#pragma once

// Defined before including GLEW to suppress deprecation messages on macOS
#ifdef __APPLE__
#define GL_SILENCE_DEPRECATION
#endif
#include <GL/glew.h>
#include <glm/glm.hpp>

#include <array>
#include <functional>
#include <unordered_map>
#include <QElapsedTimer>
#include <QOpenGLWidget>
#include <QString>
#include <QTime>
#include <QTimer>

#include "camera/camera.h"
#include "render/bloom.h"
#include "render/fullscreenquad.h"
#include "render/scenetarget.h"
#include "render/shadowmap.h"
#include "scene/testscene.h"

class Realtime : public QOpenGLWidget
{
public:
    Realtime(QWidget *parent = nullptr);
    void finish();                                      // Called on program exit
    void sceneChanged();                                // force a regenerate (e.g. "new seed")
    void settingsChanged();                             // UI changed a slider / checkbox

    // Called whenever the sun is moved from inside the viewport (right-drag / arrow keys),
    // so the UI can update its sliders.
    void setSunMovedCallback(std::function<void()> cb) { m_onSunMoved = std::move(cb); }

    // Renders one frame at w x h into an offscreen buffer and saves it as a PNG.
    bool saveImage(const QString &filePath, int w, int h);
    // Renders every case in tests/testcases.cpp into `outputDir`. Returns #failures.
    int  renderTestCases(const QString &outputDir);

protected:
    void initializeGL() override;                       // Called once at the start of the program
    void paintGL() override;                            // Called whenever the OpenGL context changes or by an update() request
    void resizeGL(int width, int height) override;      // Called when window size changes

private:
    // ---- Input ----
    void keyPressEvent(QKeyEvent *event) override;
    void keyReleaseEvent(QKeyEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
    void timerEvent(QTimerEvent *event) override;
    void focusOutEvent(QFocusEvent *event) override;    // releases held keys when focus is lost

    // ---- Setup helpers ----
    void cacheUniformLocations();
    void syncSettings(bool forceRegenerate = false);    // applies `settings` to GL state (needs a current context)
    glm::vec3 sunDirection() const;                     // direction the sun's light TRAVELS
    void moveSun(float dAzimuthDeg, float dElevationDeg);

    // ---- Render passes ----
    void renderFrame(GLuint targetFbo, int w, int h);
    void renderShadowPass();
    void renderScenePass();
    void renderSky();                                   // background + sun disc (HDR, so it blooms)
    void renderComposite(GLuint bloomTex, GLuint targetFbo, int w, int h);

    struct GeometryUniforms { GLint instanced, model, normalMatrix; };
    void drawGeometry(const GeometryUniforms &u);       // shared by shadow + scene pass

    glm::vec2 toNdc(const glm::vec2 &p) const;          // widget pixels -> [-1,1], y up
    int fbWidth()  const { return int(size().width()  * m_devicePixelRatio); }
    int fbHeight() const { return int(size().height() * m_devicePixelRatio); }

    // Tick Related Variables
    int m_timer = 0;                                    // Stores timer which attempts to run ~60 times per second
    QElapsedTimer m_elapsedTimer;                       // Stores timer which keeps track of actual time between frames

    // Input Related Variables
    bool m_mouseDown = false;                           // Stores state of left mouse button
    bool m_sunDrag   = false;                           // right mouse button: drag the sun
    glm::vec2 m_prev_mouse_pos = glm::vec2(0.f);        // Stores mouse position
    std::unordered_map<Qt::Key, bool> m_keyMap;         // Stores whether keys are pressed or not

    // Device Correction Variables
    double m_devicePixelRatio = 1.0;
    bool   m_glReady = false;                           // true once initializeGL has run

    // ---- Camera + render targets ----
    Camera         m_camera;
    SceneTarget    m_sceneTarget;
    ShadowMap      m_shadowMap;
    Bloom          m_bloom;
    FullscreenQuad m_quad;

    GLuint m_toonShader = 0, m_shadowShader = 0, m_compositeShader = 0, m_skyShader = 0;
    std::function<void()> m_onSunMoved;

    // Uniform locations, looked up ONCE (glGetUniformLocation is a string lookup).
    struct PointLightUniforms { GLint position, color, attenuation; };
    struct ToonUniforms {
        GeometryUniforms geom;
        GLint view, proj, lightSpace, camPos;
        GLint lightDir, lightColor, ambientColor;
        GLint numPointLights;
        std::array<PointLightUniforms, TestScene::kMaxLights> pointLights;
        GLint toonBands, rimColor, rimPower, rimStrength, emissiveStrength;
        GLint shadowMap, shadowsEnabled, pcfRadius, shadowBiasMin, shadowBiasSlope;
    } m_toonU{};
    struct SkyUniforms { GLint invViewProj, camPos, toSun, bgColor, sunColor, sunCosRadius, showSun; } m_skyU{};
    struct ShadowUniforms { GeometryUniforms geom; GLint lightSpace; } m_shadowU{};
    struct CompositeUniforms {
        GLint scene, bloom, depth, normal, shadowMap;
        GLint bloomEnabled, bloomStrength, exposure, tonemapper, debugView, nearPlane, farPlane;
    } m_compositeU{};

    // ---- Scene ----
    TestScene         m_scene;
    TestScene::Params m_sceneParams;                    // what m_scene was last generated with
    bool              m_sceneBuilt = false;
    glm::vec3 m_sceneCenter = glm::vec3(0.f);
    glm::vec3 m_lightDir    = glm::vec3(0.f, -1.f, 0.f);
    float     m_sceneRadius = 2.f;
};
