#pragma once
#include <cstdint>
#include <string>
namespace facet_notice {
struct Rect {int x,y,w,h;constexpr bool inside()const{return x>=0&&y>=0&&x+w<=480&&y+h<=320;} constexpr bool overlaps(Rect b)const{return x<b.x+b.w&&b.x<x+w&&y<b.y+b.h&&b.y<y+h;}};
constexpr Rect HOME_WARNING{12,226,216,44}, HOME_WEATHER{239,13,233,125}, HOME_METRICS{239,145,233,175}, HUB_NOTICE{416,2,60,48}, HUB_TITLE{65,11,350,44}, HUB_TILES{12,60,456,248}, HUB_SETTINGS{12,230,456,78}, NOTICE_READ{12,248,456,60}, NOTICE_BODY{12,60,456,178};
constexpr int HOME_WEATHER_Y=30, HOME_WEATHER_ICON=58, HOME_RANGE_Y=96;
static_assert(HOME_WEATHER.inside()&&HOME_WEATHER_Y>=HOME_WEATHER.y&&HOME_RANGE_Y+22<=HOME_WEATHER.y+HOME_WEATHER.h);
static_assert(HUB_NOTICE.inside()&&HUB_NOTICE.h>=44&&HUB_NOTICE.x>=416&&!HUB_NOTICE.overlaps(HUB_TITLE)&&!HUB_NOTICE.overlaps(HUB_TILES));
static_assert(HUB_SETTINGS.inside()&&HUB_SETTINGS.w==456);
static_assert(NOTICE_READ.inside()&&NOTICE_BODY.inside()&&!NOTICE_READ.overlaps(NOTICE_BODY));
struct ReadRequest {
 enum State{IDLE,WAIT,ACCEPT,FAILED,UNCONFIRMED};
 State state=IDLE;std::string id,message;uint32_t since=0,sequence=0;uint64_t boot_nonce=0;
 bool start(const std::string&m,uint32_t now,bool ready){if(!ready||m.empty()||state==WAIT)return false;id="n"+std::to_string(boot_nonce)+"-"+std::to_string(now)+"-"+std::to_string(++sequence);message=m;since=now;state=WAIT;return true;}
 bool reply(const std::string&request,bool success,uint32_t now){if(state!=WAIT||request!=id)return false;state=success?ACCEPT:FAILED;since=now;return true;}
 bool tick(uint32_t now){if(state==WAIT&&now-since>=5000u){state=UNCONFIRMED;since=now;return true;}if(state!=IDLE&&state!=WAIT&&now-since>=3500u){state=IDLE;id.clear();message.clear();return true;}return false;}
};
}
