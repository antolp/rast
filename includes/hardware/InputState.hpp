#ifndef RST_INPUTSTATE_HPP
#define RST_INPUTSTATE_HPP

#include <SDL2/SDL.h>

namespace rst {

struct InputState {
    bool	quit;
    int		mouseDx;
    int		mouseDy;
    bool	mouseLeft;
    bool	mouseRight;
    int		wheelY;

    const Uint8* keys; // SDL keyboard state (valid until SDL_Quit)

    InputState()
    : quit(false), mouseDx(0), mouseDy(0),
      mouseLeft(false), mouseRight(false),
      wheelY(0), keys(0)
    {}
};

} // namespace rst

#endif
