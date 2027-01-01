#pragma once
#include <cmath>
#include <cstdlib>
#include <string>

namespace facet_feedback {
// HA button and scene state is a last-action timestamp, not an on/off state.
// The curated catalog may include an available action that has never been used.
inline bool usable(const std::string &kind,const std::string &state,bool connected){
 if(!connected||state.empty()||state=="unavailable")return false;
 return state!="unknown"||kind=="button"||kind=="scene";
}
// Compare the current HA-reported state to the requested terminal result. This
// confirms HA state, not physical execution for assumed-state devices.
template<class Device,class Flight> bool reached(const Device &d,const Flight &f){
 if(d.state.empty()||d.state=="unknown"||d.state=="unavailable")return false;
 if(f.action=="homeassistant.turn_on"||f.action=="climate.turn_on")return d.state=="on"||(d.kind=="climate"&&d.state!="off");
 if(f.action=="homeassistant.turn_off"||f.action=="climate.turn_off")return d.state=="off";
 bool moving=d.kind=="cover"&&(d.state=="opening"||d.state=="closing");
 if(f.action=="cover.open_cover")return d.state=="open"&&(!std::isfinite(d.position)||d.position>=99.5f);
 if(f.action=="cover.close_cover")return d.state=="closed"&&(!std::isfinite(d.position)||d.position<=0.5f);
 if(f.action=="cover.open_cover_tilt")return !moving&&d.tilt>=99.5f;
 if(f.action=="cover.close_cover_tilt")return !moving&&d.tilt<=0.5f;
 if(f.action=="climate.set_hvac_mode")return d.state==f.value;
 if(f.action=="climate.set_fan_mode")return d.fanmode==f.value;
 if(f.action=="media_player.media_play")return d.state=="playing";
 if(f.action=="media_player.media_pause")return d.state=="paused";
 char*end=nullptr;float v=std::strtof(f.value.c_str(),&end),old=NAN;
 if(end==f.value.c_str()||*end||!std::isfinite(v)||moving)return false;
 if(f.action=="cover.set_cover_position")old=d.position;
 else if(f.action=="cover.set_cover_tilt_position")old=d.tilt;
 else if(f.action=="climate.set_temperature")old=d.temperature;
 else if(f.action=="light.turn_on"&&d.state=="on")old=d.brightness;
 else if(f.action=="fan.set_percentage"&&(d.state=="on"||v==0))old=d.percentage;
 else if(f.action=="media_player.volume_set")old=d.volume;
 return std::isfinite(old)&&std::abs(old-v)<(f.action=="media_player.volume_set"?0.011f:0.51f);
}
}
