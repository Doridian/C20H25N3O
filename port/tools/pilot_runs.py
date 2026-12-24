"""port/tools/pilot.py's runs: what the player of each does.  A run's text goes
into the script it writes."""

# D_80090624.shown, func_8006761C's screens
MAIN, OPTIONS, SCORES, SHIPS, LEVEL, SHIPS2, LEVEL2, NEXT_LEVEL, CONTROLS, POSITION = range(10)
SAVE_OPTIONS, BONUS, CODES, SAVE_GAME, LOAD_GAME, LOAD_OPTIONS = 0xA, 0xB, 0xF, 0x10, 0x11, 0x12
SOUND, SETTINGS, KILLS, BONUS_STAGE, NAME, END_SCORES, ALL_DONE, END_SAVE = 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x1A, 0x1B
FADE_OUT, FADE_IN = 0x1D, 0x1E
# state.gameState
PLAY, BETWEEN, PAUSED, MENU, FADE = 0, 1, 3, 5, 6
# the main menu's names and the options'
ONE, TWO, SPLIT, LOAD, HIGH, TO_OPTIONS, DEMO, TUTORIAL = range(8)
BACK, O_SAVE, O_LOAD, O_POSITION, O_SOUND, O_SETTINGS, O_CONTROLS, O_CODES = range(8)

CODE_NUMBERS = {'firewalls': 31, 'weapons': 32, 'lives': 33, 'levels': 34, 'ship': 35, 'bonus': 36, 'water': 37,
                'keep': 38, 'disable': 39}


def run(pads=1, check=(), **env):
    def mark(f):
        f.run, f.pads, f.check, f.env = True, pads, check, env
        return f
    return mark


# ---- the way about ----

def to_title(g, language=0):
    """from power-on, the films skipped"""
    g.step(299)
    while not g.running():
        if g.version == 'eu' and g.frame >= (680 if language else 740):  # (a later START takes English)
            break
        g.step(60, tap=['START'], every=60)
    if g.version == 'eu':  # new's language menu
        g.step(60)
        for _ in range(language):
            g.press('RIGHT', wait=76)
        g.press('CROSS', wait=60)
    g.until(g.running, 3000)
    g.until(lambda: g['state.demo'] and g['state.gameState'] == PAUSED, 12000)  # (eu looks for a missing card 16 times)
    if g['D_8008EB6C'] != language:
        g.fail('the texts are in language %d' % g['D_8008EB6C'])
    g.step(150)


def to_menu(g, language=0):
    to_title(g, language)
    g.press('CROSS')
    g.until(lambda: g['state.gameState'] == BETWEEN and g['D_80090624.shown'] == MAIN)
    g.step(20)


def shown(g, screen):
    g.until(lambda: g['D_80090624.shown'] == screen)
    g.step(4)


def choose(g, n, screen=None, pick=True):
    """the ring of names turned to its n-th, and CROSS"""
    for _ in range(20):
        g.until(lambda: g['D_800912FC'] == 0)
        angle = g['D_80091300[%d]' % g['D_80090624.shown']] * 2 & 0xFFF
        if (angle + 0x100 & 0xFFF) >> 9 == n:
            break
        g.press('DOWN', wait=4)
    else:
        g.fail('no name %d' % n)
    g.step(4)
    if pick:
        g.press('CROSS', wait=4)
        if screen is not None:
            shown(g, screen)


def back(g, screen):
    g.press('TRIANGLE', wait=4)
    shown(g, screen)


def code(level):
    """the buttons of the code of a level, or of a cheat (func_8006761C)"""
    c = 10000
    for _ in range(level + 1):
        c = c * 0x5E5 + 0x29 & 0xFFFF
    if not c & 0xC000:
        c += 0x8000
    return [('TRIANGLE', 'SQUARE', 'CIRCLE', 'CROSS')[c >> 14 - 2 * i & 3] for i in range(8)]


def enter_code(g, what):
    n = CODE_NUMBERS.get(what, what)
    for b in code(n):
        g.press(b, wait=6)
    g.step(10)
    if g['D_800913A8'] != n:
        g.fail('the code %s gave %d' % (what, g.signed('D_800913A8')))
    g.note('the code of %s' % what)
    g.step(30)


