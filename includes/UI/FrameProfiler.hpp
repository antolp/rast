// include/FrameProfiler.hpp
#ifndef RST_FRAMEPROFILER_HPP
#define RST_FRAMEPROFILER_HPP

#include <SDL2/SDL.h>
#include <SDL2/SDL_stdinc.h>
#include <cstring> // std::memset

namespace rst {

// Compile-time gating for expensive counters.
// Enable by adding -DRST_PROFILE_PIXELS to CXXFLAGS when needed.
#ifdef RST_PROFILE_PIXELS
#  define RST_PROFILE_PIXELS_ON 1
#else
#  define RST_PROFILE_PIXELS_ON 0
#endif

static inline double ticksToMs(Uint64 ticks, Uint64 freq)
{
    return (freq != 0) ? (1000.0 * (double)ticks / (double)freq) : 0.0;
}

static inline double ticksToSec(Uint64 ticks, Uint64 freq)
{
    return (freq != 0) ? ((double)ticks / (double)freq) : 0.0;
}

// RAII scope timer: accumulates elapsed ticks into a counter.
class ScopeTimer
{
public:
    ScopeTimer(Uint64& accumulatorTicks)
    : acc_(accumulatorTicks)
    , start_(SDL_GetPerformanceCounter())
    {}

    ~ScopeTimer()
    {
        const Uint64 end = SDL_GetPerformanceCounter();
        acc_ += (end - start_);
    }

private:
    ScopeTimer(const ScopeTimer&);
    ScopeTimer& operator=(const ScopeTimer&);

    Uint64& acc_;
    Uint64  start_;
};

// Per-frame profiler with a published snapshot every N seconds.
// - Call beginFrame() at the start of each frame
// - Use ScopeTimer to accumulate stage ticks (t_render, t_ui, ...)
// - Call endFrame() once per frame
//
// Display values:
// - Use disp_* fields for HUD (they update every publishPeriodSec).
// - frameMs is instantaneous (per-frame) if you still want it for debugging.
struct FrameProfiler
{
    // ---- timing base ----
    Uint64 freq;       // ticks per second
    Uint64 frameStart; // tick at beginFrame()
    Uint64 frameTicks; // ticks for last frame (instant)

    // ---- stage tick accumulators (per-frame) ----
    Uint64 t_input;
    Uint64 t_update;
    Uint64 t_render;
    Uint64 t_debugViews;
    Uint64 t_ui;

    // ---- instantaneous (per-frame) derived ----
    double frameMs; // last frame in ms (instant)

    // ---- cheap counters (per-frame) ----
    Uint32 trisSubmitted;
    Uint32 trisDrawn;

#if RST_PROFILE_PIXELS_ON
    // ---- expensive counters (per-frame, compile-time enabled) ----
    Uint64 pixelsTested;
    Uint64 pixelsDepthPassed;
    Uint64 pixelsShaded;
    Uint64 nanDepth;
    Uint64 oorDepth;
#endif

    // ---- publishing / windowed stats ----
    double publishPeriodSec; // e.g. 0.5 seconds
    double publishAccumSec;  // accumulated seconds since last publish
    Uint32 win_frames;

    Uint64 win_frameTicks;
    Uint64 win_t_input;
    Uint64 win_t_update;
    Uint64 win_t_render;
    Uint64 win_t_debugViews;
    Uint64 win_t_ui;

    // Snapshot values (update every publishPeriodSec)
    double disp_frameMs;
    double disp_fps;
    double disp_inputMs;
    double disp_updateMs;
    double disp_renderMs;
    double disp_debugMs;
    double disp_uiMs;

    // Snapshot counters (sum over window, then reset)
    Uint32 disp_trisSubmitted;
    Uint32 disp_trisDrawn;

#if RST_PROFILE_PIXELS_ON
    Uint64 disp_pixelsTested;
    Uint64 disp_pixelsDepthPassed;
    Uint64 disp_pixelsShaded;
    Uint64 disp_nanDepth;
    Uint64 disp_oorDepth;
#endif

