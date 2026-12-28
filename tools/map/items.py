#!/usr/bin/env python3
"""Writes tools/map/map.json, the list of all that is in the original, and
gfx/pictures.json, the tables that the build reads. docs/map.md explains them."""
import json
import pathlib

ROOT = pathlib.Path(__file__).resolve().parents[2]
FIRST, OFFSET = 0x5C6B, 7045
MEM = bytes(FIRST) + (ROOT / 'original' / 'MATCHPOI.TAP').read_bytes()[OFFSET:OFFSET + 0x10000 - FIRST]
items, pictures = [], []


def word(at):
    return MEM[at] | MEM[at + 1] << 8


def add(name, kind, at, length, **more):
    items.append({'id': name, 'kind': kind, 'pieces': [{'file': 1, 'offset': OFFSET + at - FIRST, 'length': length}],
                  'address': f'0x{at:04X}', **more})


def tape(name, offset, length, note):
    items.append({'id': name, 'kind': 'tape', 'pieces': [{'file': 1, 'offset': offset, 'length': length}], 'note': note})


def picture(name, at, used_by):
    """A picture with its height and its width in bytes before it."""
    height, width = MEM[at], MEM[at + 1]
    add(f'{name}/size', 'bytes', at, 2)
    add(name, 'bitmap', at + 2, height * width, width_bytes=width, height=height, used_by=used_by)
    if name.count('/') == 1:
        pictures.append({'id': name, 'region': 'game', 'address': f'0x{at + 2:04X}', 'kind': 'bitmap',
                         'width_bytes': width, 'height': height, 'sets': ['people']})


def shifted(name, table, used_by, copies=8):
    """A list of 8 places: the picture, then copies moved by 1 to 7 pixels.
    Some lists name one picture 8 times."""
    add(f'{name}/copies', 'places', table, 16)
    seen = []
    for n in range(copies):
        at = word(table + 2 * n)
        if at not in seen:
            picture(name if not seen else f'{name}/copy{n}', at, used_by)
            seen.append(at)


# --- the tape ---------------------------------------------------------------
tape('tape/header1', 0, 21, 'header: BASIC, 61 bytes, starts at line 10')
tape('tape/loader', 21, 65, 'BASIC: loads the next block to the screen, then calls 23296')
tape('tape/header2', 86, 21, 'header: bytes, 6931')
tape('tape/screen_head', 107, 3, 'length and flag')
items.append({'id': 'loading/screen', 'kind': 'screen', 'pieces': [{'file': 1, 'offset': 110, 'length': 6912}],
              'address': '0x4000', 'attributes': True})
items.append({'id': 'tape/loader2', 'kind': 'code', 'pieces': [{'file': 1, 'offset': 7022, 'length': 19}],
              'address': '0x5B00', 'note': 'loads the main block to 0x5C6B and jumps to 0x6300'})
tape('tape/main_head', 7041, 4, 'the checksum of the screen, then length and flag')
tape('tape/end', OFFSET + 0x10000 - FIRST, 1, 'checksum')

# --- pictures ---------------------------------------------------------------
add('court/screen', 'screen', 0x6303, 6912, attributes=True, used_by='the match; the clean copy that sprites are erased with')
add('court/crowd', 'bitmap', 0xC4E5, 512, width_bytes=8, height=64,
    used_by='rows 8 to 71 of the court, 4 bytes at each side, while the ball is near')
add('end/screen', 'cut_rows', 0x7E03, 0x8E50 - 0x7E03, rows=192, used_by='after a match won, by 0xEFD3')
pictures.append({'id': 'court/screen', 'region': 'game', 'address': '0x6303', 'kind': 'screen', 'sets': ['court']})
pictures.append({'id': 'court/crowd', 'region': 'game', 'address': '0xC4E5', 'kind': 'bitmap',
                 'width_bytes': 8, 'height': 64, 'sets': ['court']})

BODIES = {'low_left': 0xB7EC, 'mid_left': 0xB7FE, 'up_left': 0xB810, 'over_left': 0xB822, 'end_left': 0xB834,
          'low_right': 0xB0FE, 'mid_right': 0xB110, 'up_right': 0xB122, 'over_right': 0xB134, 'end_right': 0xB146}
SERVES = {'near0': 0xB967, 'near1': 0xBC70, 'near2': 0xBCE4, 'near3': 0xBD40,
          'far0': 0xBA9C, 'far1': 0xBE3B, 'far2': 0xBE97, 'far3': 0xBEF3}