def codes(g, *what):
    """from the main menu, and back to it"""
    choose(g, TO_OPTIONS, OPTIONS)
    choose(g, O_CODES, CODES)
    for w in what:
        enter_code(g, w)
    back(g, OPTIONS)
    choose(g, BACK, MAIN)


# ---- in the tunnel ----

def start_level(g, level, difficulty=0):
    """from the choice of the level into the tunnel"""
    g.until(lambda: g['state.unk2FC'] == 0)
    g.step(20)
    for _ in range(difficulty):
        g.press('SQUARE', wait=60)
    for _ in range(60):
        if g['D_80091250'] == level:
            break
        g.press('RIGHT' if g['D_80091250'] < level else 'LEFT', wait=24)
    else:
        g.fail('no level %d' % level)
    g.step(60)
    g.press('CROSS')
    g.until(lambda: g['state.gameState'] == PLAY)


OBJECTS, OBJECT = 'state.objects[0].kind', 0x20


def objects(g):
    """(number, kind, flags, position, angle) of each in the tunnel"""
    base = g.addr(OBJECTS) - 4
    for i in range(150):
        at = base + i * OBJECT
        flags = g.half(at + 6)
        if flags & 0x10:
            yield i, g.bytes(at + 4, 1)[0], flags, g.word(at + 0x14), g.half(at + 0x18)


def target(g, player=0, skip=()):
    """the angle of what is nearest ahead of the ship, enemies and pick-ups"""
    length = g['state.tunnelLength'] or 1
    ships = {i: (p, a) for i, _, _, p, a in objects(g) if i < 2}
    if player not in ships:
        return None
    mine, angle = ships[player]
    best = None
    last = 0x23
    eu = g.version == 'eu'
    picks = {n + eu for n in (0x24, 0x25, 0x2A, 0x2B, 0x2E)}
    for i, kind, flags, position, at in objects(g):
        if i < 2 or not (5 <= kind <= last + eu or kind in picks) or kind in skip:
            continue
        ahead = (position - mine) % length
        if not 0x100 < ahead < 0x3000:
            continue
        off = (at - angle + 0x800 & 0xFFF) - 0x800
        cost = ahead + abs(off) * 6
        if best is None or cost < best[0]:
            best = cost, off
    return best and best[1]


def hint_shown(g):
    return 0 < g['state.hint'] < 0x80000000


def fly(g, frames, stop=lambda: False, extra=None, players=(0,)):
    """plays: turns to what is nearest and shoots, for so many frames"""
    end = g.frame + frames
    while g.frame < end and not stop():
        if g['state.gameState'] != PLAY:
            break
        if hint_shown(g):  # a hint stands over the game
            g.step(16, tap=['CROSS'], every=16)
            continue
        held, tap = [], []
        for player in players:
            prefix = '2:' * player
            off = target(g, player)
            if off is not None and abs(off) >= 0x30:
                held.append(prefix + ('LEFT' if off > 0 else 'RIGHT'))
            tap.append(prefix + 'CROSS')
            tap += [prefix + b for b in (extra(g) if extra else ())]
        g.step(8, held, tap)


def next_level(g, on=None, players=(0,)):
    """the screens after a level, up to the next one's start; `on`: at the
    screen between, before it goes on"""
    seen = None
    began = g.frame
    cross = ['2:' * p + 'CROSS' for p in players]
    while g['state.gameState'] != PLAY:
        now = g['D_80090624.shown'] if g['state.gameState'] in (BETWEEN, MENU) else None
        if now != seen:
            if now not in (None, FADE_OUT, FADE_IN):
                g.note('screen %d' % now)
            seen = now
        if g.frame - began > 9000:
            g.fail('no next level')
        if hint_shown(g):
            g.step(16, tap=['CROSS'], every=16)
        elif now == NEXT_LEVEL and g['state.unk2FC'] == 0:
            g.step(20)
            if on:
                on(g)
                on = None
                continue
            g.press('CROSS', wait=20)
        elif now == ALL_DONE:
            return False
        elif now in (KILLS, BONUS, 0xC):
            g.step(16, tap=cross, every=16)
        elif now in (NAME, END_SCORES, MAIN):
            return False
        else:
            g.step(4)
    return True


