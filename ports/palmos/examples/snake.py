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


width = 18
height = 11
body = [(9, 5), (8, 5), (7, 5)]
dx, dy = 1, 0
score = 0
seed = 1
dead = False

def place_food():
    global seed
    if len(body) == width * height:
        return None
    seed = (seed * 17 + 23) % 997
    start = seed % (width * height)
    for offset in range(width * height):
        i = (start + offset) % (width * height)
        pos = (i % width + 1, i // width + 1)
        if pos not in body:
            return pos

food = place_food()

def steer(key):
    global dx, dy
    if key == 1 and dy != 1:
        dx, dy = 0, -1
    elif key == 2 and dy != -1:
        dx, dy = 0, 1
    elif key == 3 and dx != 1:
        dx, dy = -1, 0
    elif key == 4 and dx != -1:
        dx, dy = 1, 0

def frame(key):
    global body, food, score, dead
    if not dead and food is not None:
        steer(key)
        updated, grow = next_body(body, dx, dy, food, width, height)
        if updated is None:
            dead = True
        else:
            body = updated
            if grow:
                score += 1
                food = place_food()
    print('+' + '-' * width + '+')
    for y in range(1, height + 1):
        row = '|'
        for x in range(1, width + 1):
            p = (x, y)
            row += '@' if p == body[0] else 'o' if p in body else '*' if p == food else ' '
        print(row + '|')
    print('+' + '-' * width + '+')
    print('GAME OVER' if dead else 'YOU WIN' if food is None else 'Score: ' + str(score))
