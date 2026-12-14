#ifndef RST_MATH_VEC2_HPP
#define RST_MATH_VEC2_HPP

#include <cmath>
#include <ostream>

namespace rst {

struct Vec2
{
    float x, y;

    //ctor
    Vec2() : x(0.0f), y(0.0f) {}
    Vec2(float X, float Y) : x(X), y(Y) {}

    //basic arithmetic
    Vec2 operator+(const Vec2& o) const { return Vec2(x + o.x, y + o.y); }
    Vec2 operator-(const Vec2& o) const { return Vec2(x - o.x, y - o.y); }
    Vec2 operator*(float s) const       { return Vec2(x * s, y * s); }
    Vec2 operator/(float s) const       { return Vec2(x / s, y / s); }

    Vec2& operator+=(const Vec2& o) { x += o.x; y += o.y; return *this; }
    Vec2& operator-=(const Vec2& o) { x -= o.x; y -= o.y; return *this; }
    Vec2& operator*=(float s)       { x *= s;  y *= s;  return *this; }
    Vec2& operator/=(float s)       { x /= s;  y /= s;  return *this; }

    //vector ops
    float dot(const Vec2& o) const { return x*o.x + y*o.y; }

    //lenght
    float lengthSquared() const { return x*x + y*y; }
    float length() const        { return std::sqrt(lengthSquared()); }

    Vec2 normalized() const
    {
        const float lenSq = lengthSquared();
        if (lenSq <= 0.0f)
            return Vec2();

        const float invLen = 1.0f / std::sqrt(lenSq);
        return (*this) * invLen;
    }

    //reflection (not so useful in 2D)
    Vec2 reflect(const Vec2& normal) const
    {
        //r = dir - 2 * dot(dir, n) * n from minirt
        return (*this) - normal * (2.0f * this->dot(normal));
    }
	


};

inline Vec2 operator*(float s, const Vec2& v) { return v * s; }

//std::cout << vec2 << "\n";
inline std::ostream& operator<<(std::ostream& os, const Vec2& v)
{
    os << v.x << 'f' << ", " << v.y << 'f';
    return os;
}

} //rst



#endif