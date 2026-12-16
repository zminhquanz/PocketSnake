#pragma once
#include <cstddef>
#include <cstdint>
#include <cstring>

struct MusicRange {uint32_t offset=0,size=0;};
constexpr size_t musicHeaderSize=108;

inline bool musicRange(const char* header,size_t bytes,uint64_t fileSize,int id,MusicRange& range){
    if(bytes<musicHeaderSize||fileSize<musicHeaderSize||id<1||id>12||
       std::memcmp(header,"PSMP",4))return false;
    auto word=[&](size_t at){
        const auto* p=reinterpret_cast<const unsigned char*>(header+at);
        return uint32_t(p[0])|(uint32_t(p[1])<<8)|(uint32_t(p[2])<<16)|(uint32_t(p[3])<<24);
    };
    if(word(4)!=1||word(8)!=12)return false;
    uint64_t expected=musicHeaderSize;
    for(int i=0;i<12;i++){
        MusicRange entry{word(12+i*8),word(16+i*8)};
        if(entry.offset!=expected||entry.size<4||entry.size>fileSize-expected)return false;
        expected+=entry.size;
        if(i+1==id)range=entry;
    }
    return expected==fileSize;
}
