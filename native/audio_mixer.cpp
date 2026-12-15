#include "audio.h"
#include <algorithm>
#include <cstring>
#include <utility>

#define STB_VORBIS_NO_STDIO
#define STB_VORBIS_NO_PUSHDATA_API
#define STB_VORBIS_NO_INTEGER_CONVERSION
#include "third_party/stb_vorbis.c"

// Windows x64 and Android arm64 are little endian. Records may be unaligned.
template<class T> static T sampleAt(const char* p){
    T v;
    std::memcpy(&v,p,sizeof v);
    return v;
}

bool AudioMixer::loadEffects(std::string data){
    stopEffects();
    clips={};
    bank=std::move(data);
    std::array<Clip,47> parsed{};
    size_t pos=0;
    for(auto& clip:parsed){
        if(bank.size()-pos<12)return false;
        auto p=bank.data()+pos;
        clip={sampleAt<uint32_t>(p),sampleAt<uint32_t>(p+4),sampleAt<uint32_t>(p+8),p+12};
        pos+=12;
        if(!clip.rate||!clip.frames||clip.channels<1||clip.channels>2||
           clip.frames>(bank.size()-pos)/(2*clip.channels))return false;
        pos+=size_t(clip.frames)*2*clip.channels;
    }
    if(pos!=bank.size())return false;
    clips=parsed;
    return true;
}

void AudioMixer::setVolume(int musicLevel,int sfxLevel){
    musicGain=.14f*(musicLevel/70.f);
    effectGain=(.24f/32768.f)*(sfxLevel/70.f);
    if(!sfxLevel)stopEffects();
}

void AudioMixer::stopMusic(){
    if(stream)stb_vorbis_close(stream);
    stream=nullptr;
    ogg.clear();
}

bool AudioMixer::music(std::string data){
    if(stream)stb_vorbis_close(stream);
    ogg=std::move(data);
    stream=stb_vorbis_open_memory(reinterpret_cast<const unsigned char*>(ogg.data()),int(ogg.size()),nullptr,nullptr);
    if(!stream)return false;
    auto info=stb_vorbis_get_info(stream);
    if(info.channels!=2||info.sample_rate!=44100){stopMusic();return false;}
    return true;
}

void AudioMixer::effect(int id){
    if(!effectGain||id<1||id>int(clips.size())||!clips[id-1].pcm)return;
    for(size_t i=0;i<voices.size();++i){
        if(!voices[next].clip)break;
        next=(next+1)%voices.size();
    }
    voices[next]={&clips[id-1],0};
    next=(next+1)%voices.size();
}

void AudioMixer::render(float* out,int frames){
    int filled=0;
    // Loop across a partial final block. A broken stream must never spin here.
    for(int pass=0;stream&&pass<2&&filled<frames;pass++){
        if(pass&&!stb_vorbis_seek_start(stream))break;
        filled+=stb_vorbis_get_samples_float_interleaved(stream,2,out+2*filled,2*(frames-filled));
    }
    for(int i=0;i<2*filled;i++)out[i]*=musicGain;
    std::fill(out+2*filled,out+2*frames,0.f);
    for(auto& voice:voices){
        if(!voice.clip)continue;
        const Clip& c=*voice.clip;
        const double step=c.rate/44100.;
        for(int i=0;i<frames;i++){
            const auto a=uint32_t(voice.position);
            const auto b=std::min(a+1,c.frames-1);
            const float fraction=float(voice.position-a);
            for(unsigned channel=0;channel<2;channel++){
                auto pcm=c.pcm+2*(c.channels==1?0:channel);
                float first=sampleAt<int16_t>(pcm+2*a*c.channels);
                float second=sampleAt<int16_t>(pcm+2*b*c.channels);
                out[2*i+channel]+=(first+(second-first)*fraction)*effectGain;
            }
            voice.position+=step;
            if(voice.position>=c.frames){voice.clip=nullptr;break;}
        }
    }
    for(int i=0;i<2*frames;i++)out[i]=std::clamp(out[i],-1.f,1.f);
}
