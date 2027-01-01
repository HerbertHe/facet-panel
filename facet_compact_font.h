#pragma once
#include "facet_compact_font_target.h"
#include "facet_compact_font_data.h"
#include "lvgl.h"
#include "esp_timer.h"
#include "esphome/core/log.h"

// A single LVGL software draw unit owns the cache. The immutable descriptors
// can be used by the layout pass without allocating or inflating any glyph.
namespace facet_font {
inline facet_font_exp::Esp32Candidate decoder;
inline lv_font_t compact{};
inline bool ready=false;
inline uint32_t errors=0;
inline uint64_t cold_us=0,warm_us=0;
inline uint32_t fnv(const uint8_t *b,size_t n){
    uint32_t h=2166136261u;
    for(size_t i=0;i<n;i++){h^=b[i];h*=16777619u;}
    return h;
}
inline bool glyph_dsc(const lv_font_t *,lv_font_glyph_dsc_t *d,uint32_t cp,uint32_t){
    auto &r=decoder.reader();size_t i=r.find(cp);
    if(!ready||i>=r.count())return false;
    auto g=r.glyph(i);
    d->adv_w=g.advance;d->ofs_x=g.left;
    // Exactly matches ESPHome Font::get_glyph_dsc_cb with height=33, baseline=27.
    d->ofs_y=27-g.height-g.top;
    d->box_w=g.width;d->box_h=g.height;d->is_placeholder=0;
    d->format=LV_FONT_GLYPH_FORMAT_A4;d->gid.index=cp;
    return true;
}
inline const void *glyph_bitmap(lv_font_glyph_dsc_t *d,lv_draw_buf_t *buf){
    if(!ready||!buf||!buf->data)return nullptr;
    auto &r=decoder.reader();
    auto i=r.find(d->gid.index);
    auto stride=lv_draw_buf_width_to_stride(d->box_w,LV_COLOR_FORMAT_A8);
    if(!r.a8(i,buf->data,stride,buf->data_size)){
        if(++errors<=3)ESP_LOGE("facet_font","Glyph decode failed cp=%u",(unsigned)d->gid.index);
        return nullptr;
    }
    return buf;
}
inline void report(){
    auto &r=decoder.reader();
    ESP_LOGI("facet_font","engine=%s glyphs=%u bytes=%u cold_us=%llu warm_us=%llu hits=%u misses=%u blocks=%u errors=%u psram_free=%u",
        ready?"compact":"fallback",(unsigned)r.count(),(unsigned)sizeof(facet_font_data::blob),
        (unsigned long long)cold_us,(unsigned long long)warm_us,
        (unsigned)r.hits,(unsigned)r.misses,(unsigned)r.decodes,(unsigned)errors,
        (unsigned)heap_caps_get_free_size(MALLOC_CAP_SPIRAM));
}
inline const lv_font_t *begin(const lv_font_t *fallback){
    ready=false;errors=0;cold_us=warm_us=0;
    if(!decoder.open(facet_font_data::blob,sizeof(facet_font_data::blob))){
        ESP_LOGE("facet_font","Compressed font initialization failed; static fallback");
        report();return fallback;
    }
    auto &r=decoder.reader();
    if(r.count()!=facet_font_data::glyph_count){
        decoder.close();report();return fallback;
    }
    // Self-check target ROM decoding against generated packed pixel hashes.
    // Failed target allocation or decompression never prevents UI/OTA boot.
    auto test=[&](){
        for(const auto &c:facet_font_data::checks){
            auto i=r.find(c.cp);if(i>=r.count())return false;
            auto *data=r.bitmap(i);
            if(!data||fnv(data,r.glyph(i).bytes())!=c.hash)return false;
        }
        return true;
    };
    int64_t start=esp_timer_get_time();bool ok=test();cold_us=esp_timer_get_time()-start;
    start=esp_timer_get_time();ok=ok&&test();warm_us=esp_timer_get_time()-start;
    if(!ok){
        ++errors;ESP_LOGE("facet_font","Target pixel self-check failed; static fallback");
        decoder.close();report();return fallback;
    }
    compact={};compact.dsc=&decoder;
    compact.fallback=fallback;
    compact.line_height=33;compact.base_line=6;
    compact.get_glyph_dsc=glyph_dsc;compact.get_glyph_bitmap=glyph_bitmap;
    compact.subpx=LV_FONT_SUBPX_NONE;compact.underline_position=-1;compact.underline_thickness=1;
    ready=true;report();return &compact;
}
}
