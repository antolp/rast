#include "Renderer.hpp"
#include "Framebuffer.hpp"
#include "utils/font8x8_basic.h"
// #include "utils/font8x8_hiragana.h"
// #include "utils/font8x8_box.h"
// #include "utils/font8x8_block.h"
// #include "utils/font8x8_greek.h"



namespace rst {

static const int kGlyphW = 8;
static const int kGlyphH = 16; // we double 8x8 rows -> 8x16

void Renderer::drawChar(Framebuffer& fb, int x, int y, unsigned char ch,
                        Color32 fg, Color32 bg)
{
    const int W = fb.width();
    const int H = fb.height();
    Color32* pixels = fb.colorData();
    if (!pixels) return;

    // Optional: map non-printables to '?'
    if (ch < 32 || ch > 126) ch = (unsigned char)'?';

    // Trivial reject (fully off-screen)
    if (x >= W || y >= H || x + kGlyphW <= 0 || y + kGlyphH <= 0) return;

    const unsigned char* glyph =  font8x8_basic[ch]; // 8 rows

    for (int row = 0; row < 8; ++row)
    {
        const unsigned char bits = glyph[row];

        // Double each row to get 8x16
        for (int ry = 0; ry < 2; ++ry)
        {
            const int yy = y + row * 2 + ry;
            if ((unsigned)yy >= (unsigned)H) continue;

            Color32* scan = pixels + yy * W;

            // 1) Fill background cell (clipped)
            int x0 = x;       if (x0 < 0) x0 = 0;
            int x1 = x + 8;   if (x1 > W) x1 = W;
            for (int xx = x0; xx < x1; ++xx)
                scan[xx] = bg;

            // 2) Draw foreground where bits are set
            if (bits == 0) continue;

            // NOTE: font8x8_basic uses LSB as leftmost pixel in the row :contentReference[oaicite:2]{index=2}
            for (int col = 0; col < 8; ++col)
            {
                if (bits & (1u << col))
                {
                    const int xx = x + col;
                    if ((unsigned)xx < (unsigned)W)
                        scan[xx] = fg;
                }
            }
        }
    }
}

void Renderer::drawText(Framebuffer& fb, int x, int y, const char* text,
                        Color32 fg, Color32 bg)
{
    if (!text) return;

    const int startX = x;
    int cx = x;
    int cy = y;

    for (const unsigned char* p = (const unsigned char*)text; *p; ++p)
    {
        const unsigned char c = *p;

        if (c == '\n') { cx = startX; cy += kGlyphH; continue; }
        if (c == '\t') { cx += kGlyphW * 4; continue; }

        drawChar(fb, cx, cy, c, fg, bg);
        cx += kGlyphW;
    }
}

}