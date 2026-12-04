# From ARMoir/PY86 SNAKE.PY: original movement, collision and growth rules.
def next_body(body, dx, dy, food, width, height):
    x, y = body[0]
    head = (x + dx, y + dy)
    grow = head == food
    if head[0] < 1 or head[0] > width or head[1] < 1 or head[1] > height:
        return None, False
    # The minimum MicroPython configuration has no slicing.
    # Exclude the vacating tail unless eating, exactly as in PY86.
    limit = len(body) if grow else len(body) - 1
    updated = [head]
    for i in range(limit):
        if head == body[i]:
            return None, False
        updated.append(body[i])
    return updated, grow


WIDTH = 18
HEIGHT = 11


def _place_food(body, seed):
    area = WIDTH * HEIGHT
    if len(body) == area:
        return None, seed
    seed = (seed * 17 + 23) % 997
    start = seed % area
    for offset in range(area):
        i = (start + offset) % area
        pos = (i % WIDTH + 1, i // WIDTH + 1)
        if pos not in body:
            return pos, seed


def _draw(window, body, food, score, dead):
    border = '+' + '-' * WIDTH + '+'
    window.addstr(0, 0, border)
    for y in range(1, HEIGHT + 1):
        row = '|'
        for x in range(1, WIDTH + 1):
            p = (x, y)
            row += '@' if p == body[0] else 'o' if p in body else '*' if p == food else ' '
        window.addstr(y, 0, row + '|')
    window.addstr(HEIGHT + 1, 0, border)
    status = 'GAME OVER' if dead else 'YOU WIN' if food is None else 'Score: ' + str(score)
    window.addstr(HEIGHT + 2, 0, status + '  Q quits')


def main(window):
    import curses

    body = [(9, 5), (8, 5), (7, 5)]
    dx, dy = 1, 0
    score = 0
    dead = False
    food, seed = _place_food(body, 1)
    moves = {
        curses.KEY_UP: (0, -1),
        curses.KEY_DOWN: (0, 1),
        curses.KEY_LEFT: (-1, 0),
        curses.KEY_RIGHT: (1, 0),
    }
    window.keypad(True)
    window.timeout(250)
    while True:
        rows, columns = window.getmaxyx()
        fits = rows >= HEIGHT + 3 and columns >= WIDTH + 2
        window.erase()
        if fits:
            _draw(window, body, food, score, dead)
        elif rows > 1 and columns >= 10:
            window.addstr(0, 0, 'Need 20x14')
        window.refresh()

        key = window.getch()
        if key in (ord('q'), ord('Q'), 27):
            return
        if not fits or dead or food is None:
            continue
        move = moves.get(key)
        if move is not None and move != (-dx, -dy):
            dx, dy = move
        updated, grow = next_body(body, dx, dy, food, WIDTH, HEIGHT)
        if updated is None:
            dead = True
        else:
            body = updated
            if grow:
                score += 1
                food, seed = _place_food(body, seed)


def run():
    import curses

    curses.wrapper(main)


if __name__ == '__main__':
    run()
