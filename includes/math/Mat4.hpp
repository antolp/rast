//4D vectors
#ifndef RST_MATH_MAT4_HPP
#define RST_MATH_MAT4_HPP

#include <cmath>
#include "Vec3.hpp"
#include "Vec4.hpp"

namespace rst {

//Storage convention: column-major
//m[col*4 + row] <==> element at (row, col)
//
//Math convention used everywhere below:
//- Vectors are column vectors.
//- Transform is: v' = M * v
//- Translation lives in column 3: M(0,3), M(1,3), M(2,3).
struct Mat4
{
	float m[16];

	//Tag type: build Mat4 without initializing (useful for fast mul).
	struct Uninitialized {};
	Mat4(Uninitialized) {}               //does nothing
	Mat4() { setIdentity(); }            //default = identity (handy for builders)

	//Element access (row, col)
	float& at(int row, int col)             { return m[col*4 + row]; }
	const float& at(int row, int col) const { return m[col*4 + row]; }

	//Set all elements to 0
	void setZero()
	{
		for (int i = 0; i < 16; ++i) m[i] = 0.0f;
	}

	//Set to identity matrix
	void setIdentity()
	{
		setZero();
		at(0,0) = 1.0f;
		at(1,1) = 1.0f;
		at(2,2) = 1.0f;
		at(3,3) = 1.0f;
	}

	static Mat4 identity() { return Mat4(); }

	static Mat4 zero()
	{
		Mat4 r = Mat4(Uninitialized());
		r.setZero();
		return r;
	}

	//--- Basic builders -------------------------------------------------

	//Translation matrix (moves points, does NOT affect direction vectors when w=0)
	static Mat4 translation(float tx, float ty, float tz)
	{
		Mat4 r;
		r.at(0,3) = tx;
		r.at(1,3) = ty;
		r.at(2,3) = tz;
		return r;
	}

	//Scale matrix (straightfoward)
	static Mat4 scale(float sx, float sy, float sz)
	{
		Mat4 r;
		r.at(0,0) = sx;
		r.at(1,1) = sy;
		r.at(2,2) = sz;
		return r;
	}

	//Rotation around X axis (right-handed, radians)
	static Mat4 rotationX(float a)
	{
		Mat4 r;
		const float c = std::cos(a);
		const float s = std::sin(a);

		//[ 1  0   0  0 ]
		//[ 0  c  -s  0 ]
		//[ 0  s   c  0 ]
		//[ 0  0   0  1 ]
		r.at(1,1) =  c; r.at(1,2) = -s;
		r.at(2,1) =  s; r.at(2,2) =  c;
		return r;
	}

	//Rotation around Y axis (right-handed, radians)
	static Mat4 rotationY(float a)
	{
		Mat4 r;
		const float c = std::cos(a);
		const float s = std::sin(a);

		//[  c  0  s  0 ]
		//[  0  1  0  0 ]
		//[ -s  0  c  0 ]
		//[  0  0  0  1 ]
		r.at(0,0) =  c; r.at(0,2) =  s;
		r.at(2,0) = -s; r.at(2,2) =  c;
		return r;
	}

	//Rotation around Z axis (right-handed, radians)
	static Mat4 rotationZ(float a)
	{
		Mat4 r;
		const float c = std::cos(a);
		const float s = std::sin(a);

		//[ c -s  0  0 ]
		//[ s  c  0  0 ]
		//[ 0  0  1  0 ]
		//[ 0  0  0  1 ]
		r.at(0,0) =  c; r.at(0,1) = -s;
		r.at(1,0) =  s; r.at(1,1) =  c;
		return r;
	}

	//Perspective projection (right-handed, clip space like OpenGL)
	//
	//Produces classic matrix where after clip->NDC :
	//ndc = (x/w, y/w, z/w).
	//(see videos in /doc)
	static Mat4 perspective(float fovYRadians, float aspect, float zNear, float zFar)
	{
		Mat4 r = Mat4::zero();

		const float f = 1.0f / std::tan(fovYRadians * 0.5f);
		r.at(0,0) = f / aspect;
		r.at(1,1) = f;
		r.at(2,2) = (zFar + zNear) / (zNear - zFar);
		r.at(2,3) = (2.0f * zFar * zNear) / (zNear - zFar);
		r.at(3,2) = -1.0f;
		return r;
	}

