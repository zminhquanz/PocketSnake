#pragma once
#include "SDL.h"
#include <memory>
#include <string>

// The renderer owns the surface. Destroy it before releasing the SDL window.
class NativeGPU {
    struct Impl;
    std::unique_ptr<Impl> impl;
public:
    NativeGPU(SDL_Window*,const std::string& atlas,const std::string& wgsl);
    ~NativeGPU();
    bool draw(const void* data,int count,int split,int width,int height);
};
