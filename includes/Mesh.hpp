
#ifndef RST_MESH_HPP
#define RST_MESH_HPP

#include <vector>
#include "Vertex.hpp"
#include "math/Vec3.hpp"
#include "math/Vec2.hpp"
#include "utils/Types.hpp"
#include "Vertex.hpp"

namespace rst {

class Mesh {
public:
    std::vector<Vertex> vertices;
    std::vector<unsigned int> indices; // triangle list, size multiple of 3

    static Mesh makeTriangle();
};

} // namespace rast

#endif
