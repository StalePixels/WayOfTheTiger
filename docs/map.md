# The original: The Way of the Tiger (1986), 48K Spectrum

Four tape sides. The first has the loading screen and a small first program with the menu. Each of the others has one event, with an engine of its own: unarmed combat, pole fighting, sword fighting. `tools/map/map.json` has every item with its place in the files. `tools/map/check.py` decodes all of them and names the bytes that are in no item. `tools/map/dis.py` lists the code of an event.

Addresses are those of the running game. Numbers with `0x` are hexadecimal.

## The files

The blocks are plain, with the ROM's or the loader's own speed. A block starts with a flag byte and ends with a checksum.

| File | Offset, length | Address | What |
|---|---|---|---|
| 1 | 447, 6912 | 0x4000 | the loading screen. Its frame and panel stay for the whole game |
| 1 | 7366, 512 | 0xFE00 | bytes mirrored, then the mask of a byte of ink |
| 1 | 7885, 728 | 0x6000 | a font that no code uses. The texts use the ROM's |
| 1 | 8620, 1024 | 0x5BF4 | the first program |
| 1 | 9651, 251 | 0xBB3E | its tape loader |
| 2, 3, 4 | 252, 251, 260; 23358 | 0x6000 | the first half of an event |
| 2, 3, 4 | 23631, 23630, 23639; 17344 | 0xBC40 | the second half |

The first program calls an event at 0x9C40 with A = 0 to play, or not 0 for a demonstration. It shares these bytes with it: 0x5B00 endurance, 0x5B01 inner force, 0x5B04 the event in memory, 0x5B05 the controls (0x2F keyboard, 0 joystick). An event returns 0 when the player has lost, 1 when he left, 0xFF when he has won.

## The first program

- A text that waits for a key, then the menu. Keys 1 to 6: the whole game, one event for practice (2 to 4), keyboard, joystick. The joystick is chosen at the start. The chosen line of 5 and 6 is inverse. The menu also shows the name of the event in memory.
- Endurance is 64 at the start of each choice. Inner force is 64 in the whole game and 20 in practice. In the whole game both go on from event to event as they are.
- Before an event: a text with its name, until a key. After an event of the whole game: failed, mastered, or, after the third, the last text. Each waits for a key. After practice comes the menu.
- After some 31 seconds without a key the event in memory shows its demonstration.
- Texts are at 0x5DC0 to 0x5EEA. The last character has bit 7. A byte below 10 stands for the name of an event.

## Pictures

A picture is a map of cells of 8x8 pixels, down each column from the left: 5 columns of 6 in event 1, 6 columns of 7 in the others. Cell 0 is empty. Cell n is 8 bytes at `tiles + 8 * (n - 1)`. The sets of the fighters have a table with one byte for each picture, which is added to the high byte of `tiles`. `tools/map/shapes.py` has the addresses. Bit 7 of a picture's number mirrors it: it then looks to the right.

Ink is black on the paper of the scene. The mask comes from the ink: each byte is ORed with the byte above it, and the table at 0xFF00 gives the mask, which clears a border of one pixel around the ink and closes small gaps.

| Event | Set | What |
|---|---|---|
| 1 | player, type 1 | a ninja. Both fighters have the same pictures. 64 to 71 are the guarded walk near an enemy |
| 1 | types 2, 3 | a horned beast, and the same coming out of the sand |
| 1 | type 4 | a horned man who goes up in flames |
| 1 | types 5, 6 | a hooded robe, and the same coming out of the sand |
| 1 | type 7 | a giant. The picture shakes when he walks |
| 1 | types 8, 9 | a cloud, and the beast turning into the robe |
| 1 | thing, live | the scenery, and the scenery with 4 pictures in turn |
| 2 | types 2, 3 | a skeleton with a spear, a dwarf with a ball |
| 2 | thing, splash | the river: ripples, a duck, drops, a log |
| 3 | types 2, 3 | a warrior in armour with a shield, a samurai |
| 3 | thing, front, bird | clouds, a man with a barrow, a sedan chair; the walls; an owl |

The scenes: event 1 has lines 8 to 47 at 0xE800, in the order of a Spectrum's screen, and flat paper below. Event 2 has 128 lines at 0xD000 and 512 colours at 0xE800. Event 3 has lines 32 to 63 at 0xDC00 and 64 to 79 at 0xDA00, 32 bytes to a line, and it turns them around by one pixel at a time.

