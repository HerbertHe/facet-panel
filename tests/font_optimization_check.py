"""Ensure compact body glyphs retain coverage, advances and antialiasing."""
from pathlib import Path
import yaml,json
from freetype import Face
from esphome.components.font import glyph_to_glyphinfo

root=Path(__file__).resolve().parents[1]
class Loader(yaml.SafeLoader):pass
Loader.add_multi_constructor("!",lambda l,s,n:l.construct_scalar(n))
def fonts(path):
    cfg=yaml.load(path.read_text(),Loader=Loader)
    return {f["id"]:f for f in cfg["font"]}
new=fonts(root/'facet-panel.yaml')
new['font_body']=json.loads((root/'assets/font/body_font.json').read_text())
font=new['font_body']
sources={c:font["file"] for c in "".join(font["glyphs"])}
for e in font.get("extras",[]):
    sources.update({c:e["file"] for c in "".join(e["glyphs"])})
faces={path:Face(str(root/path)) for path in set(sources.values())}
assert len(sources)==7592
before=after=0
for c,path in sources.items():
    face=faces[path]
    assert face.get_char_index(ord(c)),c
    a=glyph_to_glyphinfo(c,face,23,8)
    b=glyph_to_glyphinfo(c,face,23,4)
    assert a.advance==b.advance,c
    assert not a.bitmap_data or b.bitmap_data,c
    before+=len(a.bitmap_data);after+=len(b.bitmap_data)
assert after<before*0.52
print(f"Full glyph regression: {len(sources)} glyphs unchanged, {before:,} -> {after:,} bytes ({100*after/before:.1f}%).")
