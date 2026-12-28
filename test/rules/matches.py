"""The matches that the tests play, and the state that they compare."""

# level, mode, sets, random start, pictures, then games and sets to begin with
MATCHES = {
    'show0': (0, 0, 1, 1, 6000), 'show1': (1, 0, 1, 2, 6000), 'show2': (2, 0, 1, 3, 6000),
    'one0': (0, 1, 1, 4, 6000), 'one1': (1, 1, 1, 5, 6000), 'one2': (2, 1, 1, 6, 6000),
    'two0': (0, 2, 1, 7, 6000), 'two1': (1, 2, 1, 10, 6000), 'two2': (2, 2, 1, 9, 6000),
    'set_end': (2, 0, 1, 20, 6000, 5, 6), 'set_end2': (2, 0, 1, 21, 6000, 6, 5),
    'tie_break': (2, 0, 1, 28, 9000, 6, 5), 'tie_break3': (2, 0, 3, 30, 9000, 5, 5, 1, 2),
    'change_set': (1, 0, 3, 22, 9000, 6, 5, 1, 1), 'last_set': (2, 0, 2, 23, 6000, 5, 5, 1, 1),
    'last_set5': (2, 0, 3, 25, 6000, 6, 5, 2, 2), 'second_set': (1, 1, 2, 24, 9000, 5, 6, 1, 0),
}
FIELDS = ('frame end x y z air f0 x0 y0 body0 legs0 turn0 lean0 f1 x1 y1 body1 legs1 turn1 lean1 '
          'pA gA sA pB gB sB flags server keys crowd seed aimx aimy clear farx fary curve').split()
BALL = {'x', 'y', 'z', 'air', 'aimx', 'aimy', 'clear', 'farx', 'fary', 'curve'}
