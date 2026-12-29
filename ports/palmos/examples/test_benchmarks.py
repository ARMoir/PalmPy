"""Host regressions for the exact standalone Memo Pad benchmark sources."""
from pathlib import Path
from unittest.mock import patch
import contextlib
import io
import benchmark
import bench_screen


class TestWindow:
    def __init__(self):
        self.frames = 0
        self.rows = []

    def getmaxyx(self):
        return 14, 22

    def erase(self):
        self.rows.clear()

    def addstr(self, y, x, text):
        assert (y, x) == (len(self.rows), 0)
        assert len(text) == 16
        self.rows.append(text)

    def refresh(self):
        assert len(self.rows) == 8
        assert self.rows[0] != self.rows[1]
        self.frames += 1


for module in (benchmark, bench_screen):
    path = Path(module.__file__)
    source = path.read_bytes()
    assert source.startswith(("# " + path.name + "\n").encode("ascii"))
    assert len(source) < 4096
    source.decode("ascii")

assert benchmark.integer_work(100000) == 42490
assert benchmark.float_work(2000) == 86178
assert benchmark.allocation_work(5000) == 63510
with contextlib.redirect_stdout(io.StringIO()) as output:
    benchmark.run()
assert all(str(value) in output.getvalue() for value in (42490, 86178, 63510))

window = TestWindow()
with patch.object(bench_screen, "_timer", side_effect=[86399, 1]):
    assert bench_screen.draw_frames(window, 60) == 2
assert window.frames == 60
with patch("curses.wrapper", side_effect=lambda callback: callback(TestWindow())):
    with contextlib.redirect_stdout(io.StringIO()) as output:
        bench_screen.run()
assert "60 frames" in output.getvalue()
print("PASS benchmarks (CPython)")
