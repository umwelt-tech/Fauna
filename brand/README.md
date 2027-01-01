# Umwelt Technologies

An organism’s *Umwelt* is the part of the world it can perceive. Eight bands surround the eye. Only the amber and orange bands reach the pupil. The colours represent a selection from a wider sensory range.

The eye and limited palette take their cues from 1970s scientific instrument labels. The company name and Fauna lettering use Bitstream Charter Bold.

- [Umwelt.svg](Umwelt.svg) is the full company logo for a light background. Use warm cream `#fff1cb` in place of the brown lettering `#28180f` on dark surfaces.
- [Mark.svg](Mark.svg) contains the eye alone. Use it at small sizes. Keep the cream border so the eye is visible on dark panels.
- [Mark.png](Mark.png) is a 500 × 500 pixel export for GitHub. To reproduce it, run `inkscape brand/Mark.svg --export-area-page --export-width=500 --export-filename=brand/Mark.png` from the project root.
- [Fauna.svg](Fauna.svg) is the product name for the toolbar.

The eye was drawn as vector paths for Fauna from an original imagegen concept. All lettering is outlined. The files contain no embedded fonts or external resources. [Charter-LICENSE.txt](Charter-LICENSE.txt) contains the Bitstream notice. To regenerate the two wordmarks, run `python3 tools/wordmarks.py /path/to/bchb8a.pfb` from the project root with fontTools installed.
