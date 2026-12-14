//mesh
#include "Mesh.hpp"
#include <stdint.h>


namespace rst {

//free function osef
inline bool isTriangleListValid(const rst::Mesh& m) {
	return (m.indices.size() % 3) == 0;
}

Mesh Mesh::makeTriangle()
{
	Mesh m;

	// winding rule : counter-clockwise when viewed from +Z looking toward the origin
	// (PTSD from raytracing/mapping triangles without establishing this rule beforehand ahah)

	// m.vertices.reserve(3);
	// m.indices.reserve(3);

	// //A simple triangle centered-ish around the origin on the XY plane (z=0).
	// //With a typical camera looking toward -Z, and a view translation like (0,0,-2.5),
	// //
	// //will eventually test with a cube before implementing a (copy pasting my) .obj parser

	// //once color are interpolated, verifies instantly if  rasterization is correct (nice debug tool).
	// //normal here +Z
	// const Vec3 n(0.0f, 0.0f, 1.0f);
	// m.vertices.push_back(Vertex(Vec3(-0.5f, -0.5f, 0.0f), n, packARGB(255, 255,   0,   0))); //red
	// m.vertices.push_back(Vertex(Vec3( 1.5f, -0.5f, 0.0f), n, packARGB(255,   0, 255,   0))); //green
	// m.vertices.push_back(Vertex(Vec3( 1.5f,  0.5f, 0.0f), n, packARGB(255,   0,   0, 255))); //blue

	// m.indices.push_back(0);
	// m.indices.push_back(1);
	// m.indices.push_back(2);

// Cube vertices copied 1:1 from the OpenGL array, but pushed into your Vertex buffer.
// Indices intentionally ignored.

m.vertices.clear();
m.vertices.reserve(36);
m.indices.reserve(36);

// Placeholder normal (you can compute per-face normals later if you want)
const Vec3 n(0.0f, 0.0f, 1.0f);

// Deterministic "random-ish" color from position so identical positions share the same color.
auto colorFromPos = [](const Vec3& p) -> uint32_t
{
	// Values are only -1 or +1 here, so this yields 8 consistent corner colors.
	const uint8_t r = (p.x > 0.0f) ? 220 : 40;
	const uint8_t g = (p.y > 0.0f) ? 220 : 40;
	const uint8_t b = (p.z > 0.0f) ? 220 : 40;
	return packARGB(255, r, g, b);
};
 
auto pushV = [&](float x, float y, float z)
{
	const Vec3 p(x, y, z);
	m.vertices.push_back(Vertex(p, n, colorFromPos(p)));
};

// //TEST
pushV(2.0f, -1.0f, -1.0f);
pushV(2.0f, -1.0f,  1.0f);
pushV(2.0f,  1.0f,  1.0f);

pushV(2.0f, -1.0f, -1.0f);
pushV(2.0f,  1.0f, -1.0f);
pushV(2.0f,  1.0f,  1.0f);


// triangle 1 : begin
pushV(-1.0f, -1.0f, -1.0f);
pushV(-1.0f, -1.0f,  1.0f);
pushV(-1.0f,  1.0f,  1.0f);
// triangle 1 : end

// triangle 2 : begin
pushV( 1.0f,  1.0f, -1.0f);
pushV(-1.0f, -1.0f, -1.0f);
pushV(-1.0f,  1.0f, -1.0f);
// triangle 2 : end

pushV( 1.0f, -1.0f,  1.0f);
pushV(-1.0f, -1.0f, -1.0f);
pushV( 1.0f, -1.0f, -1.0f);

pushV( 1.0f,  1.0f, -1.0f);
pushV( 1.0f, -1.0f, -1.0f);
pushV(-1.0f, -1.0f, -1.0f);

pushV(-1.0f, -1.0f, -1.0f);
pushV(-1.0f,  1.0f,  1.0f);
pushV(-1.0f,  1.0f, -1.0f);

pushV( 1.0f, -1.0f,  1.0f);
pushV(-1.0f, -1.0f,  1.0f);
pushV(-1.0f, -1.0f, -1.0f);

pushV(-1.0f,  1.0f,  1.0f);
pushV(-1.0f, -1.0f,  1.0f);
pushV( 1.0f, -1.0f,  1.0f);

pushV( 1.0f,  1.0f,  1.0f);
pushV( 1.0f, -1.0f, -1.0f);
pushV( 1.0f,  1.0f, -1.0f);

pushV( 1.0f, -1.0f, -1.0f);
pushV( 1.0f,  1.0f,  1.0f);
pushV( 1.0f, -1.0f,  1.0f);

pushV( 1.0f,  1.0f,  1.0f);
pushV( 1.0f,  1.0f, -1.0f);
pushV(-1.0f,  1.0f, -1.0f);

pushV( 1.0f,  1.0f,  1.0f);
pushV(-1.0f,  1.0f, -1.0f);
pushV(-1.0f,  1.0f,  1.0f);

pushV( 1.0f,  1.0f,  1.0f);
pushV(-1.0f,  1.0f,  1.0f);
pushV( 1.0f, -1.0f,  1.0f);


	for (std::vector<unsigned int>::value_type i = 0; i < 42; i++){
		m.indices.push_back(i);
	}


	// m.indices.push_back(0);
	// m.indices.push_back(1);
	// m.indices.push_back(2);

	// m.indices.push_back(3);
	// m.indices.push_back(4);
	// m.indices.push_back(5);

	// m.indices.push_back(6);
	// m.indices.push_back(7);
	// m.indices.push_back(8);

	// m.indices.push_back(9);
	// m.indices.push_back(10);
	// m.indices.push_back(11);

	// m.indices.push_back(12);
	// m.indices.push_back(13);
	// m.indices.push_back(14);

	// m.indices.push_back(15);
	// m.indices.push_back(16);
	// m.indices.push_back(17);

	// m.indices.push_back(18);
	// m.indices.push_back(19);
	// m.indices.push_back(20);

	// m.indices.push_back(21);
	// m.indices.push_back(22);
	// m.indices.push_back(23);

	// m.indices.push_back(24);
	// m.indices.push_back(22);
	// m.indices.push_back(23);

	// m.indices.push_back(25);
	// m.indices.push_back(22);
	// m.indices.push_back(23);

	// m.indices.push_back(26);
	// m.indices.push_back(22);
	// m.indices.push_back(23);

	// m.indices.push_back(27);
	// m.indices.push_back(28);
	// m.indices.push_back(29);

	// m.indices.push_back(30);
	// m.indices.push_back(31);
	// m.indices.push_back(32);

	// m.indices.push_back(33);
	// m.indices.push_back(34);
	// m.indices.push_back(35);

	return m; //NRVO usually avoids copies; fine for day 1
}

}



// INTERP INCONCISTANT :
// to reproduce : look at triangle from +X at a steep angle, then from -X at steep angle
// +X should give you more green, -X should give more green

	// const Vec3 n(0.0f, 0.0f, 1.0f);
	// m.vertices.push_back(Vertex(Vec3(-0.5f, -0.5f, 0.0f), n, packARGB(255, 255,   0,   0))); //red
	// m.vertices.push_back(Vertex(Vec3( 1.5f, -0.5f, 0.0f), n, packARGB(255,   0, 255,   0))); //green
	// m.vertices.push_back(Vertex(Vec3( 1.5f,  0.5f, 0.0f), n, packARGB(255,   0,   0, 255))); //blue
