#pragma once
// Target compile-only proof of concept. This is not loaded in production YAML.
#include "facet_compact_font_reader.h"
#include "esp_heap_caps.h"
#include "miniz.h"
namespace facet_font_exp {
class Esp32Candidate {
    tinfl_decompressor *state_=nullptr;
    uint8_t *cache_=nullptr,*scratch_=nullptr,*lookup_=nullptr;
    Reader<128> reader_;
    static bool decode(void*ctx,const uint8_t*in,size_t in_n,uint8_t*out,size_t out_n){
        auto *self=static_cast<Esp32Candidate*>(ctx);if(!self->state_)return false;
        tinfl_init(self->state_);
        size_t src=in_n,dst=out_n;
        auto status=tinfl_decompress(self->state_,in,&src,out,out,&dst,TINFL_FLAG_USING_NON_WRAPPING_OUTPUT_BUF);
        return status==TINFL_STATUS_DONE&&dst==out_n&&src==in_n;
    }
    static uint8_t *alloc(size_t n){return static_cast<uint8_t*>(heap_caps_malloc(n,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT));}
public:
    Esp32Candidate()=default;
    Esp32Candidate(const Esp32Candidate&)=delete;
    Esp32Candidate&operator=(const Esp32Candidate&)=delete;
    ~Esp32Candidate(){close();}
    void close(){heap_caps_free(state_);heap_caps_free(cache_);heap_caps_free(scratch_);heap_caps_free(lookup_);
        state_=nullptr;cache_=scratch_=lookup_=nullptr;reader_=Reader<128>{};}
    bool open(const uint8_t*blob,size_t n){
        close();
        if(!blob||n<20||memcmp(blob,"FCF1",4))return false;
        size_t count=u16(blob+4),max_raw=u16(blob+10),max_glyph=u32(blob+12);
        if(count==0||max_raw==0||max_raw>8192||max_glyph==0||max_glyph>1024)return false;
        state_=reinterpret_cast<tinfl_decompressor*>(alloc(sizeof(tinfl_decompressor)));
        cache_=alloc(128*max_glyph);scratch_=alloc(max_raw);lookup_=alloc(count);
        if(!state_||!cache_||!scratch_||!lookup_||!reader_.open(blob,n,cache_,128*max_glyph,scratch_,max_raw,lookup_,count,decode,this)){
            close();return false;
        }
        return true;
    }
    Reader<128>& reader(){return reader_;}
};
}
