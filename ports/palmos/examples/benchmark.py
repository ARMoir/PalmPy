# benchmark.py
"""Fixed-work CPU, floating-point and allocation benchmarks."""
import gc
import math
import time


def _timer():
    try:
        return time.monotonic()
    except AttributeError:
        t = time.localtime()
        return t[3] * 3600 + t[4] * 60 + t[5]


def _measure(label, work, count):
    gc.collect()
    start = _timer()
    result = work(count)
    elapsed = _timer() - start
    if elapsed < 0:
        elapsed += 86400
    print(label, count)
    if elapsed == 0:
        print("  <1 s (clock resolution)")
    elif isinstance(elapsed, int):
        print("  %d s (1 s clock)" % elapsed)
    else:
        print("  %.3f s" % elapsed)
    print("  Check:", result)


def integer_work(count):
    total = 0
    for i in range(count):
        total = (total + i) % 65521
    return total


def float_work(count):
    total = 0.0
    for i in range(1, count + 1):
        total += math.sqrt(i) / (i + 1)
    return int(total * 1000)


def allocation_work(count):
    total = 0
    for i in range(count):
        row = [i, i + 1, i + 2, i + 3]
        total = (total + row[3]) % 65521
    return total


def run():
    print("PalmPy CPU benchmark v1")
    print("Fixed work; lower time is better.")
    _measure("Integer", integer_work, 100000)
    _measure("Float sqrt", float_work, 2000)
    _measure("List allocation", allocation_work, 5000)
    print("Done")


if __name__ == "__main__":
    run()
