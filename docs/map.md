# The original

Match Point by Psion, 1984, for a 48K Spectrum. The tape file is `MATCHPOI.TAP`, 48923 bytes, CRC32 `EF4B333A`.

`tools/map/map.json` has the place of every item in the file, and `tools/map/items.py` writes it. `tools/map/check.py` decodes them all to `build/map/items/`, and lists the bytes that are in no item. There are none.

## The tape

| Offset | Bytes | What |
|---|---|---|
| 0 | 86 | header and BASIC loader |
| 86 | 21 | header of the second part |
| 110 | 6912 | the loading screen |
| 7022 | 19 | code that loads the main block, right after the screen's attributes |
| 7045 | 41877 | the main block, from 0x5C6B to the top of memory |

Offset in the file = 7045 + address - 0x5C6B. The program starts at 0x6300 and goes to 0xD027. Nothing is packed or scrambled except the end screen. 0x5C6B to 0x62FF, 0xFF18 to 0xFFEF and the last 13 bytes are left over from the author's machine.

## Names here

An *end* is a half of the court: 0 near, 1 far. A *side* is a line on the scoreboard: 0 the top one. The sides change ends. Coordinates are pixels from the top left. All state is in 0x8E56 to 0x9A7D.

## Time

One pass of the main loop (0xD0C5) takes one frame of 50 Hz. It moves both players and the ball, waits for the interrupt, and draws one player: the two take turns. A player takes a step in every second pass, so the ball moves 50 times a second and a player 25 times. The click stops everything for one more frame.

In a pass: side 1, side 0, the ball, the halt and abort keys, the picture, then the crowd. On level 2 the ball moves twice in a pass, and on level 1 it does so after a fast shot.

## Pictures

A picture is a byte for the height, a byte for the width in bytes, then rows from the top, one bit for a pixel. The original ORs it over the court. Most have copies moved by 2, 4 and 6 pixels, in a list of 8 places by x & 7.

| Group | Where | What |
|---|---|---|
| `court/screen` | 0x6303 | the court with its attributes |
| `court/crowd` | 0xC4E5 | the crowd that looks to the near end: rows 8 to 71, 4 bytes at each side |
| `end/screen` | 0x7E03 | for each row: blank bytes at the left, blank bytes at the right, then the others. The rows have the order of the screen's memory |
| `body` | 0xB7EC, 0xB0FE | the upper half of a player, 5 pictures from the left and 5 from the right. A word of 1 before the list: 8 pixels more to the left |
| `legs` | 0xAAA4, 0xA6C6 | the lower half: 5 pictures to the right and 5 to the left. They start in the row under the body |
| `serve` | 0xB967 and on | the four poses of a serve at each end. All but the first stay at x & 0xF8 |
| `boy` | 0xC009, 0xC29B, 0xC3B9, 0xC4D5 | a ball boy: runs to the right, to the left (a mirror), waits at the left, waits at the right. Picture (x & 14) / 2, at x & 0xF8 |
| `lose`, `win` | 0xCBAF, 0xD013 | the near player at the end of a match, 12 and 10 pictures |
| `ball` | 0xBFC6, 0xF9A7 | the ball, 2 x 2, and the mark on the ground below it |

Letters: the ROM's font, and a small one at 0xF8E8 for the codes from 64 on, 5 bytes for each, 3 pixels wide, with bit 0 at the right. Its space is at 0xF974.

The crowd shows the picture of `court/screen` while the ball is above row 0x6D, and the other one below it. The lights on the scoreboard: the side that serves is red.

## The tables of the ends

At 0x8ED4, a byte for each end, one after the other. A word has its low bytes at the offset and its high bytes 2 later.

| Offset | What |
|---|---|
| 08, 0A | x: first, and last plus 1 |
| 0C, 0E | y in a rally: first, and last plus 1 |
| 10, 12 | y during a serve |
| 14, 16 | ball y of a serve: from, to |
| 18, 1A | what a wild serve adds to x and y |
| 28 | word: place of y and x of the player who waits for a serve |
| 2C | word: the poses of the serve, 4 pairs of body and legs |
| 30, 34 | words: body and legs of a player who stands |
| 38 | added to that x in the second court |
| 3A, 3C, 3E, 40 | limits of the parts of the court: three for x, one for y |
| 42 | word: the shots of a human player |
| 46, 48 | home of the computer's player |
| 4A, 4C, 4E | limits for its choice of a place |
| 50, 52 | added to the target x when it goes right or left |
| 54 | added to the ball's target y |
| 56, 58 | how near the ball must be for a swing: first and last x |

The four serves have such a table at 0x8F32, with the court (0 or 2) plus the end: 00 x of the ball when it is hit, 04 target x, 08 x while it bounces, 0C y and x of the server, 3C and 40 the places at the chairs (0) and at the corners (2).

## A player

He has a list position for the body and one for the legs. The legs go round in 0x9A7F to 0x9A83 to the right and 0x9A85 to 0x9A89 to the left.

- Up or down: 1 pixel. Left or right: 3 pixels at the near end, 2 at the far end. At a limit he stays.
- Against the way he faces, he first turns: 4 steps with his legs going back, one in two of his turns. Then he runs with the racket on that side, and the body goes through its list.
- *Lean* is his last step: 2 to the net, 1 none, 0 back.
- Fire starts a swing, from the list for the way he faces. A picture lasts the passes at 0x9B9F + 2 x level. The end of the list ends the swing. The lists at 0xB158 end with 0 or 1, which says the way he faces then.
- He cannot hit again until the ball has been over the net.

