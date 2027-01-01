#pragma once
// Experimental, bounded reader for FCF1. No active firmware integration.
// The decoder callback may use ESP32-S3 ROM tinfl_decompress with a heap/PSRAM
// state (not its high-level stack-allocating convenience wrapper).
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
namespace facet_font_exp {
inline uint16_t u16(const uint8_t *p){return uint16_t(p[0]) | uint16_t(p[1])<<8;}
inline uint32_t u32(const uint8_t *p){return uint32_t(u16(p)) | uint32_t(u16(p+2))<<16;}
struct Glyph {uint16_t cp,offset;uint8_t advance;int8_t left,top;uint8_t width,height;size_t bytes()const{return (size_t(width)*height+1)/2;}};
using Decode = bool (*)(void*,const uint8_t*,size_t,uint8_t*,size_t);
template<size_t Slots=128> class Reader {
    static_assert(Slots>0 && Slots<255);
    static constexpr uint8_t none=255;
    struct Slot {uint16_t index=65535;uint8_t next=none,prev=none;};
    std::array<Slot,Slots> slots_{};
    uint8_t *lookup_=nullptr,head_=none,tail_=none;
    void touch(uint8_t j){
        if(j==head_)return;
        auto &s=slots_[j];
        if(s.prev!=none)slots_[s.prev].next=s.next;
        if(s.next!=none)slots_[s.next].prev=s.prev;
        else tail_=s.prev;
        s.prev=none;s.next=head_;slots_[head_].prev=j;head_=j;
    }
    const uint8_t *blob_=nullptr,*records_=nullptr,*blocks_=nullptr,*payload_=nullptr;
    uint8_t *cache_=nullptr,*scratch_=nullptr;
    size_t count_=0,per_=0,block_count_=0,max_raw_=0,max_glyph_=0,payload_size_=0;
    uint32_t last_=UINT32_MAX;
    Decode decode_=nullptr;void *ctx_=nullptr;
public:
    size_t hits=0,misses=0,decodes=0;
    bool open(const uint8_t*blob,size_t n,uint8_t*cache,size_t cache_n,uint8_t*scratch,size_t scratch_n,uint8_t*lookup,size_t lookup_n,Decode decoder,void*ctx=nullptr){
        blob_=nullptr;count_=0;
        if(!blob||!cache||!scratch||!lookup||!decoder||n<20||std::memcmp(blob,"FCF1",4))return false;
        size_t count=u16(blob+4),per=u16(blob+6),blocks=u16(blob+8),maxraw=u16(blob+10);
        size_t maxglyph=u32(blob+12),payload_n=u32(blob+16);
        if(!count||!per||!blocks||!maxraw||!maxglyph||per>64||maxraw>8192||maxglyph>1024||blocks!=(count+per-1)/per)return false;
        size_t header=20+count*10+blocks*8;
        if(header>n||n-header!=payload_n||maxraw>scratch_n||maxglyph>cache_n/Slots||lookup_n<count)return false;
        auto *rec=blob+20,*dirs=rec+count*10;
        size_t previous=0;
        for(size_t b=0;b<blocks;b++){
            auto*d=dirs+b*8;size_t off=u32(d),rn=u16(d+4),cn=u16(d+6);
            if(off!=previous||rn>maxraw||cn>rn||off>payload_n||cn>payload_n-off||(rn&&!cn))return false;
            previous=off+cn;
        }
        if(previous!=payload_n)return false;
        uint16_t prev=0;
        for(size_t i=0;i<count;i++){
            auto*r=rec+i*10;auto*d=dirs+(i/per)*8;
            uint16_t cp=u16(r),off=u16(r+2);size_t bytes=(size_t(r[7])*r[8]+1)/2,rn=u16(d+4);
            if((i&&cp<=prev)||bytes>maxglyph||off>rn||bytes>rn-off)return false;
            prev=cp;
        }
        blob_=blob;records_=rec;blocks_=dirs;payload_=dirs+blocks*8;cache_=cache;scratch_=scratch;
        count_=count;per_=per;block_count_=blocks;max_raw_=maxraw;max_glyph_=maxglyph;payload_size_=payload_n;
        decode_=decoder;ctx_=ctx;lookup_=lookup;reset();return true;
    }
    void reset(){
        if(lookup_)std::memset(lookup_,none,count_);
        for(size_t i=0;i<Slots;i++)slots_[i]={65535,uint8_t(i+1<Slots?i+1:none),uint8_t(i?i-1:none)};
        head_=0;tail_=Slots-1;last_=UINT32_MAX;hits=misses=decodes=0;
    }
    size_t count()const{return count_;}
    Glyph glyph(size_t i)const{if(!blob_||i>=count_)return {};auto*r=records_+i*10;return{u16(r),u16(r+2),r[4],int8_t(r[5]),int8_t(r[6]),r[7],r[8]};}
    size_t find(uint32_t cp)const{
        if(!blob_||cp>65535)return count_;
        size_t lo=0,hi=count_;
        while(lo<hi){size_t mid=lo+(hi-lo)/2;if(u16(records_+mid*10)<cp)lo=mid+1;else hi=mid;}
        return lo<count_&&u16(records_+lo*10)==cp?lo:count_;
    }
    // Returned view remains valid until the cache slot is evicted; copy to the
    // LVGL A8 draw buffer synchronously. The reader has a single rendering owner.
    const uint8_t *bitmap(size_t i){
        if(!blob_||i>=count_)return nullptr;
        Glyph g=glyph(i);uint8_t cached=lookup_[i];
        if(cached!=none){touch(cached);hits++;return cache_+size_t(cached)*max_glyph_;}
        uint8_t chosen=tail_;
        misses++;
        if(g.bytes()){
            size_t b=i/per_;
            if(last_!=b){
                auto*d=blocks_+b*8;size_t off=u32(d),rn=u16(d+4),cn=u16(d+6);
                // A failed decode invalidates the scratch block; no stale bytes.
                last_=UINT32_MAX;
                if(cn==rn)std::memcpy(scratch_,payload_+off,rn);
                else if(!decode_(ctx_,payload_+off,cn,scratch_,rn))return nullptr;
                decodes++;last_=uint32_t(b);
            }
            std::memcpy(cache_+chosen*max_glyph_,scratch_+g.offset,g.bytes());
        }
        auto &slot=slots_[chosen];
        if(slot.index!=65535)lookup_[slot.index]=none;
        slot.index=uint16_t(i);lookup_[i]=chosen;touch(chosen);
        return cache_+size_t(chosen)*max_glyph_;
    }
    bool a8(size_t i,uint8_t*dst,size_t stride,size_t capacity){
        if(i>=count_||!dst)return false;
        Glyph g=glyph(i);
        if(stride<g.width||(g.height&&stride>capacity/g.height))return false;
        auto*p=bitmap(i);if(!p)return false;size_t k=0;
        for(size_t y=0;y<g.height;y++)for(size_t x=0;x<g.width;x++,k++)
            dst[y*stride+x]=uint8_t(((k&1)?p[k/2]&15:p[k/2]>>4)*17);
        return true;
    }
};
}
