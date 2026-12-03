#include "camera.h"

#include <algorithm>
#include <cmath>
#include <glm/gtc/matrix_transform.hpp>

namespace {
const glm::vec3 WORLD_UP(0.f, 1.f, 0.f);
const float MAX_PITCH = glm::radians(89.f);
}

Camera::Camera() {}

// ================= Projection =================

void Camera::setAspectRatio(float aspect) { m_aspect = aspect; }
void Camera::setFovY(float fovYRadians)   { m_fovY = fovYRadians; }
void Camera::setClipPlanes(float n, float f) { m_near = n; m_far = f; }

glm::mat4 Camera::getProjectionMatrix() const {
    return glm::perspective(m_fovY, m_aspect, m_near, m_far);
}

// ================= View / queries =================

glm::vec3 Camera::fpForward() const {
    // yaw = 0, pitch = 0  ->  (0, 0, -1)
    return glm::normalize(glm::vec3(std::cos(m_pitch) * std::sin(m_yaw),
                                    std::sin(m_pitch),
                                    -std::cos(m_pitch) * std::cos(m_yaw)));
}

glm::vec3 Camera::getPosition() const {
    if (m_mode == CameraMode::Orbit)
        return m_target + m_orbitRot * glm::vec3(0.f, 0.f, m_distance);
    return m_fpPos;
}

glm::vec3 Camera::getForward() const {
    if (m_mode == CameraMode::Orbit)
        return m_orbitRot * glm::vec3(0.f, 0.f, -1.f);
    return fpForward();
}

glm::vec3 Camera::getUp() const {
    if (m_mode == CameraMode::Orbit)
        return m_orbitRot * glm::vec3(0.f, 1.f, 0.f);
    glm::vec3 right = glm::normalize(glm::cross(fpForward(), WORLD_UP));
    return glm::normalize(glm::cross(right, fpForward()));
}

glm::mat4 Camera::getViewMatrix() const {
    glm::vec3 eye = getPosition();
    return glm::lookAt(eye, eye + getForward(), getUp());
}

// ================= Mode switching =================

void Camera::setMode(CameraMode mode) {
    if (mode == m_mode) return;

    if (mode == CameraMode::FirstPerson) {
        // Start flying from exactly where the orbit camera was.
        m_fpPos = getPosition();
        glm::vec3 f = getForward();
        m_yaw   = std::atan2(f.x, -f.z);
        m_pitch = std::asin(glm::clamp(f.y, -1.f, 1.f));
        m_pitch = glm::clamp(m_pitch, -MAX_PITCH, MAX_PITCH);
    } else {
        // Return to orbit from the current position, looking at the target.
        glm::vec3 toTarget = m_target - m_fpPos;
        float d = glm::length(toTarget);
        m_distance = glm::clamp(d, m_minDistance, m_maxDistance);
        if (d > 1e-4f) {
            glm::vec3 dir = toTarget / d;
            glm::vec3 up  = std::abs(glm::dot(dir, WORLD_UP)) > 0.99f ? glm::vec3(0, 0, 1) : WORLD_UP;
            m_orbitRot = glm::quatLookAt(dir, up);  // camera-to-world, -Z = dir
        }
    }
    m_mode = mode;
}

void Camera::toggleMode() {
    setMode(m_mode == CameraMode::Orbit ? CameraMode::FirstPerson : CameraMode::Orbit);
}

// ================= Orbit =================

void Camera::setOrbitTarget(const glm::vec3 &target) { m_target = target; }

void Camera::setOrbitDistance(float distance) {
    m_distance = glm::clamp(distance, m_minDistance, m_maxDistance);
}

void Camera::setOrbitDistanceLimits(float minDistance, float maxDistance) {
    m_minDistance = std::max(minDistance, 0.01f);
    m_maxDistance = std::max(maxDistance, m_minDistance);
    m_distance    = glm::clamp(m_distance, m_minDistance, m_maxDistance);
}

void Camera::setOrbitAngles(float yawRadians, float pitchRadians) {
    // Camera sits at rot * (0, 0, d): rotate down by -pitch about x (lifts it up), then yaw about y.
    m_orbitRot = glm::normalize(glm::angleAxis(yawRadians, WORLD_UP) *
                                glm::angleAxis(-pitchRadians, glm::vec3(1.f, 0.f, 0.f)));
}

// Shoemake arcball: map a 2D point onto a unit hemisphere facing the viewer.
glm::vec3 Camera::projectToArcball(const glm::vec2 &ndc) {
    float d2 = glm::dot(ndc, ndc);
    if (d2 <= 1.f) return glm::vec3(ndc, std::sqrt(1.f - d2));
    return glm::normalize(glm::vec3(ndc, 0.f));
}

void Camera::arcballRotate(const glm::vec2 &prevNdc, const glm::vec2 &currNdc) {
    if (m_mode != CameraMode::Orbit) return;

    glm::vec3 p0 = projectToArcball(prevNdc);
    glm::vec3 p1 = projectToArcball(currNdc);
    glm::vec3 axis = glm::cross(p0, p1);            // camera space
    float len = glm::length(axis);
    if (len < 1e-6f) return;

    float angle = std::acos(glm::clamp(glm::dot(p0, p1), -1.f, 1.f)) * 2.f; // 2x feels better
    glm::quat objectRot = glm::angleAxis(angle, axis / len);

    // Rotating the object by q (camera space) == rotating the camera by q^-1.
    m_orbitRot = glm::normalize(m_orbitRot * glm::inverse(objectRot));
}

void Camera::zoom(float wheelSteps) {
    if (m_mode == CameraMode::Orbit) {
        m_distance = glm::clamp(m_distance * std::pow(0.9f, wheelSteps), m_minDistance, m_maxDistance);
    } else {
        m_fpPos += fpForward() * wheelSteps * 0.25f;
    }
}

void Camera::autoSpin(float deltaTime, float radiansPerSecond) {
    if (m_mode != CameraMode::Orbit) return;
    glm::quat spin = glm::angleAxis(radiansPerSecond * deltaTime, WORLD_UP);
    m_orbitRot = glm::normalize(spin * m_orbitRot);   // spin about world up
}

// ================= First person =================

void Camera::moveLocal(const glm::vec3 &localDir, float deltaTime) {
    if (m_mode != CameraMode::FirstPerson) return;
    if (glm::length(localDir) < 1e-6f) return;

    glm::vec3 f = fpForward();
    glm::vec3 r = glm::normalize(glm::cross(f, WORLD_UP));
    glm::vec3 move = r * localDir.x + WORLD_UP * localDir.y + f * localDir.z;
    m_fpPos += glm::normalize(move) * m_moveSpeed * deltaTime;

    // TODO (stretch): "gravity" mode – replace WORLD_UP with the asteroid
    // surface normal under the player and clamp height to r(dir) + eyeHeight.
}

void Camera::mouseLook(float dxPixels, float dyPixels) {
    if (m_mode != CameraMode::FirstPerson) return;
    m_yaw   += dxPixels * m_lookSensitivity;
    m_pitch -= dyPixels * m_lookSensitivity;
    m_pitch  = glm::clamp(m_pitch, -MAX_PITCH, MAX_PITCH);
}
