#pragma once
#include <array>
#include <cstdint>
#include <string>

struct stb_vorbis;

// All mutations are serialized with SDL's device lock. render runs on its audio thread.
class AudioMixer {
    struct Clip {
        uint32_t rate=0,channels=0,frames=0;
        const char* pcm=nullptr;
    };
    struct Voice {
        const Clip* clip=nullptr;
        double position=0;
    };
    std::string bank,ogg;
    std::array<Clip,47> clips{};
    std::array<Voice,16> voices{};
    size_t next=0;
    stb_vorbis* stream=nullptr;
    float musicGain,effectGain;
public:
    AudioMixer(){setVolume(70,70);}
    AudioMixer(const AudioMixer&)=delete;
    AudioMixer& operator=(const AudioMixer&)=delete;
    ~AudioMixer(){stop();}
    bool loadEffects(std::string data);
    void setVolume(int musicLevel,int sfxLevel);
    bool music(std::string data);
    void effect(int id);
    void stopMusic();
    void stopEffects(){voices={};}
    void stop(){stopMusic();stopEffects();}
    void render(float* stereo,int frames);
};
