// #include <SDL2/SDL.h>
// #include "hardware/SdlContext.hpp"
// #include "hardware/SdlWindow.hpp"
// #include "Framebuffer.hpp"

// int main() 
// {
//     rst::SdlContext sdl(SDL_INIT_VIDEO);

//     const int W = 1000;
//     const int H = 800;
//     rst::Window win("rst - test", W, H);
//     rst::Framebuffer fb(W, H);

//     //Simple "draw something": a gradient + a diagonal line
//     while (win.pumpEvents()) {
//         for (int y = 0; y < H; ++y) {
//             for (int x = 0; x < W; ++x) {
//                 unsigned int r = (unsigned int)(x * 255 / (W - 1));
//                 unsigned int g = (unsigned int)(y * 255 / (H - 1));
//                 unsigned int b = 64u;
//                 fb.setPixel(x, y, 0xFF000000u | (r << 16) | (g << 8) | b);
//             }
//         }
//         for (int i = H; i < W && i >= 0; --i) {
//             fb.setPixel(i, H-i, 0xFFFFFFFFu);
//         }

//         win.present(fb);
//     }
//     return 0;
// }

#include "hardware/SdlContext.hpp"
#include "hardware/SdlWindow.hpp"
#include "Framebuffer.hpp"
#include "Renderer.hpp"
#include "Mesh.hpp"
#include "math/Mat4.hpp"
#include "math/Vec3.hpp"

#include <SDL2/SDL.h>

int main()
{
    rst::SdlContext sdl(SDL_INIT_VIDEO);

    const int W = 1000;
    const int H = 800;
	
    // const int W = 20;
    // const int H = 15;
    rst::Window win("rst", W, H);
    rst::Framebuffer fb(W, H);

    rst::Renderer renderer;
    rst::Mesh tri = rst::Mesh::makeTriangle();

    float t = 0.0f;

    while (win.pumpEvents())
    {
        //clear (use your clearColor() if you have it; otherwise keep your old gradient fill)
        // fb.clearColor(0xFF101018u);
        for (int y = 0; y < H; ++y) {
            for (int x = 0; x < W; ++x) {
                fb.setPixel(x, y, 0xFFFFFFFF);
                // fb.setPixel(x, y, 0xFF101018u);
            }
        }
        fb.clearDepth(1.0f);

        // Build MVP
        const float aspect = (float)W / (float)H;
		
        const rst::Mat4 P = rst::Mat4::perspective(70.0f * 3.1415926f / 180.0f, aspect, 0.1f, 100.0f);

        // IMPORTANT: your lookAt(camPos, camTarget, up) uses "camTarget" as a *target point*
        const rst::Vec3 camPos(-0.90f, -0.5f, 1.5f);
        const rst::Vec3 target(0.0f, 0.0f, 0.0f);
        const rst::Vec3 up(0.0f, 1.0f, 0.0f);

        const rst::Mat4 V = rst::Mat4::lookAt(camPos, target, up);

        const rst::Mat4 M = rst::Mat4::identity(); // later: rotation/translation per object

        rst::RenderState state;
        state.mvp = P * V * M;
		// state.mvp = rst::Mat4::identity();
        state.flatColor = 0xFFFFFFFF; // cyan-ish

        state.depthTest = true;      
        renderer.drawMesh(fb, tri, state);
        win.present(fb);
        t += 0.016f;
    
    while (win.pumpEvents()){}
	
	}
	

    return 0;
}
