#pragma once
#include <atomic>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include <utility>
#include <algorithm>
#include "mdns.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
namespace facet_discovery {
inline std::atomic<bool> busy{false};
inline portMUX_TYPE mux=portMUX_INITIALIZER_UNLOCKED;
struct Candidate {char name[96];char host[128];};
inline Candidate candidates[8]{};inline unsigned candidate_count=0;
inline char name[96]={},host[128]={};
inline std::vector<std::pair<std::string,std::string>> list(){Candidate copy[8]{};unsigned count;portENTER_CRITICAL(&mux);count=candidate_count;memcpy(copy,candidates,sizeof(copy));portEXIT_CRITICAL(&mux);std::vector<std::pair<std::string,std::string>> out;for(unsigned i=0;i<count;i++)out.emplace_back(copy[i].name,copy[i].host);return out;}
inline std::pair<std::string,std::string> get(){char n[96],h[128];portENTER_CRITICAL(&mux);memcpy(n,name,sizeof(n));memcpy(h,host,sizeof(h));portEXIT_CRITICAL(&mux);return {n,h};}
inline void worker(void*) {
 mdns_result_t *r=nullptr;Candidate found[8]{};unsigned count=0;int priority=-1;
 if(mdns_query_ptr("_home-assistant","_tcp",1800,8,&r)==ESP_OK){
  for(auto*p=r;p&&count<8;p=p->next){if(!p->hostname)continue;auto &c=found[count];snprintf(c.name,sizeof(c.name),"%s",p->instance_name?p->instance_name:p->hostname);
   const char *suffix=strstr(p->hostname,".local")?"":".local";snprintf(c.host,sizeof(c.host),"%s%s:%u",p->hostname,suffix,(unsigned)p->port);if(strstr(p->hostname,"homeassistant"))priority=count;count++;}
 }
 if(r)mdns_query_results_free(r);
 if(priority>0)std::swap(found[0],found[priority]);
 if(!count){esp_ip4_addr_t ip{};if(mdns_query_a("homeassistant",1000,&ip)==ESP_OK){snprintf(found[0].name,sizeof(found[0].name),"Home Assistant · 候选");snprintf(found[0].host,sizeof(found[0].host),"homeassistant.local:8123");count=1;}}
 portENTER_CRITICAL(&mux);candidate_count=count;memcpy(candidates,found,sizeof(found));memcpy(name,found[0].name,sizeof(name));memcpy(host,found[0].host,sizeof(host));portEXIT_CRITICAL(&mux);
 busy=false;vTaskDelete(nullptr);
}
inline void start(){bool expected=false;if(!busy.compare_exchange_strong(expected,true))return;if(xTaskCreate(worker,"facet_mdns",4096,nullptr,1,nullptr)!=pdPASS)busy=false;}
}