	//View matrix (right-handed, OpenGL-style)
	//
	//- "camPos"    : camera position in world space
	//- "camTarget" : point the camera looks at
	//- "up"     : approximate world up (doesn't need to be perfectly orthogonal)
	static Mat4 lookAt(const Vec3& camPos, const Vec3& camTarget, const Vec3& up)
	{
		//camTargetdirection from camPos to camTargetin world space
		const Vec3 f = (camTarget- camPos).normalized();

		//Right vector (ensure not degenerate)
		Vec3 s = Vec3::cross(f, up);
		const float sLenSq = s.lengthSquared();
		if (sLenSq <= 1e-8f)
		{
			//up was parallel to f -> pick a fallback up and recompute
			const Vec3 fallbackUp = (std::fabs(f.y) < 0.999f) ? Vec3(0.0f, 1.0f, 0.0f)
															  : Vec3(1.0f, 0.0f, 0.0f);
			s = Vec3::cross(f, fallbackUp).normalized();
		}
		else
		{
			s = s * (1.0f / std::sqrt(sLenSq));
		}

		//True up (orthogonalized)
		const Vec3 u = Vec3::cross(s, f);

		Mat4 M = Mat4::identity();


		M.at(0,0) =  s.x; M.at(0,1) =  s.y; M.at(0,2) =  s.z; M.at(0,3) = -s.dot(camPos);
		M.at(1,0) =  u.x; M.at(1,1) =  u.y; M.at(1,2) =  u.z; M.at(1,3) = -u.dot(camPos);
		M.at(2,0) = -f.x; M.at(2,1) = -f.y; M.at(2,2) = -f.z; M.at(2,3) =  f.dot(camPos);

		M.at(3,0) = 0.0f; 
		M.at(3,1) = 0.0f; 
		M.at(3,2) = 0.0f; 
		M.at(3,3) = 1.0f;
		return M;
	}


		// //Columns are the camera basis
		// //Col 0 = right (s)
		// M.at(0,0) =  s.x; M.at(1,0) =  s.y; M.at(2,0) =  s.z; M.at(3,0) = 0.0f;
		// //Col 1 = up (u)
		// M.at(0,1) =  u.x; M.at(1,1) =  u.y; M.at(2,1) =  u.z; M.at(3,1) = 0.0f;
		// //Col 2 = -camTarget(-f) because OpenGL RH view looks down -Z
		// M.at(0,2) = -f.x; M.at(1,2) = -f.y; M.at(2,2) = -f.z; M.at(3,2) = 0.0f;

		// //Translation: move the world so the camera is at the origin
		// M.at(0,3) = -s.dot(camPos);
		// M.at(1,3) = -u.dot(camPos);
		// M.at(2,3) =  f.dot(camPos);
		// M.at(3,3) =  1.0f;


//    --- Helpers you’ll use in the pipeline --------------------------------

//   //Transpose (sometimes handy for debug / certain math identities)
//   Mat4 transposed() const
//   {
//       Mat4 r = Mat4(Uninitialized());
//       for (int row = 0; row < 4; ++row)
//           for (int col = 0; col < 4; ++col)
//               r.at(row, col) = this->at(col, row);
//       return r;
//   }

//   //Transform a POINT (w=1): affected by translation
//   Vec3 transformPoint(const Vec3& p) const
//   {
//       const Vec4 out = (*this) * Vec4::fromPoint(p);
//       return Vec3(out.x, out.y, out.z);
//   }

//   //Transform a DIRECTION (w=0): NOT affected by translation
//   Vec3 transformVector(const Vec3& v) const
//   {
//       const Vec4 out = (*this) * Vec4::fromVector(v);
//       return Vec3(out.x, out.y, out.z);
//   }
};

//Mat4 * Mat4
inline Mat4 operator*(const Mat4& A, const Mat4& B)
{
	Mat4 R = Mat4(Mat4::Uninitialized());
	for (int row = 0; row < 4; ++row)
	{
		for (int col = 0; col < 4; ++col)
		{
			float s = 0.0f;
			for (int k = 0; k < 4; ++k)
				s += A.at(row,k) * B.at(k,col);
			R.at(row,col) = s;
		}
	}
	return R;
}

//Mat4 * Vec4 (column-vector convention)
inline Vec4 operator*(const Mat4& M, const Vec4& v)
{
	return Vec4(
		M.at(0,0)*v.x + M.at(0,1)*v.y + M.at(0,2)*v.z + M.at(0,3)*v.w,
		M.at(1,0)*v.x + M.at(1,1)*v.y + M.at(1,2)*v.z + M.at(1,3)*v.w,
		M.at(2,0)*v.x + M.at(2,1)*v.y + M.at(2,2)*v.z + M.at(2,3)*v.w,
		M.at(3,0)*v.x + M.at(3,1)*v.y + M.at(3,2)*v.z + M.at(3,3)*v.w
	);
}

} //namespace rst

#endif