    FrameProfiler()
    : freq(SDL_GetPerformanceFrequency())
    , frameStart(0), frameTicks(0)
    , t_input(0), t_update(0), t_render(0), t_debugViews(0), t_ui(0)
    , frameMs(0.0)
    , trisSubmitted(0), trisDrawn(0)
#if RST_PROFILE_PIXELS_ON
    , pixelsTested(0), pixelsDepthPassed(0), pixelsShaded(0), nanDepth(0), oorDepth(0)
#endif
    , publishPeriodSec(0.5)
    , publishAccumSec(0.0)
    , win_frames(0)
    , win_frameTicks(0), win_t_input(0), win_t_update(0), win_t_render(0), win_t_debugViews(0), win_t_ui(0)
    , disp_frameMs(0.0), disp_fps(0.0)
    , disp_inputMs(0.0), disp_updateMs(0.0), disp_renderMs(0.0), disp_debugMs(0.0), disp_uiMs(0.0)
    , disp_trisSubmitted(0), disp_trisDrawn(0)
#if RST_PROFILE_PIXELS_ON
    , disp_pixelsTested(0), disp_pixelsDepthPassed(0), disp_pixelsShaded(0), disp_nanDepth(0), disp_oorDepth(0)
#endif
    {}

    void beginFrame()
    {
        frameStart = SDL_GetPerformanceCounter();
        frameTicks = 0;

        // reset per-frame stage ticks
        t_input = t_update = t_render = t_debugViews = t_ui = 0;

        // reset per-frame counters
        trisSubmitted = 0;
        trisDrawn = 0;

#if RST_PROFILE_PIXELS_ON
        pixelsTested = pixelsDepthPassed = pixelsShaded = 0;
        nanDepth = oorDepth = 0;
#endif
    }

    void endFrame()
    {
        const Uint64 end = SDL_GetPerformanceCounter();
        frameTicks = (end - frameStart);

        frameMs = ticksToMs(frameTicks, freq);
        const double dtSec = ticksToSec(frameTicks, freq);

        // accumulate window
        publishAccumSec += dtSec;
        ++win_frames;

        win_frameTicks   += frameTicks;
        win_t_input      += t_input;
        win_t_update     += t_update;
        win_t_render     += t_render;
        win_t_debugViews += t_debugViews;
        win_t_ui         += t_ui;

        disp_trisSubmitted += trisSubmitted;
        disp_trisDrawn     += trisDrawn;

#if RST_PROFILE_PIXELS_ON
        disp_pixelsTested      += pixelsTested;
        disp_pixelsDepthPassed += pixelsDepthPassed;
        disp_pixelsShaded      += pixelsShaded;
        disp_nanDepth          += nanDepth;
        disp_oorDepth          += oorDepth;
#endif

        // publish snapshot
        if (publishAccumSec >= publishPeriodSec && win_frames > 0)
        {
            const double winMs = ticksToMs(win_frameTicks, freq);

            disp_frameMs = winMs / (double)win_frames;
            disp_fps = (winMs > 0.0) ? (1000.0 * (double)win_frames / winMs) : 0.0;

            disp_inputMs  = ticksToMs(win_t_input, freq)      / (double)win_frames;
            disp_updateMs = ticksToMs(win_t_update, freq)     / (double)win_frames;
            disp_renderMs = ticksToMs(win_t_render, freq)     / (double)win_frames;
            disp_debugMs  = ticksToMs(win_t_debugViews, freq) / (double)win_frames;
            disp_uiMs     = ticksToMs(win_t_ui, freq)         / (double)win_frames;

            // reset window accumulators (but keep disp_* snapshot as last published)
            publishAccumSec = 0.0;
            win_frames = 0;

            win_frameTicks = 0;
            win_t_input = win_t_update = win_t_render = win_t_debugViews = win_t_ui = 0;

            // reset snapshot counters accumulation for next window
            disp_trisSubmitted = 0;
            disp_trisDrawn = 0;

#if RST_PROFILE_PIXELS_ON
            disp_pixelsTested = 0;
            disp_pixelsDepthPassed = 0;
            disp_pixelsShaded = 0;
            disp_nanDepth = 0;
            disp_oorDepth = 0;
#endif
        }
    }

    // Convenience: reset publishing window (e.g., when toggling profiling)
    void resetWindow()
    {
        publishAccumSec = 0.0;
        win_frames = 0;

        win_frameTicks = 0;
        win_t_input = win_t_update = win_t_render = win_t_debugViews = win_t_ui = 0;

        disp_frameMs = disp_fps = 0.0;
        disp_inputMs = disp_updateMs = disp_renderMs = disp_debugMs = disp_uiMs = 0.0;

        disp_trisSubmitted = 0;
        disp_trisDrawn = 0;

#if RST_PROFILE_PIXELS_ON
        disp_pixelsTested = 0;
        disp_pixelsDepthPassed = 0;
        disp_pixelsShaded = 0;
        disp_nanDepth = 0;
        disp_oorDepth = 0;
#endif
    }
};

} // namespace rst

#endif
