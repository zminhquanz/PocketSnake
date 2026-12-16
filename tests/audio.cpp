// Compile as C++17 with native/audio_mixer.cpp and run from the repository root.
#include "../native/audio.h"
#include "../native/music_pack.h"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <fstream>
#include <iostream>
#include <iterator>

static std::string read(const std::string& name){
    std::ifstream f("web/"+name,std::ios::binary);
    return {std::istreambuf_iterator<char>(f),{}};
}
static std::string track(int id){
    static const auto pack=read("music.bin");
    MusicRange range;
    assert(musicRange(pack.data(),pack.size(),pack.size(),id,range));
    return pack.substr(range.offset,range.size);
}
static void checkLevels(){
    AudioMixer mixer,reference;
    float out[1024],baseline[1024];
    auto compare=[&](int level){
        mixer.render(out,512);
        reference.render(baseline,512);
        bool heard=false;
        for(int i=0;i<1024;i++){
            heard|=std::abs(baseline[i])>.00001f;
            assert(std::abs(out[i]-baseline[i]*(level/70.f))<.000001f);
        }
        return heard;
    };
    auto silence=[&](){
        mixer.render(out,512);
        for(float v:out)assert(v==0);
    };
    for(auto m:{&mixer,&reference}){
        assert(m->loadEffects(read("audio.bin")));
        assert(m->music(track(1)));
    }
    // Both decoders must advance in sync, including through a zero-volume block.
    for(int level:{70,35,0,100}){
        mixer.setVolume(level,0);
        mixer.effect(1);
        bool heard=false;
        for(int j=0;j<100&&!heard;j++)heard=compare(level);
        assert(heard);
    }
    reference.stopMusic();
    mixer.setVolume(0,70);
    mixer.effect(1);reference.effect(1);
    assert(compare(70));
    mixer.stopMusic();
    mixer.setVolume(0,35);
    assert(compare(35));
    mixer.setVolume(0,0);
    mixer.effect(1);
    silence();
    mixer.setVolume(0,100);
    silence();
    reference.stop();
    mixer.effect(1);reference.effect(1);
    assert(compare(100));
}
int main(){
    const auto pack=read("music.bin");
    MusicRange range;
    assert(!musicRange(pack.data(),100,pack.size(),1,range));
    assert(!musicRange(pack.data(),pack.size(),pack.size()-1,1,range));
    assert(!musicRange(pack.data(),pack.size(),pack.size(),0,range));
    assert(!musicRange(pack.data(),pack.size(),pack.size(),13,range));
    checkLevels();
    AudioMixer mixer;
    float out[1024];
    auto audible=[&](){
        mixer.render(out,512);
        for(float v:out)assert(std::isfinite(v)&&std::abs(v)<=1);
        return std::any_of(out,out+1024,[](float v){return std::abs(v)>.00001f;});
    };
    assert(!audible());
    assert(!mixer.loadEffects("bad"));
    assert(mixer.loadEffects(read("audio.bin")));
    mixer.effect(1);
    assert(audible());
    float single[1024];
    std::copy(out,out+1024,single);
    mixer.stop();
    for(int i=0;i<16;i++)mixer.effect(1);
    assert(audible());
    for(int i=0;i<1024;i++)
        assert(std::abs(out[i]-std::clamp(16*single[i],-1.f,1.f))<.00001f);
    for(int i=1;i<=47;i++){
        mixer.stop();
        mixer.effect(i);
        bool heard=false;
        for(int j=0;j<700&&!heard;j++)heard=audible();
        assert(heard);
    }
    mixer.stop();
    mixer.effect(0);mixer.effect(48);
    assert(!audible());
    const int frames[]={5122944,8297856,5240448,4515575,5079703,6773098,5531816,4779865,10085935,1421435,2309237,3388032};
    for(int i=0;i<12;i++){
        assert(mixer.music(track(i+1)));
        bool heard=false,looped=false;
        for(int j=0;j<frames[i]+44100;j+=512){
            if(audible()){
                if(j<frames[i])heard=true;
                else looped=true;
            }
        }
        assert(heard&&looped);
        mixer.stop();
        assert(!audible());
    }
    std::cout<<"All effects and all music loops passed\n";
}
