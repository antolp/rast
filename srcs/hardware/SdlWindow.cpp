//SDL_Window, SDL stuff related to frame buffer streaming

#include "hardware/SdlWindow.hpp"
#include "hardware/InputState.hpp"
#include "Framebuffer.hpp"

#include <SDL2/SDL.h>
#include <stdexcept>

namespace rst {

static void destroyTexture(SDL_Texture*& t) { if (t) { SDL_DestroyTexture(t); t = 0; } }
static void destroyRenderer(SDL_Renderer*& r) { if (r) { SDL_DestroyRenderer(r); r = 0; } }
static void destroyWindow(SDL_Window*& w) { if (w) { SDL_DestroyWindow(w); w = 0; } }

Window::Window(const char* title, int w, int h) :
	w_(w) , h_(h) , win_(0) , ren_(0) , tex_(0)
{
	win_ = SDL_CreateWindow(
		title,
		SDL_WINDOWPOS_CENTERED,
		SDL_WINDOWPOS_CENTERED,
		w, h,
		SDL_WINDOW_SHOWN
	);
	if (!win_) {
		throw std::runtime_error(std::string("SDL_CreateWindow failed: ") + SDL_GetError());
	}

	//try accelerated renderer first, fallback to software if needed
	//(doesnt seem to really change performance)
	ren_ = SDL_CreateRenderer(win_, -1, SDL_RENDERER_ACCELERATED);
	if (!ren_) {
		ren_ = SDL_CreateRenderer(win_, -1, SDL_RENDERER_SOFTWARE);
	}
	if (!ren_) {
		destroyWindow(win_);
		throw std::runtime_error(std::string("SDL_CreateRenderer failed: ") + SDL_GetError());
	}

	//streaming texture, update its pixels each frame from the FrameBuffer.
	tex_ = SDL_CreateTexture(
		ren_,
		SDL_PIXELFORMAT_ARGB8888,
		SDL_TEXTUREACCESS_STREAMING,
		w, h
	);
	if (!tex_) {
		destroyRenderer(ren_);
		destroyWindow(win_);
		throw std::runtime_error(std::string("SDL_CreateTexture failed: ") + SDL_GetError());
	}

	SDL_SetTextureBlendMode(tex_, SDL_BLENDMODE_NONE);
}

Window::~Window()
{
	destroyTexture(tex_);
	destroyRenderer(ren_);
	destroyWindow(win_);
}

void Window::setTitle(const std::string& title)
{
	SDL_SetWindowTitle(win_, title.c_str());
}

bool Window::pumpEvents(InputState& in)
{
    in.quit = false;
    in.mouseDx = 0;
    in.mouseDy = 0;
    in.wheelY = 0;

    std::memset(in.pressed,  0, sizeof(in.pressed));
    std::memset(in.released, 0, sizeof(in.released));

    // Keys held (state-based)
    in.keysHeld = SDL_GetKeyboardState(NULL);

    SDL_Event e;
    while (SDL_PollEvent(&e))
    {
        if (e.type == SDL_QUIT) {
            in.quit = true;
        }
        else if (e.type == SDL_KEYDOWN) {
            // Edge-triggered press (ignore repeats)
            if (e.key.repeat == 0) {
                const SDL_Scancode sc = e.key.keysym.scancode;
                if (sc >= 0 && sc < SDL_NUM_SCANCODES)
                    in.pressed[sc] = 1;
            }
        }
        else if (e.type == SDL_KEYUP) {
            const SDL_Scancode sc = e.key.keysym.scancode;
            if (sc >= 0 && sc < SDL_NUM_SCANCODES)
                in.released[sc] = 1;
        }
        else if (e.type == SDL_MOUSEMOTION) {
            in.mouseDx += e.motion.xrel;
            in.mouseDy += e.motion.yrel;
        }
        else if (e.type == SDL_MOUSEBUTTONDOWN || e.type == SDL_MOUSEBUTTONUP) {
            const bool down = (e.type == SDL_MOUSEBUTTONDOWN);
            if (e.button.button == SDL_BUTTON_LEFT)  in.mouseLeft  = down;
            if (e.button.button == SDL_BUTTON_RIGHT) in.mouseRight = down;
        }
        else if (e.type == SDL_MOUSEWHEEL) {
            in.wheelY += e.wheel.y;
        }
    }

    return !in.quit;
}

//TO ADD
//	- resizing
//	- scaling from smaller rez framebuffer (runtime resolution setup)
void Window::present(const Framebuffer& fb)
{
	if (fb.width() != w_ || fb.height() != h_) {
		throw std::runtime_error("Window::present: framebuffer size != window size");
	}

	const int pitchBytes = w_ * static_cast<int>(sizeof(rst::Color32));
	if (SDL_UpdateTexture(tex_, 0, fb.colorData(), pitchBytes) != 0) {
		throw std::runtime_error(std::string("SDL_UpdateTexture failed: ") + SDL_GetError());
	}

	SDL_RenderClear(ren_);
	SDL_RenderCopy(ren_, tex_, 0, 0);
	SDL_RenderPresent(ren_);
}

}
