#include "hardware/SdlContext.hpp"
#include "hardware/SdlWindow.hpp"
#include "hardware/InputState.hpp"
#include "utils/Types.hpp"
#include "UI/DebugUI.hpp"
#include "UI/FrameProfiler.hpp"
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
	const int W = 1200;
	const int H = 840;

	rst::Window      win("rst - test", W, H);
	rst::Framebuffer fb(W, H);
	rst::Renderer    renderer;

	//Mesh (to rewrite)
	rst::Mesh tri = rst::Mesh::makeTriangle();

	// Camera
	rst::Camera cam;
	cam.setAspect((float)W / (float)H);
	rst::Vec3 camPos(0.0f, 0.0f, -2.0f);
	const rst::Vec3 worldUp(0.0f, 1.0f, 0.0f);
	float yaw   = 3.1415926f; // looking toward -Z (from +Z position)
	float pitch = 0.0f;

	//Timing frame stats (to rewrite)
	const Uint64 freq = SDL_GetPerformanceFrequency();
	Uint64 prev = SDL_GetPerformanceCounter();
	double titleAccum = 0.0;
	double avgMs = 16.0; // start guess

	//Input polling
	rst::InputState ins;


	rst::RenderConfig cfg;
	rst::DebugUI ui;
	rst::FrameProfiler prof; // fill this each frame with your timer

	while (win.pumpEvents(ins))
	{
		//get perf
		prof.beginFrame();
		const Uint64 now = SDL_GetPerformanceCounter();
		const double dt = (double)(now - prev) / (double)freq;
		prev = now;

		ui.handleInput(ins, cfg);

		//Update camera from input (WASD + QE + mouse look on RMB)
		const float moveSpeed = 2.5f;   // units/sec
		const float mouseSens = 0.0035f; // rad/pixel (magic)

		if (ins.mouseRight) {
			yaw   += (float)ins.mouseDx * mouseSens;
			pitch -= (float)ins.mouseDy * mouseSens;
			//stops 180 on poles
			pitch = clampf(pitch, -1.55f, 1.55f);
		}
		//camTargetdirection from pitch/yaw
		//  RIGHTHANDED
		rst::Vec3 forwardDir(
			std::cos(pitch) * std::sin(yaw),
			std::sin(pitch),
			-std::cos(pitch) * std::cos(yaw)
		);
		forwardDir = forwardDir.normalized();
		rst::Vec3 rightDir = rst::Vec3::cross(forwardDir, worldUp).normalized();

		//rst::ScopeTimer t(prof.t_render, prof.freq);
		const float step = (float)(moveSpeed * dt);
		//onst float step = (float)(moveSpeed * prog.getdt);
		if (ins.held(SDL_SCANCODE_W)) camPos = camPos + forwardDir * step;
		if (ins.held(SDL_SCANCODE_S)) camPos = camPos - forwardDir * step;
		if (ins.held(SDL_SCANCODE_D)) camPos = camPos + rightDir   * step;
		if (ins.held(SDL_SCANCODE_A)) camPos = camPos - rightDir   * step;
		if (ins.held(SDL_SCANCODE_E)) camPos = camPos + worldUp    * step;
		if (ins.held(SDL_SCANCODE_Q)) camPos = camPos - worldUp    * step;


		// std::cout << forwardDir 
		// right vector
		cam.setLookAt(camPos, camPos + forwardDir, worldUp);

		fb.clearColor(0xFF101018u);
		fb.clearDepth(1.0f);

		//Build RenderState
		//TO-DO RenderState from cfg.flags / cfg.debugView
		//in render pathmultiple branch so no eval in hot path
		rst::RenderState state;
		state.mvp = cam.viewProj() * rst::Mat4::identity();
		state.flatColor = 0xFF40D0FFu;
		state.depthTest = true;

		//eh
		state.depthTest = rst::RenderFlags::has(cfg.flags, rst::RenderFlags::DepthTest);
		renderer.drawMesh(fb, tri, state);
		if (cfg.debugView == rst::DEBUGVIEW_Depth) {
			fb.visualizeDepthToColor();
		}

		ui.drawOverlay(renderer, fb, cfg, &prof, &cam, &tri);
		win.present(fb);

		//profiler end signal
		prof.endFrame();
	}


	return 0;
}