def tour(g, levels, frames=16000, extra=None, on=None, players=(0,)):
    """plays that many levels to their end, no more than `frames` each"""
    for n in range(levels):
        level = g['state.level']
        g.note('level %d' % (level + 1))
        began = g.frame
        while g['state.gameState'] == PLAY:
            fly(g, 64, extra=extra, players=players)
            if g.frame - began > frames:
                g.fail('the level has no end')
        g.note('its end after %d frames, score %d' % (g.frame - began, g['state.scores[0].score']))
        if not next_level(g, on if n + 1 < levels else None, players):
            return False
    return True


# ---- the memory card's screens (D_80091338) ----

def card_at(g, *states):
    g.until(lambda: g['D_80091338'] in states and not g['D_80091268'], 3000)
    g.step(20)


def answer(g, yes):
    g.press('RIGHT' if yes else 'LEFT', wait=40)
    g.press('CROSS', wait=8)


def save_game(g, slot, yes=True):
    """from the screen between two levels, and back to it"""
    g.press('SQUARE', wait=8)
    shown(g, SAVE_GAME)
    card_at(g, 2, 9)
    g.note('the card says %d' % g['D_80091258'])
    if g['D_80091338'] == 2 and g['D_80091258'] in (5, 10):  # to format, to make the file
        answer(g, yes)
        if not yes:
            return shown(g, NEXT_LEVEL)
        card_at(g, 2, 9)
        if g['D_80091338'] == 2 and g['D_80091258'] in (5, 10):
            answer(g, True)
            card_at(g, 2, 9)
    if g['D_80091338'] == 9:
        choose(g, slot)
        g.step(40)
        if g['D_80091338'] == 10:  # it is used
            answer(g, yes)
            if not yes:
                return shown(g, NEXT_LEVEL)
        card_at(g, 2)
    g.note('the card says %d' % g['D_80091258'])
    if g['D_80091258'] == 1:
        g.press('CROSS', wait=8)
    else:
        g.press('TRIANGLE', wait=8)
    shown(g, NEXT_LEVEL)


def load_game(g, slot):
    """from the main menu, and back to it or on to the game's next level"""
    choose(g, LOAD, LOAD_GAME)
    card_at(g, 24, 27, 37)
    g.note('the card says %d' % g['D_80091258'])
    if g['D_80091338'] == 27:
        choose(g, slot)
        g.step(40)
        answer(g, True)
        card_at(g, 24, 37)
        g.note('the card says %d' % g['D_80091258'])
    loaded = g['D_80091258'] == 1
    g.press('CROSS' if loaded else 'TRIANGLE', wait=8)
    shown(g, NEXT_LEVEL if loaded else MAIN)


def save_options(g, yes=True):
    """from the options, and back to them"""
    choose(g, O_SAVE, SAVE_OPTIONS)
    for _ in range(4):
        card_at(g, 14, 20)
        g.note('the card says %d' % g['D_80091258'])
        if g['D_80091258'] in (5, 9, 10):
            answer(g, yes)
            if not yes:
                break
        else:
            g.press('CROSS' if g['D_80091258'] == 1 else 'TRIANGLE', wait=8)
            break
    shown(g, OPTIONS)


def load_options(g, yes=True):
    choose(g, O_LOAD, LOAD_OPTIONS)
    card_at(g, 32, 35)
    g.note('the card says %d' % g['D_80091258'])
    if g['D_80091338'] == 35:
        answer(g, yes)
        if not yes:
            return shown(g, OPTIONS)
        card_at(g, 32)
        g.note('the card says %d' % g['D_80091258'])
    g.press('CROSS' if g['D_80091258'] == 1 else 'TRIANGLE', wait=8)
    shown(g, OPTIONS)


def quit_game(g):
    """SELECT and START held, then the title and the main menu again"""
    while hint_shown(g):
        g.step(16, tap=['CROSS'], every=16)
    g.step(8, ['SELECT'])
    g.step(130, ['SELECT', 'START'])
    g.step(4)
    title_to_menu(g)


def title_to_menu(g):
    g.until(lambda: g['state.demo'] and g['state.gameState'] == PAUSED, 6000)
    g.step(150)
    g.press('CROSS')
    g.until(lambda: g['state.gameState'] == BETWEEN and g['D_80090624.shown'] == MAIN)
    g.step(20)


