#ifndef RST_MATH_VEC4_HPP
#define RST_MATH_VEC4_HPP

#include <cmath>

namespace rst {

struct Vec4
{
    float x, y, z, w;

    //ctor
    Vec4() : x(0.0f), y(0.0f), z(0.0f), w(0.0f) {}
    Vec4(float X, float Y, float Z, float W) : x(X), y(Y), z(Z), w(W) {}

    //basic arithmetic
    Vec4 operator+(const Vec4& o) const { return Vec4(x + o.x, y + o.y, z + o.z, w + o.w); }
    Vec4 operator-(const Vec4& o) const { return Vec4(x - o.x, y - o.y, z - o.z, w - o.w); }
    Vec4 operator*(float s) const       { return Vec4(x * s, y * s, z * s, w * s); }
    Vec4 operator/(float s) const       { return Vec4(x / s, y / s, z / s, w / s); }

    Vec4& operator+=(const Vec4& o) { x += o.x; y += o.y; z += o.z; w += o.w; return *this; }
    Vec4& operator-=(const Vec4& o) { x -= o.x; y -= o.y; z -= o.z; w -= o.w; return *this; }
    Vec4& operator*=(float s)       { x *= s;  y *= s;  z *= s;  w *= s;  return *this; }
    Vec4& operator/=(float s)       { x /= s;  y /= s;  z /= s;  w /= s;  return *this; }

    //vector ops
    float dot(const Vec4& o) const { return x*o.x + y*o.y + z*o.z + w*o.w; }

    //lenght
    float lengthSquared() const { return x*x + y*y + z*z + w*w; }
    float length() const        { return std::sqrt(lengthSquared()); }

    Vec4 normalized() const
    {
        const float lenSq = lengthSquared();
        if (lenSq <= 0.0f)
            return Vec4();

        const float invLen = 1.0f / std::sqrt(lenSq);
        return (*this) * invLen;
    }


};

inline Vec4 operator*(float s, const Vec4& v) { return v * s; }

}

#endif