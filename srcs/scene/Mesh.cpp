//mesh
#include "Mesh.hpp"
#include <stdint.h>


namespace rst {

//free function osef
inline bool isTriangleListValid(const rst::Mesh& m) {
	return (m.indices.size() % 3) == 0;
}

Mesh makeBigTestMesh()
{
    Mesh m;
    m.vertices.clear();
    m.indices.clear();

    // Rough estimate: ~1600 triangles => ~4800 vertices
    m.vertices.reserve(6000);
    m.indices.reserve(6000);

    // Placeholder normal (you can compute real normals later)
    const Vec3 n(0.0f, 0.0f, 1.0f);

    struct P { float x, y, z; };

    auto colorFromXYZ = [](float x, float y, float z) -> uint32_t
    {
        // Deterministic hash so same position => same color (useful placeholder)
        auto q = [](float v) -> int { return (int)floorf(v * 100.0f + (v >= 0 ? 0.5f : -0.5f)); };

        uint32_t h = 2166136261u; // FNV-ish
        auto mix = [&](int v)
        {
            h ^= (uint32_t)v;
            h *= 16777619u;
        };

        mix(q(x)); mix(q(y)); mix(q(z));

        const uint8_t r = (uint8_t)( h        & 0xFF);
        const uint8_t g = (uint8_t)((h >>  8) & 0xFF);
        const uint8_t b = (uint8_t)((h >> 16) & 0xFF);
        return packARGB(255, r, g, b);
    };

    auto pushV = [&](float x, float y, float z)
    {
        m.vertices.push_back(Vertex(Vec3(x, y, z), n, colorFromXYZ(x, y, z)));
    };

    auto tri = [&](const P& a, const P& b, const P& c)
    {
        // 1 triangle = 3 pushed vertices
        pushV(a.x, a.y, a.z);
        pushV(b.x, b.y, b.z);
        pushV(c.x, c.y, c.z);
    };

    auto addCube = [&](const P& c, float sx, float sy, float sz)
    {
        const float hx = sx * 0.5f;
        const float hy = sy * 0.5f;
        const float hz = sz * 0.5f;

        // corners: x in {-}, y in {-}, z in {-} etc.
        const P p000{c.x - hx, c.y - hy, c.z - hz};
        const P p100{c.x + hx, c.y - hy, c.z - hz};
        const P p110{c.x + hx, c.y + hy, c.z - hz};
        const P p010{c.x - hx, c.y + hy, c.z - hz};

        const P p001{c.x - hx, c.y - hy, c.z + hz};
        const P p101{c.x + hx, c.y - hy, c.z + hz};
        const P p111{c.x + hx, c.y + hy, c.z + hz};
        const P p011{c.x - hx, c.y + hy, c.z + hz};

        // -Z face
        tri(p000, p010, p110);
        tri(p000, p110, p100);

        // +Z face
        tri(p001, p101, p111);
        tri(p001, p111, p011);

        // -X face
        tri(p000, p001, p011);
        tri(p000, p011, p010);

        // +X face
        tri(p100, p110, p111);
        tri(p100, p111, p101);

        // -Y face
        tri(p000, p100, p101);
        tri(p000, p101, p001);

        // +Y face
        tri(p010, p011, p111);
        tri(p010, p111, p110);
    };

    auto addPyramid = [&](const P& c, float sx, float sy, float sz)
    {
        // Square base centered at c, apex above.
        const float hx = sx * 0.5f;
        const float hz = sz * 0.5f;

        const P b00{c.x - hx, c.y,       c.z - hz};
        const P b10{c.x + hx, c.y,       c.z - hz};
        const P b11{c.x + hx, c.y,       c.z + hz};
        const P b01{c.x - hx, c.y,       c.z + hz};
        const P apex{c.x,     c.y + sy,  c.z};

        // Base (2 triangles) - facing downward/upward doesn't matter if you don't cull
        tri(b00, b11, b10);
        tri(b00, b01, b11);

        // Sides (4 triangles)
        tri(b00, b10, apex);
        tri(b10, b11, apex);
        tri(b11, b01, apex);
        tri(b01, b00, apex);
    };

    auto addTerrain = [&](const P& origin, float width, float depth, int nx, int nz)
    {
        // Creates (nx*nz*2) triangles
        const float dx = width / (float)nx;
        const float dz = depth / (float)nz;

        auto heightAt = [&](float x, float z) -> float
        {
            // Coherent gentle waves
            return 0.8f * sinf(x * 0.25f) * cosf(z * 0.25f);
        };

        for (int iz = 0; iz < nz; ++iz)
        {
            for (int ix = 0; ix < nx; ++ix)
            {
                const float x0 = origin.x + ix * dx;
                const float x1 = origin.x + (ix + 1) * dx;
                const float z0 = origin.z + iz * dz;
                const float z1 = origin.z + (iz + 1) * dz;

                const P p00{x0, origin.y + heightAt(x0, z0), z0};
                const P p10{x1, origin.y + heightAt(x1, z0), z0};
                const P p11{x1, origin.y + heightAt(x1, z1), z1};
                const P p01{x0, origin.y + heightAt(x0, z1), z1};

                // Two triangles per quad (consistent winding)
                tri(p00, p10, p11);
                tri(p00, p11, p01);
            }
        }
    };

    // ------------------------------------------------------------
    // 1) Terrain patch (20x20 quads => 800 triangles)
    addTerrain(P{-20.0f, -3.0f, -20.0f}, 40.0f, 40.0f, 20, 20);

    // ------------------------------------------------------------
    // 2) "City" of cubes: 8x8 blocks => 64 cubes => 768 triangles
    // Placed roughly on top of the terrain, with varying footprint and height.
    {
        const float startX = -14.0f;
        const float startZ = -14.0f;
        const float step   = 4.0f;

        for (int gz = 0; gz < 8; ++gz)
        {
            for (int gx = 0; gx < 8; ++gx)
            {
                const float x = startX + gx * step;
                const float z = startZ + gz * step;

                // Vary sizes smoothly (coherent, not random chaos)
                const float w = 1.0f + 0.6f * (0.5f + 0.5f * sinf(x * 0.35f));
                const float d = 1.0f + 0.6f * (0.5f + 0.5f * cosf(z * 0.35f));
                const float h = 0.8f + 3.5f * (0.5f + 0.5f * sinf((x + z) * 0.22f));

                // Lift them a bit so they sit above the terrain baseline
                const float y = -1.8f + 0.2f * sinf(x * 0.25f) * cosf(z * 0.25f) + (h * 0.5f);

                addCube(P{x, y, z}, w, h, d);
            }
        }
    }

    // ------------------------------------------------------------
    // 3) Ring of pyramids around the center: 12 pyramids => 72 triangles
    {
        const float radius = 12.0f;
        const int   count  = 12;

        for (int i = 0; i < count; ++i)
        {
            const float t = (6.2831853f * (float)i) / (float)count;
            const float x = cosf(t) * radius;
            const float z = sinf(t) * radius;

            const float base = 1.5f + 0.5f * sinf(t * 3.0f);
            const float tall = 2.5f + 1.0f * cosf(t * 2.0f);

            addPyramid(P{x, -2.4f, z}, base, tall, base);
        }
    }

    // ------------------------------------------------------------
    // Build a trivial index buffer (0..vertexCount-1), as requested:
    const unsigned int vertices_count = (unsigned int)m.vertices.size();

    for (std::vector<unsigned int>::value_type i = 0; i < vertices_count; i++){
        m.indices.push_back(i);
    }

    return m;
}


Mesh Mesh::makeTriangle()
{
	return makeBigTestMesh();
}

}



// INTERP INCONCISTANT :
// to reproduce : look at triangle from +X at a steep angle, then from -X at steep angle
// +X should give you more green, -X should give more green

	// const Vec3 n(0.0f, 0.0f, 1.0f);
	// m.vertices.push_back(Vertex(Vec3(-0.5f, -0.5f, 0.0f), n, packARGB(255, 255,   0,   0))); //red
	// m.vertices.push_back(Vertex(Vec3( 1.5f, -0.5f, 0.0f), n, packARGB(255,   0, 255,   0))); //green
	// m.vertices.push_back(Vertex(Vec3( 1.5f,  0.5f, 0.0f), n, packARGB(255,   0,   0, 255))); //blue
