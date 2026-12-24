# HANDOFF - KAVIAR (extremely deep wind instrument, all computed, no samples)

**State 24.12.2026:** sound approved ("perfect", second listening round). Panel approved (draft 2, docs/panel.jpg). No plugin yet. Next: plugin (base: PUSTEKUCHEN), Windows test version.

**Wanted:** as deep and as clear as SAUNA, with the character of the bass in HEILANDZACK; a wind instrument, but the next level and something of its own. Panel: of extremely high quality.

## Sound (`prototype/`, approved: settings `1 .3 1.25 .6`, do not change the basic tone)
- `g++ -std=c++17 -O3 -march=x86-64-v3 -ffast-math -fno-finite-math-only -Isn body.cpp sn/engine.cpp sn/presets.cpp -o body`, `./body score out.f32 1 .3 1.25 .6` (pipe, sub, air, room)
- `sn/` = SAUNA's engine, preset KESSELDRUCK (exciter LIPS). Changed here: `halfP`, a second tap half way down the bore. Without it the pipe jumped to tones between its own overtones at very soft or very hard breath and dragged them along over several notes.
- `hz/` = HEILANDZACK: its 16' SUBBASS pipe an octave below the note (`Pipe`, one pipe that glides, never a new one for bound notes) and PUSTEKUCHEN's blown tube for the air (high-passed at 1.7 x the note). Below D1 the pipe steps up to the note itself, between 38 and 46 Hz it is silent (in unison it cancels the pipe's own fundamental).
- Lows dry and in the middle, only above 130 Hz goes into the room.
- Measured: D1..C3 every tested key within 3 cents at soft, middle and full breath (`chk3.py` with `scan3`).

## Open
- Keys around E1 are 2-4 dB softer than their neighbours. Keys, inhaling. Guard and fixed output level. 44.1/96 kHz. MPE.
- `hz/pipes.inc` holds values measured on recordings under a share-alike licence: settle before the release (same question as HEILANDZACK).
- build.yml is still missing; automerge and auto-release are in place. First release note needs [major].
- Name: quick web search found no plugin of this name; trade mark register not checked.

## Panel (draft 2, `tools/design`, `pip install bpy`)
- Draft 1 (a tin of caviar) was rejected: the panel shows the instrument, a contrabass flute, not the name. No pearls anywhere.
- Draft 2, APPROVED 24.12.2026 (docs/panel.jpg; camera and crop stay as they are): one huge contrabass flute (silver tube with the big bend, golden keys) over black water. The keys follow the notes, the breath glows out of the open holes, deep notes draw rings in the water.
- `contrabass.py OUT 100 72 GLOW PHASE` (window, about 5 minutes on two cores; GLOW 0 = nobody plays, PHASE moves the rings), `flutelib.py` = flute from PUSTEKUCHEN, `front.py OUT 100 72` (whole front) or `... console` (lower third), `compose.py FRONT CONSOLE WINDOW OUT`.
- 1500 x 960. Knobs at x = 137.5 + 175 i, y 832: PIPE SUB AIR | BITE GLIDE KEYS | ROOM | VOLUME; a thread of light up to the value, caps of black mother of pearl.
- For the plugin: keys closed / open as two pictures mixed per key (as in PUSTEKUCHEN), water as a few phases mixed.

## Next step: the plugin, in this order
1. Skeleton from PUSTEKUCHEN (processor, presets, zoom, window size, tooltips, MIDI learn, Ko-fi, welcome), own plugin code; build.yml to `main` first ([skip ci]), then a work branch.
2. Move `prototype/body.cpp` into `dsp/` as a class (mono, legato, one breath: velocity, wheel, CC2, pressure, MPE). Start values = approved settings. Compare its output with the prototype before going on.
3. Even out the keys around E1, add key noise (KEYS) and inhaling, Guard, 44.1/48/96 kHz, sleep when nothing plays.
4. Panel pictures at 2x: window dark / lit, keys closed / open, water phases, knob without pointer. Paint time on Windows below 16 ms.
5. Tests, gui check, then a pull request with the labels `test` and `hold`: Windows only, to try out.
Knobs: PIPE = SAUNA's pipe, SUB = organ pipe an octave below, AIR = blown tube, BITE = lips (embouchure), GLIDE, KEYS = key noise, ROOM, VOLUME.
