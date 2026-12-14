#ifndef RST_VERTEX_HPP
#define RST_VERTEX_HPP

#include "math/Mat4.hpp"
#include "math/Vec3.hpp"
#include "math/Vec2.hpp"
#include "utils/Types.hpp"
	
namespace rst {

	struct Vertex {
	    Vec3    position;
	    Vec3    normal;
	    Vec2    uv;
	    Color32 color;
		
	    Vertex()
	    : position()
	    , normal(0.f, 0.f, 1.f)
	    , uv(0.f, 0.f)
	    , color(0xFFFFFFFFu)
	    {}
		
	    Vertex(const Vec3& p, const Vec3& n, const Vec2& uv_, Color32 c)
	    : position(p), normal(n), uv(uv_), color(c)
	    {}
	};
}

#endif