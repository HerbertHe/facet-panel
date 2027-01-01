#include "../facet_notice.h"
#include <cassert>
#include <iostream>
int main(){
 using namespace facet_notice;
 assert(HOME_NOTICE.h>=44&&HOME_NOTICE.inside()&&!HOME_NOTICE.overlaps(HOME_WARNING)&&!HOME_NOTICE.overlaps(HOME_WEATHER)&&!HOME_NOTICE.overlaps(HOME_METRICS));
 assert(HOME_NOTICE.x>=416&&HOME_NOTICE.y==0&&HOME_WEATHER_Y>=HOME_NOTICE.y+HOME_NOTICE.h&&HOME_RANGE_Y+22<=HOME_WEATHER.y+HOME_WEATHER.h);
 assert(HUB_SETTINGS.w==456&&HUB_SETTINGS.inside()&&!NOTICE_READ.overlaps(NOTICE_BODY));
 ReadRequest r;r.boot_nonce=42;assert(!r.start("example",100,false));assert(!r.start("",100,true));assert(r.start("example",100,true));auto first=r.id;ReadRequest rebooted;rebooted.boot_nonce=43;assert(rebooted.start("example",100,true));assert(rebooted.id!=first);assert(rebooted.id.size()<=64);
 assert(!r.start("example",101,true));assert(!r.reply("unrelated",true,120));assert(r.reply(first,true,120));assert(r.state==ReadRequest::ACCEPT);assert(!r.reply(first,false,121));
 assert(r.tick(3620));assert(r.state==ReadRequest::IDLE);assert(r.start("example",4000,true));assert(r.id!=first);assert(!r.reply(first,true,4001));assert(r.reply(r.id,false,4100));assert(r.state==ReadRequest::FAILED);
 assert(r.start("example",4200,true));assert(!r.tick(9199));assert(r.tick(9200));assert(r.state==ReadRequest::UNCONFIRMED);assert(!r.reply(r.id,true,9201));assert(r.tick(12700));assert(r.state==ReadRequest::IDLE);
 assert(r.start("example",0xfffffff0u,true));assert(!r.tick(40));assert(r.tick(5000));assert(r.state==ReadRequest::UNCONFIRMED);
 std::cout<<"Reserved notification layout and correlated speech status passed.\n";
}