for group, table in (('body', BODIES), ('serve', SERVES)):
    for name, at in table.items():
        add(f'{group}/{name}/moved', 'word', at, 2, note='1: the picture is 8 pixels more to the left')
        shifted(f'{group}/{name}', at + 2, 'the upper half of a player')
for way, table in (('right', 0xAAA4), ('left', 0xA6C6)):
    add(f'legs/{way}', 'places', table, 10)
    for n in range(5):
        shifted(f'legs/{way}{n}', word(table + 2 * n), 'the lower half of a player who runs')
for name, at in {'near0': 0xBB50, 'near1': 0xBDE8, 'near2': 0xBDEB, 'near3': 0xBDEE,
                 'far0': 0xBC23, 'far1': 0xBF9B, 'far2': 0xBF9E, 'far3': 0xBFA1}.items():
    add(f'legs/{name}/place', 'bytes', at, 3, note='100, then the place of the list')
    shifted(f'legs/{name}', word(at + 1), 'the lower half of the server')


def frames(name, table, count, used_by, own=None):
    add(f'{name}/places', 'places', table, count * 2)
    for n in range(count):
        picture(f'{name}{n:02}' if own is None else own(n), word(table + 2 * n), used_by)


frames('lose/', 0xCBAF, 12, 'the near player after he lost to the far one')
frames('win/', 0xD013, 10, 'the near player after he won')
frames('boy/run', 0xC009, 8, 'a ball boy to the right', lambda n: f'boy/run{n}')
frames('boy/mirror', 0xC29B, 8, 'a ball boy to the left', lambda n: f'boy/mirror/{n}')
frames('boy/left', 0xC3B9, 8, 'a ball boy who waits', lambda n: 'boy/left' if not n else f'boy/left/copy{n}')
frames('boy/right', 0xC4D5, 8, 'a ball boy who waits', lambda n: 'boy/right' if not n else f'boy/right/copy{n}')
frames('ball/ball', 0xBFC6, 8, 'the ball', lambda n: 'ball/ball' if not n else f'ball/ball/copy{n}')
frames('ball/shadow', 0xF9A7, 8, 'the place of the ball on the ground',
       lambda n: 'ball/shadow' if not n else f'ball/shadow/copy{n}')
add('font/letters', 'font5', 0xF8E8, 140, count=28, used_by='0xF896: the menu; the codes from 64 on, 5 rows of 3 pixels')
add('font/space', 'font5', 0xF974, 5, count=1)

# --- tables -----------------------------------------------------------------
add('basic/program', 'junk', 0x5C6B, 0x6300 - 0x5C6B, note='what was in the memory of the author: a BASIC program for the tapes')
add('code/start', 'code', 0x6300, 3)
add('text/waits', 'table', 0x8E52, 4, note='y and x of the player who waits for a serve, near and far')
add('state/match', 'state', 0x8E56, 0x8ED4 - 0x8E56)
add('table/ends', 'table', 0x8ED4, 0x8F32 - 0x8ED4, note='all that differs between the two ends')
add('table/serves', 'table', 0x8F32, 68, note='all that differs between the four serves')
add('state/rows', 'state', 0x8F76, 0x9952 - 0x8F76, note='sprites, addresses of the rows, a copy of a part of the court')
add('table/keyboard', 'table', 0x9952, 9, note='the ports of the keyboard')
add('state/keys', 'state', 0x995B, 0x9977 - 0x995B)
add('table/keys', 'table', 0x9977, 50, note='keys for one player, two players and the joystick')
add('text/keys', 'text', 0x99A9, 10, note='the names of the keys in use')
add('state/keys2', 'state', 0x99B3, 30)
add('table/boxes', 'table', 0x99D1, 16, note='the four boxes of the menu: centre and half size')
add('state/choice', 'state', 0x99E1, 8)
add('table/lights', 'table', 0x99E9, 8)
add('table/menus', 'table', 0x99F1, 60, note='the four menus: text, number of lines, then row and column of each line, large and small')
add('state/more', 'state', 0x9A2D, 0x9A7E - 0x9A2D)
add('table/legs', 'table', 0x9A7E, 13, note='the order of the leg pictures')
add('table/runs', 'table', 0x9A8B, 8)
add('table/throw', 'table', 0x9A93, 43, note='heights of the ball when it is thrown up')
add('table/serve_poses', 'table', 0x9ABE, 32)
add('text/unused', 'unknown', 0x9ADE, 12, note='no code uses it')
add('table/taps', 'table', 0x9AEA, 20, note='heights of the ball at the feet of the server')
add('table/bounce', 'table', 0x9AFE, 50, note='heights of the ball after it touches the ground')
for name, at, length in (('out', 0x9B30, 6), ('second', 0x9B36, 16), ('unused2', 0x9B46, 24), ('set_point', 0x9B5E, 12),
                         ('match_point', 0x9B6A, 14), ('set', 0x9B78, 7), ('game', 0x9B7F, 8), ('no_name', 0x9B87, 8),
                         ('points', 0x9B8F, 10)):
    add(f'text/{name}', 'text', at, length)
