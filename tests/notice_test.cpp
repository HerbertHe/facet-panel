#include "../facet_notice.h"
#include "../facet_indoor.h"
#include <cassert>
#include <iostream>
int main(){
 using namespace facet_notice;
 assert(HUB_NOTICE.h>=44&&HUB_NOTICE.inside()&&HUB_NOTICE.x>=416&&!HUB_NOTICE.overlaps(HUB_TITLE)&&!HUB_NOTICE.overlaps(HUB_TILES));
 assert(HOME_WEATHER_Y==30&&HOME_WEATHER_ICON==58&&HOME_RANGE_Y==96);
 assert(HUB_SETTINGS.w==456&&HUB_SETTINGS.inside()&&!NOTICE_READ.overlaps(NOTICE_BODY));
 // Independent left/right hit regions remain disjoint even when clipped during scroll.
 for(int scroll=0;scroll<20*ROW_STRIDE;scroll+=7)for(int i=0;i<20;++i){
  auto left=list_hit(i,scroll,false,true),play=list_hit(i,scroll,true,true);
  assert(left.h==play.h);if(left.h>=44){assert(left.inside()&&play.inside()&&!left.overlaps(play));assert(left.y>=LIST_VIEW.y&&left.y+left.h<=LIST_VIEW.y+LIST_VIEW.h);}
 }
 auto left=list_hit(0,0,false,false);assert(left.w==ROW_WIDTH&&left.h==ROW_HEIGHT);
 auto cut=list_hit(0,ROW_HEIGHT-10,false,true);assert(cut.h==10); // sliver must not be clickable
 auto text=summary("智能家居自动化任务执行成功\n设备已经完成操作");assert(!text.first.empty()&&!text.second.empty());assert(utf8_prefix(text.first,12)==text.first.size());
 auto two=summary("提示\n详情文本");assert(two.first=="提示"&&two.second=="详情文本");
 auto one=summary("短通知");assert(one.first=="短通知"&&one.second.empty());
 auto emoji=summary("一二三四五六七八九十甲😀乙丙");assert(emoji.first=="一二三四五六七八九十甲😀"&&emoji.second=="乙丙");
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
