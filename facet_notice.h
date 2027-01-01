#pragma once
#include <cstdint>
#include <string>
#include <utility>
#include <algorithm>
namespace facet_notice {
struct Rect {int x,y,w,h;constexpr bool inside()const{return x>=0&&y>=0&&x+w<=480&&y+h<=320;} constexpr bool overlaps(Rect b)const{return x<b.x+b.w&&b.x<x+w&&y<b.y+b.h&&b.y<y+h;}};
constexpr Rect HOME_WARNING{12,226,216,44}, HOME_WEATHER{239,13,233,125}, HOME_METRICS{239,145,233,175}, HUB_NOTICE{416,2,60,48}, HUB_TITLE{65,11,350,44}, HUB_TILES{12,60,456,248}, HUB_SETTINGS{12,230,456,78}, NOTICE_READ{12,248,456,60}, NOTICE_BODY{12,60,456,178};
constexpr int HOME_WEATHER_Y=30, HOME_WEATHER_ICON=58, HOME_RANGE_Y=96;
static_assert(HOME_WEATHER.inside()&&HOME_WEATHER_Y>=HOME_WEATHER.y&&HOME_RANGE_Y+22<=HOME_WEATHER.y+HOME_WEATHER.h);
static_assert(HUB_NOTICE.inside()&&HUB_NOTICE.h>=44&&HUB_NOTICE.x>=416&&!HUB_NOTICE.overlaps(HUB_TITLE)&&!HUB_NOTICE.overlaps(HUB_TILES));
static_assert(HUB_SETTINGS.inside()&&HUB_SETTINGS.w==456);
static_assert(NOTICE_READ.inside()&&NOTICE_BODY.inside()&&!NOTICE_READ.overlaps(NOTICE_BODY));
constexpr Rect LIST_VIEW{12,60,456,248};
constexpr int ROW_HEIGHT=76,ROW_STRIDE=84,ROW_WIDTH=452,PLAY_X=356,PLAY_WIDTH=96,DETAIL_WIDTH=348;
static_assert(DETAIL_WIDTH+8==PLAY_X&&PLAY_X+PLAY_WIDTH==ROW_WIDTH&&ROW_WIDTH<=LIST_VIEW.w&&ROW_HEIGHT>=44);
struct Item {uint32_t id=0;std::string message;};
inline Rect list_hit(int row,int scroll,bool play,bool has_play){
 int y=LIST_VIEW.y+row*ROW_STRIDE-scroll;int top=std::max(LIST_VIEW.y,y),bottom=std::min(LIST_VIEW.y+LIST_VIEW.h,y+ROW_HEIGHT);
 return {LIST_VIEW.x+(play?PLAY_X:0),top,play?PLAY_WIDTH:(has_play?DETAIL_WIDTH:ROW_WIDTH),std::max(0,bottom-top)};
}
inline size_t utf8_prefix(const std::string&s,size_t count){size_t i=0;for(size_t n=0;i<s.size()&&n<count;++n){++i;while(i<s.size()&&((unsigned char)s[i]&0xc0)==0x80)++i;}return i;}
inline std::pair<std::string,std::string> summary(const std::string&message){
 size_t split=std::min(utf8_prefix(message,12),message.find_first_of("\r\n"));
 std::string title=message.substr(0,split),rest=message.substr(split);
 auto first=rest.find_first_not_of(" \t\r\n");if(first==std::string::npos)rest.clear();else rest.erase(0,first);
 for(char&c:rest)if(c=='\r'||c=='\n'||c=='\t')c=' ';
 if(title.empty()){size_t n=utf8_prefix(rest,12);title=rest.substr(0,n);rest.erase(0,n);}
 // Keep the list label small without splitting a UTF-8 character. Detail
 // retains the unmodified message, also used for the TTS request.
 size_t end=utf8_prefix(rest,26);if(end<rest.size())rest=rest.substr(0,end)+"…";
 return {title,rest};
}
struct ReadRequest {
 enum State{IDLE,WAIT,ACCEPT,FAILED,UNCONFIRMED};
 State state=IDLE;std::string id,message;uint32_t since=0,sequence=0;uint64_t boot_nonce=0;
 bool start(const std::string&m,uint32_t now,bool ready){if(!ready||m.empty()||state==WAIT)return false;id="n"+std::to_string(boot_nonce)+"-"+std::to_string(now)+"-"+std::to_string(++sequence);message=m;since=now;state=WAIT;return true;}
 bool reply(const std::string&request,bool success,uint32_t now){if(state!=WAIT||request!=id)return false;state=success?ACCEPT:FAILED;since=now;return true;}
 bool tick(uint32_t now){if(state==WAIT&&now-since>=5000u){state=UNCONFIRMED;since=now;return true;}if(state!=IDLE&&state!=WAIT&&now-since>=3500u){state=IDLE;id.clear();message.clear();return true;}return false;}
};
}
