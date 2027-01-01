"""Convert a voicetest meter run with neutral -7 dB trims to one gain per sound."""
import sys,math
rows=[line.split(maxsplit=3) for line in open(sys.argv[1]) if line[0].isdigit()]
assert len(rows)==328
for j,(index,rms,peak,name) in enumerate(rows):
    assert int(index)==j+1
    ratio=min(.052/float(rms),.53/float(peak))
    level=min(8.,-7.+20.*math.log10(ratio))
    print(f'{level:.2f}f, // {index} {name.strip()}')
