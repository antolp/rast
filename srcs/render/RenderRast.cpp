//Renderer.cpp
#include "Renderer.hpp"
#include "Framebuffer.hpp"
#include "Mesh.hpp"
#include "math/Vec4.hpp"


static inline float edgeFunc(float ax, float ay, float bx, float by, float px, float py)
{
	return (px - ax) * (by - ay) - (py - ay) * (bx - ax);
}

struct EdgeEq
{
    //E(x,y) = A*x + B*y + C
    float A, B, C;

    EdgeEq(float ax, float ay, float bx, float by)
    {
        A = by - ay;
        B = ax - bx;
        C = ay * bx - ax * by;
    }

    float eval(float x, float y) const { return A * x + B * y + C; }
};

namespace rst {





//compile-time evaluation of different branches, avoids evaluation on
//tight loops (pixels)
//this genuinely improves the framerate i love it
//though not much on -O2, -O3 aggressive clang opti
template <bool Depth>
void Renderer::rasterTriangleFill(Framebuffer& fb,
                                  const VertexOut& A0,
                                  const VertexOut& B0,
                                  const VertexOut& C0,
                                  Color32 color)
{
	//local copies so we can swap for consistent winding.
	VertexOut a = A0, b = B0, c = C0;

	//Signed area in screen space
	float area = edgeFunc(a.x, a.y, b.x, b.y, c.x, c.y);
	if (area == 0.0f)
	{
		// std::cout << "no !\n";
		return;
	}

	//enforce CCW area > 0 so inside test is w>=0
	//TO-DO : later backface culling instead of swapping
	if (area < 0.0f)
	{
		std::swap(b, c);
		area = -area;
	}

	const float invArea = 1.0f / area;

	//pixel bounding box
	//TO-DO : tighter maybe port AABB from rt
	float minXf = std::min(a.x, std::min(b.x, c.x));
	float minYf = std::min(a.y, std::min(b.y, c.y));
	float maxXf = std::max(a.x, std::max(b.x, c.x));
	float maxYf = std::max(a.y, std::max(b.y, c.y));

	int minX = (int)std::floor(minXf);
	int minY = (int)std::floor(minYf);
	int maxX = (int)std::ceil (maxXf) - 1;
	int maxY = (int)std::ceil (maxYf) - 1;

	//clamp to framebuffer
	if (minX < 0) minX = 0;
	if (minY < 0) minY = 0;
	if (maxX >= fb.width())  maxX = fb.width()  - 1;
	if (maxY >= fb.height()) maxY = fb.height() - 1;

	if (minX > maxX || minY > maxY)
		return;

	//edge equations for the 3 half-spaces:
	//w0 = E(b,c,p) -> weight for vertex a
	//w1 = E(c,a,p) -> weight for vertex b
	//w2 = E(a,b,p) -> weight for vertex c
	EdgeEq e0(b.x, b.y, c.x, c.y);
	EdgeEq e1(c.x, c.y, a.x, a.y);
	EdgeEq e2(a.x, a.y, b.x, b.y);

	//evaluate at top-left pixel center
	const float startX = float(minX) + 0.5f;
	const float startY = float(minY) + 0.5f;

	float w0_row = e0.eval(startX, startY);
	float w1_row = e1.eval(startX, startY);
	float w2_row = e2.eval(startX, startY);

	int idx;

	//Loop over pixels
	for (int y = minY; y <= maxY; ++y)
	{
		float w0 = w0_row;
		float w1 = w1_row;
		float w2 = w2_row;

		// index of (minX, y) in row-major layout
		idx = y * fb.width() + minX;

		for (int x = minX; x <= maxX; ++x, ++idx)
		{
			if (w0 >= 0.0f && w1 >= 0.0f && w2 >= 0.0f)
			{
				//Perspective-correct depth:
				//invW_p    = (w0*invW_a + w1*invW_b + w2*invW_c) / area
				//zOverW_p  = (w0*zOverW_a + w1*zOverW_b + w2*zOverW_c) / area
				//ndcZ_p    = zOverW_p / invW_p
				const float invW_p =
					(w0 * a.invW + w1 * b.invW + w2 * c.invW) * invArea;

				//invW_p should never be 0 for valid triangles
				const float zOverW_p =
					(w0 * a.zOverW + w1 * b.zOverW + w2 * c.zOverW) * invArea;

				
				const float ndcZ = zOverW_p;
				const float z01  = ndcZ * 0.5f + 0.5f;







				
				// --- light (for now: constant directional light) ---
				const Vec3 L = Vec3(0.3f, 1.0f, 0.2f).normalized();
				const float ambient = 0.15f;

				// --- base color from the function argument 'color' ---
				const int baseA8 = (int)((color >> 24) & 255u);
				const int baseR8 = (int)((color >> 16) & 255u);
				const int baseG8 = (int)((color >>  8) & 255u);
				const int baseB8 = (int)((color      ) & 255u);

				// ... inside your pixel loop, after inside-test ...

				// // invW_p already computed by you:
				// const float invW_p =
				// 	(w0 * a.invW + w1 * b.invW + w2 * c.invW) * invArea;

				// z01 already computed by you (using ndcZ):
				// const float z01 = ...

				// Perspective-correct normal
				const Vec3 nOverW_p =
					(a.nOverW * w0 + b.nOverW * w1 + c.nOverW * w2) * invArea;

				Vec3 n = nOverW_p * (1.0f / invW_p);

				// normalize
				const float nlsq = n.lengthSquared();
				if (nlsq > 1e-20f) n = n * (1.0f / std::sqrt(nlsq));
				else n = Vec3(0.f, 0.f, 1.f);

				// Lambert
				float ndotl = n.dot(L);
				if (ndotl < 0.0f) ndotl = 0.0f;

				float intensity = ambient + (1.0f - ambient) * ndotl;
				if (intensity > 1.0f) intensity = 1.0f;


				
				// Modulate base color (keep alpha)
				int r8 = (int)((float)baseR8 * intensity + 0.5f);
				int g8 = (int)((float)baseG8 * intensity + 0.5f);
				int b8 = (int)((float)baseB8 * intensity + 0.5f);

				if (r8 < 0) r8 = 0; if (r8 > 255) r8 = 255;
				if (g8 < 0) g8 = 0; if (g8 > 255) g8 = 255;
				if (b8 < 0) b8 = 0; if (b8 > 255) b8 = 255;

				int I8 = (int)(intensity * 255.0f + 0.5f);
				if (I8 < 0) I8 = 0; if (I8 > 255) I8 = 255;		

				const Color32 shaded = (Color32)(0xFF000000u | (I8 << 16) | (I8 << 8) | I8);

				// //COLOR INTERPOLATION
				// const float aOverW_p = (w0*a.aOverW + w1*b.aOverW + w2*c.aOverW) * invArea;
				// const float rOverW_p = (w0*a.rOverW + w1*b.rOverW + w2*c.rOverW) * invArea;
				// const float gOverW_p = (w0*a.gOverW + w1*b.gOverW + w2*c.gOverW) * invArea;
				// const float bOverW_p = (w0*a.bOverW + w1*b.bOverW + w2*c.bOverW) * invArea;

				// const float a_f = aOverW_p / invW_p;
				// const float r_f = rOverW_p / invW_p;
				// const float g_f = gOverW_p / invW_p;
				// const float b_f = bOverW_p / invW_p;

				// //clamp to 0 - 255
				// int A = (int)(a_f + 0.5f); if (A < 0) A = 0; if (A > 255) A = 255;
				// int R = (int)(r_f + 0.5f); if (R < 0) R = 0; if (R > 255) R = 255;
				// int G = (int)(g_f + 0.5f); if (G < 0) G = 0; if (G > 255) G = 255;
				// int B = (int)(b_f + 0.5f); if (B < 0) B = 0; if (B > 255) B = 255;

				// const Color32 interp = (Color32)((A<<24) | (R<<16) | (G<<8) | (B));


				// Now write shaded (NOT 'I')
				if (Depth) fb.depthTestAndWriteUnchecked(idx, z01, shaded);
				else       fb.setPixel(x, y, shaded);

			}

			//Step one pixel to the right
			w0 += e0.A;
			w1 += e1.A;
			w2 += e2.A;
		}

		//Step one row down
		w0_row += e0.B;
		w1_row += e1.B;
		w2_row += e2.B;
	}
}

void Renderer::rasterTriangle(Framebuffer& fb,
                              const VertexOut& a,
                              const VertexOut& b,
                              const VertexOut& c,
                              Color32 color,
                              bool depthTest,
							  ShadeParams shade)
{
    if (depthTest) rasterTriangleFill<true>(fb, a, b, c, color);
    else           rasterTriangleFill<false>(fb, a, b, c, color);
}


}

// Explicit instantiations so the linker can find them:
template void rst::Renderer::rasterTriangleFill<false>(
    rst::Framebuffer&,
    const rst::Renderer::VertexOut&,
    const rst::Renderer::VertexOut&,
    const rst::Renderer::VertexOut&,
    rst::Color32
);

template void rst::Renderer::rasterTriangleFill<true>(
    rst::Framebuffer&,
    const rst::Renderer::VertexOut&,
    const rst::Renderer::VertexOut&,
    const rst::Renderer::VertexOut&,
    rst::Color32
);
