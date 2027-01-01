#pragma once
#include <cstdint>
#include <string>

// Transport state independent of JSON/LVGL, tested on the host.
namespace facet_catalog {
constexpr int MAX_CHUNKS=256;
constexpr uint32_t TIMEOUT_MS=30000;
class Transfer {
 public:
  bool begin(const std::string &token, int protocol, int chunks, uint32_t now) {
    if(token.empty()||token.size()>128||(protocol!=1&&protocol!=2))return false;
    if(protocol==1&&(v2_preferred_||(active_&&protocol_==2)))return false;
    if(protocol==2&&(chunks<0||chunks>MAX_CHUNKS))return false;
    token_=token;protocol_=protocol;expected_=chunks;next_=0;started_=now;valid_=true;active_=true;return true;
  }
  bool matches(const std::string &token,int protocol)const {return active_&&token_==token&&protocol_==protocol;}
  bool can_chunk(const std::string &token,int protocol,int index) {
    if(!matches(token,protocol)||!valid_)return false;
    if(protocol==2&&(index!=next_||index>=expected_)){valid_=false;return false;}
    return true;
  }
  void parsed(bool valid) {if(!valid)valid_=false;else ++next_;}
  bool finish(const std::string &token,int protocol) {
    if(!matches(token,protocol))return false;
    active_=false;bool ok=valid_&&(protocol==1||next_==expected_);
    if(ok&&protocol==2)v2_preferred_=true;
    return ok;
  }
  bool expire(uint32_t now){if(active_&&now-started_>TIMEOUT_MS){active_=false;return true;}return false;}
  bool v2_preferred()const{return v2_preferred_;}
 private:
  std::string token_;int protocol_=0,expected_=0,next_=0;uint32_t started_=0;
  bool active_=false,valid_=false,v2_preferred_=false;
};
}
