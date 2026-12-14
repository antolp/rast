#ifndef RAST_RENDERER_HPP
#define RAST_RENDERER_HPP

#include "math/Mat4.hpp"
#include "math/Vec3.hpp"
#include "utils/Types.hpp"

namespace rst {

class Framebuffer;
class Mesh;

struct RenderState {
	Mat4 mvp;
	Color32 flatColor;
	bool depthTest;

	RenderState()
	: mvp(Mat4::identity())
	, flatColor(0xFFFF00FF)
	, depthTest(true)
	{}
};

class Renderer {
public:
	Renderer();

	void drawMesh(Framebuffer& fb, const Mesh& mesh, const RenderState& state);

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
};

}

#endif
