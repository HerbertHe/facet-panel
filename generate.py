from pathlib import Path
import re,sys,shutil,yaml,json
from fontTools.ttLib import TTFont
import cairosvg
import io
from PIL import Image
P=Path('.')
class Tag(str):
 def __new__(cls,value,tag):
  a=str.__new__(cls,value);a.tag=tag;return a
class Loader(yaml.SafeLoader):pass
Loader.add_multi_constructor('!',lambda loader,suffix,node:Tag(loader.construct_scalar(node),'!'+suffix))
class Dumper(yaml.SafeDumper):pass
Dumper.add_representer(Tag,lambda d,x:d.represent_scalar(x.tag,str(x),style='|' if '\n' in x else None))
L=lambda s:Tag(s,'!lambda')
def load(s):return yaml.load(s,Loader=Loader)
old=load(P.joinpath('reference-v016.yaml').read_text())
new={k:old[k] for k in ['substitutions','esphome','esp32','psram','logger','api','ota','wifi','captive_portal','improv_serial','mdns','esp32_ble_tracker','bluetooth_proxy','external_components','display','i2c','touchscreen','output','light','switch','sensor','text_sensor','time','button','i2s_audio','speaker','media_player']}
new['esphome']['project']['version']='0.2.0-beta.5'
new['substitutions']['home3d_url']='http://homeassistant.local:8099/'
new['esphome']['includes']=['facet_discovery.h','facet_lunar.h','facet_network.h','facet_catalog.h','facet_feedback.h','facet_notice.h','facet_indoor.h','facet_ui.h','facet_compact_font_reader.h','facet_compact_font_target.h','facet_compact_font_data.h','facet_compact_font.h']
new['touchscreen'].pop('on_touch',None)
for o in new['light']+new['switch']:o.pop('on_state',None)
new['sensor'].append({'platform':'homeassistant','id':'room_co2','internal':True})
new['api']['wizard']['pages'][0]['inputs'].append({'entity':'room_co2','description':'室内二氧化碳','target':{'entity':[{'domain':'sensor','device_class':'carbon_dioxide'}]}})
new['api']['actions']=[
 {'action':'catalog_begin','variables':{'token':'string'},'then':[{'lambda':L('facet_ui::begin(token);')}]},
 {'action':'catalog_chunk','variables':{'token':'string','payload':'string'},'then':[{'lambda':L('facet_ui::chunk(token,payload);')}]},
 {'action':'catalog_finish','variables':{'token':'string'},'then':[{'lambda':L('facet_ui::finish(token);')}]},
 {'action':'catalog_begin_v2','variables':{'token':'string','chunks':'int'},'then':[{'lambda':L('facet_ui::begin_v2(token,chunks);')}]},
 {'action':'catalog_chunk_v2','variables':{'token':'string','index':'int','payload':'string'},'then':[{'lambda':L('facet_ui::chunk_v2(token,index,payload);')}]},
 {'action':'catalog_finish_v2','variables':{'token':'string'},'then':[{'lambda':L('facet_ui::finish_v2(token);')}]},
 {'action':'show_notice_v2','variables':{'message':'string'},'then':[{'lambda':L('facet_ui::receive_notice(message);')}]},
 {'action':'notice_read_result','variables':{'request_id':'string','success':'bool'},'then':[{'lambda':L('facet_ui::notice_read_result(request_id,success);')}]},
 {'action':'panel_context','variables':{'payload':'string'},'then':[{'lambda':L('facet_ui::context(payload);')}]},
 {'action':'show_notice','variables':{'message':'string'},'then':[{'lvgl.page.show':'home_page'},{'lambda':L('facet_ui::notice=message;facet_ui::go("notice");')}]},
]
new['api']['on_client_connected']={'then':[{'delay':'2s'},{'lambda':L('facet_font::report();')},{'script.execute':'facet_sync'}]}
new['wifi']['on_connect']={'then':[{'lambda':L('facet_discovery::start();facet_ui::go("home");')},{'lvgl.page.show':'home_page'}]}
new['wifi'].pop('on_disconnect',None)
# Native pixel sizes, no runtime transform (RGB565A8 unsupported by SW transform).
src=Path('design/icons');dest=P/'assets/icons/metro18';dest.mkdir(parents=True,exist_ok=True)
shutil.copy(src/'LICENSE',dest/'LICENSE')
extras={
 'back':{38},'location':{18,24},'alert':{28},'air':{27},'thermo':{27},'drop':{27,54},
 'curtain':{43,51,54},'rotate':{43,51},'plus':{42},'minus':{42},
 'sun':{54,58},'moon':{58},'cloud':{58},'partly':{58},'rain':{58},'snow':{54,58},
 'lightning':{58},'fog':{58},'wind':{58},'fan':{54},'sync':{28,54},'power':{54},
 'check':{28},'x':{28},'light':{54},'media':{54},'scene':{54},'switch':{54},'plug':{54}
}
for key in ('up','down','drop','wind','gauge','eye','thermo','air','right'):
 extras.setdefault(key,set()).add(22)
