"""Generate compact 4bpp FCF1 glyph data from the full body font manifest.

Requires the ESPHome Python environment (same FreeType rasterizer as ESPHome).
Generated glyph bytes/metrics are the same as the old native 4bpp font.
"""
from pathlib import Path
import argparse, json, struct, zlib, hashlib
from freetype import Face
from esphome.components.font import glyph_to_glyphinfo
ROOT=Path(__file__).resolve().parents[1]
def generate(root=ROOT):
    config=json.loads((root/'assets/font/body_font.json').read_text())
    assert config['bpp']==4 and config['size']==23
    sources={c:config['file'] for c in ''.join(config['glyphs'])}
    for e in config.get('extras',[]):sources.update({c:e['file'] for c in ''.join(e['glyphs'])})
    faces={p:Face(str(root/p)) for p in set(sources.values())}
    glyphs=[]
    for c in sorted(sources):
        face=faces[sources[c]];assert face.get_char_index(ord(c)),c
        g=glyph_to_glyphinfo(c,face,23,4)
        raw=bytes(g.bitmap_data)
        assert len(raw)==(g.width*g.height+1)//2
        assert ord(c)<=65535 and 0<=g.advance<=255 and -128<=g.offset_x<=127 and -128<=g.offset_y<=127
        glyphs.append((ord(c),g.advance,g.offset_x,g.offset_y,g.width,g.height,raw))
    per=8;records=[];directory=[];payload=bytearray();maxraw=0;maxglyph=0
    for start in range(0,len(glyphs),per):
        offset=0;buf=bytearray()
        for cp,adv,x,y,w,h,raw in glyphs[start:start+per]:
            records.append(struct.pack('<HHBbbBBx',cp,offset,adv,x,y,w,h))
            buf.extend(raw);offset+=len(raw);maxglyph=max(maxglyph,len(raw))
        c=zlib.compressobj(9,zlib.DEFLATED,-15)
        d=c.compress(buf)+c.flush()
        assert zlib.decompress(d,-15)==buf
        data=d if len(d)<len(buf) else buf
        directory.append(struct.pack('<IHH',len(payload),len(buf),len(data)))
        payload.extend(data);maxraw=max(maxraw,len(buf))
    blob=struct.pack('<4sHHHHII',b'FCF1',len(glyphs),per,len(directory),maxraw,maxglyph,len(payload))+b''.join(records)+b''.join(directory)+payload
    # Representative glyphs from different blocks. Boot checks exact packed
    # pixel hashes using the target ROM decoder before selecting custom font.
    def fnv(data):
        h=2166136261
        for b in data:h=((h^b)*16777619)&0xffffffff
        return h
    samples=set(map(ord,'A中天气警瞭霜餐温美龄￥'))
    checks=[(cp,fnv(raw)) for cp,adv,x,y,w,h,raw in glyphs if cp in samples]
    assert len(checks)==len(samples)
    header=root/'facet_compact_font_data.h'
    with header.open('w') as f:
        f.write('#pragma once\n#include <cstdint>\nnamespace facet_font_data {\n')
        f.write('alignas(4) inline constexpr uint8_t blob[] = {\n')
        for i in range(0,len(blob),24):f.write('  '+','.join('0x%02x'%v for v in blob[i:i+24])+',\n')
        f.write('};\nstruct Check {uint16_t cp;uint32_t hash;};\ninline constexpr Check checks[] = {')
        f.write(','.join('{%d,0x%08xu}'%(cp,h) for cp,h in checks)+'};\n')
        f.write('inline constexpr unsigned glyph_count = %d;\n}\n'%len(glyphs))
    print('Compact font:',len(glyphs),'glyphs,',len(blob),'bytes, sha256:',hashlib.sha256(blob).hexdigest())
    return blob
if __name__=='__main__':generate()