def play(g, who=ONE, level=0, difficulty=0, ship=0):
    """from the main menu into the tunnel"""
    two = who != ONE
    choose(g, who, SHIPS2 if two else SHIPS)
    for _ in range(ship):
        g.press('RIGHT', wait=60)
        if two:
            g.press('2:LEFT', wait=60)
    g.press('CROSS', wait=30)
    if two:
        g.press('2:CROSS', wait=30)
        g.step(30)
        if g['D_80090624.shown'] == SHIPS2:
            g.press('CROSS')
    shown(g, LEVEL2 if two else LEVEL)
    start_level(g, level, difficulty)


def number(g, name, default=0):
    return int(g.options.get(name, default))


# ---- the runs ----

@run()
def saves(g):
    """A level played to its end and the game saved: the file made on an empty
    card, two of its places used, one of them again (first not, then so); the
    game left, loaded from the second and played on."""
    to_menu(g)
    play(g)

    def on(g):
        save_game(g, 0)
        save_game(g, 3)
        save_game(g, 3, yes=False)
        save_game(g, 3)
    while g['state.gameState'] == PLAY:
        fly(g, 64)
    next_level(g, on)
    fly(g, 200)
    quit_game(g)
    load_game(g, 3)
    next_level(g)
    fly(g, 200)


@run(check=('card=saves',))
def loads(g):
    """The game saves made: loaded from each place in use, and played on."""
    to_menu(g)
    load_game(g, 3)
    next_level(g)
    fly(g, 400)
    quit_game(g)
    load_game(g, 0)
    next_level(g)
    fly(g, 200)


@run(check=('card=saves:port',))
def loads_port(g):
    """The port's own card of the game saves made, loaded by the original too."""
    loads(g)


def every_card_screen(g):
    load_game(g, 0)
    choose(g, TO_OPTIONS, OPTIONS)
    load_options(g)
    save_options(g, yes=False)
    save_options(g)
    load_options(g, yes=False)
    load_options(g)
    choose(g, BACK, MAIN)


@run(check=('card=none',))
def card_none(g):
    """No memory card: a game and the options looked for, the options saved."""
    to_menu(g)
    every_card_screen(g)


@run(check=('card=full',))
def card_full(g):
    """A card without a free block: the same."""
    to_menu(g)
    every_card_screen(g)


@run(check=('card=nearly',))
def card_nearly(g):
    """A card with one free block: the options' file made and used."""
    to_menu(g)
    every_card_screen(g)


@run(check=('card=unformatted',))
def card_unformatted(g):
    """A card that isn't formatted: not to be, then to be; the options' file
    made and used."""
    to_menu(g)
    every_card_screen(g)


@run(check=('card=options', 'card-event=2700,out', 'card-event=3100,in', 'card-event=3900,out', 'card-event=4300,in',
            'card-event=5400,out'))
def card_out(g):
    """A card pulled out and put in again: before it is looked at, between the
    question and the answer, and for good."""
    to_menu(g)
    choose(g, TO_OPTIONS, OPTIONS)
    g.step(2800 - g.frame)
    load_options(g)  # no card
    g.step(3200 - g.frame)
    choose(g, O_LOAD, LOAD_OPTIONS)
    card_at(g, 32, 35)
    g.note('the card says %d' % g['D_80091258'])
    g.step(4000 - g.frame)  # pulled out at the question
    if g['D_80091338'] == 35:
        answer(g, True)
        card_at(g, 32)
        g.note('the card says %d' % g['D_80091258'])
    g.press('TRIANGLE', wait=8)
    shown(g, OPTIONS)
    g.step(4400 - g.frame)
    save_options(g)
    g.step(5410 - g.frame)
    choose(g, BACK, MAIN)
    load_game(g, 0)


