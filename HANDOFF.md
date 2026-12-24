# HANDOFF - PEQUOD (extremely deep wind instrument, all computed, no samples)

**State 24.12.2026:** 1.3 = smaller Mac download, 1.2 = the dark sea under the flute (approved as a clip, `tools/design/sea`), sound untouched. KEYS stays as it is (a plop at the start of a tone is the keys; asked and decided to keep it).

**Wanted:** as deep and as clear as SAUNA, with the character of the bass in HEILANDZACK; a wind instrument, but the next level and something of its own. Panel: of extremely high quality.

**Name (24.12.2026):** PEQUOD, Ahab's ship; 1.0 was called KAVIAR for a day. Kept from then so that projects open: plugin code Kavr, the state's tag, the LV2 address. AHAB was not taken (a doom metal band has that name).

## Sound (now `dsp/pequod.h`; first sketch `prototype/body.cpp`, approved: settings `1 .3 1.25 .6`, do not change the basic tone)
- `g++ -std=c++17 -O3 -march=x86-64-v3 -ffast-math -fno-finite-math-only -Isn body.cpp sn/engine.cpp sn/presets.cpp -o body`, `./body score out.f32 1 .3 1.25 .6` (pipe, sub, air, room)
- `dsp/sn/` = SAUNA's engine, preset KESSELDRUCK (exciter LIPS). Changed here: `halfP`, a second tap half way down the bore. Without it the pipe jumped to tones between its own overtones at very soft or very hard breath and dragged them along over several notes.
- `dsp/hz/` = HEILANDZACK: its 16' SUBBASS pipe an octave below the note (`Pipe`, one pipe that glides, never a new one for bound notes) and PUSTEKUCHEN's blown tube for the air (high-passed at 1.7 x the note). Below D1 the pipe steps up to the note itself, between 38 and 46 Hz it is silent (in unison it cancels the pipe's own fundamental).
- Lows dry and in the middle, only above 130 Hz goes into the room.
- Measured: D1..C3 every tested key within 3 cents at soft, middle and full breath (`chk3.py` with `scan3`).

- Learned: below D1 both bodies sound the same pitch and cancelled each other by chance. `Notch` takes the fundamental out of pipe and air there, the organ pipe alone holds it.
- `tools/level.py` after every change of the sound: evens the keys out (`dsp/level.inc`). `tools/render.cpp`: score to raw audio.
- Above 64 kHz the engine runs at half the rate (`Player`), so it sounds the same everywhere.

- SAG (OFF/LIGHT/MEDIUM/HEAVY, MEDIUM; `Engine::sag`, `later()` in the processor; remembered on the computer, not part of a sound) and TAPE (OFF/LIGHT/WARM/DARK, LIGHT; `dsp/tape.h`), both as in HEISSE LUFT. The instrument speaks slowly by itself (half the tone after about 155 ms), so the build-up is longer here: MEDIUM about 65 ms later, HEAVY about 110. TAPE leaves the fundamental within 1.5 dB.
- The breathing in after long phrases was removed: it sounded like a puff of air at the end of every tone and disturbed (24.12.2026). Do not bring it back; a test watches it.
- GLIDE: `Engine::note` and `off_`, one curve for pipe, organ pipe and air (the air used to jump, the pipe was there after 40 ms at the start value). SAUNA's own glide is off here. .36 takes about 0.3 s over a fifth, 1 about 1.4 s; keys that miss each other by less than 80 ms slide too.
- `KV_DEMO=file kv_test`: INIT without and with both, raw floats.

## Code
- `src/PluginProcessor.cpp`: one line, last key wins, breath = velocity, pressure, CC 2, CC 11; wheel = vibrato; MPE switch in the display's menu. `src/PluginEditor.cpp`: `Control` (cap turns as a whole, thread of light), `Flute` (three pictures mixed per key, `src/Sea.h`: the sea is a film of 16 s, decoded in its own thread, glow added per key; the flute lies over it as a picture with holes).
- Test: `cmake -B build-tools -DKV_TOOLS=ON -DKV_FORMATS=VST3`, target `kv_test [picture dir]`.

## Open
- Load of the open window, Windows runner without a graphics card, share of one core: 1050 wide 35 %, 1500 45 %, 2250 78 % (a real card not measured). The decoder alone takes about 2.5 ms a picture, 25 a second.
- The film (14.6 MB, `res/film`) is inside the plugin on Windows and Linux; on the Mac it lies once in every bundle (`Contents/Resources/film`, the build checks that the plugin finds it): 65 MB instead of 109. Smaller still only with a stronger compression, which can be measured.
- MPE slide: nothing to do. CC 74 is not passed on to the engine here (`handle()` ignores it, the SAUNA copy only gets CC 2), so a slide resting at 0 cannot jump.
- Not checked by hand: Mac, an MPE keyboard. Paint time and load on Windows: workflow `paint time` (`tools/paint_bench.cpp`).
- Licence of `dsp/hz/pipes.inc` (measured on share-alike recordings, credits in the README), same question as HEILANDZACK. Trade mark register not checked.
- The window is ONE picture on the screen: fields side by side show a grid at sizes between two pixels.

## Release checklist: PEQUOD belongs under INSTRUMENTS everywhere (decided 24.12.2026), never under synths
- Homepage `index.html`: card `data-repo="PEQUOD" data-cat="instrument"`, first in the INSTRUMENTS row; P0RT4L takes its INSTRUMENTS shelf and folder from this card, check it there after the release.
- Homepage tools: `tools/cards.py` (picture list and `WHOLE`), `tools/manuals/content.py` and `ORDER` in `gen_index.py`, next to heisse-luft.
- D4WN: `src/ui/InstrumentIcons.h`, the icon and the list of instruments (without it PEQUOD lands among the synths), and the sample list in `src/Main.cpp`.

## Panel (draft 2, `tools/design`, `pip install bpy`)
- Draft 1 (a tin of caviar) was rejected: the panel shows the instrument, a contrabass flute, not the name. No pearls anywhere.
- Draft 2, APPROVED 24.12.2026 (docs/panel.jpg; camera and crop stay as they are): one huge contrabass flute (silver tube with the big bend, golden keys) over a dark, dangerous, slow sea (since 1.2; no whale to be seen, ever; before: black water with orange rings). The keys follow the notes, the breath glows out of the open holes and breaks on the waves.
- `contrabass.py OUT 100 72 GLOW PHASE` (window, about 5 minutes on two cores; GLOW 0 = nobody plays, PHASE moves the rings), `flutelib.py` = flute from PUSTEKUCHEN, `front.py OUT 100 72` (whole front) or `... console` (lower third), `compose.py FRONT CONSOLE WINDOW OUT`.
- SAG and TAPE: frames of 190 x 46 at x 428 and 882 in `front.py`, `Switch` in the editor.
- 1500 x 960. Knobs at x = 137.5 + 175 i, y 832: PIPE SUB AIR | BITE GLIDE KEYS | ROOM | VOLUME; a thread of light up to the value, caps of black mother of pearl.
- For the plugin: `KEYS=closed|open WATER=0 contrabass.py OUT 150 44 GLOW`, `MASK=1 KEYS=closed` (where water is seen, prints the camera for `src/Stage.h`), `CLEAN=1 front.py OUT 200 48`, then `assets.py DIR` and `sea/assets_sea.py`. Only the lower third changed: `CLEAN=1 front.py OUT 200 48 console`, paste it over the old front below y 641.

