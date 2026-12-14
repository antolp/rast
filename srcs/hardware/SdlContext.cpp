//SDL_Init SDL_quit RAII, other SDL stuff

#include "hardware/SdlContext.hpp"

#include <SDL2/SDL.h>
#include <stdexcept>
#include <string>

namespace rst {

SdlContext::SdlContext(unsigned int sdlInitFlags)
{
    if (SDL_Init(sdlInitFlags) != 0) {
        throw std::runtime_error(std::string("SDL_Init failed: ") + SDL_GetError());
    }
}

SdlContext::~SdlContext()
{
    SDL_Quit();
}

}
