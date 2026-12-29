# bench_screen.py
"""Fixed-size curses redraw workload, including refresh calls."""
import time


def _timer():
    try:
        return time.monotonic()
    except AttributeError:
        t = time.localtime()
        return t[3] * 3600 + t[4] * 60 + t[5]


def draw_frames(window, count):
    rows, cols = window.getmaxyx()
    if rows < 9 or cols < 17:
        raise ValueError("Need a screen of at least 17x9")
    start = _timer()
    for i in range(count):
        window.erase()
        for y in range(8):
            text = "XXXXXXXXXXXXXXXX" if (i + y) % 2 else "................"
            window.addstr(y, 0, text)
        window.refresh()
    elapsed = _timer() - start
    if elapsed < 0:
        elapsed += 86400
    return elapsed


def run():
    import curses

    print("PalmPy screen benchmark v1")
    elapsed = curses.wrapper(lambda window: draw_frames(window, 60))
    print("60 frames, 8 x 16 characters")
    if elapsed == 0:
        print("<1 s (clock resolution)")
    elif isinstance(elapsed, int):
        print("%d s (1 s clock)" % elapsed)
    else:
        print("%.3f s" % elapsed)
    print("Done")


if __name__ == "__main__":
    run()