keys=[]
for f in sorted(src.glob('*.svg')):
 k=f.stem
 svg=f.read_text().replace('currentColor','#FFFFFF').replace('stroke-width="2"','stroke-width="2.2"' if k=='back' else 'stroke-width="1.8"')
 for size in sorted({34,44,48,52}|extras.get(k,set())):
  key=f'{k}_{size}';keys.append(key)
  raw=cairosvg.svg2png(bytestring=svg.encode(),output_width=size*3,output_height=size*3)
  Image.open(io.BytesIO(raw)).convert('RGBA').resize((size,size),Image.Resampling.LANCZOS).getchannel('A').save(dest/(key+'.png'))
 shutil.copy(f,dest/f.name)
new['image']=[{'platform':'file','file':f'assets/icons/metro18/{k}.png','id':'i_'+k,'type':'GRAYSCALE','transparency':'alpha_channel'} for k in keys]
font_src=Path('design/fonts')
shutil.copy(font_src/'BarlowCondensed_400Regular.ttf',P/'assets/font')
shutil.copy(font_src/'OFL.txt',P/'assets/font/LICENSE-Barlow.txt')
cmap=TTFont(P/'assets/font/FacetCN.otf').getBestCmap()
text=(P/'facet_ui.h').read_text()+(P/'facet_lunar.h').read_text()+(P/'facet_discovery.h').read_text()
static=sorted(set(next(x for x in old['font'] if x['id']=='font_small')['glyphs'])|{c for c in text if ord(c)>=32 and ord(c) in cmap and (ord(c)<127 or ord(c)>127)}|{chr(i) for i in range(32,127) if i in cmap})
# Former GB2312 subset for arbitrary names plus required static characters.
normal=next(x for x in old['font'] if x['id']=='font_normal')
allchars=sorted(set(normal['glyphs'])|set(static))
new['font']=[{'file':'assets/font/FacetCN.otf','id':'font_small','size':18,'bpp':8,'glyphs':static},
{'file':'assets/font/FacetCN.otf','id':'font_body','size':23,'bpp':4,'glyphs':allchars}]
# Extra weather vocabulary via the local OFL Source Han Sans font, preserving base glyphs.
weather_extra='—℉㎜㎝㎞㏎勢嚴壓壩強應氣汙溫潛潰澇濃濕濛灣災熇熱發瞭禦穩紅結臺藍號觸訊質輪險難電霧預風颱飗駕駛黃'
new['font'][1]['extras']=[{'file':'assets/font/SourceHanSansSC-Normal.otf','glyphs':[c for c in weather_extra if c not in allchars]}]
# Save full source coverage independently and keep only static glyphs in ESPHome fallback.
P.joinpath('assets/font/body_font.json').write_text(json.dumps(new['font'][1],ensure_ascii=False,indent=2)+'\n')
new['font'][1]['glyphs']=static
new['font'][1].pop('extras',None)
# Regenerate compressed header using tools/build_compact_font.py in ESPHome's Python environment.
# Static settings/setup labels use the same static font.
for size in [18,24,32,55,79,103]:
 new['font'].append({'file':'assets/font/BarlowCondensed_400Regular.ttf','id':f'num{size}','size':size,'bpp':8,'glyphs':list('0123456789-+:.%°C ppm/hPakm')})
