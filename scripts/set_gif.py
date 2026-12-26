"""Replace the clock playlist with one or more GIFs. No dependencies."""
import sys, struct
from pathlib import Path
if len(sys.argv)<2: sys.exit('Usage: python3 scripts/set_gif.py animation.gif [more.gif ...]')
lines=['#pragma once','struct GifAsset { const unsigned char *bytes; int size; };']
items=[]
for n,path in enumerate(sys.argv[1:]):
    data=Path(path).read_bytes()
    if len(data)<14 or data[:6] not in (b'GIF87a',b'GIF89a'): sys.exit('Expected GIF: '+path)
    w,h=struct.unpack_from('<HH',data,6)
    if not (1<=w<=320 and 1<=h<=240): sys.exit('Resize to fit 320 x 240: '+path)
    lines.append(f'static const unsigned char gif{n}[] = {{')
    lines.extend(','.join(map(str,data[i:i+24]))+',' for i in range(0,len(data),24))
    lines.append('};')
    items.append(f'    {{gif{n}, sizeof(gif{n})}},')
lines+=['static const GifAsset playlist[] = {',*items,'};']
(Path(__file__).resolve().parents[1]/'src/ui/gif_asset.h').write_text('\n'.join(lines)+'\n')
