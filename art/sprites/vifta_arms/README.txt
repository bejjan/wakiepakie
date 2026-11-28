VIFTA — rotation-ready arm sprites

Three 1-bit black/white drawings with binary transparency (white interior is opaque).
Minute pointing arm: 183 px radius. Hour fist or pointing arm: 136 px radius.
These lengths are estimated from the supplied 600x600 watch-face screenshot, not firmware constants.
Tight PNGs: use the per-image pivot in anchors.json. Centered PNGs: 401x401 with pivot at (200,200), useful for Figma rotation.
Both use a 12-o’clock zero angle; positive angles clockwise. Layer hour arm first, minute arm second, head last. Rotate nearest-neighbor and keep the head on top.
The screen preview is a mockup adapted from the screenshot with the approved neutral head; it is not a firmware capture.
