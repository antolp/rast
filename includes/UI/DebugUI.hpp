// include/DebugUI.hpp
#ifndef RST_DEBUGUI_HPP
#define RST_DEBUGUI_HPP

#include "RenderConfig.hpp"
#include "utils/Types.hpp"
#include <string>

namespace rst {

class Renderer;
class Framebuffer;
class Camera;
class Mesh;
struct InputState;

// Optional forward-declared profiling struct (you can define later)
struct FrameProfiler;

static inline const char* onOffStr(bool v) { return v ? "ON" : "OFF"; }


static void safe_snprintf(char* dst, size_t dstSz, const char* fmt, ...)
{
	if (!dst || dstSz == 0) return;
	va_list args;
	va_start(args, fmt);
#if defined(_MSC_VER)
	_vsnprintf(dst, dstSz, fmt, args);
	dst[dstSz - 1] = '\0';
#else
	vsnprintf(dst, dstSz, fmt, args);
#endif
	va_end(args);
}

// A tiny text-only debug UI that:
// - handles menu navigation + toggles (edge-triggered keys)
// - draws menus + selected info panels via Renderer::drawText(...)
class DebugUI
{
public:
    enum Menu
    {
        MENU_Closed = 0,
        MENU_Root,
        MENU_Render,
        MENU_DebugView,
        MENU_Info
    };

    DebugUI();

    // Call once per frame BEFORE rendering (so config affects the frame).
    // - Reads InputState (pressed keys) and updates config accordingly.
    void handleInput(const InputState& in, RenderConfig& cfg);

    // Call once per frame AFTER your 3D render (so UI overlays on top).
    // - Uses renderer.drawText(...) to draw menu and enabled info panels.
    //
    // Pointers are nullable: you can pass 0 if not available yet.
    void drawOverlay(Renderer& renderer,
                     Framebuffer& fb,
                     const RenderConfig& cfg,
                     const FrameProfiler* prof,
                     const Camera* cam,
                     const Mesh* mesh);

    // Manual control if you want
    void open()  { menu_ = MENU_Root; }
    void close() { menu_ = MENU_Closed; }
    bool isOpen() const { return menu_ != MENU_Closed; }

    Menu currentMenu() const { return menu_; }

	static inline Color32 colOn()  { return 0xFF00FF00u; } // green
	static inline Color32 colOff() { return 0xFFFF4040u; } // red-ish
	static inline Color32 colHdr() { return packARGB(255, 252, 144, 3); } // yellow
	static inline Color32 colTxt() { return 0xFFFFFFFFu; } // white
	static inline Color32 colBg()  { return 0xFF000000u; } // black

private:
    Menu menu_;

    // Layout / style (tweakable)
    int x_;
    int y_;
	int	infoX_;
	int	infoY_;
    int lineH_;
    unsigned int fg_;
    unsigned int bg_;

    // Helpers for drawing
    void drawRoot(Renderer& r, Framebuffer& fb, const RenderConfig& cfg);
    void drawRenderMenu(Renderer& r, Framebuffer& fb, const RenderConfig& cfg);
    void drawDebugViewMenu(Renderer& r, Framebuffer& fb, const RenderConfig& cfg);
    void drawInfoMenu(Renderer& r, Framebuffer& fb, const RenderConfig& cfg);

    void drawInfoPanels(Renderer& r, Framebuffer& fb,
                        const RenderConfig& cfg,
                        const FrameProfiler* prof,
                        const Camera* cam,
                        const Mesh* mesh);

    // Helpers for input actions
    static void toggleFlag(unsigned int& mask, unsigned int bit);
    static void setDebugView(RenderConfig& cfg, DebugView view);

    // Formatting helpers (no iostream required)
    static std::string onOff(bool v);
};

} // namespace rst

#endif
