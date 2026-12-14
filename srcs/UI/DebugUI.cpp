// src/DebugUI.cpp
#include "UI/DebugUI.hpp"

#include "Renderer.hpp"
#include "Framebuffer.hpp"
#include "hardware/InputState.hpp"

#include <cstdio>   // snprintf
#include <cstring>  // memset

namespace rst {

// static inline Color32 colOn()  { return 0xFF00FF00u; } // green
// static inline Color32 colOff() { return 0xFFFF4040u; } // red-ish
// static inline Color32 colHdr() { return packARGB(255, 252, 144, 3); } // yellow
// static inline Color32 colTxt() { return 0xFFFFFFFFu; } // white
// static inline Color32 colBg()  { return 0xFF000000u; } // black

static void drawLine(Renderer& r, Framebuffer& fb, int x, int y,
					 const char* text, Color32 fg, Color32 bg)
{
	r.drawText(fb, x, y, text, fg, bg);
}

DebugUI::DebugUI()
: menu_(MENU_Closed)
, x_(10)
, y_(10)
, infoX_(700)
, infoY_(y_)
, lineH_(16) // 8x8 font + small spacing
, fg_(colTxt())
, bg_(colBg())
{}

void DebugUI::toggleFlag(unsigned int& mask, unsigned int bit)
{
	mask ^= bit;
}

void DebugUI::setDebugView(RenderConfig& cfg, DebugView view)
{
	cfg.debugView = view;
}

std::string DebugUI::onOff(bool v)
{
	return v ? "ON" : "OFF";
}

void DebugUI::handleInput(const InputState& in, RenderConfig& cfg)
{
	// F1 toggles menu open/close
	if (in.pressed[SDL_SCANCODE_F1]) {
		if (menu_ == MENU_Closed) menu_ = MENU_Root;
		else menu_ = MENU_Closed;
	}

	if (menu_ == MENU_Closed) {
		// Optional: quick toggles when menu is closed (comment out if you don’t want)
		// if (in.pressed[SDL_SCANCODE_F2]) cfg.debugView = (cfg.debugView == DEBUGVIEW_FinalColor) ? DEBUGVIEW_Depth : DEBUGVIEW_FinalColor;
		return;
	}

	// ESC behavior inside menu
	if (in.pressed[SDL_SCANCODE_ESCAPE]) {
		if (menu_ == MENU_Root) menu_ = MENU_Closed;
		else menu_ = MENU_Root;
		return;
	}

	// Menu-specific handling
	switch (menu_)
	{
		case MENU_Root:
			if (in.pressed[SDL_SCANCODE_R]) menu_ = MENU_Render;
			else if (in.pressed[SDL_SCANCODE_V]) menu_ = MENU_DebugView;
			else if (in.pressed[SDL_SCANCODE_I]) menu_ = MENU_Info;
			break;

		case MENU_Render:
			if (in.pressed[SDL_SCANCODE_Z]) toggleFlag(cfg.flags, RenderFlags::DepthTest);
			if (in.pressed[SDL_SCANCODE_C]) toggleFlag(cfg.flags, RenderFlags::BackfaceCull);
			if (in.pressed[SDL_SCANCODE_W]) toggleFlag(cfg.flags, RenderFlags::Wireframe);
			break;

		case MENU_DebugView:
			if (in.pressed[SDL_SCANCODE_1]) setDebugView(cfg, DEBUGVIEW_FinalColor);
			if (in.pressed[SDL_SCANCODE_2]) setDebugView(cfg, DEBUGVIEW_Depth);
			break;

		case MENU_Info:
			if (in.pressed[SDL_SCANCODE_F]) toggleFlag(cfg.infoFlags, InfoFlags::Frame);
			if (in.pressed[SDL_SCANCODE_M]) toggleFlag(cfg.infoFlags, InfoFlags::Scene);
			if (in.pressed[SDL_SCANCODE_K]) toggleFlag(cfg.infoFlags, InfoFlags::Camera);
			if (in.pressed[SDL_SCANCODE_P]) toggleFlag(cfg.infoFlags, InfoFlags::Pipeline);
			break;

		default:
			break;
	}
}

void DebugUI::drawOverlay(Renderer& renderer,
						  Framebuffer& fb,
						  const RenderConfig& cfg,
						  const FrameProfiler* prof,
						  const Camera* cam,
						  const Mesh* mesh)
{
	// If menu is open, draw it at top-left.
	if (menu_ != MENU_Closed)
	{
		switch (menu_) {
			case MENU_Root:      drawRoot(renderer, fb, cfg); break;
			case MENU_Render:    drawRenderMenu(renderer, fb, cfg); break;
			case MENU_DebugView: drawDebugViewMenu(renderer, fb, cfg); break;
			case MENU_Info:      drawInfoMenu(renderer, fb, cfg); break;
			default: break;
		}
	}

	// Always draw enabled info panels (HUD)
	drawInfoPanels(renderer, fb, cfg, prof, cam, mesh);
}

void DebugUI::drawRoot(Renderer& r, Framebuffer& fb, const RenderConfig&)
{
	int x = x_;
	int y = y_;

	drawLine(r, fb, x, y, "== DEBUG MENU ==", colHdr(), colBg()); y += lineH_;
	drawLine(r, fb, x, y, "[R] Render settings", colTxt(), colBg()); y += lineH_;
	drawLine(r, fb, x, y, "[V] Debug view",      colTxt(), colBg()); y += lineH_;
	drawLine(r, fb, x, y, "[I] Info panels",     colTxt(), colBg()); y += lineH_;
	drawLine(r, fb, x, y, "[ESC] Close",         colTxt(), colBg()); y += lineH_;
}

void DebugUI::drawRenderMenu(Renderer& r, Framebuffer& fb, const RenderConfig& cfg)
{
	int x = x_;
	int y = y_;
	char buf[128];

	drawLine(r, fb, x, y, "== RENDER ==", colHdr(), colBg()); y += lineH_;

	safe_snprintf(buf, sizeof(buf), "[Z] Depth Test:    %s", onOffStr(RenderFlags::has(cfg.flags, RenderFlags::DepthTest)));
	drawLine(r, fb, x, y, buf,
			 RenderFlags::has(cfg.flags, RenderFlags::DepthTest) ? colOn() : colOff(),
			 colBg()); y += lineH_;

	safe_snprintf(buf, sizeof(buf), "[C] Backface Cull: %s", onOffStr(RenderFlags::has(cfg.flags, RenderFlags::BackfaceCull)));
	drawLine(r, fb, x, y, buf,
			 RenderFlags::has(cfg.flags, RenderFlags::BackfaceCull) ? colOn() : colOff(),
			 colBg()); y += lineH_;

	safe_snprintf(buf, sizeof(buf), "[W] Wireframe:     %s", onOffStr(RenderFlags::has(cfg.flags, RenderFlags::Wireframe)));
	drawLine(r, fb, x, y, buf,
			 RenderFlags::has(cfg.flags, RenderFlags::Wireframe) ? colOn() : colOff(),
			 colBg()); y += lineH_;

	drawLine(r, fb, x, y, "[ESC] Back", colTxt(), colBg()); y += lineH_;
}

void DebugUI::drawDebugViewMenu(Renderer& r, Framebuffer& fb, const RenderConfig& cfg)
{
	int x = x_;
	int y = y_;

	drawLine(r, fb, x, y, "== DEBUG VIEW ==", colHdr(), colBg()); y += lineH_;
	drawLine(r, fb, x, y,
			 (cfg.debugView == DEBUGVIEW_FinalColor) ? "[1] Final Color  *" : "[1] Final Color",
			 colTxt(), colBg()); y += lineH_;
	drawLine(r, fb, x, y,
			 (cfg.debugView == DEBUGVIEW_Depth) ? "[2] Depth        *" : "[2] Depth",
			 colTxt(), colBg()); y += lineH_;
	drawLine(r, fb, x, y, "[ESC] Back", colTxt(), colBg()); y += lineH_;
}

void DebugUI::drawInfoMenu(Renderer& r, Framebuffer& fb, const RenderConfig& cfg)
{
	int x = x_;
	int y = y_;
	char buf[128];

	drawLine(r, fb, x, y, "== INFO ==", colHdr(), colBg()); y += lineH_;

	safe_snprintf(buf, sizeof(buf), "[F] Frame timings: %s", onOffStr(InfoFlags::has(cfg.infoFlags, InfoFlags::Frame)));
	drawLine(r, fb, x, y, buf, InfoFlags::has(cfg.infoFlags, InfoFlags::Frame) ? colOn() : colOff(), colBg()); y += lineH_;

	safe_snprintf(buf, sizeof(buf), "[M] Scene stats:   %s", onOffStr(InfoFlags::has(cfg.infoFlags, InfoFlags::Scene)));
	drawLine(r, fb, x, y, buf, InfoFlags::has(cfg.infoFlags, InfoFlags::Scene) ? colOn() : colOff(), colBg()); y += lineH_;

	safe_snprintf(buf, sizeof(buf), "[K] Camera:        %s", onOffStr(InfoFlags::has(cfg.infoFlags, InfoFlags::Camera)));
	drawLine(r, fb, x, y, buf, InfoFlags::has(cfg.infoFlags, InfoFlags::Camera) ? colOn() : colOff(), colBg()); y += lineH_;

	safe_snprintf(buf, sizeof(buf), "[P] Pipeline:      %s", onOffStr(InfoFlags::has(cfg.infoFlags, InfoFlags::Pipeline)));
	drawLine(r, fb, x, y, buf, InfoFlags::has(cfg.infoFlags, InfoFlags::Pipeline) ? colOn() : colOff(), colBg()); y += lineH_;

	drawLine(r, fb, x, y, "[ESC] Back", colTxt(), colBg()); y += lineH_;
}

} // namespace rst
