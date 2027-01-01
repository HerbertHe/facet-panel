#include "../facet_notice.h"
#include "../facet_indoor.h"
#include <cassert>
#include <iostream>
int main(){
 using namespace facet_notice;
 assert(HUB_NOTICE.h>=44&&HUB_NOTICE.inside()&&HUB_NOTICE.x>=416&&!HUB_NOTICE.overlaps(HUB_TITLE)&&!HUB_NOTICE.overlaps(HUB_TILES));
 assert(HOME_WEATHER_Y==30&&HOME_WEATHER_ICON==58&&HOME_RANGE_Y==96);
 assert(HUB_SETTINGS.w==456&&HUB_SETTINGS.inside()&&!NOTICE_READ.overlaps(NOTICE_BODY));
 ReadRequest r;r.boot_nonce=42;assert(!r.start("example",100,false));assert(!r.start("",100,true));assert(r.start("example",100,true));auto first=r.id;ReadRequest rebooted;rebooted.boot_nonce=43;assert(rebooted.start("example",100,true));assert(rebooted.id!=first);assert(rebooted.id.size()<=64);
 assert(!r.start("example",101,true));assert(!r.reply("unrelated",true,120));assert(r.reply(first,true,120));assert(r.state==ReadRequest::ACCEPT);assert(!r.reply(first,false,121));
 assert(r.tick(3620));assert(r.state==ReadRequest::IDLE);assert(r.start("example",4000,true));assert(r.id!=first);assert(!r.reply(first,true,4001));assert(r.reply(r.id,false,4100));assert(r.state==ReadRequest::FAILED);
 assert(r.start("example",4200,true));assert(!r.tick(9199));assert(r.tick(9200));assert(r.state==ReadRequest::UNCONFIRMED);assert(!r.reply(r.id,true,9201));assert(r.tick(12700));assert(r.state==ReadRequest::IDLE);
 assert(r.start("example",0xfffffff0u,true));assert(!r.tick(40));assert(r.tick(5000));assert(r.state==ReadRequest::UNCONFIRMED);
 facet_indoor::Metric temp,humidity,co2;
 assert(temp.local(21.5f));assert(humidity.local(45.0f));assert(co2.local(500));
 temp.context(true,23.5f);humidity.context(true,NAN);co2.context(false,NAN);
 assert(temp.owned&&temp.value==23.5f&&humidity.owned&&std::isnan(humidity.value)&&!co2.owned&&co2.value==500);
 assert(!temp.local(99)&&!humidity.local(30)&&co2.local(600));
 assert(temp.value==23.5f&&std::isnan(humidity.value)&&co2.value==600);
 temp.context(true,NAN);assert(std::isnan(temp.value)&&!temp.local(22));
 temp.context(true,25);assert(temp.unavailable()&&std::isnan(temp.value)&&temp.owned&&!temp.local(21));
 temp.context(false,NAN);assert(!temp.owned&&temp.local(21));co2.local(NAN);assert(std::isnan(co2.value));
 std::cout<<"Independent context-owned indoor readings passed.\n";
 std::cout<<"Reserved notification layout and correlated speech status passed.\n";
}
