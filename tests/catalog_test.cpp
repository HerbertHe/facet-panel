#include "../facet_catalog.h"
#include "../facet_feedback.h"
#include <cassert>
#include <iostream>
struct Device{std::string state="open",kind="cover",fanmode;float position=NAN,tilt=NAN,temperature=NAN,brightness=NAN,percentage=NAN,volume=NAN;};
struct Flight{std::string action,value;};
int main(){
 using facet_catalog::Transfer;
 Transfer t;
 assert(t.begin("legacy",1,0,0));assert(t.can_chunk("legacy",1,0));t.parsed(true);assert(t.finish("legacy",1));
 assert(!t.begin("bad",2,-1,0));assert(!t.begin("bad",2,257,0));
 assert(t.begin("v2-a",2,2,0));assert(!t.begin("legacy",1,0,0));
 assert(t.can_chunk("v2-a",2,0));t.parsed(true);assert(!t.finish("v2-a",2));assert(!t.v2_preferred());
 assert(t.begin("v2-b",2,2,100));assert(!t.can_chunk("wrong",2,0));assert(t.can_chunk("v2-b",2,0));t.parsed(true);
 assert(!t.can_chunk("v2-b",2,0));assert(!t.finish("v2-b",2)); // duplicate
 assert(t.begin("v2-c",2,2,100));assert(!t.can_chunk("v2-c",2,1));assert(!t.finish("v2-c",2)); // gap
 assert(t.begin("v2-d",2,1,100));assert(t.can_chunk("v2-d",2,0));t.parsed(false);assert(!t.finish("v2-d",2)); // malformed JSON
 assert(t.begin("v2-e",2,1,100));assert(t.expire(30101));assert(!t.finish("v2-e",2));
 assert(t.begin("v2-f",2,2,100));assert(!t.can_chunk("v2-e",2,0));assert(t.can_chunk("v2-f",2,0));t.parsed(true);assert(t.can_chunk("v2-f",2,1));t.parsed(true);assert(t.finish("v2-f",2));assert(t.v2_preferred());
 assert(!t.begin("legacy",1,0,100));assert(t.begin("empty",2,0,100));assert(t.finish("empty",2));
 assert(t.begin("wrap",2,1,0xfffffff0u));assert(!t.expire(20));assert(t.expire(30000));
 // Available but never-pressed HAIR buttons/scenes remain actionable; unknown
 // stateful devices and explicitly unavailable or disconnected entities do not.
 for(const auto *kind:{"button","scene"}){
  assert(facet_feedback::usable(kind,"unknown",true));assert(facet_feedback::usable(kind,"2027-01-01T00:00:00Z",true));
  assert(!facet_feedback::usable(kind,"unavailable",true));assert(!facet_feedback::usable(kind,"unknown",false));assert(!facet_feedback::usable(kind,"",true));
 }
 for(const auto *kind:{"light","switch","cover","climate","fan","media_player","input_boolean"}){
  assert(!facet_feedback::usable(kind,"unknown",true));assert(!facet_feedback::usable(kind,"unavailable",true));assert(facet_feedback::usable(kind,"off",true));assert(!facet_feedback::usable(kind,"off",false));
 }
 Device unknown_action;unknown_action.kind="button";unknown_action.state="unknown";
 assert(!facet_feedback::reached(unknown_action,Flight{"button.press",""}));
 unknown_action.kind="scene";assert(!facet_feedback::reached(unknown_action,Flight{"scene.turn_on",""}));
 Device d;d.state="opening";d.position=50;assert(!facet_feedback::reached(d,Flight{"cover.open_cover",""}));
 d.position=100;assert(!facet_feedback::reached(d,Flight{"cover.set_cover_position","100"}));d.state="open";assert(facet_feedback::reached(d,Flight{"cover.open_cover",""}));
 d.position=50;assert(!facet_feedback::reached(d,Flight{"cover.open_cover",""}));d.state="closed";d.position=0;assert(facet_feedback::reached(d,Flight{"cover.close_cover",""}));
 d.kind="media_player";d.state="idle";d.volume=.1f;assert(!facet_feedback::reached(d,Flight{"media_player.volume_set","0.5"}));d.volume=.5f;assert(facet_feedback::reached(d,Flight{"media_player.volume_set","0.5"}));
 assert(!facet_feedback::reached(d,Flight{"media_player.volume_set","invalid"}));
 d.kind="light";d.state="off";d.brightness=100;assert(!facet_feedback::reached(d,Flight{"light.turn_on","100"}));d.state="on";assert(facet_feedback::reached(d,Flight{"light.turn_on","100"}));
 d.state="unavailable";assert(!facet_feedback::reached(d,Flight{"light.turn_on","100"}));
 std::cout<<"Catalog transaction and terminal-state regression passed.\n";
}
