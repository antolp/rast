//include/rst/Mesh.hpp
#ifndef RST_MESH_HPP
#define RST_MESH_HPP

#include "utils/Types.hpp"
#include "math/Vec3.hpp"
#include <vector>

namespace rst {

//explicit avoids silent conversion (e.g. passing a vec3)
struct Vertex {
    Vec3    position;
    Vec3    normal;
    Color32 color;

    Vertex()
    : position(), normal(0.0f, 0.0f, 1.0f), color(0xFFFFFFFFu) {}

    Vertex(const Vec3& p, const Vec3& n, Color32 c)
    : position(p), normal(n), color(c) {}
};

//mesh has a vertex buffer and an index buffer (VBO and IBO in OpenGL)
//vertex buffer holds raw vertex data, index buffer defines how those vertices are connected into primitives 
class Mesh {
public:
	unsigned int	vCount;
    std::vector<Vertex>        vertices;
    std::vector<unsigned int>  indices; //3 per triangle

    static Mesh makeTriangle();
};

}

#endif