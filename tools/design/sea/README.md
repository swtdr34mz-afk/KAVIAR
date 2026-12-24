# The dark sea under the flute (example, not in the plugin yet)
`film.cpp` computes the window (1400 x 576) with a moving sea, 16 seconds that close; `gui.py` puts it into the whole front.
`prep.py` makes the inputs from the renders of `contrabass.py` (closed, open, lit, mask; `mask_open.png` = MASK=1 KEYS=open).
Run: `prep.py`, then `film 0 400 1 .74 1.5 | gui.py | ffmpeg ...`.
Too heavy to compute live (more than 1 s per picture on two cores). Plan for the plugin: play the finished loop
(one layer sea, one layer glow, mixed by key and breath like closed/open/lit), one JPEG decodes in about 4 ms.
