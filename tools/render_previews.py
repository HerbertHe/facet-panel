"""Illustrative 480x320 previews of the current layouts using fictional data.
These are not screenshots captured from a physical device or running LVGL.
"""
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / 'docs/screenshots'
OUT.mkdir(parents=True, exist_ok=True)
BG = '#070b12'
TILE = '#103a78'
WHITE = '#f4f8ff'
MUTED = '#a7b9d0'
DIM = '#74869e'
BLUE = '#9acfff'
HOT = '#ffc294'
GREEN = '#4cc58a'

def render(name):
    img = Image.new('RGB', (480, 320), BG)
    d = ImageDraw.Draw(img)
    def text(x, y, value, size=23, color=WHITE, numeric=False, anchor='lt'):
        path = ROOT / 'assets/font' / ('BarlowCondensed_400Regular.ttf' if numeric else 'FacetCN.otf')
        f = ImageFont.truetype(str(path), size)
        d.text((x, y), value, font=f, fill=color, anchor=anchor)
    def icon(key, x, y, size, color=WHITE):
        path = ROOT / 'assets/icons/metro18' / f'{key}_{size}.png'
        mask = Image.open(path).convert('L')
        img.paste(color, (x, y, x+size, y+size), mask)
    def tile(x,y,w,h,key,title,sub=None):
        d.rectangle((x,y,x+w-1,y+h-1), fill=TILE)
        if w*100<=h*130:
            sz=52 if h>=180 else 34
            block=sz+9+23+(25 if sub else 0)
            top=y+(h-block)//2
            icon(key,x+(w-sz)//2,top,sz)
            text(x+w//2,top+sz+9,title,23,anchor='mt')
            if sub:text(x+w//2,top+sz+37,sub,18,MUTED,anchor='mt')
        else:
            sz=48 if w>240 else 44
            pad=26 if w>240 else 18
            icon(key,x+pad,y+(h-sz)//2,sz)
            text(x+pad+sz+12,y+(h-23-(25 if sub else 0))//2,title)
            if sub:text(x+pad+sz+12,y+(h-48)//2+29,sub,18,MUTED)
    def head(title, count=None, back=True):
        if back:icon('back',12,9,38)
        text(240,17,title,23,anchor='mt')
        if count:text(464,19,count,18,MUTED,all(ord(c)<128 for c in count),'rt')
    if name=='home':
        text(21,30,'14:28',103,numeric=True)
        icon('location',21,127,18,MUTED)
        text(45,127,'示例城市',18,MUTED)
        text(22,162,'2027年06月15日 · 周二',18,MUTED)
        text(22,195,'农历五月十一',18,DIM)
        icon('alert',27,234,28,HOT);text(63,230,'黄色预警',23,HOT)
        icon('partly',250,30,58,HOT)
        text(460,29,'26°C',55,WHITE,True,'rt')
        icon('up',322,97,22,HOT);text(348,96,'29°',24,HOT,True)
        icon('down',398,97,22,BLUE);text(424,96,'20°',24,BLUE,True)
        d.line((248,145,462,145),fill='#202b3b')
        text(250,162,'室内',18,MUTED)
        for x,k,v,u in [(239,'thermo','23.5','°C'),(317,'drop','48','%'),(395,'air','612','ppm')]:
            icon(k,x+25,207,22,MUTED)
            text(x+36,239,v,32,WHITE,True,'mt')
            text(x+36,267,u,18,DIM,True,'mt')
    elif name=='family':
        head('家庭',back=False)
        icon('bell',429,9,34,BLUE);d.rectangle((465,8,471,14),fill=BLUE)
        tile(12,60,223,78,'rooms','房间')
        tile(245,60,223,78,'switch','快捷开关')
        tile(12,145,223,78,'scene','场景')
        tile(245,145,223,78,'home','3D 家庭')
        tile(12,230,456,78,'settings','设置')
    elif name=='notice-list':
        head('通知','3 条')
        for i,(title,sub) in enumerate([('自动化执行完成','客厅灯光已关闭'),('天气预警','请注意天气变化'),('系统通知','设备连接正常')]):
            y=60+i*84
            d.rectangle((12,y,359,y+75),fill=TILE)
            text(24,y+5,title,23);text(24,y+40,sub,18,MUTED)
            d.rectangle((368,y,463,y+75),fill=TILE);icon('play',399,y+21,34)
    elif name=='notice':
        head('通知详情')
        d.rectangle((12,60,467,237),fill=TILE)
        text(28,78,'自动化执行完成。',23)
        text(28,112,'这是示例通知。',23)
        d.rectangle((12,248,467,307),fill=TILE)
        icon('sound',27,261,34);text(75,260,'播报',23);text(446,264,'点击播报',18,MUTED,anchor='rt')
    elif name=='rooms':
        head('房间','1/1')
        for j,(i,t) in enumerate([('sofa','客厅'),('bed','卧室'),('kitchen','厨房'),('desk','书房')]):
            tile(12+(j%2)*233,60+(j//2)*130,223,120,i,t)
    elif name=='weather':
        head('天气详情')
        for i,t in enumerate(['实况','每日','昼夜','每小时']):
            x=12+i*115
            d.rectangle((x,60,x+110,102),fill=TILE if i==0 else '#172536')
            text(x+55,70,t,18,WHITE,anchor='mt')
        icon('partly',24,119,58,HOT)
        text(92,123,'26°C',55,WHITE,True)
        icon('up',270,135,22,HOT);text(296,135,'29°',24,HOT,True)
        icon('down',366,135,22,BLUE);text(392,135,'20°',24,BLUE,True)
        d.line((22,192,458,192),fill='#253243')
        for x,y,i,t,v in [(24,200,'gauge','气压','1013 hPa'),(250,200,'drop','湿度','64%'),(24,258,'wind','风速','12.5 km/h'),(250,258,'eye','能见度','10 km')]:
            icon(i,x,y+6,34,BLUE);text(x+46,y,t,18,MUTED)
            text(x+46,y+24,v,32,WHITE,True)
    img.save(OUT/(name+'.png'), optimize=True)

for name in ('home','family','rooms','weather','notice-list','notice'):
    render(name)
