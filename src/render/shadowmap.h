#pragma once
#include <GL/glew.h>
#include <glm/glm.hpp>

// Directional-light shadow map.
// The asteroid is bounded, so we fit an orthographic frustum to its bounding
// sphere – stable (no shimmering) and independent of the camera.
class ShadowMap {
public:
    void init(int resolution = 2048);
    void setResolution(int resolution);   // re-creates the depth texture if it changed
    void cleanup();

    // Call once per generation (or when the light moves).
    void updateLightMatrices(const glm::vec3 &lightDir,      // direction light TRAVELS (sun -> scene)
                             const glm::vec3 &sceneCenter,
                             float sceneRadius);

    // Bind FBO, set viewport, clear depth. cullFrontFaces = render only the faces
    // pointing away from the light into the map (removes most acne on lit surfaces).
    void beginPass(bool cullFrontFaces = true) const;
    // Restore culling state. Caller rebinds the next FBO + viewport.
    void endPass() const;

    GLuint depthTexture() const { return m_depthTex; }
    const glm::mat4 &lightSpaceMatrix() const { return m_lightSpace; }
    int resolution() const { return m_resolution; }

private:
    GLuint m_fbo = 0, m_depthTex = 0;
    int m_resolution = 2048;
    glm::mat4 m_lightSpace = glm::mat4(1.f);
};