def names(g, letters='ABCDEFGHIJKLMNOPQRSTUVWXYZ.', player=0):
    """a high score's name: every letter chosen, the first ones taken back"""
    table = 'ABCDEFG.HIJKLMN.OPQRSTU.VWXYZ...'
    prefix = '2:' * player
    shown(g, NAME)
    g.step(40)

    def to(cell):
        for _ in range(20):
            at = g['D_8009138C[%d]' % player]
            if at == cell:
                return
            if at >> 3 != cell >> 3:
                g.press(prefix + ('DOWN' if (cell >> 3) - (at >> 3) & 3 <= 2 else 'UP'))
            else:
                g.press(prefix + ('RIGHT' if (cell - at) % 7 <= 3 else 'LEFT'))
        g.fail('no letter at %d' % cell)
    count = 0
    for letter in letters:
        if count == 3:
            for _ in range(3):
                to(0x1D)
                g.press(prefix + 'CROSS')
            count = 0
        to(0x1C if letter == '.' else table.index(letter))
        g.press(prefix + 'CROSS')
        count += 1
    to(0x1E)
    g.press(prefix + 'CROSS')


def die(g, players=(0,), frames=20000):
    """plays on without shooting, to the game's end"""
    began = g.frame
    while g['state.gameState'] == PLAY or g['state.gameState'] == FADE:
        if g.frame - began > frames:
            g.fail('still alive')
        g.step(64, tap=['CROSS'] if hint_shown(g) else (), every=16)


@run()
def scores(g):
    """A game over with a new high score: its name entered with every letter
    of the table, the scores saved; and another game over, its name too."""
    to_menu(g)
    codes(g, 'levels')
    play(g, level=12)
    fly(g, 1500)
    die(g)
    names(g)
    shown(g, END_SCORES)
    g.step(60)
    g.press('SQUARE', wait=8)
    shown(g, END_SAVE)
    for _ in range(4):
        card_at(g, 40, 41)
        g.note('the card says %d' % g['D_80091258'])
        if g['D_80091258'] in (5, 9, 10):
            answer(g, True)
        else:
            break
    g.press('CROSS', wait=8)
    shown(g, END_SCORES)
    g.step(60)
    g.press('CROSS', wait=8)
    title_to_menu(g)
    choose(g, HIGH, SCORES)
    g.step(200)


@run(check=('card=scores',))
def scores_loaded(g):
    """The scores saved, as a new start finds them, and loaded with the
    options."""
    to_menu(g)
    choose(g, HIGH, SCORES)
    g.step(200)
    back(g, MAIN)
    choose(g, TO_OPTIONS, OPTIONS)
    load_options(g)
    choose(g, BACK, MAIN)
    choose(g, HIGH, SCORES)
    g.step(300)


@run(pads=2)
def scores_two(g):
    """Two players' game over: the second player's name and the first's."""
    to_menu(g)
    codes(g, 'levels')
    play(g, TWO, level=12)
    fly(g, 1500, players=(0, 1))
    die(g, (0, 1))
    for _ in range(2):
        if g['D_80090624.next'] == NAME or g['D_80090624.shown'] == NAME:
            shown(g, NAME)
            player = g['state.unk394'] - 1 & 1
            g.note("player %d's name" % (player + 1))
            names(g, 'KLM' if player else 'XYZ', player)
            g.step(60)
    shown(g, END_SCORES)
    g.step(100)
    g.press('CROSS', wait=8)
    title_to_menu(g)


# ---- the options ----

@run()
def options(g):
    """Every one of the options: the picture moved, each row of the sound and
    of the game's settings, all layouts of the buttons and one of its own, the
    codes; saved, and changed, and loaded again; then played."""
    to_menu(g)
    choose(g, TO_OPTIONS, OPTIONS)
    choose(g, O_POSITION, POSITION)
    for b in ('RIGHT', 'DOWN', 'LEFT', 'UP'):
        g.step(60, [b])
        g.step(10)
    g.step(30, ['RIGHT', 'DOWN'])
    g.step(4)
    g.press('CROSS')
    shown(g, OPTIONS)
    choose(g, O_SOUND, SOUND)
    for _ in range(4):
        g.press('LEFT', wait=20)
    for _ in range(3):
        g.press('DOWN', wait=12)
        g.step(60, ['LEFT'])
        g.step(20, ['RIGHT'])
        g.step(4)
    g.press('DOWN', wait=12)
    for _ in range(8):
        g.press('RIGHT', wait=60)
    g.press('LEFT', wait=60)
    g.press('DOWN', wait=12)
    g.press('UP', wait=12)
    g.press('UP', wait=12)
    back(g, OPTIONS)
    choose(g, O_SETTINGS, SETTINGS)
    for _ in range(5):
        for b in ('LEFT', 'LEFT', 'RIGHT', 'LEFT'):
            g.press(b, wait=12)
        g.press('DOWN', wait=12)
    g.press('UP', wait=12)
    back(g, OPTIONS)
    own_buttons(g)
    save_options(g)
    choose(g, O_SETTINGS, SETTINGS)
    g.press('RIGHT', wait=12)
    back(g, OPTIONS)
    load_options(g)
    choose(g, BACK, MAIN)
    play(g)
    fly(g, 900, extra=lambda g: ['SQUARE'])


