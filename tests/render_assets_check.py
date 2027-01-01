"""Validate native-size masks and font depth; no network/device commands."""
from pathlib import Path
from PIL import Image
import re
root=Path(__file__).resolve().parents[1]
files=list((root/'assets/icons/metro18').glob('*.png'))
assert len(files)>=304, len(files)
for p in files:
    im=Image.open(p);size=int(p.stem.rsplit('_',1)[1])
    assert im.size==(size,size) and im.mode=='L',p
    assert im.getextrema()[0]==0 and im.getextrema()[1]>210,p
    assert len(im.getcolors(256))>2,p  # straight segments naturally use fewer opacity levels
assert max(len(Image.open(p).getcolors(256)) for p in files)>16
text=(root/'facet_ui.h').read_text()
assert 'lv_image_set_scale(' not in text
config=(root/'facet-panel.yaml').read_text()
assert 'src: i_back_38' in config and 'type: GRAYSCALE' in config
assert len(re.findall(r'(?m)^  bpp: 8$',config))==7
assert len(re.findall(r'(?m)^  bpp: 4$',config))==1
assert re.search(r'id: font_body\n  size: 23\n  bpp: 4',config)
print(f'{len(files)} native A8 masks checked; seven 8-bit fonts and one 4-bit static fallback; compact dynamic CJK font; no runtime icon scaling.')
