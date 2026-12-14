#ifndef RST_OBJLOADER_HPP
#define RST_OBJLOADER_HPP

#include "Mesh.hpp"

namespace rst {

class ObjLoader
{
public:
    // Loads only:
    //  - v
    //  - f (uses only vertex index part: v, v//vn, v/vt/vn ...)
    // Ignores vt/vn/usemtl/mtllib for now.
    static bool loadSimple(const char* path, Mesh& out);

	// Loads all :
	// - v
	// - f
	// - vn
	//(uv coord from vt next up)
    static bool loadFull(const char* path, Mesh& out);

    static bool loadFullStrict(const char* path, Mesh& out);

};

} // namespace rst

#endif
