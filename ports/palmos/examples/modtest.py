# Portable module regression adapted from PY86 ports/dos16/tests/MODTEST.PY.
import gc, json, errno, re, hashlib, random, struct, array, collections, io
assert errno.ENOENT > 0 and errno.EEXIST > 0 and errno.EINVAL > 0
print('PASS errno')
obj = json.loads('{"score":42,"ok":true,"nil":null,"items":[1,2,3]}')
assert obj['score'] == 42 and obj['ok'] is True
assert obj['nil'] is None and obj['items'] == [1,2,3]
data = {"name":"PalmPy","active":True,"values":[3,2,1]}
assert json.loads(json.dumps(data)) == data
assert json.loads('"escape\\n"') == 'escape\n'
print('PASS json')
assert re.match('a+b','aaabc').group(0) == 'aaab'
assert re.search('[0-9]+','clock123time').group(0) == '123'
m = re.match('(a)(b)','abc')
assert m.groups() == ('a','b') and m.span() == (0,2)
assert re.sub('a+','X','aaab') == 'Xb'
print('PASS re')
abc = b'\xba\x78\x16\xbf\x8f\x01\xcf\xea\x41\x41\x40\xde\x5d\xae\x22\x23\xb0\x03\x61\xa3\x96\x17\x7a\x9c\xb4\x10\xff\x61\xf2\x00\x15\xad'
assert hashlib.sha256(b'abc').digest() == abc
h = hashlib.sha256()
h.update(b'a')
h.update(b'bc')
assert h.digest() == abc
print('PASS hashlib')
random.seed(123)
n = random.getrandbits(8)
random.seed(123)
assert random.getrandbits(8) == n
assert 1 <= random.randint(1,6) <= 6
print('PASS random')
assert struct.unpack('>H',struct.pack('>H',12345)) == (12345,)
assert array.array('B',[1,2,3])[1] == 2
P = collections.namedtuple('P',('x','y'))
assert P(1,2).y == 2
assert io.StringIO('hello').read() == 'hello'
assert [1,2,3][:-1] == [1,2]
if hasattr(gc, 'mem_free'):
    assert gc.mem_free() > 0
print('PASS portable_modules')

# Numeric parity with CPython/PY86 (software binary64 on Palm).
import math, cmath
assert 3 / 2 == 1.5 and -7.5 / 2.5 == -3.0
assert 1.5 + 2.25 == 3.75 and 6.5 * 2 == 13.0
assert math.isclose(math.sqrt(2), 1.4142135623730951)
assert math.isclose(math.sin(math.pi / 6), 0.5)
assert math.isclose(math.cos(math.pi), -1.0)
assert math.isclose(math.exp(1), math.e)
assert math.isclose(math.log(8, 2), 3.0)
assert math.isclose(math.log2(8), 3.0)
assert math.copysign(1.0, -0.0) == -1.0
assert math.copysign(-2.0, 1.0) == 2.0
assert -7.5 // 2.0 == -4.0 and -7.5 % 2.0 == 0.5
assert math.isclose(math.atan2(1, 1), math.pi / 4)
assert math.floor(-1.25) == -2 and math.ceil(1.25) == 2
assert math.isinf(float('inf')) and math.isnan(float('nan'))
assert not math.isfinite(float('inf'))
assert math.isclose(math.erf(1), 0.8427007929497149)
assert math.isclose(math.gamma(5), 24.0)
assert math.factorial(30) == 265252859812191058636308480000000
n = 2 ** 100
assert (n + 5) % n == 5 and (n * 7) // n == 7
assert int(str(n)) == n and int(2.0 ** 50) == 2 ** 50
assert math.isclose(float(n), 2.0 ** 100)
assert (3 + 4j) * (1 - 2j) == 11 - 2j
assert abs(3 + 4j) == 5.0
assert abs(cmath.exp(1j * math.pi) + 1) < 1e-10
assert json.loads(json.dumps({'value': 1.25, 'n': n})) == {'value': 1.25, 'n': n}
assert struct.unpack('>d', struct.pack('>d', 1.25)) == (1.25,)
random.seed(123)
x = random.random()
assert 0.0 <= x < 1.0
assert math.isclose(float(str(1.23456789012345)), 1.23456789012345, rel_tol=1e-13)
print('PASS numeric_modules')
