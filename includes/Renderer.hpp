#ifndef RST_RENDERER_HPP
#define RST_RENDERER_HPP

#include "math/Mat4.hpp"
#include "math/Vec3.hpp"
#include "math/Vec2.hpp"
#include "Vertex.hpp"
#include "utils/Types.hpp"
#include "RenderConfig.hpp"

namespace rst {

class Framebuffer;
class Mesh;

struct RenderState {
	Mat4    mvp;
	Color32 flatColor;
	Uint32  flags; // RenderFlags::Bits

	RenderState()
	: mvp(Mat4::identity())
	, flatColor(0xFFFF00FFu)
	, flags(RenderFlags::DepthTest | RenderFlags::BackfaceCull)
	{}
};

class Renderer {
public:
	Renderer();

	void drawMesh(Framebuffer& fb, const Mesh& mesh, const RenderState& state);

	void drawText(Framebuffer& fb, int x, int y, const char* text,
						Color32 fg, Color32 bg);

	void drawChar(Framebuffer& fb, int x, int y, unsigned char ch,
						Color32 fg, Color32 bg);
private:

	//minimal internal structs for the pipeline
	struct VertexOut {
		float x, y;     //screen space
		float invW;     //1 / clip.w
		float zOverW;   //clip.z / clip.w  (i.e., ndcZ at the vertex)
		//normal/uv interpolation from obj file, ill write some actual computation on loading if I feel like it
		//loading more than a few millions vertices is already way too long, this wont scale  
		Vec2  uvOverW;
		Vec3  nOverW;
		

		float rOverW, gOverW, bOverW, aOverW;
	};

	//TO-DO
	//	study implementation of clip_near/clip_far per-view
	struct ClipVertex {
		Vec4 clip;   // clip-space position
		// varyings in a form i can linearly interpolate in clip space
		Vec2 uv;     // or uvOverW later
		Vec3 n;      // object/view space normal (later transform)
		Color32 color;
	};

	//not used yet
	struct ShadeParams {
		Vec3    lightDir;   // normalized, in SAME space as normals
		float   ambient;    // 0..1
		Color32 baseColor;  // what you modulate (flatColor for now)
	};


	//color
	static inline void unpackARGB(Color32 c, float& a, float& r, float& g, float& b)
	{
		a = float((c >> 24) & 255) * (1.0f / 255.0f);
		r = float((c >> 16) & 255) * (1.0f / 255.0f);
		g = float((c >>  8) & 255) * (1.0f / 255.0f);
		b = float((c      ) & 255) * (1.0f / 255.0f);
	}
	
	static inline Color32 packARGBf(float a, float r, float g, float b)
	{
		int ia = (int)(a * 255.0f + 0.5f); if (ia < 0) ia = 0; if (ia > 255) ia = 255;
		int ir = (int)(r * 255.0f + 0.5f); if (ir < 0) ir = 0; if (ir > 255) ir = 255;
		int ig = (int)(g * 255.0f + 0.5f); if (ig < 0) ig = 0; if (ig > 255) ig = 255;
		int ib = (int)(b * 255.0f + 0.5f); if (ib < 0) ib = 0; if (ib > 255) ib = 255;
		return (Color32)((ia << 24) | (ir << 16) | (ig << 8) | ib);
	}
	



	static void fillColorOverW(VertexOut& o, Color32 c);
	
	static void fillAttribsOverW(VertexOut& out, const Vertex& v);
	
	static bool projectToScreen(VertexOut& out, const Mat4& mvp,
								const Vec3& pos,
								int w, int h);


	static inline void fillUvNormalOverW(Renderer::VertexOut& o, const Vertex& v)
	{
		o.uvOverW = v.uv * o.invW;
		o.nOverW  = v.normal * o.invW; // correct for perspective interpolation
	}

	static void rasterTriangle(Framebuffer& fb,
							  const VertexOut& a,
							  const VertexOut& b,
							  const VertexOut& c,
							  Color32 color,
							  bool depthTest,
							  ShadeParams shade);

	//dispatch to avoid branch in tight loop
	typedef void (*RasterTriFn)(Framebuffer&,
								const VertexOut&,
								const VertexOut&,
								const VertexOut&,
								Color32);

	template <bool Depth>
	static void rasterTriangleFill(Framebuffer& fb,
								   const VertexOut& a,
								   const VertexOut& b,
								   const VertexOut& c,
								   Color32 color);

	template <bool Depth>
	static void rasterTriangleWire(Framebuffer& fb,
								   const VertexOut& a,
								   const VertexOut& b,
								   const VertexOut& c,
								   Color32 color);

	template <bool Depth>
	static void drawLine(Framebuffer& fb,
						 const VertexOut& p0,
						 const VertexOut& p1,
						 Color32 color);

};

}

#endif
