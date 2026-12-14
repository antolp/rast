//include/rst/Window.hpp
#ifndef RST_WINDOW_HPP
#define RST_WINDOW_HPP

#include "utils/NonCopyable.hpp"
#include "utils/Types.hpp"
#include <string>

struct SDL_Window;
struct SDL_Renderer;
struct SDL_Texture;
union  SDL_Event;

namespace rst {

class Framebuffer;
class InputState;

class Window : private NonCopyable {
public:
    Window(const char* title, int w, int h);
    ~Window();

    int width()  const { return w_; }
    int height() const { return h_; }

	void setTitle(const std::string& title);

    //returns false when user wants to quit
    bool pumpEvents(InputState& in);

    void present(const Framebuffer& fb);

private:
    int w_;
    int h_;

    SDL_Window*   win_;
    SDL_Renderer* ren_;
    SDL_Texture*  tex_;
};

}

#endif