# Remove duplicate spaces from Barlow glyph list.
for f in new['font']:f['glyphs']=list(dict.fromkeys(f['glyphs']))
oldpages=old['lvgl']['pages'];setup=next(x for x in oldpages if x['id']=='setup_page');dpp=next(x for x in oldpages if x['id']=='dpp_page')
def update_pages(node):
 if isinstance(node,dict):
  for k,v in list(node.items()):
   if k=='radius':node[k]=0
   elif k=='bg_color':node[k]=0x103a78 if 'widgets' in node and 'id' in node and 'width' in node else 0x070b12
   elif k=='text_font':node[k]='font_small' if v in ('font_tiny','font_small') else 'font_body'
   else:update_pages(v)
 elif isinstance(node,list):
  for n in node:update_pages(n)
for p in (setup,dpp):update_pages(p)
def align_provision(pages):
 def widgets(node):
  if isinstance(node,dict):
   if 'id' in node: yield node
   for val in node.values():yield from widgets(val)
  elif isinstance(node,list):
   for val in node:yield from widgets(val)
 lookup={x['id']:x for x in widgets(pages) if isinstance(x['id'],str)}
 def setv(id,**kw):lookup[id].update(kw)
 def centered(id,y,w=480):setv(id,x=0,y=y,width=w,text_align='CENTER')
 centered('setup_title',12);centered('setup_instruction',43)
 setv('wifi_qr',x=22,y=79,size=200)
 setv('setup_ssid_l',x=248,y=78,width=210)
 setv('setup_ssid_v',x=248,y=104,width=210)
 setv('setup_url',x=248,y=143,width=210,text_font='num24')
 setv('setup_tip',x=248,y=172,width=210)
 setv('dpp_page_open',x=248,y=208,width=210,height=46);setv('setup_back',x=248,y=260,width=210,height=46)
 centered('dpp_page_text',9,210);centered('setup_back_txt',9,210)
 centered('dpp_title',12);centered('dpp_tip',43)
 setv('dpp_qr',x=22,y=79,size=200);setv('dpp_wait',x=248,y=104,width=210)
 setv('dpp_back',x=248,y=260,width=210,height=46);centered('dpp_back_t',9,210)
 setv('dpp_back_t',text='返回')
 setv('dpp_page_open',on_click={'then':[{'lambda':L('facet_ui::dpp_from_setup=true;')},{'lvgl.page.show':'dpp_page'}]})
 setv('dpp_back',on_click={'then':[{'if':{'condition':{'lambda':L('return facet_ui::dpp_from_setup;')},'then':[{'lvgl.page.show':'setup_page'}],'else':[{'lvgl.page.show':'home_page'}]}}]})
