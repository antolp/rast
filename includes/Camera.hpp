//include/rast/Camera.hpp
#ifndef RST_CAMERA_HPP
#define RST_CAMERA_HPP

#include "math/Vec3.hpp"
#include "math/Mat4.hpp"

namespace rst {

class Camera {
public:
    Camera();

    //View parameters
    void setLookAt(const Vec3& camPos, const Vec3& camTarget, const Vec3& up);
    void setPosition(const Vec3& camPos);
    void setcamTarget(const Vec3& camTarget);
    void setUp(const Vec3& up);

    const Vec3& position()	const { return camPos_; }
    const Vec3& camTarget()	const { return camTarget_; }
    const Vec3& up()		const { return up_; }

    //Projection parameters
    void setPerspective(float fovDeg, float aspect, float zNear, float zFar, float speed);
    void setAspect(float aspect);

    float speed()	const { return speed_; }
    float fovY()	const { return fovY_; }
    float aspect()	const { return aspect_; }
    float zNear()	const { return zNear_; }
    float zFar()	const { return zFar_; }

    //Matrices
    Mat4 view()		const;        //world to view
    Mat4 proj()		const;        //view to clip
    Mat4 viewProj()	const;    //world to clip

private:
    Vec3  camPos_;
    Vec3  camTarget_;
    Vec3  up_;

	float speed_;
    float fovY_;
	float fovYRad_;
    float aspect_;
    float zNear_;
    float zFar_;
};

} //namespace rast

#endif
