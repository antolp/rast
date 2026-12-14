//3D vectors shamelessly taken from my C raytracer
#ifndef RST_MATH_VEC3_HPP
#define RST_MATH_VEC3_HPP

#include <cmath>
#include <ostream>

namespace rst {

struct Vec3
{
    float x, y, z;

    //ctor
    Vec3() : x(0.0f), y(0.0f), z(0.0f) {}
    Vec3(float X, float Y, float Z) : x(X), y(Y), z(Z) {}

    //basic arithmetic
    Vec3 operator+(const Vec3& o) const { return Vec3(x + o.x, y + o.y, z + o.z); }
    Vec3 operator-(const Vec3& o) const { return Vec3(x - o.x, y - o.y, z - o.z); }
    Vec3 operator*(float s) const       { return Vec3(x * s, y * s, z * s); }
    Vec3 operator/(float s) const       { return Vec3(x / s, y / s, z / s); }

    Vec3& operator+=(const Vec3& o) { x += o.x; y += o.y; z += o.z; return *this; }
    Vec3& operator-=(const Vec3& o) { x -= o.x; y -= o.y; z -= o.z; return *this; }
    Vec3& operator*=(float s)       { x *= s;  y *= s;  z *= s;  return *this; }
    Vec3& operator/=(float s)       { x /= s;  y /= s;  z /= s;  return *this; }

    //vector ops
    float dot(const Vec3& o) const { return x*o.x + y*o.y + z*o.z; }

    static Vec3 cross(const Vec3& a, const Vec3& b)
    {
        return Vec3(
            a.y*b.z - a.z*b.y,
            a.z*b.x - a.x*b.z,
            a.x*b.y - a.y*b.x
        );
    }

    //lenght
    //performance-friendly, avoid sqrt when only comparison is needed
    float lengthSquared() const { return x*x + y*y + z*z; }
    float length() const { return std::sqrt(lengthSquared()); }

	//called like : Vec3 u = v.normalized(); (const member function)
    Vec3 normalized() const
    {
        const float lenSq = lengthSquared();
        if (lenSq <= 0.0f)
            return Vec3();

        const float invLen = 1.0f / std::sqrt(lenSq);
        return (*this) * invLen;
    }

    //reflection
    //assumes dir and normal are normalized
    //called as : Vec3 r = Vec3::reflect(dir, n); (unlike normalized, takes two vec3 returns a third)
	static Vec3 reflect(const Vec3& dir, const Vec3& normal)
    {
        //reminder : r = dir - 2 * dot(dir, n) * n
        return dir - normal * (2.0f * dir.dot(normal));
    }

};

//std::cout << vec2 << "\n";
inline std::ostream& operator<<(std::ostream& os, const Vec3& v)
{
	os << v.x << 'f' << ", " << v.y << 'f' << ", " << v.z << 'f';
	return os;
}

//allows "2.0f * v" (float doesnt have a operator*(Vec3) still learning cpp)
inline Vec3 operator*(float s, const Vec3& v) { return v * s; }

}

#endif