def own_buttons(g):
    """the layouts looked at, then one made of one's own (the sixth, START), once
    given up (SELECT) and once to its end"""
    choose(g, O_CONTROLS, CONTROLS)
    for _ in range(6):
        g.press('RIGHT', wait=80)
    g.press('LEFT', wait=80)
    g.press('START', wait=30)
    g.press('UP', wait=30)
    g.press('SELECT', wait=30)
    g.press('START', wait=30)
    # (in the order they are asked for: left and right as they are, SQUARE and CIRCLE changed over, L1 and R1 too)
    for b in ('LEFT', 'RIGHT', 'SQUARE', 'CIRCLE', 'TRIANGLE', 'L1', 'UP', 'L2', 'DOWN', 'R1', 'R2'):
        g.press(b, wait=30)
    g.step(40)
    if g['D_80090C1C[0].unkC']:
        g.fail('a button is still asked for')
    g.press('TRIANGLE', wait=30)
    shown(g, OPTIONS)


@run(check=('card=options',))
def options_kept(g):
    """The options another start saved: loaded, seen in play."""
    to_menu(g)
    choose(g, TO_OPTIONS, OPTIONS)
    load_options(g)
    choose(g, BACK, MAIN)
    play(g)
    fly(g, 600, extra=lambda g: ['SQUARE', 'CIRCLE'])


def settings_play(g, wanted, layout, sound=0):
    """a set of settings, (row, how often RIGHT), the layout of the buttons"""
    to_menu(g)
    codes(g, 'firewalls', 'weapons', 'water')
    choose(g, TO_OPTIONS, OPTIONS)
    choose(g, O_SETTINGS, SETTINGS)
    for row in range(5):
        for _ in range(wanted[row]):
            g.press('RIGHT', wait=12)
        g.press('DOWN', wait=12)
    back(g, OPTIONS)
    if sound:
        choose(g, O_SOUND, SOUND)
        for _ in range(sound):
            g.press('RIGHT', wait=20)
        back(g, OPTIONS)
    choose(g, O_CONTROLS, CONTROLS)
    for _ in range(layout):
        g.press('RIGHT', wait=80)
    g.press('TRIANGLE', wait=30)
    shown(g, OPTIONS)
    choose(g, BACK, MAIN)
    play(g)
    turns = [('SQUARE',), ('CIRCLE',), ('TRIANGLE',), ('L1',), ('R1',), ('L2',), ('R2',), ('UP',), ('DOWN',), ('L1', 'R1')]
    for b in turns:
        g.note(' '.join(b))
        fly(g, 160, extra=lambda g, b=b: b)
    g.press('START', wait=60)  # the pause
    for b in ('SELECT', 'DOWN', 'UP', 'LEFT', 'RIGHT', 'CROSS'):
        if g['state.gameState'] == PAUSED:
            g.press(b, wait=30)
    if g['state.gameState'] == PAUSED:
        g.press('START', wait=30)
    fly(g, 300)


@run()
def settings_1(g):
    """Each first other value of the game's settings, the second layout of the
    buttons, every button in play, the pause; the sound's second mode."""
    settings_play(g, (1, 1, 1, 1, 1), 1, 1)


@run()
def settings_2(g):
    """The settings' second other values, the third layout, the third mode."""
    settings_play(g, (2, 2, 0, 1, 0), 2, 2)


@run()
def settings_3(g):
    """The fourth layout, the camera not turning."""
    settings_play(g, (0, 1, 1, 0, 1), 3)


@run()
def settings_4(g):
    """The fifth layout, hatching at random."""
    settings_play(g, (1, 0, 0, 1, 1), 4)