## Places

An x is in units of 2 pixels. In event 1 the left edge of a picture is at 2x - 32, in the others at 2x - 40. A mirrored fighter of events 2 and 3 is drawn 4 units further to the right. A y is the top line of a picture. Fighters stand at y = 0x40, on the bridge at 0x20. Pictures end at line 127 and at the frame.

## A pass

Nothing paces the game. A pass takes the time of its drawing, some 5 to 8 frames. In T-states (`test/rules/time.py` fits them):

| | event 1 | event 2 | event 3 |
|---|---|---|---|
| each pass | 100100 | 145700 | 102800 |
| each picture | 1800 | 6100 | 3500 |
| each cell in place | 1370 | 1210 | 1340 |
| each cell between two bytes | 1640 | 1490 | 1610 |
| and for each of its shifts, 8 less the pixels | 183 | 153 | 182 |
| the background moves | | | 35100 |

The order in event 1: the planes move, the player, the far plane, the middle plane with an enemy that waits behind a thing, the enemy, the dials, the near plane. In events 2 and 3: the background, the player, the scenery, the enemy, in event 3 the walls and the bird, then the dials. Then the picture shows, then the sounds, then the end of the event is looked for, also CAPS SHIFT with SPACE.

## Controls

Q W E, A D, Z X C as eight directions, and any key from SPACE to B as the button, or a Kempston joystick. The first of these keys that is down counts: Q, W, E, A, D, Z, X, C. The value is right 1, left 2, down 4, up 8, button 16. When the player looks to the left, 1 and 2 change places, so 1 is always ahead and 2 is back. The value is the number of the move. It is read only when no move runs.

For each move there is a list of pictures, one for each pass. 0xFF ends the list. 0xFE means that the move has no pictures and its routine does all: standing and walking. Each move can also have an effect:

| Move | |
|---|---|
| 1, 2 | walk ahead, back: 1 unit a pass, 8 pictures |
| 4, 6, 8 | in event 1 hops and a jump on the spot. 8 is a jump in all |
| 0x12 | turn: at the 4th picture in event 1, at the 3rd in the others |
| 0x14, 0x18 | a flip back, a flip ahead: 2 units a pass, with the heights of a jump |
| 0x1A | in event 1 the only blow that also reaches behind |
| 0x1B to 0x1F | thrown by a blow: 2 units a pass |
| 0x0F, 0x17 | death |

The other numbers are blows and blocks. Some set which list of targets counts: high, middle, low.

- Event 1: the player stays at x = 0x48 and the desert moves. A jump sinks the desert by the height: once for the far plane, twice for the middle, four times for the near one.
- Event 1, faults that stay: when he is thrown (0x1D, 0x1E), the desert sinks only when he looks to the left.
- Event 2: he can go from x = 0x26 to 0x5B, in event 3 from 0x24 to 0x55. At an edge he stays and has his last picture.
- Event 2: in each pass of a jump the chance is 1 in 32 that he slips and falls off the bridge. A flip at the edge of the bridge is a fall too when he is high enough.
- Event 2: after 7 pictures of a blow that ends with picture 0x14, the moves 0x1A, 0x16 and 0x11 go on at once from their 3rd picture.
- Events 2 and 3: when two blows meet, or a block meets a blow, the move runs back to its start.

## Blows

A blow counts in the pass when the fighter has the hit picture of his move (a table with one picture for each move), looks at the other one, and is near enough. Each blow has a list: a reaction, then rows with a move of the other one and the pictures of it. In event 1 a blow lands when the other's move and picture are in the list. In events 2 and 3 it lands when they are not: the list has what blocks it.

Event 1, the enemy's x on the screen: the player reaches 0x3D to 0x3F and 0x4D to 0x53, the enemy 0x3B to 0x54. In the others the distance must be below 0x10 on the bridge, and below 0x0E for the player and 0x0D for the enemy in event 3. Both must stand on the ground.

A blow gives the other one a reaction, a move. The number is 2 less when both look the same way, but 0x1F stays. The enemy keeps his own move when he is in it for 3 pictures or more and, in events 1 and 3, when it is one of the 8 blows of his table. In event 1 a player in the air keeps his move.

