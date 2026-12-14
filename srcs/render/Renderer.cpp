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

#include <cmath> // std::fabs, std::floor

static inline int iround(float v)
{
    // pixel center rounding; fine for screen coords
    return (int)std::floor(v + 0.5f);
}

template <bool Depth>
void Renderer::drawLine(Framebuffer& fb,
                        const VertexOut& p0,
                        const VertexOut& p1,
                        Color32 color)
{
    const float x0 = p0.x, y0 = p0.y;
    const float x1 = p1.x, y1 = p1.y;

    // IMPORTANT: in your pipeline zOverW currently stores ndcZ (z/w) at the vertex.
    const float z0 = p0.zOverW;
    const float z1 = p1.zOverW;

    const float dx = x1 - x0;
    const float dy = y1 - y0;

    const float adx = (float)std::fabs(dx);
    const float ady = (float)std::fabs(dy);
    const int steps = (int)( (adx > ady ? adx : ady) + 0.5f );

    if (steps <= 0)
    {
        const int x = iround(x0);
        const int y = iround(y0);
        const float z01 = (z0 * 0.5f + 0.5f);
        if (Depth) fb.depthTestAndWrite(x, y, z01, color);
        else       fb.setPixel(x, y, color);
        return;
    }

    const float invSteps = 1.0f / (float)steps;

    for (int i = 0; i <= steps; ++i)
    {
        const float t = (float)i * invSteps;

        const int x = iround(x0 + dx * t);
        const int y = iround(y0 + dy * t);

        const float ndcZ = z0 + (z1 - z0) * t;
        const float z01  = ndcZ * 0.5f + 0.5f;

        if (Depth) fb.depthTestAndWrite(x, y, z01, color);
        else       fb.setPixel(x, y, color);
    }
}

template <bool Depth>
void Renderer::rasterTriangleWire(Framebuffer& fb,
                                  const VertexOut& a,
                                  const VertexOut& b,
                                  const VertexOut& c,
                                  Color32 color)
{
    drawLine<Depth>(fb, a, b, color);
    drawLine<Depth>(fb, b, c, color);
    drawLine<Depth>(fb, c, a, color);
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

		//for now, if any vertex ends up behind the camera (w <= 0),
		//skip the triangle (proper fix later: near-plane clipping)
		if (!projectToScreen(a, state.mvp, va.position, w, h)) continue;
		if (!projectToScreen(b, state.mvp, vb.position, w, h)) continue;
		if (!projectToScreen(c, state.mvp, vc.position, w, h)) continue;

		//pixel color interpolation from barycentrics
		// ISSUE, NOT CONCISTANT, written value depends on incidence angle see Mesh.cpp eof 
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

	//Avoid division explosions (and behind camera issues).
	//Proper clipping later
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

} //namespace rst