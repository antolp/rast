#ifndef RAST_RENDERER_HPP
#define RAST_RENDERER_HPP

#include "math/Mat4.hpp"
#include "math/Vec3.hpp"
#include "utils/Types.hpp"

namespace rst {

class Framebuffer;
class Mesh;

struct RenderState {
	Mat4    mvp;
	Color32 flatColor;
	bool    depthTest;
	bool    wireframe;
	bool    backfaceCull; 

	RenderState()
	: mvp(Mat4::identity())
	, flatColor(0xFFFF00FFu)
	, depthTest(true)
	, wireframe(false)
	, backfaceCull(false)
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

		float rOverW, gOverW, bOverW, aOverW;
	};

	static void fillColorOverW(VertexOut& o, Color32 c);

	static bool projectToScreen(VertexOut& out, const Mat4& mvp,
								const Vec3& pos,
								int w, int h);

	static void rasterTriangle(Framebuffer& fb,
							  const VertexOut& a,
							  const VertexOut& b,
							  const VertexOut& c,
							  Color32 color,
							  bool depthTest);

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
