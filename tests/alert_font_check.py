"""Regression: dynamic weather warnings must use the full compiled CJK font."""
from pathlib import Path
import yaml,json

root=Path(__file__).resolve().parents[1]
class Loader(yaml.SafeLoader):
    pass
Loader.add_multi_constructor("!",lambda l,s,n:l.construct_scalar(n))
config=yaml.load((root/"facet-panel.yaml").read_text(),Loader=Loader)
fonts={f["id"]:set("".join(f["glyphs"])+"".join("".join(e["glyphs"]) for e in f.get("extras",[]))) for f in config["font"]}
full=json.loads((root/'assets/font/body_font.json').read_text())
fonts['font_body']=set(''.join(full['glyphs'])+''.join(''.join(e['glyphs']) for e in full.get('extras',[])))
sample=("某地气象台发布道路结冰黄色预警信号。"
        "预计未来十二小时内部分地区将出现对交通有影响的道路结冰。"
        "请注意防范，谨慎驾驶，避免滑倒。"
        "大雾、寒潮、霜冻、暴雪、低温、雷电、大风、暴雨、冰雹、"
        "森林火险、干旱、地质灾害、山洪、台风、沙尘暴、霾。"
        "防御指南：有关部门和单位按照职责做好防御准备工作。船舶加强瞭望，注意飑线、霰和积水。")
assert set(sample)-fonts["font_small"], "Fixture must exercise missing static glyphs"
assert not set(sample)-fonts["font_body"], set(sample)-fonts["font_body"]
ui=(root/"facet_ui.h").read_text()
alert=ui.split('else if(screen=="alert"){',1)[1].split('else if(screen=="notice")',1)[0]
assert "alert_font=body;" in alert and "LV_LABEL_LONG_MODE_WRAP" in alert
assert "alert_scroll_max=std::max(0,total-height)" in alert
assert "std::clamp(scroll-dy,0,alert_scroll_max)" in ui
from PIL import ImageFont
date="2027年12月31日 · 周五"
assert not set(date)-fonts["font_small"],set(date)-fonts["font_small"]
date_font=ImageFont.truetype(str(root/"assets/font/FacetCN.otf"),18)
assert date_font.getlength(date)<=216
assert "%04d年%02d月%02d日" in ui
print(f"Date layout: {date_font.getlength(date)}px <= 216px; year and weekday covered.")
print(f"Weather-alert fixture: all {len(set(sample))} unique glyphs covered; wrapping and dynamic scroll bounds checked.")
