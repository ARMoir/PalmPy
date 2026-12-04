"""Run a Palm 68K PRC with a narrow trap model, without Palm ROM or hardware."""
import argparse
import collections
import hashlib
import struct
from pathlib import Path

from unicorn import UC_ARCH_M68K, UC_HOOK_INTR, UC_HOOK_MEM_WRITE, UC_MODE_BIG_ENDIAN, Uc
from unicorn.m68k_const import (UC_CPU_M68K_M68000, UC_M68K_REG_A0,
    UC_M68K_REG_A1, UC_M68K_REG_A5, UC_M68K_REG_A7, UC_M68K_REG_D0,
    UC_M68K_REG_D1, UC_M68K_REG_PC)

APP, PREVIOUS, GLOBAL, RET = 0x40000, 0x41100, 0x42000, 0x1000
STACK_TOP, STACK_BOTTOM, RESOURCE = 0x90000, 0x82000, 0xa0000


def resources(data):
    count, = struct.unpack_from('>H', data, 76)
    rows = sorted((offset, kind.decode('ascii'), ident) for kind, ident, offset in
                  (struct.unpack_from('>4sHI', data, 78 + 10 * i) for i in range(count)))
    rows.append((len(data), '', 0))
    return {(kind, ident): data[offset:end] for (offset, kind, ident), (end, _, _) in zip(rows, rows[1:])}


