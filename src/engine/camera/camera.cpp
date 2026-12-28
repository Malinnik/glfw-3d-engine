#include <glm/ext.hpp>

#include "camera.h"
#include "CameraManager.h"
#include "config.h"


Camera::Camera(vec3 position, float fov): position(position), fov(fov), rotation(1.0f){
    updateVectors();
    CameraManager::instance().registerCamera(this);
}
Camera::~Camera() {
    CameraManager::instance().unregisterCamera(this);
};

void Camera::updateVectors(){
    front = vec3(rotation * vec4(0,0,-1,1));
    right = vec3(rotation * vec4(1,0,0,1));
    up = vec3(rotation * vec4(0,1,0,1));
}

void Camera::rotate(float x, float y, float z){
    rotation = glm::rotate(rotation, z, vec3(0,0,1));
    rotation = glm::rotate(rotation, y, vec3(0,1,0));
    rotation = glm::rotate(rotation, x, vec3(1,0,0));

    updateVectors();
}

mat4 Camera::getProjection(){
    float aspect = (float)WIDTH / (float)HEIGHT;
    return glm::perspective(fov, aspect, 0.1f, farPlane);
}

mat4 Camera::getView(){
    return  glm::lookAt(position, position+front, up);
}

void Camera::updateFrustum()
{
    frustum.extractFromMatrix(getProjection() * getView());
}
