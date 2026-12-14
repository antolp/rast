#ifndef RST_RENDERCONFIG_HPP
#define RST_RENDERCONFIG_HPP

#include <SDL2/SDL_stdinc.h> // Uint32

namespace rst {

// Mutually exclusive debug output modes.
enum DebugView
{
    DEBUGVIEW_FinalColor = 0,
    DEBUGVIEW_Depth      = 1,
    // later: DEBUGVIEW_Barycentrics, DEBUGVIEW_Normals, DEBUGVIEW_Overdraw, ...
};

// Bitflags for toggling multiple info panels.
struct InfoFlags
{
    enum Bits
    {
        None        = 0,
        Frame       = 1 << 0, // frame ms, fps, averages (FrameProfiler)
        Scene       = 1 << 1, // triangles, meshes, etc.
        Camera      = 1 << 2, // cam pos, forward/target, yaw/pitch, near/far
        Pipeline    = 1 << 3  // optional: toggles summary / stage timings
        // later: Lights, Shadow, Memory, ...
    };

    static inline bool has(Uint32 mask, Uint32 bit) { return (mask & bit) != 0; }
};

// Bitflags for toggling renderer features.
struct RenderFlags
{
    enum Bits
    {
        None            = 0,
        DepthTest       = 1 << 0,
        BackfaceCull    = 1 << 1,
        Wireframe       = 1 << 2,
        // later:
        // NearClip     = 1 << 3,
        // Perspective  = 1 << 4,
        // Multithread  = 1 << 5,
        // EarlyZ       = 1 << 6,
        // ...
    };

    static inline bool has(Uint32 mask, Uint32 bit) { return (mask & bit) != 0; }
};

struct RenderConfig
{
    // Feature toggles
    Uint32 flags;      // RenderFlags::Bits
    DebugView debugView;
    Uint32 infoFlags;  // InfoFlags::Bits

    // Optional: global debug/profiling toggles
    bool showMenu;     // whether DebugUI is open (UI state can also own this)
    bool enableProfiling;

    RenderConfig()
    : flags(RenderFlags::DepthTest | RenderFlags::BackfaceCull)
    , debugView(DEBUGVIEW_FinalColor)
    , infoFlags(0)
    , showMenu(false)
    , enableProfiling(true)
    {}
};

} // namespace rst

#endif
