"""Rebuild Fauna's outlined wordmarks from the Bitstream Charter Type 1 outlines.

Usage: python3 tools/wordmarks.py /path/to/bchb8a.pfb
Requires fontTools. The eye remains the original artwork in brand/Mark.svg.
"""
from pathlib import Path
import sys
from fontTools.pens.boundsPen import BoundsPen
from fontTools.pens.svgPathPen import SVGPathPen
from fontTools.pens.transformPen import TransformPen
from fontTools.t1Lib import T1Font

brand = Path(__file__).resolve().parents[1] / 'brand'
font = T1Font(sys.argv[1])
if font['FontInfo']['FullName'] != 'Bitstream Charter Bold':
    raise ValueError('Expected Bitstream Charter Bold')
letters = font.getGlyphSet()


def lettering(text, left, top, width, spacing, colour):
    positions = []
    pen = BoundsPen(letters)
    x = 0
    for char in text:
        positions.append(x)
        glyph = letters[char]
        glyph.draw(TransformPen(pen, (1, 0, 0, 1, x, 0)))
        x += glyph.width + spacing
    x0, y0, x1, y1 = pen.bounds
    scale = width / (x1 - x0)
    paths = [f'  <g fill="{colour}">']
    for char, x in zip(text, positions):
        svg = SVGPathPen(letters, ntos=lambda n: f'{n:.2f}'.rstrip('0').rstrip('.'))
        matrix = (scale, 0, 0, -scale, left + (x - x0) * scale, top + y1 * scale)
        letters[char].draw(TransformPen(svg, matrix))
        paths.append(f'    <path d="{svg.getCommands()}"/>')
    paths.append('  </g>')
    return '\n'.join(paths), round(scale * (y1 - y0))


name, height = lettering('Umwelt', 719, 0, 1470, -18, '#28180f')
subtitle, small = lettering('TECHNOLOGIES', 738, 0, 1432, 187, '#28180f')
y = round(320 - (height + 40 + small) / 2)
name, _ = lettering('Umwelt', 719, y, 1470, -18, '#28180f')
subtitle, _ = lettering('TECHNOLOGIES', 738, y + height + 40, 1432, 187, '#28180f')
eye = (brand / 'Mark.svg').read_text().splitlines()[1:-1]
notice = '<!-- Bitstream Charter Bold. See Charter-LICENSE.txt. -->'
(brand / 'Umwelt.svg').write_text('\n'.join([
    '<svg xmlns="http://www.w3.org/2000/svg" width="2240" height="680" viewBox="-20 -20 2240 680">',
    *eye, '  ' + notice, name, subtitle, '</svg>', '']))
product, ph = lettering('Fauna', 2, 2, 1200, -19, '#fff1cb')
(brand / 'Fauna.svg').write_text('\n'.join([
    f'<svg xmlns="http://www.w3.org/2000/svg" width="1204" height="{ph+5}" viewBox="0 0 1204 {ph+5}">',
    '  <title>Fauna</title>', '  ' + notice, product, '</svg>', '']))
