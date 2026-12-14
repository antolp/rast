//Renderer.cpp
#include "Renderer.hpp"
#include "Framebuffer.hpp"
#include "Mesh.hpp"
#include "math/Vec4.hpp"
#include <iostream>
#include <iomanip>
#include <algorithm> //std::min/max, std::swap
#include <cmath>     //floorf/ceilf (or floor/ceil), fabs, sqrt

namespace rst {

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

Renderer::Renderer() {}

void Renderer::fillColorOverW(VertexOut& o, Color32 c)
{
	//??
    const float a = float((c >> 24) & 0xFF);
    const float r = float((c >> 16) & 0xFF);
    const float g = float((c >>  8) & 0xFF);
    const float b = float((c >>  0) & 0xFF);

    o.aOverW = a * o.invW;
    o.rOverW = r * o.invW;
    o.gOverW = g * o.invW;
    o.bOverW = b * o.invW;
}

void Renderer::drawMesh(Framebuffer& fb, const Mesh& mesh, const RenderState& state)
{
	const int w = fb.width();
	const int h = fb.height();

	const std::vector<unsigned int>& idx = mesh.indices;
	const std::vector<Vertex>& vtx = mesh.vertices;

	for (size_t i = 0; i + 2 < idx.size(); i += 3)
	{
		const Vertex& va = vtx[idx[i + 0]];
		const Vertex& vb = vtx[idx[i + 1]];
		const Vertex& vc = vtx[idx[i + 2]];

		VertexOut a, b, c;


		//Day-1 stability rule: if any vertex ends up behind the camera (w <= 0),
		//skip the triangle. Proper fix later: near-plane clipping.
		if (!projectToScreen(a, state.mvp, va.position, w, h)) continue;
		if (!projectToScreen(b, state.mvp, vb.position, w, h)) continue;
		if (!projectToScreen(c, state.mvp, vc.position, w, h)) continue;

		//pixel color interpolation from barycentrics
		// ISSUE, NOT CONCISTANT, written value depends on incidence angle
		fillColorOverW(a, va.color);
		fillColorOverW(b, vb.color);
		fillColorOverW(c, vc.color);

		rasterTriangle(fb, a, b, c, state.flatColor, state.depthTest);

	}
}


bool Renderer::projectToScreen(VertexOut& out, const Mat4& mvp,
							   const Vec3& pos, int w, int h)
{
	const Vec4 clip = mvp * Vec4(pos.x, pos.y, pos.z, 1.0f);

	//Avoid division explosions (and “behind camera” issues).
	//Proper clipping comes later.
	const float eps = 1e-6f;
	if (clip.w <= eps)
	    return false;

	// std::cout << "clip.w : " << clip.w << "\n"; 

	const float invW = 1.0f / clip.w;
	const float ndcX = clip.x * invW;
	const float ndcY = clip.y * invW;
	const float ndcZ = clip.z * invW; //OpenGL NDC z in [-1, +1]

	//Viewport mapping:
	//NDC x,y in [-1,1]
	//Screen x in [0..w-1], y in [0..h-1] with Y down (SDL)
	out.x = (ndcX * 0.5f + 0.5f) * float(w - 1);
	out.y = (1.0f - (ndcY * 0.5f + 0.5f)) * float(h - 1);

	out.invW   = invW;
	out.zOverW = ndcZ; //== clip.z * invW

	return true;
}

void Renderer::rasterTriangle(Framebuffer& fb,
							  const VertexOut& A0,
							  const VertexOut& B0,
							  const VertexOut& C0,
							  Color32 color,
							  bool depthTest)
{
	//Make local copies so we can swap for consistent winding.
	VertexOut a = A0, b = B0, c = C0;
	//Signed area in screen space
	float area = edgeFunc(a.x, a.y, b.x, b.y, c.x, c.y);
	if (area == 0.0f)
	{

		// std::cout << "coucou !\n";
		return;
	}

	//Enforce CCW area > 0 so inside test is w>=0.
	//Later backface culling instead of swapping.
	if (area < 0.0f)
	{
		std::swap(b, c);
		area = -area;
	}

	const float invArea = 1.0f / area;

	//Compute pixel bounding box (tight enough for now)
	float minXf = std::min(a.x, std::min(b.x, c.x));
	float minYf = std::min(a.y, std::min(b.y, c.y));
	float maxXf = std::max(a.x, std::max(b.x, c.x));
	float maxYf = std::max(a.y, std::max(b.y, c.y));

	int minX = (int)std::floor(minXf);
	int minY = (int)std::floor(minYf);
	int maxX = (int)std::ceil (maxXf) - 1;
	int maxY = (int)std::ceil (maxYf) - 1;

	//Clamp to framebuffer
	if (minX < 0) minX = 0;
	if (minY < 0) minY = 0;
	if (maxX >= fb.width())  maxX = fb.width()  - 1;
	if (maxY >= fb.height()) maxY = fb.height() - 1;

	if (minX > maxX || minY > maxY)
		return;

	//Edge equations for the 3 half-spaces:
	//w0 = E(b,c,p) -> weight for vertex a
	//w1 = E(c,a,p) -> weight for vertex b
	//w2 = E(a,b,p) -> weight for vertex c
	EdgeEq e0(b.x, b.y, c.x, c.y);
	EdgeEq e1(c.x, c.y, a.x, a.y);
	EdgeEq e2(a.x, a.y, b.x, b.y);

	//Evaluate at top-left pixel center
	const float startX = float(minX) + 0.5f;
	const float startY = float(minY) + 0.5f;

	float w0_row = e0.eval(startX, startY);
	float w1_row = e1.eval(startX, startY);
	float w2_row = e2.eval(startX, startY);

	//DEBUG
	// {
	// 	std::cout	<< "a=(" << a.x << "," << a.y << ") "
	// 				<< "b=(" << b.x << "," << b.y << ") "
	// 				<< "c=(" << c.x << "," << c.y << ")\n";
	// 	std::cout << "area(edgeFunc a,b,c) = " << area << "\n";
		
	// 	const float px = (a.x + b.x + c.x) / 3.0f;
	// 	const float py = (a.y + b.y + c.y) / 3.0f; // centroid: guaranteed inside for non-degenerate tri
		
	// 	const float w0_eq = e0.eval(px, py);
	// 	const float w1_eq = e1.eval(px, py);
	// 	const float w2_eq = e2.eval(px, py);
		
	// 	const float w0_fn = edgeFunc(b.x,b.y, c.x,c.y, px,py);
	// 	const float w1_fn = edgeFunc(c.x,c.y, a.x,a.y, px,py);
	// 	const float w2_fn = edgeFunc(a.x,a.y, b.x,b.y, px,py);
		
	// 	std::cout << "centroid p=(" << px << "," << py << ")\n";
	// 	std::cout << "EdgeEq:   w0=" << w0_eq << " w1=" << w1_eq << " w2=" << w2_eq << "\n";
	// 	std::cout << "edgeFunc: w0=" << w0_fn << " w1=" << w1_fn << " w2=" << w2_fn << "\n";
	// }

	long long unsigned int idx;

	//Loop over pixels
	for (int y = minY; y <= maxY; ++y)
	{
		float w0 = w0_row;
		float w1 = w1_row;
		float w2 = w2_row;

		for (int x = minX; x <= maxX; ++x)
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

				const float ndcZ = zOverW_p;// / invW_p;
				const float z01  = ndcZ * 0.5f + 0.5f;

				// //COLOR INTERPOLATION
				const float aOverW_p = (w0*a.aOverW + w1*b.aOverW + w2*c.aOverW) * invArea;
				const float rOverW_p = (w0*a.rOverW + w1*b.rOverW + w2*c.rOverW) * invArea;
				const float gOverW_p = (w0*a.gOverW + w1*b.gOverW + w2*c.gOverW) * invArea;
				const float bOverW_p = (w0*a.bOverW + w1*b.bOverW + w2*c.bOverW) * invArea;

				const float a_f = aOverW_p / invW_p;
				const float r_f = rOverW_p / invW_p;
				const float g_f = gOverW_p / invW_p;
				const float b_f = bOverW_p / invW_p;

				//clamp to 0 - 255
				int A = (int)(a_f + 0.5f); if (A < 0) A = 0; if (A > 255) A = 255;
				int R = (int)(r_f + 0.5f); if (R < 0) R = 0; if (R > 255) R = 255;
				int G = (int)(g_f + 0.5f); if (G < 0) G = 0; if (G > 255) G = 255;
				int B = (int)(b_f + 0.5f); if (B < 0) B = 0; if (B > 255) B = 255;

				const Color32 interp = (Color32)((A<<24) | (R<<16) | (G<<8) | (B));


				if (!depthTest)
				{
					fb.setPixel(x, y, color);
				}
				else
				{
					fb.depthTestAndWrite(x, y, z01, interp);
					//I NEED AN INDEX
					//idx = y*w_ + minX (once per row), then idx++ (once per pixel)
					// fb.depthTestAndWriteUnchecked(x, y, interp);

				}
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

} //namespace rst