//src/Camera.cpp
#include "Camera.hpp"

namespace rst {

Camera::Camera()
: camPos_(0.f, 0.f, 0.f)
, camTarget_(0.f, 0.f, -1.f) //rightheanded
, up_(0.f, 1.f, 0.f)
, speed_(2.5f)
, fovY_(65.f)
, fovYRad_(fovY_ * 3.1415926f / 180.f)
, aspect_(4.f / 3.f)
, zNear_(0.5f)
, zFar_(10000000.f)
{
}

void Camera::setLookAt(const Vec3& camPos, const Vec3& camTarget, const Vec3& up) {
    camPos_ = camPos;
    camTarget_ = camTarget;
    up_ = up;
}

void Camera::setPosition(const Vec3& camPos) { camPos_ = camPos; }
void Camera::setcamTarget(const Vec3& camTarget) { camTarget_ = camTarget; }
void Camera::setUp(const Vec3& up) { up_ = up; }

void Camera::setPerspective(float fovDeg, float aspect, float zNear, float zFar, float speed) {
	speed_ = speed;
	fovY_ = fovDeg;
    fovYRad_ = fovDeg * 3.1415926f / 180.f;
    aspect_ = aspect;
    zNear_ = zNear;
    zFar_ = zFar;
}

void Camera::setAspect(float aspect) { aspect_ = aspect; }

Mat4 Camera::view() const {
    return Mat4::lookAt(camPos_, camTarget_, up_);
}

Mat4 Camera::proj() const {
    return Mat4::perspective(fovYRad_, aspect_, zNear_, zFar_);
}

Mat4 Camera::viewProj() const {
    return proj() * view();
}

} //namespace rast
