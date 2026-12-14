//here set-up the different info menus
#include "UI/DebugUI.hpp"
#include "Renderer.hpp"
#include "Framebuffer.hpp"
#include "math/Vec3.hpp"
#include "Mesh.hpp"
#include "Camera.hpp"
#include "UI/FrameProfiler.hpp"


namespace rst {

static void drawLine(Renderer& r, Framebuffer& fb, int x, int y,
					 const char* text, Color32 fg, Color32 bg)
{
	r.drawText(fb, x, y, text, fg, bg);
}

void DebugUI::drawInfoPanels(Renderer& r, Framebuffer& fb,
							 const RenderConfig& cfg,
							 const FrameProfiler* prof,
							 const Camera* cam,
							 const Mesh* mesh)
{
	//HUD position: if one menu is open push HUD down 
	int x = infoX_;
	int y = (menu_ == MENU_Closed) ? y_ : (y_ + 70) - 70;

	char buf[160];

	// Frame panel
	if (InfoFlags::has(cfg.infoFlags, InfoFlags::Frame))
	{
		drawLine(r, fb, x, y, " - frame :", colTxt(), colBg()); y += lineH_;
		if (prof) {

			safe_snprintf(buf, sizeof(buf), "Width: %u", fb.width());
			drawLine(r, fb, x, y, buf, colTxt(), colBg()); y += lineH_;

			safe_snprintf(buf, sizeof(buf), "Height: %u", fb.height());
			drawLine(r, fb, x, y, buf, colTxt(), colBg()); y += lineH_;

			safe_snprintf(buf, sizeof(buf), "pixels total: %u", fb.width() * fb.height());
			drawLine(r, fb, x, y, buf, colTxt(), colBg()); y += lineH_;

			safe_snprintf(buf, sizeof(buf), "dt:  %.2f ms", prof->frameMs);
			drawLine(r, fb, x, y, buf, colTxt(), colBg()); y += lineH_;

			safe_snprintf(buf, sizeof(buf), "avg: %.2f ms", prof->disp_frameMs);
			drawLine(r, fb, x, y, buf, colTxt(), colBg()); y += lineH_;

			safe_snprintf(buf, sizeof(buf), "fps: %.1f", prof->disp_fps);
			drawLine(r, fb, x, y, buf, colTxt(), colBg()); y += lineH_;

			safe_snprintf(buf, sizeof(buf), "frames total: %u", prof->win_frames);
			drawLine(r, fb, x, y, buf, colTxt(), colBg()); y += lineH_;
		} else {
			drawLine(r, fb, x, y, "(no profiler)", colOff(), colBg()); y += lineH_;
		}
		// y += lineH_ / 2;
	}

	//Scene panel
	//TO-DO use mesh built-ins size when rewrite
	if (InfoFlags::has(cfg.infoFlags, InfoFlags::Scene))
	{
		drawLine(r, fb, x, y, " - scene :", colTxt(), colBg()); y += lineH_;
		if (mesh) {
			const unsigned int vcount = (unsigned int)mesh->vertices.size();
			const unsigned int icount = (unsigned int)mesh->indices.size();
			const unsigned int tris   = icount / 3u;

			safe_snprintf(buf, sizeof(buf), "verts: %u", vcount);
			drawLine(r, fb, x, y, buf, colTxt(), colBg()); y += lineH_;

			safe_snprintf(buf, sizeof(buf), "tris:  %u", tris);
			drawLine(r, fb, x, y, buf, colTxt(), colBg()); y += lineH_;
		} else {
			drawLine(r, fb, x, y, "(no mesh)", colOff(), colBg()); y += lineH_;
		}
	}

	//camera infos
	if (InfoFlags::has(cfg.infoFlags, InfoFlags::Camera))
	{
		drawLine(r, fb, x, y, " - cam", colTxt(), colBg()); y += lineH_;
		if (cam) {
			const Vec3& p = cam->position();
			const Vec3& t = cam->camTarget();

			safe_snprintf(buf, sizeof(buf), "pos: (%.2f %.2f %.2f)", p.x, p.y, p.z);
			drawLine(r, fb, x, y, buf, colTxt(), colBg()); y += lineH_;

			safe_snprintf(buf, sizeof(buf), "tgt: (%.2f %.2f %.2f)", t.x, t.y, t.z);
			drawLine(r, fb, x, y, buf, colTxt(), colBg()); y += lineH_;

			safe_snprintf(buf, sizeof(buf), "near/far: %.2f / %.2f", cam->zNear(), cam->zFar());
			drawLine(r, fb, x, y, buf, colTxt(), colBg()); y += lineH_;

			safe_snprintf(buf, sizeof(buf), "fov: %.2f", cam->fovY());
			drawLine(r, fb, x, y, buf, colTxt(), colBg()); y += lineH_;

			safe_snprintf(buf, sizeof(buf), "speed: %.2f", cam->speed());
			drawLine(r, fb, x, y, buf, colTxt(), colBg()); y += lineH_;

		} else {
			drawLine(r, fb, x, y, "(no camera)", colOff(), colBg()); y += lineH_;
		}
		// y += lineH_ / 2;
	}

	//pipeline, will 100% reuse, or extend this when implementing shading
	if (InfoFlags::has(cfg.infoFlags, InfoFlags::Pipeline))
	{
		drawLine(r, fb, x, y, " - pipeline", colTxt(), colBg()); y += lineH_;

		safe_snprintf(buf, sizeof(buf), "ZTest: %s", onOffStr(RenderFlags::has(cfg.flags, RenderFlags::DepthTest)));
		drawLine(r, fb, x, y, buf, colTxt(), colBg()); y += lineH_;

		safe_snprintf(buf, sizeof(buf), "Cull:  %s", onOffStr(RenderFlags::has(cfg.flags, RenderFlags::BackfaceCull)));
		drawLine(r, fb, x, y, buf, colTxt(), colBg()); y += lineH_;

		safe_snprintf(buf, sizeof(buf), "Wire:  %s", onOffStr(RenderFlags::has(cfg.flags, RenderFlags::Wireframe)));
		drawLine(r, fb, x, y, buf, colTxt(), colBg()); y += lineH_;

		safe_snprintf(buf, sizeof(buf), "View:  %s", (cfg.debugView == DEBUGVIEW_Depth) ? "Depth" : "Final");
		drawLine(r, fb, x, y, buf, colTxt(), colBg()); y += lineH_;
	}
}

}