align_provision([setup,dpp])
new['lvgl']={'id':'facet_ui_component','displays':'lcd','touchscreens':'touch','rotation':90,'buffer_size':'100%','bg_color':0x070b12,'text_font':'font_small','text_color':0xf4f8ff,'pages':[{'id':'home_page','bg_color':0x070b12,'widgets':[{'image':{'src':'i_back_38','hidden':True}},{'line':{'points':[[0,0],[1,1]],'hidden':True}}]},setup,dpp]}
# Preserve the verified native API pairing and add authored LVGL tree.
register='\n'.join(f'facet_ui::icons["{k}"]=id(i_{k}).get_lv_image_dsc();' for k in keys)
boot=register+'''
facet_ui::send_fn=[](std::string service,std::string entity,std::string key,std::string value,uint32_t seq){ id(facet_command).execute(service,entity,key,value,(int)seq); };
facet_ui::forecast_fn=[](std::string entity,std::string kind,int mode,uint32_t seq){id(facet_forecast).execute(entity,kind,mode,(int)seq);};
facet_ui::restart_fn=[](){id(restart_button).press();};
facet_ui::sync_fn=[](){id(facet_sync).execute();};
facet_ui::notice_read_fn=[](std::string message,std::string request_id){id(facet_notice_read).execute(message,request_id);};
facet_ui::discover_fn=[](){facet_discovery::start();};
facet_ui::discovered_list=[](){return facet_discovery::list();};
facet_ui::setup_fn=[](){id(facet_open_setup).execute();};
facet_ui::dpp_fn=[](){id(facet_open_dpp).execute();};
facet_ui::backlight_fn=[](bool on,int level){auto call=id(backlight).make_call();call.set_state(on);if(on)call.set_brightness(level/100.0f);call.perform();};
facet_ui::sound_fn=[](int kind,int volume){id(facet_tone).execute(kind,volume);};
facet_ui::notice_volume_fn=[](int level){auto call=id(facet_player).make_call();call.set_volume(level/100.0f);call.perform();};
facet_ui::notice_test_fn=[](){id(facet_tone).execute(0,facet_ui::settings.notice_volume);};
facet_ui::home3d_url = "${home3d_url}";
auto *facet_body = facet_font::begin(id(font_body).get_lv_font());
facet_ui::init(id(home_page)->obj,facet_body,id(font_small).get_lv_font(),facet_body,id(num18).get_lv_font(),id(num24).get_lv_font(),id(num32).get_lv_font(),id(num55).get_lv_font(),id(num79).get_lv_font(),id(num103).get_lv_font());
facet_ui::backlight_fn(true,facet_ui::settings.bright);
if(id(weather_target).has_entity_id()){
 auto *server=esphome::api::global_api_server;
 server->subscribe_home_assistant_state(id(weather_target).entity_id().c_str(),"temperature",[](esphome::StringRef v){auto f=parse_number<float>(v.c_str());if(!facet_ui::context_weather_owned&&f.has_value()&&!facet_ui::number_equal(facet_ui::environment.outside,*f)){facet_ui::environment.outside=*f;if(facet_ui::context_view())facet_ui::dirty=true;}});
 server->subscribe_home_assistant_state(id(weather_target).entity_id().c_str(),nullptr,[](esphome::StringRef v){if(!facet_ui::context_weather_owned&&facet_ui::environment.condition!=v.str()){facet_ui::environment.condition=v.str();if(facet_ui::context_view())facet_ui::dirty=true;}});
}
facet_discovery::start();
'''
new['esphome']['on_boot']=[{'priority':-100,'then':[{'lambda':L(boot)},{'delay':'1s'},{'if':{'condition':{'wifi.connected':{}},'then':[{'lambda':L('facet_discovery::start();')}],'else':[{'lvgl.page.show':'setup_page'}]}}]}]
# HA action request on_success/on_error callbacks with distinct parameter fields.
def action_data(key):
 data={'entity_id':L('return entity;')}
 if key:data[key]=L('return value;')
 return {'homeassistant.action':{'action':L('return service;'),'data':data,'on_success':[{'lambda':L('facet_ui::done((uint32_t)seq,true);')}],'on_error':[{'lambda':L('facet_ui::done((uint32_t)seq,false);')} ]}}
cmd=[]
for key in ['','position','tilt_position','temperature','brightness_pct','percentage','volume_level','hvac_mode','fan_mode']:
 cmd.append({'if':{'condition':{'lambda':L('return key == '+repr(key).replace("'",'"')+' && id(facet_api).is_connected(true);')},'then':[action_data(key)]}})