Damage in lights of endurance: the player's blow half of his inner force plus 8, the enemy's a quarter of his plus 8. A move hits once.

## The dials

A dial has 16 lights with 4 pixels each. A pass takes away one of endurance while there is damage. At a multiple of 16 one of inner force goes too, and at 0 the fighter dies. When endurance is empty it starts again at 64. When the player's does that, the enemy's dials stand still for this pass: a fault. A dead enemy gives inner force: 8 in event 1, 4 in the others, up to 64.

## The enemies

They come one after the other, from a list: 8 in event 1 and 4 in the others. A record has inner force, endurance, in event 1 the thing that he waits behind, how he comes, his type, and a delay in passes.

How they come: from the edge that the player looks to; from behind a thing of the middle plane when it is in view; out of the sand, as type 3 or 6; out of a cloud; on the bridge as bones that come together. In events 2 and 3 a demonstration, too, takes them in this order.

The enemy decides when his move is over, or in each pass when he stands or walks:

1. He looks the wrong way: he turns.
2. He is too far away: he walks. Event 1: x below 0x3D or from 0x54 on. The others: a distance from 0x10, or 0x0D, on.
3. He is too near: he flips over the player, or away. The giant does not.
4. Strong enemies watch the player. In event 1 with inner force of 28 or more: with a chance of 200 in 256 the move comes from a table with an answer for each of the player's moves. In the others from 24 on: against move 0x0A he ducks.
5. Weak enemies, below 8 or 16, that the player has struck first: one of 4 moves.
6. Else one of the 8 blows of his type.

Who struck first is in front of the other one.

In the demonstration, and only there, each enemy dies after 100 passes. It ends with the 4th enemy in event 1 and with the 3rd in the others.

## Random numbers

The next seed is (seed * 254) with the high byte taken from the low one, less 1 when there was no borrow. The seed starts at 0 with each event. Events 2 and 3 give the seed XOR the R register.

## The scenery

- **Event 1:** a list at 0xFAE0 with 5 bytes for each thing: x, picture, y, and for a thing with 4 pictures 0x80 plus the picture. 20 things are in the far plane, 40 in the middle and 20 in the near one. A plane repeats after 0x1E0, 0x3C0 and 0x780 units. When the player moves by 1, the planes move by a half, 1 and 2.
- **Event 2:** four things. A free place gets a new thing with a chance of 1 in 64: a ripple, a duck, a drop or the log. A drop falls for 8 passes, then is a ripple 24 lines lower. The duck swims, and between x = 0x3C and 0x59 flies up with a chance of 10 in 256. The log comes from the far shore and grows on its way.
- **Event 3:** three things: clouds, a man with a barrow or a chair, who can stop and wave, and the owl, which lands on the wall, looks around in 7 ways and goes. The view moves by a list at 0xA952: across, down, passes. All but the clouds moves with it. The background turns by one pixel for each unit, one pass later.

## Sounds

All are on the speaker, and the game stands still for them.

- **Noise:** n bytes of the ROM from address 0. Each gives bits 3 and 4 to the speaker, and half of its value is the wait, 13 T-states each.
- **Tone v:** (v + 6) * 8 half waves. The first has a wait of 10 more than that number, and each next one 1 less.
- **Notes:** at the start of an event, at 0x9FE1, 0x9FD7 and 0xA17B: the number of waves less 1, then the ROM's length. After each second note there is a rest of 53000 T-states. Two zeros end them.

| When | |
|---|---|
| a light goes on | noise 2 |
| a blow lands | noise 200 |
| the player dies | noise 100 |
| the giant's step | noise 100 |
| two blades meet, or the enemy of event 3 dies | noise 50 |
| a line of the scene appears, events 1 and 3 | noise 20 |
| something comes out of the sand or a cloud, a burning enemy | noise 2 for each pass |
| a fall from the bridge | noise 6 for each pass |
| endurance at a multiple of 4 | tone 0 for the player, 2 for the enemy |
| a drop hits the water | tone 8 |
| the robe attacks | tone 0 to 7, at random |
| an enemy grows out of the sand | a tone with the number of his picture |

## Bytes that nothing uses

`check.py` lists them. They are zeros, the picture that the original works on (0xE000 on), and pieces of pictures of the other events.
