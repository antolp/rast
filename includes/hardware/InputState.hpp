// #ifndef RST_INPUTSTATE_HPP
// #define RST_INPUTSTATE_HPP

// #include <SDL2/SDL.h>

// namespace rst {

// struct InputState {
//     bool	quit;
//     int		mouseDx;
//     int		mouseDy;
//     bool	mouseLeft;
//     bool	mouseRight;
//     int		wheelY;

//     const Uint8* keys; // SDL keyboard state (valid until SDL_Quit)

//     InputState()
//     : quit(false), mouseDx(0), mouseDy(0),
//       mouseLeft(false), mouseRight(false),
//       wheelY(0), keys(0)
//     {}
// };

// } // namespace rst

// #endif


#ifndef RST_INPUTSTATE_HPP
#define RST_INPUTSTATE_HPP

#include <SDL2/SDL.h>
#include <cstring> // std::memset

namespace rst {

struct InputState {
    bool    quit;       // only SDL_QUIT (window close)
    int     mouseDx;
    int     mouseDy;
    bool    mouseLeft;
    bool    mouseRight;
    int     wheelY;

    const Uint8* keysHeld;                 // SDL keyboard state (held)
    Uint8        pressed[SDL_NUM_SCANCODES];  // 1 if pressed THIS frame
    Uint8        released[SDL_NUM_SCANCODES]; // 1 if released THIS frame (optional)

    InputState()
    : quit(false), mouseDx(0), mouseDy(0),
      mouseLeft(false), mouseRight(false),
      wheelY(0), keysHeld(0)
    {
        std::memset(pressed,  0, sizeof(pressed));
        std::memset(released, 0, sizeof(released));
    }

    // Optional convenience helpers
    bool held(SDL_Scancode sc) const     { return keysHeld && keysHeld[sc]; }
    bool down(SDL_Scancode sc) const     { return pressed[sc] != 0; }   // pressed this frame
    bool up(SDL_Scancode sc) const       { return released[sc] != 0; }  // released this frame
};

} // namespace rst

#endif
