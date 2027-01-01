#pragma once
#include "esp_netif.h"
#include "esp_wifi.h"
#include "lwip/netdb.h"
#include "lwip/inet.h"
#include "ping/ping_sock.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <cstring>
#include <atomic>
#include <cstdio>
namespace facet_network {
struct Snapshot {char ip[20]{},mask[20]{},gateway[20]{},dns1[20]{},dns2[20]{},resolved[20]{};int rssi=-127,route=0,gw=0,dns=0;unsigned rtt=0;bool ready=false;uint32_t revision=0;};
inline Snapshot data;
inline std::atomic<bool> busy{false};
inline portMUX_TYPE mux=portMUX_INITIALIZER_UNLOCKED;
inline Snapshot get(){portENTER_CRITICAL(&mux);auto s=data;portEXIT_CRITICAL(&mux);return s;}
inline void publish(Snapshot &s){portENTER_CRITICAL(&mux);s.revision=data.revision+1;data=s;portEXIT_CRITICAL(&mux);}
inline void ipstr(char *dst,const esp_ip4_addr_t *addr){if(addr->addr)snprintf(dst,20,IPSTR,IP2STR(addr));}
struct Ping {TaskHandle_t worker;uint32_t count=0,rtt=0;};
inline void ping_success(esp_ping_handle_t h,void *arg){auto *p=static_cast<Ping*>(arg);p->count++;esp_ping_get_profile(h,ESP_PING_PROF_TIMEGAP,&p->rtt,sizeof(p->rtt));}
inline void ping_end(esp_ping_handle_t,void *arg){xTaskNotifyGive(static_cast<Ping*>(arg)->worker);}
inline void worker(void*){
 Snapshot s;auto *net=esp_netif_get_handle_from_ifkey("WIFI_STA_DEF");esp_netif_ip_info_t info{};
 if(net&&esp_netif_get_ip_info(net,&info)==ESP_OK){
  ipstr(s.ip,&info.ip);ipstr(s.mask,&info.netmask);ipstr(s.gateway,&info.gw);
  s.route=info.gw.addr&&esp_netif_get_default_netif()==net?1:-1;
  esp_netif_dns_info_t dns{};if(esp_netif_get_dns_info(net,ESP_NETIF_DNS_MAIN,&dns)==ESP_OK&&dns.ip.type==ESP_IPADDR_TYPE_V4)ipstr(s.dns1,&dns.ip.u_addr.ip4);
  if(esp_netif_get_dns_info(net,ESP_NETIF_DNS_BACKUP,&dns)==ESP_OK&&dns.ip.type==ESP_IPADDR_TYPE_V4)ipstr(s.dns2,&dns.ip.u_addr.ip4);
 }
 wifi_ap_record_t ap{};if(esp_wifi_sta_get_ap_info(&ap)==ESP_OK)s.rssi=ap.rssi;
 publish(s);
 if(info.gw.addr){
  esp_ping_config_t cfg=ESP_PING_DEFAULT_CONFIG();cfg.count=2;cfg.interval_ms=350;cfg.timeout_ms=850;cfg.data_size=32;cfg.interface=esp_netif_get_netif_impl_index(net);
  if(ipaddr_aton(s.gateway,&cfg.target_addr)){
   Ping p{xTaskGetCurrentTaskHandle()};esp_ping_callbacks_t cb{};cb.cb_args=&p;cb.on_ping_success=ping_success;cb.on_ping_end=ping_end;
   esp_ping_handle_t h=nullptr;
   if(esp_ping_new_session(&cfg,&cb,&h)==ESP_OK){
    if(esp_ping_start(h)==ESP_OK){ulTaskNotifyTake(pdTRUE,portMAX_DELAY);s.gw=p.count?1:-1;s.rtt=p.rtt;}
    else s.gw=-2;
    esp_ping_delete_session(h);
   }else s.gw=-2;
  }
 }else s.gw=-2;
 publish(s);
 if(info.ip.addr&&s.dns1[0]){
  addrinfo hints{};hints.ai_family=AF_INET;hints.ai_socktype=SOCK_STREAM;addrinfo *result=nullptr;
  if(getaddrinfo("example.com",nullptr,&hints,&result)==0&&result){
   auto *addr=reinterpret_cast<sockaddr_in*>(result->ai_addr);inet_ntop(AF_INET,&addr->sin_addr,s.resolved,sizeof(s.resolved));s.dns=1;freeaddrinfo(result);
  }else{s.dns=-1;if(result)freeaddrinfo(result);}
 }else s.dns=-2;
 s.ready=true;publish(s);busy=false;vTaskDelete(nullptr);
}
inline void start(){bool expected=false;if(!busy.compare_exchange_strong(expected,true))return;if(xTaskCreate(worker,"facet_netdiag",6144,nullptr,1,nullptr)!=pdPASS){busy=false;Snapshot s;s.ready=true;s.gw=-2;s.dns=-2;publish(s);}}
}