new['script']=[
 {'id':'facet_forecast','mode':'parallel','max_runs':3,'parameters':{'entity':'string','kind':'string','mode':'int','seq':'int'},'then':[{'homeassistant.action':{'action':'weather.get_forecasts','data':{'entity_id':L('return entity;'),'type':L('return kind;')},'capture_response':True,'response_template':"{% set out = namespace(rows=[]) %}{% set entry = response.values() | list | first | default({}) %}{% for r in entry.get('forecast',[]) %}{% set t = as_local(as_datetime(r.datetime)) %}{% set out.rows = out.rows + [{'date':t.strftime('%m/%d'),'time':t.strftime('%H:%M'),'weekday':t.weekday(),'day':r.get('is_daytime',none),'condition':r.get('condition','unknown'),'temperature':r.get('temperature',none),'low':r.get('templow',none),'pop':r.get('precipitation_probability',none),'wind':r.get('wind_speed',none)}] %}{% endfor %}{{ {'rows':out.rows} }}",'on_success':[{'lambda':L('facet_ui::forecast_result(response,mode,(uint32_t)seq);')}],'on_error':[{'lambda':L('facet_ui::forecast_error(mode,(uint32_t)seq);')}]}}]},
 {'id':'facet_sync','mode':'restart','then':[{'delay':'650ms'},{'if':{'condition':{'api.connected':{}},'then':[{'homeassistant.event':{'event':'esphome.facet_catalog_request','data':{'panel':L('return esphome::App.get_name();'),'protocol':'2'}}}]}}]},
 {'id':'facet_notice_read','mode':'single','parameters':{'message':'string','request_id':'string'},'then':[{'homeassistant.event':{'event':'esphome.facet_notice_read','data':{'panel':L('return esphome::App.get_name();'),'message':L('return message;'),'request_id':L('return request_id;')}}}]},
 {'id':'facet_command','mode':'parallel','max_runs':3,'parameters':{'service':'string','entity':'string','key':'string','value':'string','seq':'int'},'then':cmd},
 {'id':'facet_open_setup','then':[{'lvgl.page.show':'setup_page'}]},
 {'id':'facet_open_dpp','then':[{'lvgl.page.show':'dpp_page'}]},
 {'id':'facet_tone','mode':'single','parameters':{'kind':'int','volume':'int'},'then':[
  {'if':{'condition':{'lambda':L('return volume > 0 && id(facet_speaker).is_stopped() && (id(facet_player).state == media_player::MEDIA_PLAYER_STATE_IDLE || id(facet_player).state == media_player::MEDIA_PLAYER_STATE_OFF || id(facet_player).state == media_player::MEDIA_PLAYER_STATE_ON || id(facet_player).state == media_player::MEDIA_PLAYER_STATE_NONE);')},'then':[
   {'lambda':L('facet_ui::tone_saved_volume=id(facet_speaker).get_volume();facet_ui::tone_saved_mute=id(facet_speaker).get_mute_state();id(facet_speaker).set_volume(1.0f);id(facet_speaker).set_mute_state(false);id(facet_speaker).set_audio_stream_info(audio::AudioStreamInfo(16,1,16000));id(facet_speaker).start();')},
   {'wait_until':{'condition':{'speaker.is_playing':'facet_speaker'},'timeout':'1200ms'}},
   {'lambda':L("""if(id(facet_speaker).is_running()){
std::vector<uint8_t> out(4160,0);
float amp=std::clamp(volume,0,100)*280.0f;
float freq=kind?390.0f:1040.0f;
for(int i=320;i<1760;i++){float env=std::min(1.0f,std::min((i-320)/100.0f,(1759-i)/220.0f));int16_t sample=(int16_t)(amp*env*sinf(6.2831853f*freq*i/16000.0f));out[i*2]=sample&255;out[i*2+1]=(sample>>8)&255;}
auto n=id(facet_speaker).play(out.data(),out.size(),0);ESP_LOGI("facet_sound","PCM queued: %u/%u bytes",(unsigned)n,(unsigned)out.size());
}else ESP_LOGW("facet_sound","Speaker did not start");
id(facet_speaker).finish();""")},
   {'wait_until':{'condition':{'speaker.is_stopped':'facet_speaker'},'timeout':'1500ms'}},
   {'lambda':L('id(facet_speaker).set_volume(facet_ui::tone_saved_volume);id(facet_speaker).set_mute_state(facet_ui::tone_saved_mute);')}
  ]}}
 ]}
]
new['interval']=[{'interval':'40ms','then':[{'lambda':L('''
 auto tm=id(ha_time).now();auto d=facet_discovery::get();
 facet_ui::tick(id(facet_api).is_connected(true),id(facet_wifi).is_connected(),id(room_temp).state,id(room_humi).state,id(room_co2).state,id(ip_addr).state,d.first,d.second,tm.is_valid()?tm.year:0,tm.month,tm.day_of_month,tm.day_of_week,tm.hour,tm.minute);
''')}]}]
new['json']={}
# Explicit dormant direct state subscriptions are supported by existing homeassistant sensors.
new['api']['homeassistant_states']=True
P.joinpath('facet-panel.yaml').write_text(yaml.dump(new,Dumper=Dumper,sort_keys=False,allow_unicode=True,width=110))
print('icons',len(keys),'font body',len(allchars),'static',len(static))
