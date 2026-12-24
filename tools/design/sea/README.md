# The dark sea under the flute
`sea.h` computes it (three layers of waves, foam, the glow of the keys), 400 pictures of 16 seconds that close. `film.cpp` + `gui.py`: the approved clip.
For the plugin (needs closed/open/lit.rgb, mask.gray, shade.gray from `prep.py`, which takes the renders of `contrabass.py` and `mask_open.png`):
1. `loop 0 400 1 .74 1.5 | ffmpeg -f rawvideo -pix_fmt rgb24 -s 1408x816 -r 25 -i - -c:v ffv1 -pix_fmt bgr0 loop.mkv` (about 15 minutes on two cores): the sea, below it the glow of all keys, both as roots
2. `gray.py`: brightness only (gray.yuv), `tint.py`: the colours belonging to it (src/film/tint.h)
3. `ffmpeg -f rawvideo -pix_fmt yuv420p -s 1408x816 -r 25 -i gray.yuv -c:v mpeg1video -q:v 9 -bf 2 -g 100 -sc_threshold 1000000000 -flags +cgop -pix_fmt yuv420p -trellis 2 -mbd rd -cmp satd -subcmp satd sea.m1v`, `split -b 1500000 -d -a 2 --additional-suffix=.bin sea.m1v res/film/sea_`
4. `assets_sea.py DIR` once after `../assets.py`: the flute without its old water
`src/Sea.h` plays it. The decoder is changed for speed (marked PEQUOD in pl_mpeg.h) and stays exact to the bit.