add('table/swing_time', 'table', 0x9B99, 12, note='passes for a picture of a swing; from 0x9B9F, a word for each level')
add('table/reach', 'table', 0x9BA5, 40, note='the edges of each stroke')
add('table/shots', 'table', 0x9BCD, 240, note='where a human shot goes')
add('table/targets', 'table', 0x9CBD, 32)
add('table/wild', 'table', 0x9CDD, 32)
add('table/shots_computer', 'table', 0x9CFD, 104 - 8)
add('table/reach_computer', 'table', 0x9D5D, 8)
add('table/fast', 'table', 0x9D65, 3)
add('table/places', 'table', 0x9D68, 32)
add('table/home', 'table', 0x9D88, 6)
add('text/help', 'texts', 0x9D8E, 0x9E1A - 0x9D8E)
add('text/help_names', 'texts', 0x9E1A, 0x9E6A - 0x9E1A)
add('text/demo', 'text', 0x9E6A, 34)
add('text/redefine', 'text', 0x9E8C, 30)
add('text/menus', 'texts', 0x9EAA, 0x9F38 - 0x9EAA)
add('text/names', 'text', 0x9F38, 28, note='a length and a name of 8 letters')
add('text/messages', 'texts', 0x9F54, 0xA192 - 0x9F54)
add('text/author', 'text', 0xA192, 352, note='a note of the authors that no code uses')
add('table/leg_count', 'bytes', 0xAAA3, 1)
add('table/body_lists', 'places', 0xB158, 44, note='the pictures of each swing; 0 or 1 ends one')
for n, at in enumerate((0xB979, 0xBAAE)):
    add(f'table/serve_list{n}', 'places', at, 2)
for n, at in enumerate((0xBD52, 0xBF05)):
    add(f'table/serve_list{n + 2}', 'places', at, 6)
for n, at in enumerate((0xC019, 0xC2AB, 0xC6E5)):
    add(f'table/frames_end{n}', 'bytes', at, 2, note='0 ends the list')
add('free/two', 'bytes', 0x8E50, 2)
add('free/one', 'bytes', 0xA6C5, 1)
add('table/gold', 'table', 0xBFD6, 0xC009 - 0xBFD6, note='the cells of the cup: place in the attributes, and length')

