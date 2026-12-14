#ifndef RST_TYPES_HPP
#define RST_TYPES_HPP


#include <SDL2/SDL_stdinc.h>

namespace rst {

//may switch to Uint32 from sdl2 header
typedef unsigned int u32;
typedef u32 Color32;

//pack 0..255 components into ARGB (to match SDL_PIXELFORMAT_ARGB8888)
inline Color32 packARGB(u32 a, u32 r, u32 g, u32 b)
{
    return (a << 24) | (r << 16) | (g << 8) | (b);
}


}

#endif
