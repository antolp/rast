// src/main.cpp
#include "hardware/SdlContext.hpp"
#include "hardware/SdlWindow.hpp"
#include "hardware/InputState.hpp"
#include "utils/Types.hpp"
#include "Framebuffer.hpp"
#include "Renderer.hpp"
#include "Mesh.hpp"
#include "Camera.hpp"


#include <SDL2/SDL.h>
#include <sstream>
#include <iomanip>
#include <iostream>
#include <cmath>

static inline float clampf(float x, float a, float b)
{
	return (x < a) ? a : (x > b) ? b : x;
}

int main(int ac, char **av)
{
	(void)ac;
	(void)av;
	rst::SdlContext sdl(SDL_INIT_VIDEO);

	// const int W = 10;
	// const int H = 8;
	const int W = 1000;
	const int H = 800;

	rst::Window      win("rst - test", W, H);
	rst::Framebuffer fb(W, H);
	rst::Renderer    renderer;
	
	// //empty loop sdl tests 
	// rst::InputState in;
	// while (win.pumpEvents(in)) {
	// 	std::cout << "caoiphcaoiphfoaihoi\n\n";

	// }


	rst::Mesh tri = rst::Mesh::makeTriangle();

	// Camera
	rst::Camera cam;
	cam.setAspect((float)W / (float)H);

	// We'll control the camera with yaw/pitch + position.
	rst::Vec3 camPos(0.0f, 0.0f, -2.0f);
	const rst::Vec3 worldUp(0.0f, 1.0f, 0.0f);
	float yaw   = 3.1415926f; // looking toward -Z (from +Z position)
	float pitch = 0.0f;

	// Timing
	const Uint64 freq = SDL_GetPerformanceFrequency();
	Uint64 prev = SDL_GetPerformanceCounter();

	// Title update throttling
	double titleAccum = 0.0;
	double avgMs = 16.0; // start guess

	rst::InputState in;

	SDL_ShowCursor(SDL_DISABLE); 
	while (win.pumpEvents(in))
	{
		const Uint64 now = SDL_GetPerformanceCounter();
		const double dt = (double)(now - prev) / (double)freq;
		prev = now;

		// --- Update camera from input (WASD + QE + mouse look on RMB) ---
		const float moveSpeed = 2.5f;   // units/sec
		const float mouseSens = 0.0035f; // rad/pixel

		if (in.mouseRight) {
			yaw   += (float)in.mouseDx * mouseSens;
			pitch -= (float)in.mouseDy * mouseSens;
			//stops 180 on poles
			pitch = clampf(pitch, -1.55f, 1.55f);
		}

		// camTargetdirection from yaw/pitch
		// (right-handed, y up)
		rst::Vec3 forwardDir(
			std::cos(pitch) * std::sin(yaw),
			std::sin(pitch),
			-std::cos(pitch) * std::cos(yaw)
		);
		forwardDir = forwardDir.normalized();
		// std::cout << forwardDir 

		// right vector
		rst::Vec3 rightDir = rst::Vec3::cross(forwardDir, worldUp).normalized();

		const float step = (float)(moveSpeed * dt);

		if (in.held(SDL_SCANCODE_W)) camPos = camPos + forwardDir * step;
		if (in.held(SDL_SCANCODE_S)) camPos = camPos - forwardDir * step;
		if (in.held(SDL_SCANCODE_D)) camPos = camPos + rightDir   * step;
		if (in.held(SDL_SCANCODE_A)) camPos = camPos - rightDir   * step;
		if (in.held(SDL_SCANCODE_E)) camPos = camPos + worldUp    * step;
		if (in.held(SDL_SCANCODE_Q)) camPos = camPos - worldUp    * step;

		// Camera looks at a target point: camPos + forwardDir
		cam.setLookAt(camPos, camPos + forwardDir, worldUp);

		// --- Render ---
		// fb.clearColor(0xFF40D0FFu); //blue ugly
		fb.clearColor(0xFFFFFFFF); 
		fb.clearDepth(1.0f);

		// fb.dbg_passCount = 0;
		// fb.dbg_nanCount = 0;
		// fb.dbg_oobCount = 0;
		// fb.dbg_outRangeCount = 0;

		rst::RenderState state;
		state.mvp = cam.viewProj() * rst::Mat4::identity();
		state.flatColor = 0xFF40D0FFu;
		state.depthTest = true;

		renderer.drawMesh(fb, tri, state);
	
		// eventually should move to a debug interface once Im done laying the bricks
		const bool debugDepthView = false;
		if (debugDepthView) {
			fb.visualizeDepthToColor();
		}

		//renderer.drawText(fb, 8, 8, "CECI EST DU TEXT !!\n \noui oui ok 123 ceci est un caractere non reconnu : \t\n\n\n123\t456\t789\tok\n123\t456\t789\tnon\n987\t654\t321\tfin\nabcdefghijklmnopkrstuvwxyz\nABCDEFGHIJKLMNOPQRSTUVWXYZ\n123456789", rst::packARGB(255, 255, 255, 255), rst::packARGB(255,   0,   0,   0));

		// White-on-black ASCII test chart (C++98-friendly string literal)
		static const char* kAsciiTestText =
		"ASCII\n"
		"ASCII Printable 20-7E:\n"
		"20 SP  !  \"  #  $  %  &  '  (  )  *  +  ,  -  .  /\n"
		"30  0  1  2  3  4  5  6  7  8  9  :  ;  <  =  >  ?\n"
		"40  @  A  B  C  D  E  F  G  H  I  J  K  L  M  N  O\n"
		"50  P  Q  R  S  T  U  V  W  X  Y  Z  [  \\  ]  ^  _\n"
		"60  `  a  b  c  d  e  f  g  h  i  j  k  l  m  n  o\n"
		"70  p  q  r  s  t  u  v  w  x  y  z  {  |  }  ~  7F ^?\n";

		// Example color tests (use your packARGB)
		rst::Color32 WHITE = rst::packARGB(255,255,255,255);
		rst::Color32 BLACK = rst::packARGB(255,  0,  0,  0);
		rst::Color32 RED   = rst::packARGB(255,255,  0,  0);
		rst::Color32 GREEN = rst::packARGB(255,  0,255,  0);
		rst::Color32 BLUE  = rst::packARGB(255,  0,  0,255);
		rst::Color32 YELL  = rst::packARGB(255,255,255,  0);
		rst::Color32 CYAN  = rst::packARGB(255,  0,255,255);
		rst::Color32 MAG   = rst::packARGB(255,255,  0,255);

// After your 3D pass, before SDL_UpdateTexture:
renderer.drawText(fb, 8,   96, kAsciiTestText, WHITE, BLACK);

int y = 8 + 16 * 14; // rough: 14 lines * glyphH(16); adjust if needed
renderer.drawText(fb, 8, y +  0, "WHITE on BLACK", WHITE, BLACK);
renderer.drawText(fb, 8, y + 16, "BLACK on WHITE", BLACK, WHITE);
renderer.drawText(fb, 8, y + 32, "RED on BLACK",   RED,   BLACK);
renderer.drawText(fb, 8, y +48, "MAG on BLACK",   MAG,   BLACK);
// renderer.drawText(fb, 8, y + 48, "GREEN on BLACK", GREEN, BLACK);
// renderer.drawText(fb, 8, y + 64, "BLUE on BLACK",  BLUE,  BLACK);
// renderer.drawText(fb, 8, y + 80, "YELL on BLUE",   YELL,  BLUE);
// renderer.drawText(fb, 8, y + 96, "CYAN on BLACK",  CYAN,  BLACK);



		win.present(fb);

		//timiung to window title
		const double frameMs = dt * 1000.0;
		avgMs = avgMs * 0.90 + frameMs * 0.10; // EMA smoothing
		titleAccum += dt;

		if (titleAccum >= 0.5) {
			titleAccum = 0.0;
			const double fps = (avgMs > 0.0) ? (1000.0 / avgMs) : 0.0;

			std::ostringstream oss;
			rst::Vec3 camTarget = camPos + forwardDir;
			
			// float ratio =
				// static_cast<float>(fb.dbg_passCount) /
				// static_cast<float>(fb.dbg_outRangeCount + fb.dbg_nanCount + fb.dbg_oobCount);

			rst::Framebuffer::DepthStats ds = fb.computeDepthStats();
			
			oss << "rst "
				<< std::fixed << std::setprecision(2)
				<< avgMs << " ms  (" << fps << " fps)"
				<< " | cam=(pos : "
				<< std::setprecision(2)
				<< camPos.x << "," << camPos.y << "," << camPos.z
				<< "  targ : "
				<< std::setprecision(2)
				<< camTarget.x << "," << camTarget.y << "," << camTarget.z << ")"
				<< " fwd : "
				// << std::setprecision(2)
				// << forwardDir.x << "," << forwardDir.y << "," << forwardDir.z << ")"
				// << "pass= " << fb.dbg_passCount << " nan= " << fb.dbg_nanCount << " oob =" << fb.dbg_oobCount << " oor" << fb.dbg_outRangeCount
				// << " ratio= " << std::setprecision(3) << ratio
				// <<	std::setprecision(7) 
				// <<  "  |  w=" << ds.written << " clear=" << ds.clear << " minZ=" << ds.minZ << " maxZ=" << ds.maxZ
				// <<	" neg=" << ds.neg << " pos=" << ds.pos
				;

			win.setTitle(oss.str());
		}
		
	}

	return 0;
}