# --- code -------------------------------------------------------------------
CODE = [
    (0xD027, 'main'), (0xD203, 'demo_text'), (0xD20A, 'halt_abort'), (0xD287, 'clear_text_row'), (0xD29A, 'whose_picture'),
    (0xD29B, 'read_player'), (0xD31C, 'delay'), (0xD323, 'wait_key'), (0xD336, 'wait_key_time'), (0xD351, 'try_y'),
    (0xD38B, 'only_sideways'), (0xD392, 'try_x'), (0xD3BE, 'gap1'), (0xD3BF, 'compare'), (0xD3C5, 'move_player'),
    (0xD572, 'swing_start'), (0xD5BE, 'ball_fetch'), (0xD713, 'body_next'), (0xD751, 'boy_kneels'), (0xD76F, 'copy_middle'),
    (0xD77C, 'click'), (0xD7A0, 'match_reset'), (0xD83C, 'players_reset'), (0xD865, 'court_draw'), (0xD87A, 'match_setup'),
    (0xD9E5, 'court_texts'), (0xDA30, 'clear_lines'), (0xDA49, 'aim'), (0xDA96, 'flight'), (0xDB9C, 'bounce'),
    (0xDBB4, 'ball_step'), (0xDD74, 'random'), (0xDD84, 'say'), (0xDD94, 'multiply8'), (0xDDA0, 'divide8'),
    (0xDDAF, 'multiply16'), (0xDDC3, 'root'), (0xDDD9, 'divide32'), (0xDE0F, 'negate'), (0xDE18, 'computer'),
    (0xDF19, 'computer_place'), (0xDFE3, 'computer_meet'), (0xE0E5, 'computer_hit'), (0xE249, 'human_hit'), (0xE302, 'shot'),
    (0xE3E0, 'court_part'), (0xE42E, 'stroke'), (0xE4FB, 'point_done'), (0xE742, 'show_points'), (0xE7ED, 'show_sets'),
    (0xE817, 'next_server'), (0xE874, 'walk'), (0xE922, 'say_name'), (0xE94A, 'show_set_done'), (0xE98B, 'keep_texts'),
    (0xE9B8, 'stand'), (0xEAA1, 'serve'), (0xED86, 'show_server'), (0xEDA8, 'colour_box'), (0xEDCE, 'sprite'),
    (0xEF1F, 'rows_reset'), (0xEF53, 'type_name'), (0xEFD3, 'end_screen'), (0xF01C, 'show_player'), (0xF0A6, 'show_ball'),
    (0xF0F0, 'sprites_reset'), (0xF14A, 'crowd'), (0xF1A3, 'keyboard'), (0xF1BB, 'read_keys'), (0xF1BF, 'kempston'),
    (0xF1E2, 'redefine'), (0xF337, 'any_key'), (0xF347, 'keys_to_joystick'), (0xF380, 'key_name'), (0xF3E5, 'key_letters'),
    (0xF415, 'flash_colour'), (0xF416, 'after_match'), (0xF500, 'who_won'), (0xF529, 'last_scene'), (0xF587, 'end_colours'),
    (0xF5B8, 'menu'), (0xF78F, 'menu_clear'), (0xF80C, 'help_lines'), (0xF823, 'one_key'), (0xF838, 'demo_start'),
    (0xF854, 'menu_lines'), (0xF896, 'small_text'),
]
for (at, name), (end, _) in zip(CODE, CODE[1:] + [(0xF8E8, '')]):
    add(f'code/{name}', 'code', at, end - at)
CODE = [(0xF9B7, 'letter_place'), (0xF9C5, 'clear_screen'), (0xF9D4, 'number'), (0xFA26, 'line'), (0xFA7B, 'letter'),
        (0xFA87, 'pixel'), (0xFBF1, 'text_after_call'), (0xFBF6, 'text'), (0xFC20, 'random_next'), (0xFC55, 'stacks'),
        (0xFC96, 'letter_address'), (0xFCB5, 'digits')]
for (at, name), (end, _) in zip(CODE, CODE[1:] + [(0xFCE1, '')]):
    add(f'code/{name}', 'code', at, end - at)
add('free/zeros', 'zeros', 0xFCE1, 0xFF18 - 0xFCE1)
add('junk/font', 'junk', 0xFF18, 0xFFF0 - 0xFF18, note='from the memory of the author')
add('code/entry', 'code', 0xFFF0, 3)
add('junk/end', 'junk', 0xFFF3, 13, note='from the memory of the author')

(ROOT / 'tools/map/map.json').write_text('[\n' + ',\n'.join(' ' + json.dumps(i) for i in items) + '\n]\n')
tables = {
    'regions': [{'name': 'game', 'page': 48, 'first': f'0x{FIRST:04X}',
                 'pieces': [{'file': 1, 'offset': OFFSET, 'length': 0x10000 - FIRST}]}],
    'groups': [{'name': 'court', 'region': 'game', 'page': 54, 'pages': 7, 'pictures': ['court']},
               {'name': 'people', 'region': 'game', 'page': 61, 'pages': 5,
                'pictures': ['body', 'serve', 'legs', 'boy', 'ball', 'lose', 'win']}],
    'sets': [{'name': 'court', 'first': 0, 'count': 256}, {'name': 'people', 'first': 0, 'count': 80}],
    'pictures': pictures, 'data': []}
lines = ['{']
for key, rows in tables.items():
    lines.append(f' "{key}": [' + ('' if not rows else '\n' + ',\n'.join('  ' + json.dumps(r) for r in rows) + '\n ')
                 + '],')
lines[-1] = lines[-1][:-1]
(ROOT / 'gfx/pictures.json').write_text('\n'.join(lines) + '\n}\n')
print(len(items), 'items,', len(pictures), 'pictures')