The computer's player takes a step in every fourth pass on level 0, and in every second one above.

## The ball

The target is a place on the ground. The ball goes there one pixel at a time along the longer way, with a remainder for the other that starts at half of the longer one.

With `D` the distance in y, `m` the distance in y from the start to row 110, `h` the start height, `c` the clearance, and `d` the way in y so far:

```
q     = 10 (D - m) m / | D c - (D - m) h |       curve = - D q, or + D q when the difference is below 0
bend(d) = 10 d d / curve
height  = h + bend(d) - (h + bend(D)) d / D
```

All divisions cut off, and their results are 16 bits. The clearance is 20, 16 for a fast shot and a serve, 60 for a lob, 9 for one that goes into the net.

- In row 108, a height below 12 is the net. The point is over.
- At height 0, or below it, the ball bounces: the heights come from the list at 0x9AFE, which starts again at its end. After the second bounce nobody can hit it.
- A wild shot is OUT at its first bounce. It counts for the other side.
- The rally ends when the ball leaves x 1 to 253 or y 37 to 188.

## Shots

A human player hits when the ball is not above 33 and inside the box of his stroke: the picture of the swing gives a stroke from 1 to 5, and 0x9BA5 has left, right, top and bottom for each, 20 bytes later for the far end. The box counts from the place of his last picture, which can be one step old.

The shot is a byte in a table: 24 bytes for each stroke, 8 for each lean, 1 for each part of the court. A random bit takes its low or its high half, 1 to 8, which is one of the 8 targets at 0x9CBD.

- From the back of the court with no lean, and the other player at the net: a lob.
- With a lean to the net: fast.
- Then a random byte: below 5 goes into the net, 5 to 14 is wild and adds the numbers at 0x9CDD. All others add up to 31 to x and up to 22 to y.

## The computer

- When it has no target, and the last shot was its own: with the chance at 0x9D88 it goes home, with that at 0x9D8B it stays. Else level 0 goes to the home x. Levels 1 and 2 take one of 8 places at 0x9D68, by where the ball goes and by its own place.
- After a shot of the other player, it goes where the line of the ball crosses its row. At the net it keeps its row.
- It swings when the ball is near. It hits in the box at 0x9D5D.
- Its shot comes from 0x9CFD: 24 bytes for each part of its own half, 8 for each level, 1 for each part where the other player is. Two of those entries are lobs. The chance of a fast shot is at 0x9D65.
- A serve bounces 2 to 9 times. Then random bits choose fast or not, and left, right or straight.

## A serve

The ball bounces with the heights at 0x9AF3 and 0x9AEA until the server presses fire. Left and right move the target by 20, and up or down makes it fast. Then the heights at 0x9A93 for the throw: 32, 7 and 3 of them, with a new pose after each part. The other player can go to the sides and swing.

## The count

Points 0, 15, 30, 40, AD. A game needs 4 points and 2 more than the other. A set needs 6 games and 2 more, or a tie break at 6 all. In the last set of three or five there is none, and it goes on to 2 games more. A tie break needs 7 points and 2 more, with a change of server after each odd point, and of ends after each 6.

The sides change ends after each odd game. Both players walk to the chairs, and then to their corners.

SET POINT and MATCH POINT show when the next point wins it. The set point of a normal game needs 5 games and more than the other.

When the ball is in the net, the players walk back, and the boy on the side of the shot takes the ball to the nearer end of the net.

## Random numbers

31 bits at 0x9A67. The next is `s + (s turned left by 9)` in 31 bits, plus 1 when it goes over the top, and its low byte is the number. The first byte of the start value is the ROM's frame counter.

## Menu

Four menus at 0x99F1: level, players, sets, controls. SPACE goes to the next one, 0 to the next line, and ENTER starts. With KEYBOARD, R asks for new keys. After 90 seconds without a key a demonstration starts, which any key ends.

EXHIBITION is a match between two computers. In a match H halts the game, and T with H ends it. The redefinition can give both another key.

| Controls | Player 1 | Player 2 |
|---|---|---|
| Sinclair joystick | 1 2 3 4 5 | 6 7 8 9 0 |
| Kempston joystick | port 0x1F | I P Z Q, and the bottom right row |
| Keyboard, one player | I P Z Q, and the bottom right row | |
| Keyboard, two players | S D Q 1 CAPS SHIFT | J K O 0 SPACE |

The order is left, right, down, up, fire.

After a match won against the computer: the near player's pictures, the end screen, and the next level. Level 2 ends with the champion, and the cup changes its colours.

## Sound

There is one, at 0xD78C, for a bounce and for a hit. It turns the speaker on and off every 51 T-states, 768 times. That is too fast to hear: what is left is the click at its start and its end, 11 ms apart.

## Faults that a player can see

- The multiplication at 0xDD94 loses the zeros at the end of its first number. So strokes 2, 3 and 5 share a table, and two of the five are never used.
- The pitch of the click has no effect, so a bounce and a hit sound the same.
- After a serve from the far end, the flag of the wrong player is cleared.
- Before a serve the game waits until player 1 lets go of fire and player 2 lets go of left.
- While the other player serves, the keys of player 2 move the computer's player to the sides.
- When a random number would end in 255 after it went over the top, it gets 2.
