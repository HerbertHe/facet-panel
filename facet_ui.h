#pragma once
#include "esphome/components/json/json_util.h"
#include "esphome/core/log.h"
#include "esphome/core/hal.h"
#include "esphome/core/application.h"
#include "esphome/core/preferences.h"
#include "lvgl.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <functional>
#include <tuple>
#include <utility>
#include <cstdlib>
#include <cctype>
#include <map>
#include <string>
#include <vector>
#include "facet_catalog.h"
#include "facet_feedback.h"
#include "facet_notice.h"
#include "facet_indoor.h"
#include "facet_lunar.h"
#include "facet_network.h"
#include "esphome/components/bluetooth_proxy/bluetooth_proxy.h"
#include "esphome/components/esp32_ble_tracker/esp32_ble_tracker.h"
#include "esp_heap_caps.h"
#include "esp_timer.h"
#include "esp_random.h"
namespace facet_ui {
using std::string;
using std::vector;
constexpr uint32_t BG=0x070b12,TILE=0x103a78,ON=0x164b98,OFF=0x102951,WHITE=0xf4f8ff,MUTED=0xb6cdef,BLUE=0x99c9ff,DIM=0x7597c4,GREEN=0x176246,RED=0x581b27,GRAY=0x35404d;
using Callback=std::function<void()>;
using Send=std::function<void(string,string,string,string,uint32_t)>;
struct Device {
 string id,name,state,kind,fanmode;
 vector<string> modes,fans;
 float position=NAN,tilt=NAN,temperature=NAN,minimum=16,maximum=30,step=1,brightness=NAN,percentage=NAN,volume=NAN;
 uint32_t features=0;
 bool favorite=false;
};
struct Area {string id,name;vector<Device> devices;};
struct Home {string weather_id,pressure_unit,wind_unit,visibility_unit,temp_unit,city,condition,lunar,wtitle,wtext,wguide,wsender,wissued,wcolor,wtype,wstate,mesh_state;int mesh_devices=-1,mesh_sessions=-1,notice_tts=-1;facet_indoor::Metric inside,humidity,co2;float outside=NAN,high=NAN,low=NAN,pressure=NAN,out_humidity=NAN,wind=NAN,visibility=NAN;};
struct Box {int x,y,w,h;lv_obj_t *view;Callback click,hold;std::function<void(int)> drag;bool contains(int px,int py)const{return px>=x&&py>=y&&px<x+w&&py<y+h;}};
struct LocalSettings { uint8_t volume=35, sound=1, sleep=60, bright=70, notice_volume=45, sleep_code=1; uint32_t version=0xF017A001; };
inline LocalSettings settings;
inline esphome::ESPPreferenceObject pref;
struct Favorites { uint32_t keys[48]{};uint8_t count=0;};
inline Favorites starred;inline esphome::ESPPreferenceObject favpref;
inline uint32_t hash(const string&s){uint32_t v=2166136261u;for(unsigned char c:s){v^=c;v*=16777619u;}return v?v:1;}
inline bool favorite(const Device &d){uint32_t key=hash(d.id);return d.favorite||std::find(starred.keys,starred.keys+starred.count,key)!=starred.keys+starred.count;}
inline void swap_favorite(const string &id){uint32_t k=hash(id);auto e=starred.keys+starred.count;auto it=std::find(starred.keys,e,k);if(it!=e){std::move(it+1,e,it);starred.count--;}else if(starred.count<48){starred.keys[starred.count++]=k;}favpref.save(&starred);}
inline vector<Area> areas,pending_catalog;
inline string home3d_url="http://homeassistant.local:8099/";
inline facet_catalog::Transfer catalog_transfer;
inline size_t pending_devices=0;
inline uint32_t catalogs_committed=0,catalogs_unchanged=0,catalogs_rejected=0,render_count=0,render_max_us=0,render_last_report=0;
inline uint64_t render_total_us=0,pending_touch_us=0,touch_tree_total_us=0;
inline uint32_t touch_tree_count=0,touch_tree_max_us=0;
inline string area_id,chosen,return_view="rooms",screen="home",confirm_title,notice,command_view,refresh_key;
inline Home environment;
inline bool context_weather_owned=false;
struct ForecastRow {string date,time,condition;int weekday=-1,day=-1;float temperature=NAN,low=NAN,pop=NAN;};
struct ForecastCache {vector<ForecastRow> rows; uint32_t loaded=0,started=0,seq=0; bool pending=false,error=false;};
inline ForecastCache forecasts[3];
inline int forecast_mode=0;
inline bool weather_overview=true;
inline uint32_t forecast_serial=0;
inline std::function<void(string,string,int,uint32_t)> forecast_fn;
inline const char *forecast_kinds[]={"daily","twice_daily","hourly"};
inline vector<Box> hit;
inline lv_obj_t *root=nullptr,*content=nullptr,*overlay=nullptr,*forecast_list=nullptr,*forecast_scrollbar=nullptr;
inline int forecast_scroll_max=0,forecast_drag_origin=0,hour_selected=-1;
inline int alert_scroll_max=0,alert_drag_origin=0,alert_scroll_height=224;
inline lv_obj_t *alert_stack=nullptr,*alert_scrollbar=nullptr,*home_clock=nullptr,*notice_list_stack=nullptr,*notice_list_scrollbar=nullptr;
inline int notice_list_max=0,notice_list_drag_origin=0,notice_list_saved_scroll=0;
inline bool notice_list_drag=false;
inline bool alert_drag=false;
inline bool forecast_drag=false;
inline lv_point_precise_t chart_segments[96][2]{};
inline const lv_font_t *body=nullptr,*small=nullptr,*header_font=nullptr,*n18=nullptr,*n24=nullptr,*n32=nullptr,*n55=nullptr,*n79=nullptr,*n103=nullptr;
inline std::map<string,const lv_image_dsc_t*> icons;
inline bool connected=false,wifi=false,initialized=false,dirty=true,pressed=false,moved=false,wake_only=false,screen_awake=true,warning_available=false;
inline int page=0,scroll=0,hit_index=-1,px0=0,py0=0,drag_val=-1;
inline uint32_t down_at=0,last_touch=0,last_action=0,last_sound=0,serial=0;
inline string clock_text="--:--",date_text="等待时间",lunar_text,ip,disco_name,disco_host;
inline void request_forecast(int mode,bool force=false){
 if(mode<0||mode>2||!connected||!forecast_fn||environment.weather_id.empty())return;
 auto &c=forecasts[mode];uint32_t now=esphome::millis();
 if(c.pending||(!force&&!c.rows.empty()&&now-c.loaded<300000u))return;
 c.started=now;c.pending=true;c.error=false;c.seq=++forecast_serial;dirty=true;
 forecast_fn(environment.weather_id,forecast_kinds[mode],mode,c.seq);
}
inline void forecast_error(int mode,uint32_t seq){
 if(mode<0||mode>2||forecasts[mode].seq!=seq)return;
 auto &c=forecasts[mode];c.pending=false;c.error=true;if(screen=="weather")dirty=true;
 ESP_LOGW("facet_ui","Forecast request failed (%s)",forecast_kinds[mode]);
}
inline void forecast_result(JsonObjectConst response,int mode,uint32_t seq){
 if(mode<0||mode>2||forecasts[mode].seq!=seq||!forecasts[mode].pending)return;
 auto &c=forecasts[mode];vector<ForecastRow> next;
 auto decode=[&](JsonObjectConst root){
  for(JsonObjectConst r:root["rows"].as<JsonArrayConst>()){
   if(next.size()>=96)break;
   ForecastRow f;f.date=r["date"]|"";f.time=r["time"]|"";f.condition=r["condition"]|"unknown";
   f.weekday=r["weekday"]|-1;f.day=r["day"].is<bool>()?(r["day"].as<bool>()?1:0):-1;
   auto v=[&](const char*k){return r[k].is<float>()?r[k].as<float>():NAN;};
   f.temperature=v("temperature");f.low=v("low");f.pop=v("pop");
   if(!f.date.empty())next.push_back(std::move(f));
  }
 };
 auto v=response["response"];
 if(v.is<JsonObjectConst>())decode(v.as<JsonObjectConst>());
 else if(v.is<const char*>())esphome::json::parse_json(v.as<const char*>(),[&](JsonObject r){decode(r);return true;});
 else decode(response);
 if(next.empty()){forecast_error(mode,seq);return;}
 c.rows.swap(next);c.loaded=esphome::millis();c.pending=false;c.error=false;if(screen=="weather")dirty=true;
 ESP_LOGI("facet_ui","Forecast %s: %u rows",forecast_kinds[mode],(unsigned)c.rows.size());
}

inline Callback restart_fn,sync_fn,discover_fn,setup_fn,dpp_fn,notice_test_fn;
inline std::function<void(bool,int)> backlight_fn;
inline std::function<void(int,int)> sound_fn;
inline std::function<void(int)> notice_volume_fn;
inline std::function<void(string,string)> notice_read_fn;
inline facet_notice::ReadRequest notice_read;
inline string notice_parent="home";
inline vector<facet_notice::Item> notices;
inline facet_notice::Item notice_selected;
inline uint32_t notice_serial=0,notice_read_item=0;
inline bool notice_received=false;
inline Send send_fn;
inline float tone_saved_volume=1.0f;inline bool tone_saved_mute=false;
inline uint32_t net_revision=0;
inline string discover_parent="ha",provision_parent="network",address_parent="network";
inline bool dpp_from_setup=false;
struct BleStatus {int scan=-1;bool active_scan=false,active_gatt=false,subscribed=false,available=false;};
inline BleStatus ble_status{};
inline uint32_t status_poll=0;
inline BleStatus read_ble_status(){
 auto *p=esphome::bluetooth_proxy::global_bluetooth_proxy;
 auto *t=esphome::esp32_ble_tracker::global_esp32_ble_tracker;
 BleStatus x;
 if(p&&!p->is_failed()){x.available=true;x.subscribed=p->get_api_connection()!=nullptr;x.active_gatt=p->has_active();}
 if(t&&!t->is_failed()){x.scan=static_cast<int>(t->get_scanner_state());x.active_scan=t->get_scan_active();}
 return x;
}
inline string ble_scan_label(int state){
 switch(state){case 1:return "启动中";case 2:return "扫描中";case 3:return "扫描异常";case 4:return "停止中";case 5:return "已停止";case 0:return "空闲";default:return "不可用";}
}
inline string ble_link_label(const BleStatus&b){return !b.available?"不可用":b.subscribed?"已订阅":"等待订阅";}
inline string mesh_link_label(){
 if(!connected)return "HA 离线";
 if(environment.mesh_state.empty()||environment.mesh_state=="unknown"||environment.mesh_state=="unavailable")return "状态不可用";
 if(environment.mesh_state=="disconnected")return "代理未连接";
 if(environment.mesh_state=="connected"||environment.mesh_state=="on")return "已连接";
 return environment.mesh_state;
}
inline string ble_address(){
 auto *p=esphome::bluetooth_proxy::global_bluetooth_proxy;
 auto *t=esphome::esp32_ble_tracker::global_esp32_ble_tracker;
 if(!p||p->is_failed()||!t||t->is_failed())return "--";
 char mac[esphome::MAC_ADDRESS_PRETTY_BUFFER_SIZE]{};
 p->get_bluetooth_mac_address_pretty(mac);
 return *mac?mac:"--";
}
inline string runtime_duration(){
 auto mins=esp_timer_get_time()/60000000LL;
 return std::to_string(mins/60)+"h "+std::to_string(mins%60)+"m";
}
inline std::function<vector<std::pair<string,string>>()> discovered_list;inline string chosen_ha;
inline Callback confirmation;
struct Flight {string entity,action,value,expected;uint32_t id=0,since=0,done=0;enum Result{NONE,WAIT,ACCEPT,OK,SENT,ERROR,UNCONFIRMED} result=NONE;} inline flight;
inline bool reached(const Device &d,const Flight&f){return facet_feedback::reached(d,f);}
inline Device *find(const string&id){for(auto &a:areas)for(auto &d:a.devices)if(d.id==id)return &d;return nullptr;}
inline Area *area(){for(auto &a:areas)if(a.id==area_id)return &a;return nullptr;}
inline string fmt(float v,int precision=0,const char *suffix=""){if(!std::isfinite(v))return string("--")+suffix;char b[64];snprintf(b,sizeof(b),"%.*f%s",precision,v,suffix);return b;}
inline bool usable(const Device &d){return facet_feedback::usable(d.kind,d.state,connected);}
inline string mode_label(const string &m){if(m=="cool")return "制冷";if(m=="heat")return "制热";if(m=="dry")return "除湿";if(m=="fan_only")return "送风";if(m=="heat_cool"||m=="auto")return "自动";if(m=="off")return "关闭";if(m=="low")return "低风";if(m=="medium")return "中风";if(m=="high")return "高风";return m.empty()?"--":m;}
struct Mode {string icon;uint32_t color,accent;};
inline Mode climate_mode(const string&m){
 if(m=="cool")return {"snow",0x164576,0x90d0ff};if(m=="heat")return {"sun",0x633b2a,0xffd0a0};
 if(m=="dry")return {"drop",0x235650,0x9fe0cd};if(m=="fan_only")return {"fan",0x34475e,0xbfdaff};
 if(m=="auto"||m=="heat_cool")return {"sync",0x443d69,0xd8c9f9};return {"power",0x303945,0xc8d0da};}
inline bool active(const Device&d){return d.state=="on"||d.state=="open"||d.state=="playing"||(d.kind=="climate"&&d.state!="off"&&usable(d));}
inline string status(const Device&d){
 if(!usable(d))return "离线";
 if(d.kind=="button")return "HAIR 按钮";
 if(d.kind=="scene")return "场景";
 if(d.kind=="climate")return mode_label(d.state)+(std::isfinite(d.temperature)?" "+fmt(d.temperature,0,"°"):"");
 if(d.kind=="cover"&&std::isfinite(d.position))return "开合 "+fmt(d.position,0,"%");
 if(d.kind=="light"&&active(d)&&std::isfinite(d.brightness))return "亮度 "+fmt(d.brightness,0,"%");
 if(d.state=="opening")return "打开中";if(d.state=="closing")return "关闭中";
 return active(d)?"已开启":(d.state=="off"||d.state=="closed"||d.state=="idle"||d.state=="paused"?"已关闭":d.state);
}
inline string dev_icon(const Device&d){if(d.kind=="climate")return climate_mode(d.state).icon;if(d.kind=="light")return "light";if(d.kind=="fan")return "fan";if(d.kind=="cover")return "curtain";if(d.kind=="media_player")return "media";if(d.kind=="scene")return "scene";if(d.kind=="button")return "switch";return "plug";}
inline string area_icon(const Area&a){if(a.name.find("卧")!=string::npos)return "bed";if(a.name.find("客厅")!=string::npos)return "sofa";if(a.name.find("厨房")!=string::npos)return "kitchen";if(a.name.find("餐厅")!=string::npos)return "dining";if(a.name.find("书房")!=string::npos)return "desk";if(a.name.find("卫")!=string::npos)return "bath";return "rooms";}
inline lv_obj_t *obj(lv_obj_t*p,int x,int y,int w,int h,uint32_t bg=BG,bool transparent=false){
 auto *o=lv_obj_create(p);lv_obj_remove_style_all(o);lv_obj_set_pos(o,x,y);lv_obj_set_size(o,w,h);
 lv_obj_set_style_bg_color(o,lv_color_hex(bg),0);lv_obj_set_style_bg_opa(o,transparent?LV_OPA_TRANSP:LV_OPA_COVER,0);
 lv_obj_set_style_radius(o,0,0);lv_obj_set_style_pad_all(o,0,0);lv_obj_remove_flag(o,static_cast<lv_obj_flag_t>(LV_OBJ_FLAG_SCROLLABLE|LV_OBJ_FLAG_CLICKABLE));return o;
}
inline lv_obj_t *label(lv_obj_t*p,const string&s,int x,int y,int w,int h,const lv_font_t*f,uint32_t color=WHITE,lv_text_align_t align=LV_TEXT_ALIGN_LEFT){
 auto *l=lv_label_create(p);lv_obj_remove_style_all(l);lv_obj_set_pos(l,x,y);lv_obj_set_size(l,w,std::max(h,(int)(f?f:body)->line_height+1));
 lv_obj_set_style_text_font(l,f?f:body,0);lv_obj_set_style_text_color(l,lv_color_hex(color),0);lv_obj_set_style_text_align(l,align,0);
 lv_obj_set_style_text_line_space(l,1,0);lv_label_set_long_mode(l,LV_LABEL_LONG_MODE_DOTS);lv_label_set_text(l,s.c_str());lv_obj_remove_flag(l,static_cast<lv_obj_flag_t>(LV_OBJ_FLAG_CLICKABLE|LV_OBJ_FLAG_SCROLLABLE));return l;
}
inline void icon(lv_obj_t*p,const string&key,int x,int y,int size,uint32_t color=WHITE){
 auto it=icons.find(key+"_"+std::to_string(size));if(it==icons.end()){ESP_LOGW("facet_ui","Missing native icon %s at %d",key.c_str(),size);return;}
 auto *im=lv_image_create(p);lv_image_set_src(im,it->second);lv_obj_set_pos(im,x,y);
 // Native-size transparent image: no transform or runtime scaling on RGB565A8.
 lv_obj_set_style_image_recolor(im,lv_color_hex(color),0);lv_obj_set_style_image_recolor_opa(im,LV_OPA_COVER,0);lv_obj_remove_flag(im,static_cast<lv_obj_flag_t>(LV_OBJ_FLAG_CLICKABLE|LV_OBJ_FLAG_SCROLLABLE));
}
inline void add_box(int x,int y,int w,int h,lv_obj_t *o,Callback click,Callback hold={},std::function<void(int)> drag={}){hit.push_back({x,y,w,h,o,std::move(click),std::move(hold),std::move(drag)});}
inline void go(const string&s,int num=0){screen=s;page=num;scroll=0;dirty=true;}
inline void receive_notice(string message){
 // 500 UTF-8 code points, maximum four bytes per code point. Never truncate a
 // message used for TTS or details; only the list summary is shortened.
 if(message.empty()||message.size()>2000)return;
 size_t points=0;for(unsigned char c:message)if((c&0xc0)!=0x80)++points;
 if(points>500)return;
 if(notices.size()>=20)notices.erase(notices.begin());
 notices.push_back({++notice_serial,std::move(message)});notice_received=true;
 if(screen=="notice_list"&&scroll>0)scroll+=facet_notice::ROW_STRIDE;
 if(screen=="notice"&&notice_list_saved_scroll>0)notice_list_saved_scroll+=facet_notice::ROW_STRIDE;
 // A new notice never interrupts the current detail or Home.
 if(screen=="hub"||screen=="notice_list")dirty=true;
}
inline void open_notices(){notice_parent=screen;notice_received=false;notice_list_saved_scroll=0;go("notice_list");}
inline void open_notice_detail(const facet_notice::Item&item){notice_selected=item;notice_list_saved_scroll=scroll;go("notice");}
inline void legacy_notice(string message){notice_selected={0,std::move(message)};notice_parent="home";go("notice");}
inline bool speech_ready(){return connected&&environment.notice_tts==1&&bool(notice_read_fn);}
inline void request_notice_read(const facet_notice::Item&item){if(item.id&&notice_read.start(item.message,esphome::millis(),speech_ready())){notice_read_item=item.id;dirty=true;notice_read_fn(item.message,notice_read.id);}}
inline void notice_read_result(const string&id,bool success){if(notice_read.reply(id,success,esphome::millis())&&(screen=="notice"||screen=="notice_list"))dirty=true;}
inline bool notice_waiting(){return notice_read.state==facet_notice::ReadRequest::WAIT;}
inline string notice_status(uint32_t item){
 if(item!=notice_read_item)return "";
 switch(notice_read.state){case facet_notice::ReadRequest::WAIT:return "请求中";case facet_notice::ReadRequest::ACCEPT:return "已接受";case facet_notice::ReadRequest::FAILED:return "播报失败";case facet_notice::ReadRequest::UNCONFIRMED:return "未确认";default:return "";}
}
inline void back();
inline void head(const string&s,const string&count="",bool allow=true){
 if(allow){icon(content,"back",15,10,38);add_box(0,0,60,60,nullptr,[]{back();});}
 string right=count;uint32_t color=MUTED;
 if(right.empty()&&flight.entity==chosen&&(screen=="device"||screen=="cover"||screen=="tilt")){
  if(flight.result==Flight::WAIT)right="等待中";
  else if(flight.result==Flight::ACCEPT){auto*d=find(chosen);right=d&&d->kind=="cover"&&(d->state=="opening"||d->state=="closing")?"进行中":"待确认";}
  else if(flight.result==Flight::OK){right="已确认";color=0xa3e5be;}
  else if(flight.result==Flight::SENT){right="已发送";color=BLUE;}
  else if(flight.result==Flight::UNCONFIRMED)right="未确认";
  else if(flight.result==Flight::ERROR){right="失败";color=0xff938b;}
 }
 label(content,s,right.empty()?65:74,11,right.empty()?350:332,44,header_font,WHITE,LV_TEXT_ALIGN_CENTER);
 if(!right.empty())label(content,right,408,15,58,34,small,color,LV_TEXT_ALIGN_RIGHT);
}
inline lv_obj_t *tile(int x,int y,int w,int h,const string&i,const string&t,const string&sub="",uint32_t color=TILE,Callback click={},Callback hold={},uint32_t accent=WHITE){
 auto *o=obj(content,x,y,w,h,color);
 if(w*100<=h*130){
  int sz=h>=180?52:34;int lh=body->line_height, sh=sub.empty()?0:small->line_height+5;
  lv_point_t p{};lv_text_get_size(&p,t.c_str(),body,0,1,w-24,LV_TEXT_FLAG_NONE);int lines=std::min(2,std::max(1,(int)((p.y+lh-1)/lh)));
  int th=lh*lines+2,block=sz+9+th+sh,iy=(h-block)/2;
  icon(o,i,(w-sz)/2,iy,sz,accent);
  label(o,t,12,iy+sz+9,w-24,th,body,WHITE,LV_TEXT_ALIGN_CENTER);
  if(!sub.empty())label(o,sub,12,iy+sz+9+th+3,w-24,small->line_height+3,small,MUTED,LV_TEXT_ALIGN_CENTER);
 }else{
  int sz=w>240?48:44, pad=w>240?26:18,gap=12, tx=pad+sz+gap,tw=w-tx-12;
  lv_point_t p{};lv_text_get_size(&p,t.c_str(),body,0,1,tw,LV_TEXT_FLAG_NONE);
  int lh=body->line_height, lines=std::min(2,std::max(1,(int)((p.y+lh-1)/lh)));
  if(h<90)lines=1;
  int th=lh*lines+2, sh=sub.empty()?0:small->line_height+4,by=(h-th-sh)/2;
  icon(o,i,pad,(h-sz)/2,sz,accent);label(o,t,tx,by,tw,th,body);
  if(!sub.empty())label(o,sub,tx,by+th+1,tw,small->line_height+3,small,MUTED);
 }
 if(click||hold)add_box(x,y,w,h,o,std::move(click),std::move(hold));
 return o;
}
inline int text_width(const string &s,const lv_font_t *f){lv_point_t p{};lv_text_get_size(&p,s.c_str(),f,0,0,1000,LV_TEXT_FLAG_NONE);return (int)p.x;}
inline int ink_offset(const lv_font_t *f,char c='0'){
 lv_font_glyph_dsc_t gd{};if(!lv_font_get_glyph_dsc(f,&gd,(uint32_t)c,0))return 0;
 return (int)f->line_height-(int)f->base_line-(int)gd.box_h-(int)gd.ofs_y;
}
inline lv_obj_t *numeric(lv_obj_t*p,const string&s,int x,int y,int w,const lv_font_t*f,uint32_t color=WHITE,lv_text_align_t align=LV_TEXT_ALIGN_LEFT){
 return label(p,s,x,y-ink_offset(f),w,f->line_height+3,f,color,align);
}
inline void readout(lv_obj_t *p,int cx,int y,int w,const string&v,const string&unit,const lv_font_t *font){
 int a=text_width(v,font),b=text_width(unit,n32);
 int start=std::max(0,cx-(a+b+10)/2);
 int baseline=y-ink_offset(font)+(font->line_height-font->base_line);
 numeric(p,v,start,y,std::min(w-start,a+7),font);
 label(p,unit,start+a+10,baseline-(n32->line_height-n32->base_line),std::min(w-start-a-10,b+8),n32->line_height+3,n32);
}
inline void slider(int x,int y,int w,int val,std::function<void(int)> callback,lv_obj_t*parent=nullptr,int absx=0,int absy=0){
 if(!parent)parent=content;
 obj(parent,x,y,w,10,0x0b2347);
 if(val>0)obj(parent,x,y,std::max(1,w*val/100),10,BLUE);
 auto *knob=obj(parent,x+std::clamp(w*val/100,8,w-8)-8,y-12,16,34,WHITE);
 label(parent,"0%",x,y+26,50,26,small,MUTED);
 label(parent,"100%",x+w-55,y+26,55,26,small,MUTED,LV_TEXT_ALIGN_RIGHT);
 if(callback)add_box(absx+x-8,absy+y-22,w+16,59,knob,{}, {},std::move(callback));
}
inline void percent_card(const string&name,int val,std::function<void(int)> callback){
 auto *o=obj(content,12,60,456,124,TILE);readout(o,99,18,190,std::to_string(val),"%",n55);label(o,name,12,86,175,29,small,MUTED,LV_TEXT_ALIGN_CENTER);
 slider(208,49,217,val,std::move(callback),o,12,60);
}
inline void tone(int kind=0,bool force=false){
 if(!sound_fn||(!force&&!settings.sound)||esphome::millis()-last_sound<110)return;
 last_sound=esphome::millis();sound_fn(kind,settings.volume);
}
inline void persist(){pref.save(&settings);}
inline void act(string id,string service,string key="",string v=""){
 if(!connected||!send_fn)return;
 if((flight.result==Flight::WAIT||flight.result==Flight::ACCEPT)&&!(flight.entity==id&&(service=="cover.stop_cover"||service=="cover.stop_cover_tilt")))return;
 if(!find(id)||!usable(*find(id)))return;
 flight={id,service,v,"",++serial,esphome::millis(),0,Flight::WAIT};
 dirty=true;send_fn(service,id,key,v,flight.id);
}
inline void done(uint32_t seq,bool success){
 if(seq!=flight.id||flight.result!=Flight::WAIT)return;
 if(!success){flight.result=Flight::ERROR;flight.done=esphome::millis();tone(1);}
 else if(flight.action=="button.press"||flight.action=="scene.turn_on"||flight.action=="cover.stop_cover"||flight.action=="cover.stop_cover_tilt"){
  flight.result=Flight::SENT;flight.done=esphome::millis();
 }else{flight.result=Flight::ACCEPT;}
 if(sync_fn)sync_fn();dirty=true;
}
inline void confirm(const string&title,Callback fn){confirm_title=title;confirmation=std::move(fn);command_view=screen;go("confirm");}
inline void execute(const string&id,bool info=false){
 auto*d=find(id);if(!d)return;
 if(info){chosen=id;return_view=screen;go("info");return;}
 if(!usable(*d))return;
 if(d->kind=="cover"||d->kind=="climate"||d->kind=="light"||d->kind=="fan"||d->kind=="media_player"){
  chosen=id;return_view=screen;go("device");return;
 }
 if(d->kind=="scene"){confirm(d->name+"？",[id]{act(id,"scene.turn_on");});return;}
 if(d->kind=="button"){string n=d->name;for(char &c:n)if((unsigned char)c<128)c=std::tolower((unsigned char)c);if(n.find("重启")!=string::npos||n.find("复位")!=string::npos||n.find("解锁")!=string::npos||n.find("开锁")!=string::npos||n.find("unlock")!=string::npos||n.find("reset")!=string::npos)confirm(d->name+"？",[id]{act(id,"button.press");});else act(id,"button.press");return;}
 act(id,active(*d)?"homeassistant.turn_off":"homeassistant.turn_on");
}
inline void show_device_tile(const Device&d,int x,int y,int w,int h,bool quick=false){
 string k=dev_icon(d),sub=status(d);uint32_t color=active(d)?ON:TILE;uint32_t accent=WHITE;
 if(d.kind=="climate"&&usable(d)){auto m=climate_mode(d.state);color=m.color;accent=m.accent;}
 if(!usable(d))color=OFF;
 if(flight.entity==d.id&&flight.result!=Flight::NONE){
  if(flight.result==Flight::WAIT){sub="等待 HA 响应";color=ON;}
  else if(flight.result==Flight::ACCEPT){sub=d.kind=="cover"&&(d.state=="opening"||d.state=="closing")?"进行中":"等待状态";color=ON;}
  else if(flight.result==Flight::OK){sub="状态已确认";color=GREEN;k="check";}
  else if(flight.result==Flight::SENT){sub="已发送";color=ON;k="sync";}
  else if(flight.result==Flight::UNCONFIRMED){sub="未确认";color=GRAY;k="info";}
  else{color=RED;sub="执行失败";k="x";}
 }
 string id=d.id;tile(x,y,w,h,k,d.name,sub,color,[id,quick]{
  auto*d=find(id);if(!d||!usable(*d))return;
  if(quick&&(d->kind=="switch"||d->kind=="light"||d->kind=="fan"||d->kind=="input_boolean"))act(id,active(*d)?"homeassistant.turn_off":"homeassistant.turn_on");else execute(id);
 },[id]{execute(id,true);},accent);
}
inline string warning_level(){
 string v=environment.wcolor;for(char&c:v)if((unsigned char)c<128)c=std::tolower((unsigned char)c);
 if(v=="blue"||v=="蓝色"||environment.wtitle.find("蓝色")!=string::npos)return "蓝色";
 if(v=="yellow"||v=="黄色"||environment.wtitle.find("黄色")!=string::npos)return "黄色";
 if(v=="orange"||v=="橙色"||environment.wtitle.find("橙色")!=string::npos)return "橙色";
 if(v=="red"||v=="红色"||environment.wtitle.find("红色")!=string::npos)return "红色";
 return "";
}
inline uint32_t warning_color(){auto v=warning_level();if(v=="蓝色")return 0x88c4ff;if(v=="黄色")return 0xffd36b;if(v=="橙色")return 0xffab66;if(v=="红色")return 0xff938b;return MUTED;}
inline const char *weather_label(const string&v){
 if(v=="sunny")return "晴";if(v=="partlycloudy")return "多云";if(v=="cloudy")return "阴";if(v=="rainy"||v=="pouring")return "雨";if(v=="snowy"||v=="snowy-rainy")return "雪";if(v=="lightning"||v=="lightning-rainy")return "雷雨";if(v=="fog")return "雾";if(v=="windy"||v=="windy-variant")return "大风";if(v=="clear-night")return "晴夜";return "天气不可用";}
inline std::pair<string,uint32_t> weather_style(const string&w){
 if(w=="sunny")return {"sun",0xffe0a0};if(w=="partlycloudy")return {"partly",0xdce7f4};
 if(w=="rainy"||w=="pouring")return {"rain",0x7bb8ff};if(w=="snowy"||w=="snowy-rainy"||w=="hail")return {"snow",0xe2f2ff};
 if(w=="lightning"||w=="lightning-rainy")return {"lightning",0xc3abf5};if(w=="fog")return {"fog",0xbbcbd7};
 if(w=="clear-night")return {"moon",0xbecdf4};if(w=="windy"||w=="windy-variant")return {"wind",0xa8ddeb};
 return {"cloud",w=="cloudy"?0xc9d3e1:DIM};
}
inline uint32_t temp_color(float t){return !std::isfinite(t)?DIM:t<0?0x95ceff:t<10?0xa8d5ff:t<25?WHITE:t<32?0xf9d291:0xffad7e;}
inline string unit_text(string u,const string&fallback){return u.empty()?fallback:u;}
inline string degree(float t){return fmt(t,1,"°");}
inline void metric(lv_obj_t *p,const string&key,float value,int precision,const string&unit,int x,int y,int width,uint32_t col=WHITE){
 if(!connected)value=NAN;
 icon(p,key,x,y+1,22,(key=="up"||key=="down")?(std::isfinite(value)?col:DIM):MUTED);
 string v=std::isfinite(value)?fmt(value,precision,unit.c_str()):"--";
 const lv_font_t*f=n24;
 // Units must never be truncated; retain a readable compact fallback.
 if(text_width(v,f)>width-26)f=small;
 if(std::isfinite(value)&&!unit.empty()&&text_width(v,f)>width-26){
  // Split exceptionally long values into number and unit within the 45-pixel row.
  string u=unit;while(!u.empty()&&u.front()==' ')u.erase(0,1);
  numeric(p,fmt(value,precision),x+26,y-3,width-26,n24,col);
  label(p,u,x+26,y+19,width-26,23,small,MUTED);
 }else if(f==n24)numeric(p,v,x+26,y,width-26,f,std::isfinite(value)?col:DIM);
 else label(p,v,x+26,y-2,width-26,29,f,std::isfinite(value)?col:DIM);
}
inline void open_weather(int mode=-1){weather_overview=mode<0;forecast_mode=std::clamp(mode,0,2);go("weather");if(!weather_overview)request_forecast(forecast_mode);}
inline void home_number(lv_obj_t*p,const string&v,int x,int y,int width,lv_text_align_t align=LV_TEXT_ALIGN_LEFT){
 const lv_font_t*font=n32;
 if(text_width(v,font)>width-3)font=n24;
 if(text_width(v,font)>width-3)font=n18;
 numeric(p,v,x,y,width,font,WHITE,align);
}
inline void home_center_metric(const string&key,float value,int precision,const string&unit,int x,int width,int y){
 icon(content,key,x+(width-22)/2,y,22,MUTED);
 string v=connected&&std::isfinite(value)?fmt(value,precision):"--";
 home_number(content,v,x,y+32,width,LV_TEXT_ALIGN_CENTER);
 numeric(content,unit,x,y+60,width,n18,DIM,LV_TEXT_ALIGN_CENTER);
}
inline void home_side_metric(const string&key,float value,int precision,const string&unit,int x,int y){
 icon(content,key,x,y+7,22,MUTED);
 string v=connected&&std::isfinite(value)?fmt(value,precision):"--";
 home_number(content,v,x+30,y,74);
 numeric(content,unit,x+31,y+29,73,n18,MUTED);
}
// City text is dynamic. Seed common/current city glyphs: 宣州. Unknown names fall back to full CJK.
inline const lv_font_t *city_font(const string&text){
 for(size_t i=0;i<text.size();){
  uint32_t cp=(unsigned char)text[i++];int extra=0;
  if(cp>=0xF0){cp&=7;extra=3;}else if(cp>=0xE0){cp&=15;extra=2;}else if(cp>=0xC0){cp&=31;extra=1;}
  while(extra--&&i<text.size())cp=(cp<<6)|((unsigned char)text[i++]&63);
  lv_font_glyph_dsc_t gd{};if(!small->get_glyph_dsc(small,&gd,cp,0)||gd.is_placeholder)return body;
 }return small;
}
inline void render_weather_summary(int left,int right,int y,int icon_size,bool right_align=true){
 auto w=weather_style(environment.condition);float t=connected?environment.outside:NAN;
 string temp=std::isfinite(t)?fmt(t,std::abs(t-roundf(t))>.05?1:0):"--";
 string unit=std::isfinite(t)?"°":"";
 const lv_font_t *tf=n55,*uf=n32;int tw=text_width(temp,tf),uw=text_width(unit,uf),gap=unit.empty()?0:6;
 if(tw+uw+gap>right-left-icon_size-12){tf=n32;uf=n24;tw=text_width(temp,tf);uw=text_width(unit,uf);}
 lv_font_glyph_dsc_t gd{};int gh=40;if(lv_font_get_glyph_dsc(tf,&gd,'0',0))gh=gd.box_h;
 int ty=y+icon_size/2-gh/2,tx=right_align?right-(tw+uw+gap):left+icon_size+12;
 icon(content,w.first,left,y,icon_size,connected?w.second:DIM);
 numeric(content,temp,tx,ty,tw+5,tf,temp_color(t));
 if(!unit.empty())numeric(content,unit,tx+tw+gap,ty+2,uw+7,uf,temp_color(t));
}
inline void weather_range(int left,int right,int y){
 bool hv=connected&&std::isfinite(environment.high),lv=connected&&std::isfinite(environment.low);
 string high=hv?fmt(environment.high,1,"°"):"--",low=lv?fmt(environment.low,1,"°"):"--";
 const lv_font_t*f=n24;
 int hw=text_width(high,f),lw=text_width(low,f),total=22+4+hw+12+22+4+lw;
 if(total>right-left){f=n18;hw=text_width(high,f);lw=text_width(low,f);total=22+4+hw+12+22+4+lw;}
 int x=right-total;
 uint32_t hc=hv?0xffc294:DIM,lc=lv?0x9acfff:DIM;
 icon(content,"up",x,y+1,22,hc);numeric(content,high,x+26,y,hw+4,f,hc);
 x+=26+hw+12;
 icon(content,"down",x,y+1,22,lc);numeric(content,low,x+26,y,lw+4,f,lc);
}
inline void render_home(){
 bool warn=connected&&warning_available&&!environment.wtitle.empty()&&environment.wstate!="without_warning"&&environment.wstate!="unavailable";
 home_clock=numeric(content,clock_text,21,26,215,n103,WHITE);
 string city=environment.city.empty()?"家庭":environment.city;
 const lv_font_t *cf=city_font(city);lv_font_glyph_dsc_t citygd{};int city_y=127;
 if(lv_font_get_glyph_dsc(cf,&citygd,0x5bb6,0)){
  int off=cf->line_height-cf->base_line-citygd.box_h-citygd.ofs_y;
  city_y=127+(18-citygd.box_h)/2-off;
 }
 icon(content,"location",21,127,18,MUTED);label(content,city,45,city_y,185,29,cf,MUTED);
 label(content,date_text,22,162,216,31,small,MUTED);
 if(!lunar_text.empty())label(content,lunar_text,22,195,215,29,small,DIM);
 if(warn){const auto&r=facet_notice::HOME_WARNING;auto*line=obj(content,r.x,r.y,r.w,r.h,BG,true);icon(line,"alert",15,8,28,warning_color());label(line,warning_level()+"预警",51,4,153,34,body,warning_color());add_box(r.x,r.y,r.w,r.h,line,[]{go("alert");});}
 render_weather_summary(250,460,facet_notice::HOME_WEATHER_Y,facet_notice::HOME_WEATHER_ICON);
 weather_range(318,460,facet_notice::HOME_RANGE_Y);
 {const auto&r=facet_notice::HOME_WEATHER;add_box(r.x,r.y,r.w,r.h,nullptr,[]{open_weather();});}
 obj(content,248,145,214,1,0x202b3b);
 label(content,connected?"室内":"室内 · HA 离线",250,162,214,28,small,MUTED);
 home_center_metric("thermo",environment.inside.value,1,"°C",239,73,207);
 home_center_metric("drop",environment.humidity.value,0,"%",317,73,207);
 home_center_metric("air",environment.co2.value,0,"ppm",395,73,207);

}
inline void scroll_forecast(int value){
 scroll=std::clamp(value,0,forecast_scroll_max);
 if(forecast_list)lv_obj_set_y(forecast_list,-scroll);
 if(forecast_scrollbar&&forecast_scroll_max>0){
  int h=std::max(20,164*164/(forecast_scroll_max+164));
  lv_obj_set_y(forecast_scrollbar,144+(164-h)*scroll/forecast_scroll_max);
 }
}
inline void render_hourly(const ForecastCache &c){
 int n=std::min<int>(c.rows.size(),96);
 auto*o=obj(content,12,145,456,164,TILE);
 float lo=INFINITY,hi=-INFINITY;
 for(int j=0;j<n;j++)if(std::isfinite(c.rows[j].temperature)){lo=std::min(lo,c.rows[j].temperature);hi=std::max(hi,c.rows[j].temperature);}
 if(!std::isfinite(lo)){label(o,"暂无温度预报",0,60,456,35,body,MUTED,LV_TEXT_ALIGN_CENTER);return;}
 float minY=std::floor(lo),maxY=std::ceil(hi);
 if(maxY-minY<2){minY=std::floor(lo)-1;maxY=minY+2;}
 const int x0=55,x1=440,y0=32,y1=110;
 auto xpos=[&](int j){return x0+(x1-x0)*j/std::max(1,n-1);};
 auto ypos=[&](float v){return y1-(int)std::round((v-minY)/(maxY-minY)*(y1-y0));};
 if(hour_selected<0||hour_selected>=n)hour_selected=0;
 int selected=hour_selected;
 label(o,c.rows[selected].date+" "+c.rows[selected].time,12,2,190,28,small,MUTED);
 numeric(o,degree(c.rows[selected].temperature),260,7,180,n24,temp_color(c.rows[selected].temperature),LV_TEXT_ALIGN_RIGHT);
 for(int k=0;k<3;k++){
  float v=minY+(maxY-minY)*(2-k)/2.0f;int y=y0+(y1-y0)*k/2;
  numeric(o,fmt(v,std::abs(v-std::round(v))>.05?1:0,"°"),1,y-5,47,n18,MUTED,LV_TEXT_ALIGN_RIGHT);
  obj(o,x0,y,x1-x0+1,1,0x36537e);
 }
 for(int j=1;j<n;j++){
  float a=c.rows[j-1].temperature,b=c.rows[j].temperature;
  if(!std::isfinite(a)||!std::isfinite(b))continue;
  chart_segments[j][0].x=xpos(j-1);chart_segments[j][0].y=ypos(a);
  chart_segments[j][1].x=xpos(j);chart_segments[j][1].y=ypos(b);
  lv_obj_t *line=lv_line_create(o);lv_obj_remove_style_all(line);lv_obj_set_pos(line,0,0);lv_obj_set_size(line,456,164);
  lv_line_set_points(line,chart_segments[j],2);
  lv_obj_set_style_line_width(line,3,0);lv_obj_set_style_line_color(line,lv_color_hex(BLUE),0);lv_obj_set_style_line_rounded(line,true,0);
  lv_obj_remove_flag(line,static_cast<lv_obj_flag_t>(LV_OBJ_FLAG_CLICKABLE|LV_OBJ_FLAG_SCROLLABLE));
 }
 // Show five evenly spaced local-time ticks, avoiding overlaps at either edge.
 for(int k=0;k<5;k++){
  int j=(n-1)*k/4;if(k&&j==(n-1)*(k-1)/4)continue;
  int x=xpos(j);int tx=k==0?x0:k==4?402:std::clamp(x-24,x0,402);numeric(o,c.rows[j].time,tx,137,48,n18,MUTED,k==0?LV_TEXT_ALIGN_LEFT:k==4?LV_TEXT_ALIGN_RIGHT:LV_TEXT_ALIGN_CENTER);
 }
 if(std::isfinite(c.rows[selected].temperature)){
  int x=xpos(selected),y=ypos(c.rows[selected].temperature);
  obj(o,x,y0,1,y1-y0+1,0x7597c4);
  auto *dot=obj(o,x-4,y-4,9,9,WHITE);lv_obj_set_style_radius(dot,LV_RADIUS_CIRCLE,0);
 }
 add_box(12+x0,145+y0,x1-x0+1,y1-y0+1,nullptr,[n,x0,x1]{hour_selected=std::clamp((int)std::round((px0-12-x0)*(n-1)/(float)(x1-x0)),0,n-1);dirty=true;});
}
// Current conditions use two compact left-aligned columns: icon, label and value.
inline void weather_detail_metric(const string&key,const string&title,float value,int precision,const string&unit,int x,int y){
 if(!connected)value=NAN;
 const uint32_t tint=std::isfinite(value)?MUTED:DIM;
 icon(content,key,x,y+9,34,tint);
 label(content,title,x+46,y,164,24,small,tint);
 string v=std::isfinite(value)?fmt(value,precision,unit.c_str()):"--";
 const lv_font_t *f=text_width(v,n32)<=159?n32:n24;
 if(text_width(v,f)>159)f=small;
 if(f==small)label(content,v,x+46,y+23,164,27,f,std::isfinite(value)?WHITE:DIM);
 else numeric(content,v,x+46,y+26,164,f,std::isfinite(value)?WHITE:DIM);
}
inline void render_weather_now(){
 render_weather_summary(24,235,119,58,false);
 weather_range(250,458,135);
 if(!connected)label(content,"HA 离线",24,165,170,25,small,DIM);
 obj(content,22,192,436,1,0x253243);
 weather_detail_metric("gauge","气压",environment.pressure,0," "+unit_text(environment.pressure_unit,"hPa"),24,200);
 weather_detail_metric("drop","湿度",environment.out_humidity,0,"%",250,200);
 weather_detail_metric("wind","风速",environment.wind,1," "+unit_text(environment.wind_unit,"km/h"),24,258);
 weather_detail_metric("eye","能见度",environment.visibility,0," "+unit_text(environment.visibility_unit,"km"),250,258);
}
// Center the visible glyph ink rather than the font line box. This matters for
// CJK fonts whose baseline and glyph bearings leave unequal top/bottom padding.
inline void center_tab_text(lv_obj_t *p,const string&text,int w,int h,const lv_font_t *font){
 vector<uint32_t> cps;
 for(size_t i=0;i<text.size();){
  uint32_t cp=(unsigned char)text[i++];int extra=0;
  if(cp>=0xF0){cp&=7;extra=3;}else if(cp>=0xE0){cp&=15;extra=2;}else if(cp>=0xC0){cp&=31;extra=1;}
  while(extra--&&i<text.size())cp=(cp<<6)|((unsigned char)text[i++]&63);
  cps.push_back(cp);
 }
 int pen=0,xmin=1000,xmax=-1000,ymin=1000,ymax=-1000;
 for(size_t i=0;i<cps.size();i++){
  lv_font_glyph_dsc_t d{};
  if(!lv_font_get_glyph_dsc(font,&d,cps[i],i+1<cps.size()?cps[i+1]:0))continue;
  if(d.box_w&&d.box_h){
   int x=pen+d.ofs_x,y=font->line_height-font->base_line-d.box_h-d.ofs_y;
   xmin=std::min(xmin,x);xmax=std::max(xmax,x+(int)d.box_w);
   ymin=std::min(ymin,y);ymax=std::max(ymax,y+(int)d.box_h);
  }
  pen+=d.adv_w;
 }
 if(xmax<=xmin||ymax<=ymin){label(p,text,0,(h-font->line_height)/2,w,font->line_height+2,font,WHITE,LV_TEXT_ALIGN_CENTER);return;}
 int x=(w-(xmax-xmin))/2-xmin,y=(h-(ymax-ymin))/2-ymin;
 int width=std::max(text_width(text,font)+5,xmax+2);
 label(p,text,x,y,width,font->line_height+2,font,WHITE,LV_TEXT_ALIGN_LEFT);
}
inline void render_weather(){
 auto &c=forecasts[forecast_mode];int n=c.rows.size();
 head("天气详情",!weather_overview&&n?std::to_string(n)+(forecast_mode==2?"h":""):"");
 const char *tabs[]={"实况","每日","昼夜","每小时"};
 for(int i=0;i<4;i++){
  int x=12+i*115;bool active=weather_overview?i==0:i==forecast_mode+1;
  auto*o=obj(content,x,59,110,47,active?ON:TILE);
  center_tab_text(o,tabs[i],110,47,body);
  auto select=[i](bool force){weather_overview=i==0;if(i>0)forecast_mode=i-1;page=0;scroll=0;hour_selected=-1;dirty=true;if(i>0)request_forecast(forecast_mode,force);};
  add_box(x,59,110,47,o,[select]{select(false);},[select]{select(true);});
 }
 if(weather_overview){render_weather_now();return;}
 metric(content,"up",environment.high,1,"°",17,115,110,0xffc294);
 metric(content,"down",environment.low,1,"°",137,115,110,0x9acfff);
 if(c.pending)label(content,"更新中",277,113,190,30,small,MUTED,LV_TEXT_ALIGN_RIGHT);
 else if(!connected||c.error)label(content,n?"历史数据":"无预报",277,113,190,30,small,DIM,LV_TEXT_ALIGN_RIGHT);
 else if(c.loaded&&esphome::millis()-c.loaded>=300000u)label(content,"历史数据",277,113,190,30,small,DIM,LV_TEXT_ALIGN_RIGHT);
 if(n==0){
  tile(12,144,456,164,!connected?"ha":c.pending?"clock":"sync",!connected?"HA 离线":c.pending?"正在获取天气":environment.weather_id.empty()?"等待天气同步":"暂无预报",c.pending?"":connected?"点击重试":"",TILE,connected&&!c.pending?Callback([]{request_forecast(forecast_mode,true);}):Callback{});
  return;
 }
 if(forecast_mode==2){render_hourly(c);return;}
 const int height=std::max(164,n*55-5);
 forecast_scroll_max=height-164;scroll=std::clamp(scroll,0,forecast_scroll_max);
 auto *viewport=obj(content,12,144,452,164,BG);
 forecast_list=obj(viewport,0,-scroll,452,height,BG);
 static const char *days[]={"周一","周二","周三","周四","周五","周六","周日"};
 for(int j=0;j<n;j++){
  const auto&r=c.rows[j];auto*o=obj(forecast_list,0,j*55,452,50,TILE);
  string sub=forecast_mode==1?(r.day==1?"白天":r.day==0?"夜间":r.time):(r.weekday>=0&&r.weekday<7?days[r.weekday]:"");
  label(o,r.date,12,0,78,24,small,MUTED);label(o,sub,12,23,78,24,small,WHITE);
  auto w=weather_style(r.condition);icon(o,w.first,95,8,34,w.second);
  label(o,weather_label(r.condition),135,11,94,32,small,WHITE);
  icon(o,"up",235,14,22,0xffc294);numeric(o,degree(r.temperature),259,12,85,text_width(degree(r.temperature),n32)<=82?n32:n24,0xffc294,LV_TEXT_ALIGN_LEFT);
  icon(o,"down",348,14,22,0x9acfff);numeric(o,degree(r.low),372,12,74,text_width(degree(r.low),n32)<=71?n32:n24,0x9acfff,LV_TEXT_ALIGN_LEFT);
 }
 if(forecast_scroll_max>0){
  obj(content,467,144,3,164,0x253243);int h=std::max(20,164*164/height);
  forecast_scrollbar=obj(content,467,144+(164-h)*scroll/forecast_scroll_max,3,h,BLUE);
 }
}
inline void open_netdiag(){go("net_diag");facet_network::start();}
inline void network_row(int y,const string&key,const string&title,const string&value,uint32_t color=MUTED){
 auto *o=obj(content,12,y,456,65,TILE);icon(o,key,15,15,34,color);
 label(o,title,61,4,380,27,small,MUTED);label(o,value,61,30,380,30,body,WHITE);
}
inline void render_network(){
 auto d=facet_network::get();page=std::clamp(page,0,1);
 head("网络诊断",page?"2/2":"1/2");
 if(!page){
  network_row(60,"wifi","Wi-Fi / IP",wifi?(string(d.ip[0]?d.ip:ip.c_str())+"  "+(d.rssi>-127?std::to_string(d.rssi)+" dBm":"")):"未连接");
  network_row(130,"ip","默认网关 / 子网掩码",string(d.gateway[0]?d.gateway:"--")+" / "+(d.mask[0]?d.mask:"--"));
  network_row(200,"server","DNS 服务",string(d.dns1[0]?d.dns1:"--")+(d.dns2[0]?string(" / ")+d.dns2:""));
 }else{
  string gateway=d.gw==1?"网关回应 "+std::to_string(d.rtt)+" ms":d.gw==-1?"无回应（可能禁 Ping）":d.gw==-2?"无法检测": "检测中";
  network_row(60,d.gw==1?"check":"ip",d.route==1?"默认路由已配置":"默认路由待确认",gateway,d.gw==1?0xa3e5be:MUTED);
  network_row(130,d.dns==1?"check":"server","DNS · example.com",d.dns==1?string(d.resolved):d.dns==-1?"解析失败":d.dns==-2?"无可用 DNS":"检测中",d.dns==1?0xa3e5be:MUTED);
  network_row(200,connected?"check":"ha","HA Native API",connected?"已建立连接":"未连接",connected?0xa3e5be:MUTED);
 }
 auto*o=obj(content,12,273,456,37,facet_network::busy?OFF:TILE);label(o,facet_network::busy?"检测中…":"重新检测",0,5,456,28,small,WHITE,LV_TEXT_ALIGN_CENTER);
 add_box(12,269,456,44,o,[]{facet_network::start();dirty=true;});
}
inline void render_catalog(){
 vector<Device*> ds;
 bool rooms=screen=="rooms",room=screen=="room",quick=screen=="quick",scene=screen=="scenes";
 Area *a=area();if(room&&a)for(auto&d:a->devices)if(d.kind!="scene")ds.push_back(&d);
 if(quick||scene)for(auto &r:areas)for(auto&d:r.devices)if((scene&&d.kind=="scene")||(quick&&d.kind!="scene"&&favorite(d)))ds.push_back(&d);
 int total=rooms?areas.size():ds.size(),pages=std::max(1,(total+3)/4);page=std::clamp(page,0,pages-1);
 head(rooms?"房间":room&&a?a->name:scene?"场景":"快捷开关",std::to_string(page+1)+"/"+std::to_string(pages));
 if(total==0){tile(12,60,456,248,quick?"switch":"rooms",quick?"尚无收藏":connected?"暂无设备":"等待 HA 连接",quick?"长按房间设备查看详情并收藏":"",TILE);return;}
 int shown=std::min(4,total-page*4);
 for(int j=0;j<shown;j++){int n=page*4+j,x=12+(j%2)*233,y=60+(j/2)*130,w=223,h=120;
  if(shown==1){w=456;h=248;}else if(shown==2){h=248;}else if(shown==3&&j==2){w=456;}
  if(rooms){auto &r=areas[n];string key=r.id;tile(x,y,w,h,area_icon(r),r.name,"",TILE,[key]{area_id=key;go("room");});}
  else show_device_tile(*ds[n],x,y,w,h,quick);
 }
}
inline void render_cover(Device&d,bool tilt){
 bool both=std::isfinite(d.position)&&std::isfinite(d.tilt);
 string id=d.id;
 if(screen=="device"&&both){
  head(d.name);for(int i=0;i<2;i++){int x=12+i*233;auto *o=obj(content,x,60,223,248,TILE);icon(o,i?"rotate":"curtain",86,24,51,BLUE);
   readout(o,111,92,223,fmt(i?d.tilt:d.position),"%",n79);label(o,i?"叶片旋转":"开合位置",12,164,199,38,body,WHITE,LV_TEXT_ALIGN_CENTER);
   add_box(x,60,223,248,o,[i]{go(i?"tilt":"cover");});}return;
 }
 head(tilt?"叶片旋转":d.name);auto *o=obj(content,12,60,223,248,TILE);icon(o,tilt?"rotate":"curtain",90,20,43,BLUE);
 float val=tilt?d.tilt:d.position;readout(o,111,68,223,fmt(val),"%",n79);label(o,tilt?"旋转位置":"开合位置",12,137,199,31,body,MUTED,LV_TEXT_ALIGN_CENTER);
 if(std::isfinite(val)&&(d.features==0||(d.features&(tilt?128:4))))slider(22,185,179,(int)val,[id,tilt](int n){act(id,tilt?"cover.set_cover_tilt_position":"cover.set_cover_position",tilt?"tilt_position":"position",std::to_string(n));},o,12,60);
 int bit[3]={tilt?16:1,tilt?64:8,tilt?32:2};
 const char* code[3]={tilt?"cover.open_cover_tilt":"cover.open_cover",tilt?"cover.stop_cover_tilt":"cover.stop_cover",tilt?"cover.close_cover_tilt":"cover.close_cover"};
 const char* names[3]={tilt?"打开叶片":"打开","停止",tilt?"关闭叶片":"关闭"};
 vector<int> supported;for(int j=0;j<3;j++)if(d.features==0||(d.features&bit[j]))supported.push_back(j);int cnt=supported.size();for(int i=0;i<cnt;i++){int j=supported[i],h=(248-(cnt-1)*10)/cnt;string service=code[j];tile(245,60+i*(h+10),223,h,j==0?"curtain_open":j==1?"stop":"curtain_close",names[j],"",TILE,[id,service]{act(id,service);});}
}
inline void render_climate(Device&d){
 head(d.name);string id=d.id;auto mode=climate_mode(d.state);
 if(std::isfinite(d.temperature)&&d.state!="off"&&(d.features&1||!d.features)){
  auto*o=obj(content,12,60,223,154,mode.color);readout(o,111,24,223,fmt(d.temperature,std::abs(d.temperature-roundf(d.temperature))>.05?1:0),"°C",n79);label(o,"设定温度",12,111,199,30,small,mode.accent,LV_TEXT_ALIGN_CENTER);
  for(int i=0;i<2;i++){int x=12+i*117;auto*b=obj(content,x,224,106,84,mode.color);icon(b,i?"plus":"minus",32,21,42);add_box(x,224,106,84,b,[id,i]{auto*d=find(id);if(d&&std::isfinite(d->temperature)){float v=std::clamp(d->temperature+(i?d->step:-d->step),std::min(d->minimum,d->maximum),std::max(d->minimum,d->maximum));act(id,"climate.set_temperature","temperature",fmt(v,1));}});}
 }else{auto*o=obj(content,12,60,223,248,mode.color);icon(o,mode.icon,85,48,54,mode.accent);label(o,mode_label(d.state),12,120,199,50,header_font,WHITE,LV_TEXT_ALIGN_CENTER);label(o,"当前模式",12,186,199,28,small,mode.accent,LV_TEXT_ALIGN_CENTER);}
 struct Operation{string icon,label,sub;uint32_t color,accent;Callback fn;};
 vector<Operation> ops;
 if(!d.modes.empty())ops.push_back({mode.icon,mode_label(d.state),"模式",mode.color,mode.accent,[]{go("hvac");}});
 if(!d.fans.empty())ops.push_back({"fan",mode_label(d.fanmode),"风速",TILE,WHITE,[]{go("hvac_fan");}});
 ops.push_back({"power",d.state=="off"?"开机":"关机",active(d)?"当前开启":"当前关闭",TILE,WHITE,[id]{auto*d=find(id);if(d)act(id,d->state=="off"?"climate.turn_on":"climate.turn_off");}});
 int cnt=ops.size(),h=(248-(cnt-1)*10)/cnt;for(int i=0;i<cnt;i++){auto&o=ops[i];tile(245,60+i*(h+10),223,h,o.icon,o.label,o.sub,o.color,o.fn,{},o.accent);}
}
inline void render_generic(Device&d){
 head(d.name);string id=d.id;string k=dev_icon(d);float val=d.kind=="light"?d.brightness:d.kind=="fan"?d.percentage:d.volume*100;
 auto *o=obj(content,12,60,300,248,TILE);icon(o,k,123,28,54,BLUE);readout(o,150,89,300,fmt(val),"%",n79);label(o,d.kind=="light"?"亮度":d.kind=="fan"?"风速":"音量",12,151,276,34,body,MUTED,LV_TEXT_ALIGN_CENTER);
 if(std::isfinite(val))slider(30,186,240,(int)val,[id](int n){auto*d=find(id);if(!d)return;if(d->kind=="light")act(id,"light.turn_on","brightness_pct",std::to_string(n));else if(d->kind=="fan")act(id,"fan.set_percentage","percentage",std::to_string(n));else act(id,"media_player.volume_set","volume_level",fmt(n/100.0f,2));},o,12,60);
 tile(322,60,146,248,"power",active(d)?"关闭":"开启",status(d),active(d)?ON:OFF,[id]{auto*d=find(id);if(!d)return;if(d->kind=="media_player")act(id,d->state=="playing"?"media_player.media_pause":"media_player.media_play");else act(id,active(*d)?"homeassistant.turn_off":"homeassistant.turn_on");});
}
inline void render_modes(Device &d,bool fan){
 auto list=fan?d.fans:d.modes;int n=list.size(),pages=std::max(1,(n+3)/4);page=std::clamp(page,0,pages-1);head(fan?"空调风速":"空调模式",std::to_string(page+1)+"/"+std::to_string(pages));
 for(int j=0;j<4&&page*4+j<n;j++){string v=list[page*4+j],id=d.id;auto m=climate_mode(v);bool selected=fan?d.fanmode==v:d.state==v;tile(12+(j%2)*233,60+(j/2)*130,223,120,fan?"fan":m.icon,mode_label(v),selected?"当前模式":"",fan?TILE:m.color,[id,v,fan]{act(id,fan?"climate.set_fan_mode":"climate.set_hvac_mode",fan?"fan_mode":"hvac_mode",v);go("device");},{},fan?WHITE:m.accent);}
}
struct RenderTiming {
 uint64_t start=esp_timer_get_time();
 ~RenderTiming(){uint64_t end=esp_timer_get_time();uint32_t us=static_cast<uint32_t>(end-start);++render_count;render_total_us+=us;render_max_us=std::max(render_max_us,us);
  if(pending_touch_us){uint64_t latency=end-pending_touch_us;if(latency<2000000u){++touch_tree_count;touch_tree_total_us+=latency;touch_tree_max_us=std::max(touch_tree_max_us,(uint32_t)latency);}pending_touch_us=0;}}
};
inline void render(){
 if(!initialized||pressed||!root||lv_screen_active()!=root){dirty=true;return;}
 RenderTiming timing;dirty=false;forecast_list=nullptr;forecast_scrollbar=nullptr;forecast_scroll_max=0;alert_stack=nullptr;alert_scrollbar=nullptr;notice_list_stack=nullptr;notice_list_scrollbar=nullptr;notice_list_max=0;home_clock=nullptr;lv_obj_clean(content);hit.clear();
 if(screen=="home"){render_home();return;}
 if(screen=="weather"){render_weather();return;}
 if(screen=="net_diag"){render_network();return;}
 if(screen=="hub"){head("家庭","",false);
  // Single notification bell in the family header, outside title and all tiles.
  {const auto&r=facet_notice::HUB_NOTICE;auto*button=obj(content,r.x,r.y,r.w,r.h,BG,true);icon(button,"bell",13,7,34,notice_received?BLUE:MUTED);if(notice_received)obj(button,49,6,7,7,BLUE);add_box(r.x,r.y,r.w,r.h,button,[]{open_notices();});}
  tile(12,60,223,78,"rooms","房间","",TILE,[]{go("rooms");});tile(245,60,223,78,"switch","快捷开关","",TILE,[]{go("quick");});tile(12,145,223,78,"scene","场景","",TILE,[]{go("scenes");});tile(245,145,223,78,"home","3D 家庭","",TILE,[]{go("home3d");});const auto&s=facet_notice::HUB_SETTINGS;
 tile(s.x,s.y,s.w,s.h,"settings","设置","",TILE,[]{go("settings");});}
 else if(screen=="home3d"){
  head("3D 家庭");
  // Explicit white quiet zone: at least 32px around a 176px QR matrix.
  auto *border=obj(content,12,60,240,240,0xffffff);
  auto *qr=lv_qrcode_create(border);lv_obj_set_pos(qr,32,32);lv_qrcode_set_size(qr,176);lv_qrcode_set_dark_color(qr,lv_color_hex(0));lv_qrcode_set_light_color(qr,lv_color_hex(0xffffff));
  lv_obj_remove_flag(qr,static_cast<lv_obj_flag_t>(LV_OBJ_FLAG_SCROLLABLE|LV_OBJ_FLAG_CLICKABLE));
  if(lv_qrcode_update(qr,home3d_url.c_str(),home3d_url.size())!=LV_RESULT_OK){ESP_LOGW("facet_ui","3D home QR generation failed");label(border,"二维码不可用",8,100,224,36,body,0x000000,LV_TEXT_ALIGN_CENTER);}
  icon(content,"qr",337,78,52,BLUE);label(content,"扫码打开",270,141,198,34,body,WHITE,LV_TEXT_ALIGN_CENTER);
  string link=home3d_url;size_t port=link.find(':',link.find("://")+3);if(port!=string::npos)link.insert(port,"\n");
  label(content,link,262,184,206,82,small,MUTED,LV_TEXT_ALIGN_CENTER);
 }
 else if(screen=="rooms"||screen=="room"||screen=="quick"||screen=="scenes")render_catalog();
 else if(screen=="device"||screen=="cover"||screen=="tilt"||screen=="hvac"||screen=="hvac_fan"||screen=="info"){
  auto*d=find(chosen);if(!d){go("rooms");return;}
  if(screen=="info"){
   head("设备详情");auto *o=obj(content,12,60,456,126,TILE);label(o,d->name,20,12,416,100,body);
   string id=d->id;tile(12,198,223,110,"check",favorite(*d)?"取消收藏":"添加收藏","",TILE,[id]{swap_favorite(id);dirty=true;});
   tile(245,198,223,110,dev_icon(*d),status(*d),"",TILE);
  }else if(screen=="hvac"||screen=="hvac_fan")render_modes(*d,screen=="hvac_fan");
  else if(d->kind=="cover")render_cover(*d,screen=="tilt"||(!std::isfinite(d->position)&&std::isfinite(d->tilt)));
  else if(d->kind=="climate")render_climate(*d);else render_generic(*d);
 }
 else if(screen=="confirm"){
  head("确认操作");tile(12,60,456,108,"alert",confirm_title,"",TILE);
  tile(12,180,223,128,"x","取消","",GRAY,[]{go(command_view);confirmation={};});
  tile(245,180,223,128,"check","确认","",GREEN,[]{auto cb=confirmation;confirmation={};go(command_view);if(cb)cb();});
 }
 else if(screen=="settings"){
  head("设置",page?"2/2":"1/2");if(!page){tile(12,60,223,120,"wifi","网络","",TILE,[]{go("network");});tile(245,60,223,120,"sun","外观","",TILE,[]{go("appearance");});tile(12,190,223,120,"ha","Home Assistant","",TILE,[]{go("ha");});tile(245,190,223,120,"mesh","组网","",TILE,[]{go("mesh");});}
  else{tile(12,60,223,248,"sound","声音","",TILE,[]{go("sound");});tile(245,60,223,248,"info","系统","",TILE,[]{go("system");});}
 }
 else if(screen=="appearance"){head("外观");percent_card("背光亮度",settings.bright,[](int n){settings.bright=std::clamp(n,5,100);persist();if(backlight_fn)backlight_fn(true,settings.bright);dirty=true;});tile(12,196,456,112,"clock","自动息屏",settings.sleep_code==3?"常亮":settings.sleep_code==2?"5 分钟":settings.sleep_code==1?"60 秒":"30 秒",TILE,[]{go("sleep");});}
 else if(screen=="sleep"){head("自动息屏");for(int i=0;i<4;i++){tile(12+(i%2)*233,60+(i/2)*130,223,120,i==3?"sun":"clock",i==0?"30 秒":i==1?"60 秒":i==2?"5 分钟":"常亮",settings.sleep_code==i?"已选择":"",settings.sleep_code==i?ON:TILE,[i]{settings.sleep_code=i;persist();go("appearance");});}}
 else if(screen=="sound"){head("声音");tile(12,60,223,248,"sound","触控反馈",settings.sound?"开启":"关闭",TILE,[]{go("touch_sound");});tile(245,60,223,248,"bell","通知提示音",std::to_string(settings.notice_volume)+"%",TILE,[]{go("notice_sound");});}
 else if(screen=="touch_sound"||screen=="notice_sound"){bool touch=screen=="touch_sound";head(touch?"触控反馈":"通知提示音");percent_card(touch?"触控音量":"通知音量",touch?settings.volume:settings.notice_volume,[touch](int n){if(touch)settings.volume=n;else{settings.notice_volume=n;if(notice_volume_fn)notice_volume_fn(n);}persist();dirty=true;});
  if(touch)tile(12,196,223,112,"power","触控音",settings.sound?"已开启":"已关闭",settings.sound?ON:OFF,[]{settings.sound=!settings.sound;persist();dirty=true;});
  else tile(12,196,223,112,"bell","通知音量","独立音量",TILE);
  tile(245,196,223,112,"play","试听","",TILE,[touch]{if(touch)tone(0,true);else if(notice_test_fn)notice_test_fn();});}
 else if(screen=="mesh"){
  auto b=read_ble_status();head("组网");
  tile(12,60,223,120,"bluetooth","蓝牙代理",ble_link_label(b),b.subscribed?ON:TILE,[]{go("ble");});
  tile(245,60,223,120,"home","米家 Mesh",connected?"HA 管理":"HA 离线",TILE,[]{go("mijia");});
  tile(12,190,456,120,"info","组网诊断","查看各链路状态",TILE,[]{go("mesh_diag");});
 }
 else if(screen=="ble"){
  auto b=read_ble_status();head("蓝牙代理");
  tile(12,60,223,120,"bluetooth","扫描状态",ble_scan_label(b.scan),b.scan==2?ON:TILE);
  tile(245,60,223,120,"ha","代理订阅",ble_link_label(b),b.subscribed?ON:TILE);
  tile(12,190,456,120,"info","连接信息","蓝牙地址 / GATT",TILE,[]{go("ble_info");});
 }
 else if(screen=="ble_info"){
  auto b=read_ble_status();head("蓝牙连接信息");
  network_row(60,"bluetooth","蓝牙适配器地址",ble_address());
  network_row(130,"discover","扫描方式 / 当前状态",(b.active_scan?string("主动扫描"):string("被动扫描"))+" / "+ble_scan_label(b.scan));
  network_row(200,"ha","代理订阅 / 连接容量",ble_link_label(b)+" / "+(b.active_gatt?std::to_string(BLUETOOTH_PROXY_MAX_CONNECTIONS)+" GATT":"--"),b.subscribed?0xa3e5be:MUTED);
  label(content,"连接容量为配置上限，并非已连接数",20,277,440,28,small,DIM);
 }
 else if(screen=="mijia"){
  head("米家 Mesh");
  tile(12,60,456,120,"home","由 HA 管理",mesh_link_label(),TILE);
  tile(12,190,223,120,"bluetooth","Mesh 设备",!connected||environment.mesh_devices<0?"--":std::to_string(environment.mesh_devices),TILE);
  tile(245,190,223,120,"wifi","GATT 会话",!connected||environment.mesh_sessions<0?"--":std::to_string(environment.mesh_sessions),TILE);
 }
 else if(screen=="mesh_diag"){
  auto b=read_ble_status();head("组网诊断");
  tile(12,60,223,120,"bluetooth","蓝牙扫描",ble_scan_label(b.scan),b.scan==2?ON:TILE);
  tile(245,60,223,120,"ha","代理订阅",ble_link_label(b),b.subscribed?ON:TILE);
  tile(12,190,223,120,"home","米家 Mesh",mesh_link_label(),TILE);
  tile(245,190,223,120,"wifi","局域网",wifi?"已连接":"未连接",wifi?ON:TILE);
 }
 else if(screen=="network"){
  head("网络");
  tile(12,60,223,120,"wifi","Wi-Fi",wifi?"已连接":"未连接",TILE,[]{go("wifi");});
  tile(245,60,223,120,"qr","快速配网","",TILE,[]{provision_parent="network";go("provision");});
  tile(12,190,223,120,"ip","设备地址","",TILE,[]{address_parent="network";go("address");});
  tile(245,190,223,120,"info","网络诊断","",TILE,[]{open_netdiag();});
 }
 else if(screen=="wifi"){
  head("Wi-Fi");wifi_ap_record_t ap{};bool known=wifi&&esp_wifi_sta_get_ap_info(&ap)==ESP_OK;
  string ssid=known?reinterpret_cast<const char*>(ap.ssid):"";
  tile(12,60,456,148,"wifi",known?ssid:(wifi?"已连接":"未连接"),known?std::to_string(ap.rssi)+" dBm":ip,TILE);
  tile(12,220,223,88,"ip","设备地址","",TILE,[]{address_parent="wifi";go("address");});
  tile(245,220,223,88,"qr","快速配网","",TILE,[]{provision_parent="wifi";go("provision");});
 }
 else if(screen=="provision"){
  head("快速配网");
  tile(12,60,223,248,"qr","扫码配网","DPP",TILE,[]{dpp_from_setup=false;if(dpp_fn)dpp_fn();});
  tile(245,60,223,248,"wifi","热点配网","",TILE,[]{if(setup_fn)setup_fn();});
 }
 else if(screen=="address"){
  head("设备地址");
  tile(12,60,456,120,"ip","IPv4 地址",ip.empty()?"等待网络":ip,TILE);
  tile(12,190,456,120,"discover","mDNS",esphome::App.get_name()+".local",TILE);
 }
 else if(screen=="ha"){head("Home Assistant");tile(12,60,223,120,"ha","连接状态",connected?"已连接":"未连接",TILE,[]{go("ha_status");});tile(245,60,223,120,"discover","自动发现","",TILE,[]{discover_parent="ha";if(discover_fn)discover_fn();go("discover");});tile(12,190,223,120,"sync","数据来源","",TILE,[]{go("data");});tile(245,190,223,120,"rooms","设备同步",std::to_string(areas.size())+" 个区域",TILE,[]{go("sync");});}
 else if(screen=="discover"){
  auto found=discovered_list?discovered_list():vector<std::pair<string,string>>{};int n=found.size(),pages=std::max(1,(n+1)/2);page=std::clamp(page,0,pages-1);head("自动发现 HA",std::to_string(page+1)+"/"+std::to_string(pages));
  if(n){for(int j=0;j<2&&page*2+j<n;j++){auto v=found[page*2+j];tile(12,60+j*82,456,76,"ha",v.first,v.second,TILE,[v]{chosen_ha=v.second;go("pair");});}}
  else tile(12,60,456,154,"ha","尚未发现","可查看默认地址",TILE);
  tile(12,224,223,84,"ip","默认地址","",TILE,[]{chosen_ha="homeassistant.local:8123";go("pair");});
  tile(245,224,223,84,"sync","再次搜索","",TILE,[]{if(discover_fn)discover_fn();dirty=true;});
 }
 else if(screen=="pair"){head("HA 配对");tile(12,60,456,112,"ha","Home Assistant",chosen_ha.empty()?disco_host:chosen_ha,TILE);tile(12,184,456,124,"ip","请在 HA 添加 ESPHome",ip.empty()?"加密 API":ip,TILE);}
 else if(screen=="ha_status"){head("连接状态");tile(12,60,456,114,"ha",connected?"已连接":"等待 HA",disco_host,TILE);tile(12,186,223,122,"sync","重新搜索","",TILE,[]{discover_parent="ha_status";if(discover_fn)discover_fn();go("discover");});tile(245,186,223,122,"ip","连接信息","",TILE,[]{go("ha_info");});}
 else if(screen=="ha_info"){head("HA 连接信息");tile(12,60,456,120,"ha","发现地址",disco_host,TILE);tile(12,190,456,120,"shield","Native API",connected?"加密连接":"未连接",TILE);}
 else if(screen=="data"){head("数据来源");tile(12,60,223,120,"cloud","天气地点","HA",TILE);tile(245,60,223,120,"thermo","室内环境","HA",TILE);tile(12,190,223,120,"alert","天气预警",warning_available?"已绑定":"未绑定",TILE);tile(245,190,223,120,"rooms","设备场景","自动同步",TILE);}
 else if(screen=="sync"){head("设备同步");tile(12,60,456,132,"rooms",std::to_string(areas.size())+" 个区域",connected?"HA 已连接":"离线",TILE);tile(12,204,456,104,"sync","立即同步","",TILE,[ ]{if(sync_fn)sync_fn();});}
 else if(screen=="system"){head("系统");tile(12,60,223,120,"info","设备信息","",TILE,[]{go("system_info");});tile(245,60,223,120,"download","固件信息","",TILE,[]{go("firmware");});tile(12,190,223,120,"restart","重启","",TILE,[]{confirm("重启设备？",[]{if(restart_fn)restart_fn();});});tile(245,190,223,120,"sync","运行状态","",TILE,[]{go("system_status");});}
 else if(screen=="system_status"){
  head("运行状态");
  tile(12,60,223,120,"clock","运行时间",runtime_duration(),TILE);
  tile(245,60,223,120,"server","可用内存",std::to_string(heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)/1024)+" KB",TILE);
  tile(12,190,223,120,"wifi","Wi-Fi",wifi?"已连接":"未连接",wifi?ON:TILE);
  tile(245,190,223,120,"ha","Native API",connected?"已连接":"未连接",connected?ON:TILE);
 }
 else if(screen=="system_info"){head("设备信息");tile(12,60,456,120,"info","JC3248W535","480 × 320",TILE);tile(12,190,456,120,"server","ESP32-S3","BLE / Wi-Fi",TILE);}
 else if(screen=="firmware"){head("固件信息");tile(12,60,456,248,"download","FACET 0.2.0-beta.6","ESPHome OTA",TILE);}
 else if(screen=="alert"){
  head("天气预警");
  const uint32_t c=warning_color(), bg=c==0xff938b?RED:c==0xffab66?0x673314:c==0xffd36b?0x57400f:0x123b68;
  auto *o=obj(content,12,60,456,248,bg);
  constexpr int width=416, height=224;alert_scroll_height=height;
  auto *region=obj(o,16,12,424,height,bg);
  // HA warning text is dynamic Chinese, not the 422-glyph static UI font.
  // Use the full CJK body font for title, description, guidance and source.
  const lv_font_t *alert_font=body;
  vector<std::pair<string,uint32_t>> sections;
  if(!environment.wtitle.empty())sections.emplace_back(environment.wtitle,c);
  if(!environment.wtext.empty())sections.emplace_back(environment.wtext,WHITE);
  if(!environment.wguide.empty())sections.emplace_back(environment.wguide,WHITE);
  string source=environment.wsender;
  if(!environment.wissued.empty()){if(!source.empty())source+="\n";source+=environment.wissued;}
  if(!source.empty())sections.emplace_back(source,MUTED);
  if(sections.empty())sections.emplace_back("暂无预警",WHITE);
  vector<int> heights;
  int total=0;
  for(const auto &section:sections){
   lv_point_t sz{};lv_text_get_size(&sz,section.first.c_str(),alert_font,0,2,width,LV_TEXT_FLAG_NONE);
   int h=std::max((int)alert_font->line_height,(int)sz.y)+2;
   heights.push_back(h);total+=h+10;
  }
  total-=10;
  alert_scroll_max=std::max(0,total-height);
  scroll=std::clamp(scroll,0,alert_scroll_max);
  auto *stack=obj(region,0,-scroll,width,total,bg,true);alert_stack=stack;
  int y=0;
  for(size_t i=0;i<sections.size();++i){
   auto *l=label(stack,sections[i].first,0,y,width,heights[i],alert_font,sections[i].second);
   lv_label_set_long_mode(l,LV_LABEL_LONG_MODE_WRAP);
   lv_obj_set_style_text_line_space(l,2,0);
   lv_label_set_text(l,sections[i].first.c_str());
   y+=heights[i]+10;
  }
  if(alert_scroll_max>0){const int thumb=std::max(18,height*height/total);
   alert_scrollbar=obj(o,443,12+(height-thumb)*scroll/alert_scroll_max,3,thumb,c);}
 }
 else if(screen=="notice_list"){
  head("通知",std::to_string(notices.size())+" 条");
  if(notices.empty()){tile(12,60,456,248,"bell","暂无通知","",TILE);return;}
  const auto&v=facet_notice::LIST_VIEW;int total=(int)notices.size()*facet_notice::ROW_STRIDE-(facet_notice::ROW_STRIDE-facet_notice::ROW_HEIGHT);
  notice_list_max=std::max(0,total-v.h);scroll=std::clamp(scroll,0,notice_list_max);
  auto*region=obj(content,v.x,v.y,v.w,v.h,BG,true);notice_list_stack=obj(region,0,-scroll,v.w,std::max(v.h,total),BG,true);
  bool ready=speech_ready();bool waiting=notice_waiting();
  for(int i=0;i<(int)notices.size();++i){auto item=notices[notices.size()-1-i];int y=i*facet_notice::ROW_STRIDE;
   string feedback=notice_status(item.id);bool show_play=ready||!feedback.empty();int left=show_play?facet_notice::DETAIL_WIDTH:facet_notice::ROW_WIDTH;
   auto*detail=obj(notice_list_stack,0,y,left,facet_notice::ROW_HEIGHT,TILE);auto text=facet_notice::summary(item.message);
   label(detail,text.first,12,text.second.empty()?19:3,left-24,34,body);
   if(!text.second.empty())label(detail,text.second,12,38,left-24,34,city_font(text.second),MUTED);
   auto hit_rect=facet_notice::list_hit(i,scroll,false,show_play);if(hit_rect.h>=44)add_box(hit_rect.x,hit_rect.y,hit_rect.w,hit_rect.h,detail,[item]{open_notice_detail(item);});
   if(show_play){bool enabled=ready&&!waiting;uint32_t color=enabled?TILE:GRAY,accent=enabled?WHITE:MUTED;string pic="play";
    if(!feedback.empty()){pic=notice_read.state==facet_notice::ReadRequest::WAIT?"sync":notice_read.state==facet_notice::ReadRequest::ACCEPT?"check":notice_read.state==facet_notice::ReadRequest::FAILED?"x":"info";if(notice_read.state==facet_notice::ReadRequest::FAILED)accent=0xff938b;else if(notice_read.state==facet_notice::ReadRequest::ACCEPT)accent=BLUE;}
    auto*play=obj(notice_list_stack,facet_notice::PLAY_X,y,facet_notice::PLAY_WIDTH,facet_notice::ROW_HEIGHT,color);icon(play,pic,31,feedback.empty()?21:7,34,accent);
    if(!feedback.empty())label(play,feedback,3,45,90,28,small,accent,LV_TEXT_ALIGN_CENTER);
    auto p=facet_notice::list_hit(i,scroll,true,show_play);if(enabled&&p.h>=44)add_box(p.x,p.y,p.w,p.h,play,[item]{request_notice_read(item);});
   }
  }
  if(notice_list_max>0){int thumb=std::max(20,v.h*v.h/total);notice_list_scrollbar=obj(region,453,(v.h-thumb)*scroll/notice_list_max,3,thumb,BLUE);}
 }
 else if(screen=="notice"){
  head("通知详情");auto item=notice_selected;string message=item.message;if(message.empty())message="暂无通知";
  bool ready=item.id&&speech_ready(),waiting=notice_waiting();string feedback=notice_status(item.id);bool show_play=ready||!feedback.empty();
  int card_h=show_play?178:248;auto*card=obj(content,12,60,456,card_h,TILE);
  const int height=card_h-24,width=416;alert_scroll_height=height;
  auto*region=obj(card,16,12,424,height,TILE);lv_point_t sz{};lv_text_get_size(&sz,message.c_str(),body,0,2,width,LV_TEXT_FLAG_NONE);
  int total=std::max(height,(int)sz.y+5);alert_scroll_max=std::max(0,total-height);scroll=std::clamp(scroll,0,alert_scroll_max);
  alert_stack=obj(region,0,-scroll,width,total,TILE,true);auto*l=label(alert_stack,message,0,0,width,total,body);lv_label_set_long_mode(l,LV_LABEL_LONG_MODE_WRAP);lv_obj_set_style_text_line_space(l,2,0);
  if(alert_scroll_max){int thumb=std::max(18,height*height/total);alert_scrollbar=obj(card,443,12+(height-thumb)*scroll/alert_scroll_max,3,thumb,BLUE);}
  if(show_play){const auto&r=facet_notice::NOTICE_READ;string speech_status=feedback.empty()?(waiting?"请求中":"点击播报"):feedback;
   bool enabled=ready&&!waiting;uint32_t color=enabled?TILE:GRAY,accent=enabled?WHITE:MUTED;
   auto*read=obj(content,r.x,r.y,r.w,r.h,color);icon(read,"sound",15,13,34,accent);label(read,"播报",63,12,150,38,body,accent);label(read,speech_status,215,16,220,30,small,MUTED,LV_TEXT_ALIGN_RIGHT);
   if(enabled)add_box(r.x,r.y,r.w,r.h,read,[item]{request_notice_read(item);});
  }
 }

}
inline void back(){
 if(screen=="room")go("rooms");else if(screen=="device"||screen=="info")go(return_view);
 else if(screen=="cover"||screen=="tilt"||screen=="hvac"||screen=="hvac_fan")go("device");
 else if(screen=="confirm"){confirmation={};go(command_view);}
 else if(screen=="notice"){if(notice_selected.id){go("notice_list");scroll=notice_list_saved_scroll;}else go("home");}
 else if(screen=="notice_list")go(notice_parent);
 else if(screen=="home"||screen=="hub"||screen=="alert"||screen=="weather")go("home");
 else if(screen=="rooms"||screen=="quick"||screen=="scenes"||screen=="settings"||screen=="home3d")go("hub");
 else if(screen=="sleep")go("appearance");
 else if(screen=="touch_sound"||screen=="notice_sound")go("sound");
 else if(screen=="provision")go(provision_parent);
 else if(screen=="address")go(address_parent);
 else if(screen=="wifi"||screen=="net_diag")go("network");
 else if(screen=="discover")go(discover_parent);
 else if(screen=="ha_status"||screen=="data"||screen=="sync")go("ha");
 else if(screen=="pair")go("discover");else if(screen=="ha_info")go("ha_status");
 else if(screen=="ble"||screen=="mijia"||screen=="mesh_diag")go("mesh");
 else if(screen=="ble_info")go("ble");
 else if(screen=="firmware"||screen=="system_info"||screen=="system_status")go("system");
 else if(screen=="sound"||screen=="system")go("settings",1);
 else go("settings");
}
inline void scroll_alert(int value){
 scroll=std::clamp(value,0,alert_scroll_max);
 if(alert_stack)lv_obj_set_y(alert_stack,-scroll);
 if(alert_scrollbar&&alert_scroll_max>0){const int h=lv_obj_get_height(alert_scrollbar),height=alert_scroll_height;lv_obj_set_y(alert_scrollbar,12+(height-h)*scroll/alert_scroll_max);}
}
inline void scroll_notice_list(int value){
 scroll=std::clamp(value,0,notice_list_max);
 if(notice_list_stack)lv_obj_set_y(notice_list_stack,-scroll);
 if(notice_list_scrollbar&&notice_list_max>0){int h=lv_obj_get_height(notice_list_scrollbar),height=facet_notice::LIST_VIEW.h;lv_obj_set_y(notice_list_scrollbar,(height-h)*scroll/notice_list_max);}
}
inline bool pageable(){return screen=="net_diag"||screen=="rooms"||screen=="room"||screen=="quick"||screen=="scenes"||screen=="settings"||screen=="hvac"||screen=="hvac_fan"||screen=="discover";}
inline void swipe(int dx,int dy){
 if(screen=="notice_list"&&std::abs(dy)>25&&std::abs(dy)>std::abs(dx)){scroll_notice_list(scroll-dy);dirty=true;return;}
 if((screen=="alert"||screen=="notice")&&std::abs(dy)>44&&std::abs(dy)>std::abs(dx)){scroll=std::clamp(scroll-dy,0,alert_scroll_max);dirty=true;return;}
 if(screen=="home"||screen=="hub"){
  if(std::abs(dy)>=35&&std::abs(dy)>std::abs(dx)*1.15f){if(screen=="home"&&dy<0)go("hub");else if(screen=="hub"&&dy>0)go("home");}return;
 }
 if(screen=="weather"){if(!weather_overview&&forecast_mode!=2&&std::abs(dy)>std::abs(dx)&&std::abs(dy)>=25){scroll_forecast(scroll-dy);dirty=true;}return;}
 if(std::abs(dx)<44||std::abs(dx)<std::abs(dy)*1.3f)return;

 if(pageable()){page=std::max(0,page+(dx<0?1:-1));if(screen=="settings"||screen=="net_diag")page=std::min(1,page);dirty=true;}
}
inline void event(lv_event_t*e){
 auto code=lv_event_get_code(e);auto*indev=lv_indev_active();if(!indev)return;lv_point_t p;lv_indev_get_point(indev,&p);uint32_t now=esphome::millis();
 if(code==LV_EVENT_PRESSED){pressed=true;moved=false;px0=p.x;py0=p.y;down_at=now;last_touch=now;hit_index=-1;drag_val=-1;forecast_drag=false;alert_drag=false;notice_list_drag=false;forecast_drag_origin=scroll;alert_drag_origin=scroll;notice_list_drag_origin=scroll;wake_only=!screen_awake;
  if(wake_only){screen_awake=true;if(backlight_fn)backlight_fn(true,settings.bright);return;}
  for(int j=(int)hit.size()-1;j>=0;j--)if(hit[j].contains(p.x,p.y)){hit_index=j;break;}
  if(hit_index>=0&&hit[hit_index].view&&!hit[hit_index].drag){lv_obj_set_style_border_width(hit[hit_index].view,2,0);lv_obj_set_style_border_color(hit[hit_index].view,lv_color_hex(BLUE),0);}
 }else if(code==LV_EVENT_PRESSING&&pressed){
  if(std::abs(p.x-px0)>10||std::abs(p.y-py0)>10){moved=true;if(hit_index>=0&&hit[hit_index].view&&!hit[hit_index].drag)lv_obj_set_style_border_width(hit[hit_index].view,0,0);}
  if(!wake_only&&screen=="weather"&&forecast_mode!=2&&forecast_list&&py0>=144&&std::abs(p.y-py0)>10&&std::abs(p.y-py0)>std::abs(p.x-px0)){forecast_drag=true;scroll_forecast(forecast_drag_origin-(p.y-py0));}
  if(!wake_only&&screen=="notice_list"&&notice_list_stack&&py0>=facet_notice::LIST_VIEW.y&&std::abs(p.y-py0)>10&&std::abs(p.y-py0)>std::abs(p.x-px0)){notice_list_drag=true;scroll_notice_list(notice_list_drag_origin-(p.y-py0));}
  if(!wake_only&&(screen=="alert"||screen=="notice")&&alert_stack&&py0>=60&&(screen!="notice"||py0<60+alert_scroll_height+24)&&std::abs(p.y-py0)>10&&std::abs(p.y-py0)>std::abs(p.x-px0)){alert_drag=true;scroll_alert(alert_drag_origin-(p.y-py0));}
  if(hit_index>=0&&hit[hit_index].drag&&!wake_only){auto &b=hit[hit_index];drag_val=std::clamp((int)((p.x-b.x-8)*100/std::max(1,b.w-16)),0,100);if(b.view){lv_area_t a;lv_obj_get_coords(lv_obj_get_parent(b.view),&a);int origin=b.x+8-a.x1;lv_obj_set_x(b.view,origin+std::clamp((b.w-16)*drag_val/100,8,b.w-24)-8);}}
 }else if((code==LV_EVENT_RELEASED||code==LV_EVENT_PRESS_LOST)&&pressed){
  pressed=false;last_touch=now;int j=hit_index;hit_index=-1;
  if(j>=0&&hit[j].view&&!hit[j].drag)lv_obj_set_style_border_width(hit[j].view,0,0);
  if(wake_only||code==LV_EVENT_PRESS_LOST){dirty=true;return;}
  if(j>=0&&hit[j].drag&&(moved||now-down_at>=80)){auto fn=hit[j].drag;auto &b=hit[j];int v=std::clamp((int)((p.x-b.x-8)*100/std::max(1,b.w-16)),0,100);if(b.contains(p.x,p.y)){tone();fn(v);dirty=true;}return;}
  if(notice_list_drag){notice_list_drag=false;dirty=true;return;}
  if(forecast_drag||alert_drag){forecast_drag=false;alert_drag=false;return;}
  if(moved){swipe(p.x-px0,p.y-py0);if(dirty)pending_touch_us=esp_timer_get_time();return;}
  if(j>=0&&hit[j].contains(p.x,p.y)&&now-down_at>=45&&now-last_action>=220){
   auto fn=(now-down_at>=650&&hit[j].hold)?hit[j].hold:hit[j].click;
   if(fn){last_action=now;if(!(screen=="notice"&&p.y>=248)&&!(screen=="notice_list"&&speech_ready()&&p.x>=facet_notice::LIST_VIEW.x+facet_notice::PLAY_X))tone();fn();if(dirty)pending_touch_us=esp_timer_get_time();}
  }
 }
}
inline void init(lv_obj_t*screen_obj,const lv_font_t*b,const lv_font_t*s,const lv_font_t*h,const lv_font_t*z,const lv_font_t*a,const lv_font_t*d,const lv_font_t*e,const lv_font_t*f,const lv_font_t*g){
 notice_read.boot_nonce=(uint64_t(esp_random())<<32)|esp_random();
 root=screen_obj;body=b;small=s;header_font=h;n18=z;n24=a;n32=d;n55=e;n79=f;n103=g;
 lv_obj_set_style_bg_color(root,lv_color_hex(BG),0);lv_obj_set_style_pad_all(root,0,0);lv_obj_remove_flag(root,LV_OBJ_FLAG_SCROLLABLE);
 content=obj(root,0,0,480,320,BG);overlay=obj(root,0,0,480,320,BG,true);lv_obj_add_flag(overlay,LV_OBJ_FLAG_CLICKABLE);lv_obj_add_event_cb(overlay,event,LV_EVENT_ALL,nullptr);
 pref=esphome::global_preferences->make_preference<LocalSettings>(0x52545317);pref.load(&settings);if(settings.version!=0xF017A001)settings=LocalSettings{};
 favpref=esphome::global_preferences->make_preference<Favorites>(0x52545318);favpref.load(&starred);starred.count=std::min<uint8_t>(48,starred.count);last_touch=esphome::millis();initialized=true;render();
}
inline bool number_equal(float a,float b){return a==b||(std::isnan(a)&&std::isnan(b));}
inline bool device_equal(const Device&a,const Device&b){
 return std::tie(a.id,a.name,a.state,a.kind,a.fanmode,a.modes,a.fans,a.features,a.favorite)==std::tie(b.id,b.name,b.state,b.kind,b.fanmode,b.modes,b.fans,b.features,b.favorite)&&
 number_equal(a.position,b.position)&&number_equal(a.tilt,b.tilt)&&number_equal(a.temperature,b.temperature)&&number_equal(a.minimum,b.minimum)&&number_equal(a.maximum,b.maximum)&&number_equal(a.step,b.step)&&number_equal(a.brightness,b.brightness)&&number_equal(a.percentage,b.percentage)&&number_equal(a.volume,b.volume);
}
inline bool catalog_equal(const vector<Area>&a,const vector<Area>&b){
 if(a.size()!=b.size())return false;
 for(size_t i=0;i<a.size();++i){if(a[i].id!=b[i].id||a[i].name!=b[i].name||a[i].devices.size()!=b[i].devices.size())return false;
  for(size_t j=0;j<a[i].devices.size();++j)if(!device_equal(a[i].devices[j],b[i].devices[j]))return false;}
 return true;
}
inline bool catalog_view(){return screen=="rooms"||screen=="room"||screen=="quick"||screen=="scenes"||screen=="device"||screen=="cover"||screen=="tilt"||screen=="hvac"||screen=="hvac_fan"||screen=="info";}
inline void begin_catalog(const string&t,int protocol,int chunks){
 if(catalog_transfer.begin(t,protocol,chunks,esphome::millis())){pending_catalog.clear();pending_devices=0;}
}
inline void begin(const string&t){begin_catalog(t,1,0);}
inline void begin_v2(const string&t,int chunks){begin_catalog(t,2,chunks);}
inline void chunk_catalog(const string&t,int protocol,int index,string payload){
 if(!catalog_transfer.can_chunk(t,protocol,index))return;
 if(payload.size()>8192){catalog_transfer.parsed(false);return;}
 if(!payload.empty()&&payload.back()=='!')payload.pop_back();
 bool valid=esphome::json::parse_json(payload,[&](JsonObject r){
  string key=r["id"]|"",name=r["name"]|"";if(key.empty()||key.size()>128||name.empty()||name.size()>256||!r["devices"].is<JsonArray>())return false;
  auto it=std::find_if(pending_catalog.begin(),pending_catalog.end(),[&](const Area&a){return a.id==key;});if(it==pending_catalog.end()){if(pending_catalog.size()>=128)return false;pending_catalog.push_back({key,name,{}});it=std::prev(pending_catalog.end());}else if(it->name!=name)return false;
  JsonArray device_rows=r["devices"].as<JsonArray>();for(JsonVariant row:device_rows){
   if(it->devices.size()>=180||pending_devices>=1024||!row.is<JsonObject>())return false;
   auto q=row.as<JsonObject>();Device d;d.id=q["id"]|"";d.name=q["name"]|"";d.state=q["state"]|"";d.kind=q["kind"]|"";
   if(d.id.empty()||d.id.size()>256||d.kind.empty()||d.name.empty()||d.name.size()>512||d.state.size()>128)return false;
   for(const auto &a:pending_catalog)for(const auto &other:a.devices)if(other.id==d.id)return false;
   d.features=q["features"]|0;d.favorite=q["favorite"]|false;
   auto f=[&](const char*k){return q[k].is<float>()?q[k].as<float>():NAN;};
   d.position=f("position");d.tilt=f("tilt");d.temperature=f("temperature");d.brightness=f("brightness");d.percentage=f("percentage");d.volume=f("volume");
   if(std::isfinite(f("min")))d.minimum=f("min");if(std::isfinite(f("max")))d.maximum=f("max");if(std::isfinite(f("step")))d.step=f("step");if(d.step<=0)d.step=1;
   d.fanmode=q["fan_mode"]|"";
   JsonArray mode_rows=q["modes"].as<JsonArray>();for(const char *v:mode_rows){if(!v||d.modes.size()>=32||strlen(v)>64)return false;d.modes.emplace_back(v);}
   JsonArray fan_rows=q["fans"].as<JsonArray>();for(const char *v:fan_rows){if(!v||d.fans.size()>=32||strlen(v)>64)return false;d.fans.emplace_back(v);}
   it->devices.push_back(std::move(d));++pending_devices;
  }return true;
 });catalog_transfer.parsed(valid);
}
inline void chunk(const string&t,string payload){chunk_catalog(t,1,0,std::move(payload));}
inline void chunk_v2(const string&t,int index,string payload){chunk_catalog(t,2,index,std::move(payload));}
inline void finish_catalog(const string&t,int protocol){
 if(!catalog_transfer.matches(t,protocol))return;
 if(!catalog_transfer.finish(t,protocol)){++catalogs_rejected;pending_catalog.clear();ESP_LOGW("facet_ui","Catalog rejected, keeping last complete snapshot");return;}
 bool changed=!catalog_equal(areas,pending_catalog);
 if(changed){areas.swap(pending_catalog);++catalogs_committed;if(catalog_view())dirty=true;}else ++catalogs_unchanged;
 pending_catalog.clear();
 // Even an identical post-command snapshot can confirm the requested state.
 if(flight.result==Flight::ACCEPT){auto*d=find(flight.entity);if(d&&reached(*d,flight)){flight.result=Flight::OK;flight.done=esphome::millis();if(catalog_view())dirty=true;}}
 ESP_LOGD("facet_ui","Catalog v%d: %u areas, changed=%d",protocol,(unsigned)areas.size(),changed);
}
inline void finish(const string&t){finish_catalog(t,1);}
inline void finish_v2(const string&t){finish_catalog(t,2);}
inline bool context_equal(const Home&a,const Home&b){
 return std::tie(a.weather_id,a.pressure_unit,a.wind_unit,a.visibility_unit,a.city,a.condition,a.wtitle,a.wtext,a.wguide,a.wsender,a.wissued,a.wcolor,a.wtype,a.wstate,a.mesh_state,a.mesh_devices,a.mesh_sessions,a.notice_tts)==std::tie(b.weather_id,b.pressure_unit,b.wind_unit,b.visibility_unit,b.city,b.condition,b.wtitle,b.wtext,b.wguide,b.wsender,b.wissued,b.wcolor,b.wtype,b.wstate,b.mesh_state,b.mesh_devices,b.mesh_sessions,b.notice_tts)&&
 number_equal(a.high,b.high)&&number_equal(a.low,b.low)&&number_equal(a.pressure,b.pressure)&&number_equal(a.out_humidity,b.out_humidity)&&number_equal(a.wind,b.wind)&&number_equal(a.visibility,b.visibility)&&number_equal(a.outside,b.outside)&&number_equal(a.inside.value,b.inside.value)&&number_equal(a.humidity.value,b.humidity.value)&&number_equal(a.co2.value,b.co2.value);
}
inline bool context_view(){return screen=="home"||screen=="weather"||screen=="alert"||screen=="mesh"||screen=="mijia"||screen=="mesh_diag"||screen=="notice"||screen=="notice_list";}
inline void context(string payload){
 if(!payload.empty()&&payload.back()=='!')payload.pop_back();if(payload.size()>8192)return;
 esphome::json::parse_json(payload,[](JsonObject r){
  Home prior=environment;bool prior_warning=warning_available;
  context_weather_owned=r.containsKey("weather_id")&&r.containsKey("outside")&&r.containsKey("condition");
  string weather_id=r["weather_id"]|"";
  if(weather_id!=environment.weather_id){environment.weather_id=weather_id;for(auto &c:forecasts)c=ForecastCache{};}
  auto val=[&](const char*k){return r[k].is<float>()?r[k].as<float>():NAN;};
  environment.high=val("high");environment.low=val("low");environment.pressure=val("pressure");environment.out_humidity=val("out_humidity");environment.wind=val("wind_speed");environment.visibility=val("visibility");
  environment.pressure_unit=r["pressure_unit"]|"";environment.wind_unit=r["wind_speed_unit"]|"";environment.visibility_unit=r["visibility_unit"]|"";
  environment.city=r["city"]|"";environment.condition=r["condition"]|"";
  if(r["outside"].is<float>())environment.outside=r["outside"].as<float>();else environment.outside=NAN;
  environment.inside.context(r.containsKey("inside"),val("inside"));
  environment.humidity.context(r.containsKey("humidity"),val("humidity"));
  environment.co2.context(r.containsKey("co2"),val("co2"));
  environment.wstate=r["wstate"]|"";environment.wtitle=r["title"]|"";environment.wtext=r["text"]|"";environment.wguide=r["instruction"]|"";environment.wsender=r["sender"]|"";environment.wissued=r["issued"]|"";environment.wcolor=r["color"]|"";environment.wtype=r["type"]|"";
  environment.mesh_state=r["mesh_state"]|"";environment.mesh_devices=r["mesh_devices"]|-1;environment.mesh_sessions=r["mesh_sessions"]|-1;environment.notice_tts=r["notice_tts"].is<bool>()?(r["notice_tts"].as<bool>()?1:0):-1;warning_available=!environment.wstate.empty()&&environment.wstate!="unavailable"&&environment.wstate!="unknown";if((!context_equal(prior,environment)||prior_warning!=warning_available)&&context_view())dirty=true;return true;
 });
}
inline void tick(bool conn,bool wlan,float inside,float humidity,float co2,const string&addr,const string&name,const string&host,int year,int month,int day,int weekday,int hour,int minute){
 bool changed=conn!=connected||wlan!=wifi||addr!=ip||name!=disco_name||host!=disco_host;
 if(!conn){warning_available=false;if(connected){environment.inside.unavailable();environment.humidity.unavailable();environment.co2.unavailable();if(context_weather_owned){environment.outside=NAN;environment.condition.clear();}}}
 connected=conn;wifi=wlan;ip=addr;disco_name=name;disco_host=host;
 bool indoor_changed=environment.inside.local(conn?inside:NAN);indoor_changed=environment.humidity.local(conn?humidity:NAN)||indoor_changed;indoor_changed=environment.co2.local(conn?co2:NAN)||indoor_changed;
 if(indoor_changed&&screen=="home")changed=true;
 if(year>=2020){char b[32];snprintf(b,sizeof(b),"%02d:%02d",hour,minute);string t=b;if(clock_text!=t){clock_text=t;if(screen=="home"){if(home_clock&&!dirty&&!pressed&&screen_awake&&lv_screen_active()==root)lv_label_set_text(home_clock,clock_text.c_str());else changed=true;}}
  static const char*days[]={"","周日","周一","周二","周三","周四","周五","周六"};snprintf(b,sizeof(b),"%04d年%02d月%02d日",year,month,day);string date=string(b)+" · "+days[std::clamp(weekday,1,7)];
  if(date!=date_text){date_text=date;lunar_text=facet_lunar::get(year,month,day);if(screen=="home")changed=true;}}
 uint32_t now=esphome::millis();
 if(screen=="net_diag"){auto revision=facet_network::get().revision;if(revision!=net_revision){net_revision=revision;changed=true;}}
 if((screen=="mesh"||screen=="ble"||screen=="ble_info"||screen=="mesh_diag"||screen=="system_status")&&now-status_poll>=1500u){
  status_poll=now;auto b=read_ble_status();
  if(b.scan!=ble_status.scan||b.active_scan!=ble_status.active_scan||b.active_gatt!=ble_status.active_gatt||b.subscribed!=ble_status.subscribed||b.available!=ble_status.available||screen=="system_status")changed=true;
  ble_status=b;
 }
 if(notice_read.tick(now)&&(screen=="notice"||screen=="notice_list"))changed=true;
 if(catalog_transfer.expire(now)){pending_catalog.clear();++catalogs_rejected;}
 uint32_t wait_limit=(flight.result==Flight::ACCEPT&&flight.action.rfind("cover.",0)==0)?45000u:10000u;
 if((flight.result==Flight::WAIT||flight.result==Flight::ACCEPT)&&now-flight.since>wait_limit){flight.result=Flight::UNCONFIRMED;flight.done=now;if(catalog_view())changed=true;}
 if((flight.result==Flight::OK||flight.result==Flight::ERROR||flight.result==Flight::SENT||flight.result==Flight::UNCONFIRMED)&&now-flight.done>2500){flight=Flight{};if(catalog_view())changed=true;}
 if(now-render_last_report>=30000u){render_last_report=now;ESP_LOGI("facet_perf","renders=%u avg_us=%u max_us=%u catalog_changed=%u unchanged=%u rejected=%u gesture_tree_count=%u gesture_tree_avg_us=%u gesture_tree_max_us=%u psram_free=%u",(unsigned)render_count,(unsigned)(render_count?render_total_us/render_count:0),(unsigned)render_max_us,(unsigned)catalogs_committed,(unsigned)catalogs_unchanged,(unsigned)catalogs_rejected,(unsigned)touch_tree_count,(unsigned)(touch_tree_count?touch_tree_total_us/touch_tree_count:0),(unsigned)touch_tree_max_us,(unsigned)heap_caps_get_free_size(MALLOC_CAP_SPIRAM));render_count=render_max_us=0;render_total_us=0;catalogs_committed=catalogs_unchanged=catalogs_rejected=0;touch_tree_count=touch_tree_max_us=0;touch_tree_total_us=0;}
 for(auto &c:forecasts)if(c.pending&&now-c.started>15000u){c.pending=false;c.error=true;if(screen=="weather")changed=true;}
 if(screen=="weather"&&!weather_overview&&connected&&(changed||forecasts[forecast_mode].rows.empty())&&!forecasts[forecast_mode].pending&&!forecasts[forecast_mode].error)request_forecast(forecast_mode);
 uint32_t seconds=settings.sleep_code==0?30:settings.sleep_code==1?60:settings.sleep_code==2?300:0;
 if(seconds&&screen_awake&&!pressed&&now-last_touch>seconds*1000u&&lv_screen_active()==root){screen_awake=false;if(backlight_fn)backlight_fn(false,0);}
 if(changed)dirty=true;if(dirty&&screen_awake&&!pressed)render();
}
}