def paused(g):
    return g['state.flags'] & 1


def pause(g, on=True):
    """START until the game stands still or goes on, hints put away first"""
    while hint_shown(g):
        g.step(16, tap=['CROSS'], every=16)
    for _ in range(10):
        if paused(g) == on:
            return
        g.press('START', wait=30)
    g.fail('START does nothing: flags %#x' % g['state.flags'])


def pause_quit(g, *answers):
    """START, SELECT: the pause menu, and what is pressed in it"""
    pause(g)
    g.press('SELECT', wait=40)
    for b in answers:
        g.press(b, wait=30)


@run(pads=2)
def pauses(g):
    """The pause and its menu, the settings in play with every row changed,
    "quit" answered both ways in each; the controllers pulled out in play and
    in a menu; the same by player 2 on a split screen."""
    to_menu(g)
    codes(g, 'firewalls', 'weapons')
    play(g)
    fly(g, 400)
    pause(g)
    for _ in range(3):
        g.press('CROSS', wait=30)  # the views
    pause(g, False)
    pause_quit(g, 'DOWN', 'UP', 'CROSS')  # goes on
    fly(g, 200)
    pause_quit(g, 'DOWN', 'CROSS', 'UP', 'CROSS')  # quit?  no
    fly(g, 200)
    pause(g, False)
    g.press('SELECT', wait=60)  # the settings
    for row in range(6):
        for b in ('RIGHT', 'RIGHT', 'LEFT', 'LEFT', 'LEFT', 'RIGHT'):
            g.press(b, wait=20)
        g.step(40, ['LEFT'])
        g.step(40, ['RIGHT'])
        g.press('DOWN', wait=20)
    for b in ('UP', 'DOWN', 'CROSS', 'RIGHT', 'LEFT', 'CROSS', 'CROSS', 'TRIANGLE', 'DOWN', 'UP'):
        g.press(b, wait=30)
    g.press('START', wait=60)
    fly(g, 300)
    g.note('pad 1 out')
    g.step(200, ['UNPLUGGED'])
    g.step(120)
    pause(g, False)
    fly(g, 200)
    g.note('the settings: quit')
    g.press('SELECT', wait=60)
    g.press('UP', wait=30)
    for b in ('DOWN',) * 7:
        if g['D_8008EC84'] == 6:
            break
        g.press(b, wait=20)
    for b in ('CROSS', 'RIGHT', 'CROSS'):
        g.press(b, wait=30)
    g.until(lambda: g['state.gameState'] != PLAY or g['state.demo'])
    g.step(300)
    g.note('two')
    if g['state.demo']:
        title_to_menu(g)
    else:
        for _ in range(60):
            if g['state.gameState'] == BETWEEN and g['D_80090624.shown'] == MAIN:
                break
            g.press('CROSS', wait=60)
    g.step(200, ['UNPLUGGED'])
    g.step(60)
    play(g, SPLIT)
    fly(g, 400, players=(0, 1))
    g.note('pad 2 out')
    g.step(200, ['2:UNPLUGGED'])
    g.step(120)
    if paused(g):
        g.press('2:START', wait=60)
    fly(g, 200, players=(0, 1))
    g.press('2:SELECT', wait=60)
    for b in ('2:DOWN', '2:RIGHT', '2:LEFT', '2:SELECT'):
        g.press(b, wait=30)
    fly(g, 100, players=(0, 1))
    g.press('2:START', wait=60)
    g.press('2:CROSS', wait=30)
    g.press('2:SELECT', wait=40)
    for b in ('2:DOWN', '2:CROSS', '2:DOWN', '2:CROSS'):
        g.press(b, wait=30)
    g.step(600)


@run(check=('lid-event=6000,open', 'lid-event=6400,close', 'lid-event=9000,open', 'lid-event=9300,close',))
def lid(g):
    """The console's lid opened and closed in play, twice."""
    to_menu(g)
    codes(g, 'firewalls', 'weapons', 'lives')
    play(g)
    while g.frame < 12000:
        if paused(g):
            g.step(60)
            if g.frame > 6800 and not 8900 < g.frame < 10000:
                g.press('START', wait=60)
        else:
            fly(g, 60)
            if g['state.gameState'] != PLAY:
                g.step(60, tap=['CROSS'], every=60)


