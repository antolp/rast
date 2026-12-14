//Renderer.cpp
#include "Renderer.hpp"
#include "Vertex.hpp"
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

void rst::Renderer::fillAttribsOverW(VertexOut& out, const Vertex& v)
{
    // out.invW must already be set by projectToScreen()
    out.uvOverW = v.uv * out.invW;
    out.nOverW  = v.normal * out.invW; // normalize later per pixel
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





static inline float edgeFunc(float ax, float ay, float bx, float by, float px, float py)
{
	return (px - ax) * (by - ay) - (py - ay) * (bx - ax);
}

void Renderer::drawMesh(Framebuffer& fb, const Mesh& mesh, const RenderState& state)
{
	const int w = fb.width();
	const int h = fb.height();

	const std::vector<unsigned int>& idx = mesh.indices;
	const std::vector<Vertex>& vtx = mesh.vertices;

	const bool depth = hasFlag(state.flags, RenderFlags::DepthTest);
	const bool wire  = hasFlag(state.flags, RenderFlags::Wireframe);

	// ---- DISPATCH (once) ----
	RasterTriFn rasterFn = 0;

	if (wire)
	{
		// std::cout << "fvcsoiwashiotsahokjshg\n\n";
		rasterFn = depth
			? &Renderer::rasterTriangleWire<true>
			: &Renderer::rasterTriangleWire<false>;
	}
	else
	{
		rasterFn = depth
			? &Renderer::rasterTriangleFill<true>
			: &Renderer::rasterTriangleFill<false>;
	}
// }

//
	// Wireframe doesn’t need per-vertex color interpolation (for now)
	// const bool needVertexColor = !wire;
	const bool needVertexColor = 1;
	for (size_t i = 0; i + 2 < idx.size(); i += 3)
	{
		const Vertex& va = vtx[idx[i + 0]];
		const Vertex& vb = vtx[idx[i + 1]];
		const Vertex& vc = vtx[idx[i + 2]];

		VertexOut a, b, c;

		if (!projectToScreen(a, state.mvp, va.position, w, h)) continue;
		if (!projectToScreen(b, state.mvp, vb.position, w, h)) continue;
		if (!projectToScreen(c, state.mvp, vc.position, w, h)) continue;

		a.nOverW  = va.normal * a.invW;
		b.nOverW  = vb.normal * b.invW;
		c.nOverW  = vc.normal * c.invW;

		// // (optional, for later textures)
		// a.uvOverW = va.uv * a.invW;
		// b.uvOverW = vb.uv * b.invW;
		// c.uvOverW = vc.uv * c.invW;

		// // (UV too, if you want it ready)
		// a.uvOverW = va.uv * a.invW;
		// b.uvOverW = vb.uv * b.invW;
		// c.uvOverW = vc.uv * c.invW;
		
		fillUvNormalOverW(a, va);
		fillUvNormalOverW(b, vb);
		fillUvNormalOverW(c, vc);
		// if (state.backfaceCull)
		// {
		    const float area = edgeFunc(a.x, a.y, b.x, b.y, c.x, c.y);
		    if (area <= 0.0f) continue;
		// }

		if (needVertexColor)
		{
			fillColorOverW(a, va.color);
			fillColorOverW(b, vb.color);
			fillColorOverW(c, vc.color);
		}

		fillAttribsOverW(a, va);
		fillAttribsOverW(b, vb);
		fillAttribsOverW(c, vc);


		rasterFn(fb, a, b, c, state.flatColor);
	}
}


// void Renderer::drawMesh(Framebuffer& fb, const Mesh& mesh, const RenderState& state)
// {
// 	const int w = fb.width();
// 	const int h = fb.height();

// 	const std::vector<unsigned int>& idx = mesh.indices;
// 	const std::vector<Vertex>& vtx = mesh.vertices;

// 	for (size_t i = 0; i + 2 < idx.size(); i += 3)
// 	{
// 		const Vertex& va = vtx[idx[i + 0]];
// 		const Vertex& vb = vtx[idx[i + 1]];
// 		const Vertex& vc = vtx[idx[i + 2]];

// 		VertexOut a, b, c;

// 		//for now, if any vertex ends up behind the camera (w <= 0),
// 		//skip the triangle (proper fix later: near-plane clipping)
// 		if (!projectToScreen(a, state.mvp, va.position, w, h)) continue;
// 		if (!projectToScreen(b, state.mvp, vb.position, w, h)) continue;
// 		if (!projectToScreen(c, state.mvp, vc.position, w, h)) continue;

// 		//pixel color interpolation from barycentrics
// 		// ISSUE, NOT CONCISTANT, written value depends on incidence angle see Mesh.cpp eof 
// 		fillColorOverW(a, va.color);
// 		fillColorOverW(b, vb.color);
// 		fillColorOverW(c, vc.color);

// 		rasterTriangle(fb, a, b, c, state.flatColor, state.depthTest);
// 	}
// }

//world to screen space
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