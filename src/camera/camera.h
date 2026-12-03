#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>

// Two-mode camera for Star Birbs.
//   Orbit       : arcball rotation around a target (the asteroid), scroll to zoom.
//   FirstPerson : free-fly WASD + mouse look.
// Switching modes keeps the camera where it is, so there is no visual "jump".
enum class CameraMode { Orbit, FirstPerson };

class Camera {
public:
    Camera();

    // ---------- Projection ----------
    void setAspectRatio(float aspect);
    void setFovY(float fovYRadians);
    void setClipPlanes(float nearPlane, float farPlane);

    // ---------- Matrices / queries ----------
    glm::mat4 getViewMatrix() const;
    glm::mat4 getProjectionMatrix() const;
    glm::vec3 getPosition() const;
    glm::vec3 getForward() const;   // world-space look direction
    glm::vec3 getUp() const;        // world-space up of the camera
    CameraMode getMode() const { return m_mode; }

    // ---------- Mode switching ----------
    void setMode(CameraMode mode);
    void toggleMode();

    // ---------- Orbit controls ----------
    void setOrbitTarget(const glm::vec3 &target);
    void setOrbitDistance(float distance);
    void setOrbitDistanceLimits(float minDistance, float maxDistance);
    // Places the orbit camera at a fixed pose: yaw about world +y, pitch > 0 = above the target.
    void setOrbitAngles(float yawRadians, float pitchRadians);
    // prevNdc / currNdc are mouse positions in [-1, 1] (y up).
    void arcballRotate(const glm::vec2 &prevNdc, const glm::vec2 &currNdc);
    void zoom(float wheelSteps);               // + = closer
    void autoSpin(float deltaTime, float radiansPerSecond);

    // ---------- First-person controls ----------
    // localDir: x = right, y = up, z = forward (each in [-1, 1]).
    void moveLocal(const glm::vec3 &localDir, float deltaTime);
    void mouseLook(float dxPixels, float dyPixels);
    void setMoveSpeed(float unitsPerSecond) { m_moveSpeed = unitsPerSecond; }
    void setLookSensitivity(float radiansPerPixel) { m_lookSensitivity = radiansPerPixel; }

private:
    static glm::vec3 projectToArcball(const glm::vec2 &ndc);
    glm::vec3 fpForward() const;

    CameraMode m_mode = CameraMode::Orbit;

    // Projection
    float m_aspect  = 1.f;
    float m_fovY    = glm::radians(45.f);
    float m_near    = 0.1f;
    float m_far     = 200.f;

    // Orbit state: m_orbitRot is camera-to-world rotation (camera looks down -Z).
    glm::vec3 m_target      = glm::vec3(0.f);
    float     m_distance    = 6.f;
    float     m_minDistance = 1.5f;
    float     m_maxDistance = 50.f;
    glm::quat m_orbitRot    = glm::quat(1.f, 0.f, 0.f, 0.f);

    // First-person state
    glm::vec3 m_fpPos   = glm::vec3(0.f, 0.f, 6.f);
    float     m_yaw     = 0.f;   // radians, 0 = looking down -Z
    float     m_pitch   = 0.f;   // radians, clamped to avoid flipping
    float     m_moveSpeed       = 3.f;
    float     m_lookSensitivity = 0.0035f;
};