@run(pads=2)
def alone(g):
    """A split screen on which player 2 does nothing: once his ships are gone
    player 1 goes on alone, --set from=N,of=M through the levels."""
    to_menu(g)
    if number(g, 'from'):
        codes(g, 'levels', 'firewalls', 'weapons')
    play(g, SPLIT, level=number(g, 'from'), difficulty=number(g, 'difficulty', 1))
    end = g.frame + number(g, 'frames', 24000)
    while g.frame < end:
        if g['state.gameState'] == PLAY:
            fly(g, 200, extra=weapons)
        else:
            g.step(60, tap=['CROSS'], every=60)


# ---- the levels ----

def weapons(g):
    """each special weapon in its turn, a firewall now and then"""
    n = g.frame // 8
    return ['SQUARE'] * (n % 4 == 0) + ['CIRCLE'] * (n % 61 == 0) + ['R1'] * (n % 97 == 0) + ['TRIANGLE'] * (n % 89 == 0)


@run()
def levels(g):
    """Levels played to their ends, one after the other: --set from=N of=N
    difficulty=0-2 ship=N who=0-2 (one player, two, two with half the picture
    each) bonus=1."""
    who, two = number(g, 'who'), number(g, 'who') > 0
    to_menu(g)
    codes(g, 'firewalls', 'weapons', 'lives', 'levels', *(['bonus'] if number(g, 'bonus') else []))
    play(g, who, number(g, 'from'), number(g, 'difficulty'), number(g, 'ship'))
    players = (0, 1) if two else (0,)
    tour(g, number(g, 'of', 1), extra=weapons, players=players)


levels.pads = 2


@run()
def ending(g):
    """The last level, the ending (which NEW.EXE plays), and the game after it.
    eu's hard difficulty has 15 levels: --set level=14 difficulty=2."""
    to_menu(g)
    codes(g, 'firewalls', 'weapons', 'lives', 'levels')
    play(g, level=number(g, 'level', 29), difficulty=number(g, 'difficulty'))
    tour(g, 1, extra=weapons)
    g.step(100)
    g.press('CROSS', wait=60)
    g.until(lambda: not g.running(), 3000)
    g.note('the ending')
    g.until(g.running, 30000)
    g.note('the game again')
    g.until(lambda: NAME in (g['D_80090624.shown'], g['D_80090624.next']) or g['state.demo'], 3000)
    if g['D_80090624.shown'] == NAME or g['D_80090624.next'] == NAME:
        names(g, 'END')
        shown(g, END_SCORES)
        g.step(100)
        g.press('CROSS', wait=8)
    title_to_menu(g)


@run()
def languages(g):
    """eu's languages (--set language=0-5): every screen with words of its
    own, the hints of the tutorial and of the first level."""
    to_menu(g, number(g, 'language'))
    load_game(g, 0)
    choose(g, HIGH, SCORES)
    g.step(60)
    back(g, MAIN)
    choose(g, TO_OPTIONS, OPTIONS)
    load_options(g)
    save_options(g)
    choose(g, O_POSITION, POSITION)
    g.step(40)
    back(g, OPTIONS)
    choose(g, O_SOUND, SOUND)
    for _ in range(4):
        g.press('RIGHT', wait=30)
    back(g, OPTIONS)
    choose(g, O_SETTINGS, SETTINGS)
    for _ in range(5):
        for _ in range(3):
            g.press('RIGHT', wait=16)
        g.press('DOWN', wait=16)
    back(g, OPTIONS)
    choose(g, O_CONTROLS, CONTROLS)
    for _ in range(6):
        g.press('RIGHT', wait=90)
    g.press('TRIANGLE', wait=30)
    shown(g, OPTIONS)
    choose(g, O_CODES, CODES)
    for w in ('firewalls', 'weapons', 'lives', 'levels', 'ship', 'bonus', 'water', 'keep', 20, 'disable'):
        enter_code(g, w)
    back(g, OPTIONS)
    choose(g, BACK, MAIN)
    choose(g, TUTORIAL)
    g.until(lambda: g['state.gameState'] == PLAY, 3000)
    fly(g, 3000)
    quit_game(g)
    play(g)
    fly(g, 1200)