def run(prc, code_base, heap_base, command, failed_allocation, expected_text):
    uc = Uc(UC_ARCH_M68K, UC_MODE_BIG_ENDIAN)
    uc.ctl_set_cpu_model(UC_CPU_M68K_M68000)
    uc.mem_map(0x1000, 0x7ff000)
    uc.mem_write(code_base, prc['code', 1])
    handles = {}
    cursor = RESOURCE
    for (kind, ident), binary in prc.items():
        if kind == 'code':
            continue
        handle, data_ptr = cursor, cursor + 0x10
        uc.mem_write(data_ptr, binary)
        handles[handle] = (kind, ident, data_ptr, len(binary))
        cursor = (data_ptr + len(binary) + 3) & ~3
    uc.mem_write(APP, struct.pack('>hIH', command, 0, 4 if command == 0 else 0))
    uc.mem_write(STACK_TOP - 4, struct.pack('>I', RET))
    uc.reg_write(UC_M68K_REG_A5, PREVIOUS)
    uc.reg_write(UC_M68K_REG_A7, STACK_TOP - 4)
    opened = collections.Counter()
    locked = collections.Counter()
    allocated = {}
    calls = []
    alerts = []
    asserted_heap_write = False
    next_heap = heap_base
    next_storage = 0x600000
    features = {}
    dynamic_peak = 0
    allocation_attempt = 0

    def trap(cpu, vector, _):
        nonlocal asserted_heap_write, next_heap, next_storage, allocation_attempt, dynamic_peak
        pc = cpu.reg_read(UC_M68K_REG_PC)
        sp = cpu.reg_read(UC_M68K_REG_A7)
        opcode, selector = struct.unpack('>HH', cpu.mem_read(pc, 4))
        assert vector == 47 and opcode == 0x4e4f, (vector, hex(pc), hex(opcode), hex(selector))
        assert sp % 2 == 0 and (STACK_BOTTOM <= sp < STACK_TOP or
                               any(base <= sp < base + size for base, size in allocated.items()))

        def args(fmt):
            return struct.unpack('>' + fmt, cpu.mem_read(sp, struct.calcsize('>' + fmt)))

        d0 = a0 = 0
        if selector == 0xa08f:   # SysAppStartup
            out = args('III')
            assert all(STACK_BOTTOM <= ptr < STACK_TOP and ptr % 2 == 0 for ptr in out)
            for pointer, value in zip(out, (APP, PREVIOUS, GLOBAL)):
                cpu.mem_write(pointer, struct.pack('>I', value))
            cpu.reg_write(UC_M68K_REG_A5, GLOBAL)
            calls.append(('startup',))
        elif selector == 0xa090: # SysAppExit
            assert args('III') == (APP, PREVIOUS, GLOBAL), tuple(map(hex, args('III')))
            cpu.reg_write(UC_M68K_REG_A5, PREVIOUS)
            calls.append(('exit',))
        elif selector == 0xa013: # MemPtrNew
            size, = args('I')
            assert 0 < size < 65536 and next_heap not in allocated
            allocation_attempt += 1
            a0 = 0 if allocation_attempt == failed_allocation else next_heap
            if a0:
                allocated[a0] = size
                dynamic_peak = max(dynamic_peak, sum(allocated.values()))
                # Model a constrained dynamic heap, separately from storage.
                assert not expected_text or dynamic_peak <= 96 * 1024, dynamic_peak
                cpu.mem_write(a0, b'\xd3' * size)
                next_heap += (size + 0xdfff) & ~0xfff
            calls.append(('allocate', size))
        elif selector == 0xa27b: # FtrGet, ROM version
            creator, number, out = args('IHI')
            assert creator == int.from_bytes(b'psys', 'big') and number == 1
            cpu.mem_write(out, struct.pack('>I', 0x03503000))
        elif selector == 0xa35a: # FtrPtrNew
            creator, number, size, out = args('IHII')
            assert creator == int.from_bytes(b'PyPy', 'big')
            assert 0x7100 <= number < 0x7106 and 0 < size < 65536
            assert number not in features
            allocation_attempt += 1
            if allocation_attempt == failed_allocation:
                d0 = 1
            else:
                ptr = next_storage
                next_storage += (size + 0xfff) & ~0xfff
                features[number] = (ptr, size)
                cpu.mem_write(ptr, b'\xd3' * size)
                cpu.mem_write(out, struct.pack('>I', ptr))
            calls.append(('storage allocate', size))
        elif selector == 0xa35b: # FtrPtrFree
            creator, number = args('IH')
            assert creator == int.from_bytes(b'PyPy', 'big')
            _, size = features.pop(number)
            calls.append(('storage free', size))
        elif selector == 0xa076: # DmWrite, only to allocated feature memory
            ptr, offset, source, size = args('IIII')
            assert any(ptr == base and offset + size <= length
                       for base, length in features.values()), (ptr, offset, size)
            cpu.mem_write(ptr + offset, bytes(cpu.mem_read(source, size)))
        elif selector == 0xa012: # MemChunkFree
            pointer, = args('I')
            size = allocated.pop(pointer)
            calls.append(('free', size))
        elif selector == 0xa027: # MemSet
            pointer, size, value = args('IIB')
            is_heap = any(base <= pointer and pointer + size <= base + length
                          for base, length in allocated.items())
            assert (is_heap or STACK_BOTTOM <= pointer and pointer + size < STACK_TOP) and value == 0, (hex(pointer), size, value)
            cpu.mem_write(pointer, b'\0' * size)
            asserted_heap_write |= is_heap
            calls.append(('set', size))
        elif selector == 0xa026: # MemMove
            dest, source, size = args('III')
            assert 0 < size < 0x40000
            value = cpu.mem_read(source, size)
            cpu.mem_write(dest, bytes(value))
            calls.append(('move', size, bytes(value) if size == 4 else None))
        elif selector == 0xa192: # FrmAlert
            alert, = args('H')
            assert ('Talt', alert) in prc, alert
            assert not allocated, allocated
            alerts.append(alert)
            calls.append(('alert', alert))
        elif selector == 0xa194: # FrmCustomAlert
            alert, text, second, third = args('HIII')
            assert ('Talt', alert) in prc and not allocated and not features, (alert, allocated)
            def read_string(address):
                return bytes(cpu.mem_read(address, 512)).split(b'\0', 1)[0].decode('ascii')

            assert read_string(second) == read_string(third) == ''
            message = read_string(text)
            assert message == (expected_text if not failed_allocation else ''), message
            alerts.append(alert)
            calls.append(('custom alert', alert, message))
        elif selector == 0xa060: # DmGet1Resource
            kind, ident = args('4sH')
            kind = kind.decode('ascii')
            for handle, (rk, ri, _, _) in handles.items():
                if (kind, ident) == (rk, ri):
                    opened[handle] += 1
                    a0 = handle
                    break
            calls.append(('resource', kind, ident, bool(a0)))
        elif selector == 0xa02d: # MemHandleSize
            handle, = args('I')
            assert opened[handle] > 0
            d0 = handles[handle][3]
        elif selector == 0xa021: # MemHandleLock
            handle, = args('I')
            assert opened[handle] > 0
            locked[handle] += 1
            a0 = handles[handle][2]
        elif selector == 0xa022: # MemHandleUnlock
            handle, = args('I')
            assert locked[handle] > 0
            locked[handle] -= 1
        elif selector == 0xa061: # DmReleaseResource
            handle, = args('I')
            assert opened[handle] > 0 and not locked[handle]
            opened[handle] -= 1
        else:
            raise AssertionError(f'unmodeled trap {selector:#x} at {pc:#x}')
        cpu.reg_write(UC_M68K_REG_D0, d0)
        cpu.reg_write(UC_M68K_REG_A0, a0)
        cpu.reg_write(UC_M68K_REG_D1, 0xdeadbeef)
        cpu.reg_write(UC_M68K_REG_A1, 0xdeadbeef)
        cpu.reg_write(UC_M68K_REG_PC, pc + 4)

    def protect_storage(cpu, access, address, size, value, _):
        assert not any(address < base + length and address + size > base
                       for base, length in features.values()), 'Direct write to storage code'
    uc.hook_add(UC_HOOK_MEM_WRITE, protect_storage)
    uc.hook_add(UC_HOOK_INTR, trap)
    uc.emu_start(code_base, RET, timeout=15_000_000, count=20_000_000)
    assert uc.reg_read(UC_M68K_REG_PC) == RET, hex(uc.reg_read(UC_M68K_REG_PC))
    assert uc.reg_read(UC_M68K_REG_D0) == 0, hex(uc.reg_read(UC_M68K_REG_D0))
    assert uc.reg_read(UC_M68K_REG_A7) == STACK_TOP
    assert not allocated and not features and not +opened and not +locked
    expected_alert = [] if command else [1001 if failed_allocation else 1000]
    assert calls[0] == ('startup',) and calls[-1] == ('exit',)
    assert alerts == expected_alert, calls
    if failed_allocation:
        assert allocation_attempt == failed_allocation
    if not command and not failed_allocation:
        assert asserted_heap_write
        if ('PyRl', 0) in prc:
            if expected_text is None:
                assert ('move', 4, b'Py35') in calls, calls
            else:
                assert ('custom alert', 1000, expected_text) in calls
        else:
            assert ('allocate', 32768) in calls
    if command:
        assert calls == [('startup',), ('exit',)]
    print(f'dynamic peak={dynamic_peak} bytes; code={code_base:#x}, heap={heap_base:#x}, cmd={command}, allocation_failure={failed_allocation}: {calls}')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('prc', type=Path)
    parser.add_argument('--runtime', action='store_true', help='Verify the embedded Python output')
    opts = parser.parse_args()
    expected_text = (
        "MicroPython 1.29.0, m68000 big-endian, 32768-byte GC heap\n"
        "Hello from PalmPy!\n"
        "Python arithmetic, exceptions and GC passed\n"
        "Uncaught Python exception crossed the C boundary\n"
    ) if opts.runtime else None
    data = opts.prc.read_bytes()
    print(f'{opts.prc.name}, SHA-256 {hashlib.sha256(data).hexdigest()}')
    prc = resources(data)
    print(f'{len(data)} bytes, resource lengths: {[(k, len(v)) for k, v in prc.items()]}')
    for code, heap in ((0x10000, 0x110000), (0x20002, 0x410002)):
        run(prc, code, heap, 0, 0, expected_text)
    metadata = prc.get(('PyRl', 0))
    banks = 0
    if metadata:
        bank_count, = struct.unpack_from('>I', metadata)
        banks = sum(struct.unpack_from('>II', metadata, 12 + 8 * i)[1] != 0 for i in range(bank_count))
    allocations = (banks or 1) + int(expected_text is not None)
    for attempt in range(1, allocations + 1):
        run(prc, 0x10000, 0x110000, 0, attempt, expected_text)
    run(prc, 0x10000, 0x110000, 1, 0, expected_text)
    print('PASS: Unicorn m68000, synthetic Palm trap model (no Palm OS ROM)')
