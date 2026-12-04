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
