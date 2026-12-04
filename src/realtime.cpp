#include "realtime.h"

#include <QCoreApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QImage>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QWheelEvent>
#include <algorithm>
#include <cmath>
#include <iostream>
#include <string>
#include <vector>
#include <glm/gtc/matrix_transform.hpp>

#include "settings.h"
#include "tests/testcases.h"
#include "utils/shaderloader.h"

//From Project 5, particularly the movement and the such
Realtime::Realtime(QWidget *parent)
    : QOpenGLWidget(parent)
{
    m_prev_mouse_pos = glm::vec2(size().width()/2, size().height()/2);
    setMouseTracking(true);
    setFocusPolicy(Qt::StrongFocus);

    m_keyMap[Qt::Key_W]       = false;
    m_keyMap[Qt::Key_A]       = false;
    m_keyMap[Qt::Key_S]       = false;
    m_keyMap[Qt::Key_D]       = false;
    m_keyMap[Qt::Key_Control] = false;
    m_keyMap[Qt::Key_Meta]    = false;
    m_keyMap[Qt::Key_Space]   = false;
}

// Project 5 / CS1230 lab stencil finish(): GL cleanup on exit (our own objects added).
void Realtime::finish() {
    killTimer(m_timer);
    this->makeCurrent();

    // Anything requiring OpenGL calls when the program exits is done here
    m_scene.cleanup();
    m_sceneTarget.cleanup();
    m_shadowMap.cleanup();
    m_bloom.cleanup();
    m_quad.cleanup();
    glDeleteProgram(m_toonShader);
    glDeleteProgram(m_shadowShader);
    glDeleteProgram(m_compositeShader);
    glDeleteProgram(m_skyShader);
    m_toonShader = m_shadowShader = m_compositeShader = m_skyShader = 0;
    m_glReady = false;

    this->doneCurrent();
}


void Realtime::initializeGL() {
    m_devicePixelRatio = this->devicePixelRatio();

    // From Project 5 timer, GLEW init, depth test + back-face culling.
    m_timer = startTimer(1000/60);
    m_elapsedTimer.start();

    // Initializing GL.
    // GLEW (GL Extension Wrangler) provides access to OpenGL functions.
    glewExperimental = GL_TRUE;
    GLenum err = glewInit();
    // GLEW_ERROR_NO_GLX_DISPLAY happens on Wayland/EGL even though GL works fine.
    if (err != GLEW_OK && err != GLEW_ERROR_NO_GLX_DISPLAY) {
        std::cerr << "Error while initializing GL: " << glewGetErrorString(err) << std::endl;
    }
    while (glGetError() != GL_NO_ERROR) {}   // glewInit can leave a harmless error
    std::cout << "Initialized GL: Version " << glewGetString(GLEW_VERSION)
              << " | OpenGL " << glGetString(GL_VERSION) << " | " << glGetString(GL_RENDERER) << std::endl;

    // Allows OpenGL to draw objects appropriately on top of one another
    glEnable(GL_DEPTH_TEST);
    // Tells OpenGL to only draw the front face
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    // [end lab stencil]

    // ---- Shaders ---- ([From Lab] ShaderLoader::createShaderProgram usage)
    try {
        m_toonShader      = ShaderLoader::createShaderProgram(":/resources/shaders/toon.vert",
                                                              ":/resources/shaders/toon.frag");
        m_shadowShader    = ShaderLoader::createShaderProgram(":/resources/shaders/shadow.vert",
                                                              ":/resources/shaders/shadow.frag");
        m_compositeShader = ShaderLoader::createShaderProgram(":/resources/shaders/fullscreen.vert",
                                                              ":/resources/shaders/composite.frag");
        m_skyShader       = ShaderLoader::createShaderProgram(":/resources/shaders/fullscreen.vert",
                                                              ":/resources/shaders/sky.frag");
    } catch (const std::runtime_error &e) {
        std::cerr << "Shader error: " << e.what() << std::endl;
        return;   // m_glReady stays false: paintGL just clears
    }
    cacheUniformLocations();

    // ---- Render targets ----
    m_quad.init();
    m_sceneTarget.init(fbWidth(), fbHeight());
    m_shadowMap.init(settings.shadowMapSize);
    m_bloom.init(fbWidth(), fbHeight(), 6);

    // ---- Camera ----
    m_camera.setAspectRatio(float(width()) / float(std::max(height(), 1)));
    m_camera.setOrbitTarget(m_sceneCenter);
    m_camera.setOrbitDistance(6.f);
    m_camera.setOrbitAngles(glm::radians(25.f), glm::radians(20.f));

    m_glReady = true;
    syncSettings(/*forceRegenerate=*/true);   // build the first scene
}

// [From Project 5] caching uniform locations once instead of every frame.
void Realtime::cacheUniformLocations() {
    auto loc = [](GLuint prog, const std::string &name) { return glGetUniformLocation(prog, name.c_str()); };

    // ---- toon ----
    GLuint s = m_toonShader;
    m_toonU.geom = { loc(s, "u_instanced"), loc(s, "u_model"), loc(s, "u_normalMatrix") };
    m_toonU.view             = loc(s, "u_view");
    m_toonU.proj             = loc(s, "u_proj");
    m_toonU.lightSpace       = loc(s, "u_lightSpace");
    m_toonU.camPos           = loc(s, "u_camPos");
    m_toonU.lightDir         = loc(s, "u_lightDir");
    m_toonU.lightColor       = loc(s, "u_lightColor");
    m_toonU.ambientColor     = loc(s, "u_ambientColor");
    m_toonU.numPointLights   = loc(s, "u_numPointLights");
    for (int i = 0; i < TestScene::kMaxLights; ++i) {
        const std::string p = "u_pointLights[" + std::to_string(i) + "].";
        m_toonU.pointLights[i] = { loc(s, p + "position"), loc(s, p + "color"), loc(s, p + "attenuation") };
    }
    m_toonU.toonBands        = loc(s, "u_toonBands");
    m_toonU.rimColor         = loc(s, "u_rimColor");
    m_toonU.rimPower         = loc(s, "u_rimPower");
    m_toonU.rimStrength      = loc(s, "u_rimStrength");
    m_toonU.emissiveStrength = loc(s, "u_emissiveStrength");
    m_toonU.shadowMap        = loc(s, "u_shadowMap");
    m_toonU.shadowsEnabled   = loc(s, "u_shadowsEnabled");
    m_toonU.pcfRadius        = loc(s, "u_pcfRadius");
    m_toonU.shadowBiasMin    = loc(s, "u_shadowBiasMin");
    m_toonU.shadowBiasSlope  = loc(s, "u_shadowBiasSlope");

    // ---- shadow ----
    s = m_shadowShader;
    m_shadowU.geom       = { loc(s, "u_instanced"), loc(s, "u_model"), -1 };
    m_shadowU.lightSpace = loc(s, "u_lightSpace");

    // ---- sky ----
    s = m_skyShader;
    m_skyU.invViewProj  = loc(s, "u_invViewProj");
    m_skyU.camPos       = loc(s, "u_camPos");
    m_skyU.toSun        = loc(s, "u_toSun");
    m_skyU.bgColor      = loc(s, "u_bgColor");
    m_skyU.sunColor     = loc(s, "u_sunColor");
    m_skyU.sunCosRadius = loc(s, "u_sunCosRadius");
    m_skyU.showSun      = loc(s, "u_showSun");

    // ---- composite ----
    s = m_compositeShader;
    m_compositeU.scene         = loc(s, "u_scene");
    m_compositeU.bloom         = loc(s, "u_bloom");
    m_compositeU.depth         = loc(s, "u_depth");
    m_compositeU.normal        = loc(s, "u_normal");
    m_compositeU.shadowMap     = loc(s, "u_shadowMap");
    m_compositeU.bloomEnabled  = loc(s, "u_bloomEnabled");
    m_compositeU.bloomStrength = loc(s, "u_bloomStrength");
    m_compositeU.exposure      = loc(s, "u_exposure");
    m_compositeU.tonemapper    = loc(s, "u_tonemapper");
    m_compositeU.debugView     = loc(s, "u_debugView");
    m_compositeU.nearPlane     = loc(s, "u_near");
    m_compositeU.farPlane      = loc(s, "u_far");
}

glm::vec3 Realtime::sunDirection() const {
    const float az = glm::radians(settings.sunAzimuth);
    const float el = glm::radians(glm::clamp(settings.sunElevation, -89.f, 89.f));
    const glm::vec3 toSun(std::cos(el) * std::sin(az), std::sin(el), std::cos(el) * std::cos(az));
    return -glm::normalize(toSun);
}

void Realtime::moveSun(float dAzimuthDeg, float dElevationDeg) {
    float az = std::fmod(settings.sunAzimuth + dAzimuthDeg, 360.f);
    if (az < 0.f) az += 360.f;
    settings.sunAzimuth   = az;
    settings.sunElevation = glm::clamp(settings.sunElevation + dElevationDeg, -80.f, 89.f);
    if (m_onSunMoved) m_onSunMoved();
    update();
}

// Pushes `settings` into GL state. Cheap when nothing changed, so it runs every frame.
void Realtime::syncSettings(bool forceRegenerate) {
    // ---- Scene: regenerate only if a generation parameter changed ----
    TestScene::Params p;
    p.seed           = uint32_t(std::max(settings.seed, 0));
    p.planetParam1   = settings.planetParam1;
    p.planetParam2   = settings.planetParam2;
    p.primitiveCount = settings.primitiveCount;
    p.triangleCount  = settings.triangleCount;
    p.lightCount     = settings.lightCount;
    if (forceRegenerate || !m_sceneBuilt || !(p == m_sceneParams)) {
        m_scene.generate(p);
        m_sceneParams = p;
        m_sceneBuilt  = true;
        m_sceneRadius = m_scene.boundingRadius();
        m_camera.setOrbitDistanceLimits(m_scene.planetRadius() * 1.15f, 50.f);
    }

    // ---- Shadow map: resolution + light frustum fitted to the scene ----
    m_shadowMap.setResolution(settings.shadowMapSize);
    m_lightDir = sunDirection();
    m_shadowMap.updateLightMatrices(m_lightDir, m_sceneCenter, m_sceneRadius);

    m_camera.setClipPlanes(settings.nearPlane, settings.farPlane);
}

void Realtime::sceneChanged() {
    if (!m_glReady) return;
    makeCurrent();               // GL calls outside initializeGL/paintGL/resizeGL need this
    syncSettings(/*forceRegenerate=*/true);
    doneCurrent();
    update();
}

void Realtime::settingsChanged() {
    if (!m_glReady) return;
    makeCurrent();
    syncSettings();
    doneCurrent();
    update(); // asks for a PaintGL() call to occur
}

void Realtime::resizeGL(int w, int h) {
    if (!m_glReady) return;
    m_devicePixelRatio = this->devicePixelRatio();   // may change when moved to another screen
    m_sceneTarget.resize(fbWidth(), fbHeight());
    m_bloom.resize(fbWidth(), fbHeight());
    m_camera.setAspectRatio(float(w) / float(std::max(h, 1)));
}

// ============================================================================
// Frame
// ============================================================================

void Realtime::paintGL() {
    if (!m_glReady) {
        glClearColor(0.f, 0.f, 0.f, 1.f);
        glClear(GL_COLOR_BUFFER_BIT);
        return;
    }
    renderFrame(defaultFramebufferObject(), fbWidth(), fbHeight());
}

// Full pipeline. Scene / bloom targets must already be sized w x h.
void Realtime::renderFrame(GLuint targetFbo, int w, int h) {
    syncSettings();

    // 1. depth from the sun (skipped entirely when shadows are off, unless we want to look at it)
    if (settings.shadowsEnabled || settings.debugView == 4) renderShadowPass();
    // 2. toon -> HDR target (color + normals + depth texture)
    renderScenePass();

    // 3. bloom
    GLuint bloomTex = m_bloom.bloomTexture();
    const bool needBloom = settings.bloomEnabled || settings.debugView == 3;
    if (needBloom) {
        Bloom::Params bp;
        bp.threshold    = settings.bloomThreshold;
        bp.knee         = settings.bloomKnee;
        bp.filterRadius = settings.bloomRadius;
        bp.scatter      = settings.bloomScatter;
        bloomTex = m_bloom.render(m_sceneTarget.colorTexture(), bp, m_quad);
    }
    // 4. to screen / target
    renderComposite(bloomTex, targetFbo, w, h);
}

// Draw everything that casts/receives light. Works for both shaders
// because they share the vertex layout + u_instanced/u_model uniforms.
void Realtime::drawGeometry(const GeometryUniforms &u) {
    // ---- Planet (single mesh, vertices already in world space) ----
    const glm::mat4 model(1.f);
    // [From Lab 10] normal matrix = inverse-transpose of the model matrix.
    const glm::mat3 normalMatrix = glm::inverse(glm::transpose(glm::mat3(model)));
    glUniform1i(u.instanced, 0);
    glUniformMatrix4fv(u.model, 1, GL_FALSE, &model[0][0]);
    if (u.normalMatrix >= 0) glUniformMatrix3fv(u.normalMatrix, 1, GL_FALSE, &normalMatrix[0][0]);
    m_scene.drawPlanet();

    // ---- Primitives, triangles, lamps (instanced, one draw per type) ----
    glUniform1i(u.instanced, 1);
    m_scene.drawProps();
}

void Realtime::renderShadowPass() {
    m_shadowMap.beginPass(settings.shadowCullFront);
    glUseProgram(m_shadowShader);
    glUniformMatrix4fv(m_shadowU.lightSpace, 1, GL_FALSE, &m_shadowMap.lightSpaceMatrix()[0][0]);
    drawGeometry(m_shadowU.geom);
    glUseProgram(0);
    m_shadowMap.endPass();
}

void Realtime::renderScenePass() {
    m_sceneTarget.bind();
    m_sceneTarget.clear();
    renderSky();
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glDisable(GL_BLEND);

    const ToonUniforms &u = m_toonU;
    glUseProgram(m_toonShader);

    glm::mat4 view   = m_camera.getViewMatrix();
    glm::mat4 proj   = m_camera.getProjectionMatrix();
    glm::vec3 camPos = m_camera.getPosition();
    glUniformMatrix4fv(u.view, 1, GL_FALSE, &view[0][0]);
    glUniformMatrix4fv(u.proj, 1, GL_FALSE, &proj[0][0]);
    glUniformMatrix4fv(u.lightSpace, 1, GL_FALSE, &m_shadowMap.lightSpaceMatrix()[0][0]);
    glUniform3fv(u.camPos, 1, &camPos[0]);

    // Sun
    glUniform3fv(u.lightDir, 1, &m_lightDir[0]);
    glUniform3f(u.lightColor,   1.10f, 1.00f, 0.95f);
    glUniform3f(u.ambientColor, 0.22f, 0.18f, 0.38f);

    // Point lights
    const std::vector<PointLight> &lights = m_scene.lights();
    const int numLights = std::min<int>(int(lights.size()), TestScene::kMaxLights);
    glUniform1i(u.numPointLights, numLights);
    for (int i = 0; i < numLights; ++i) {
        glUniform3fv(u.pointLights[i].position,    1, &lights[i].position[0]);
        glUniform3fv(u.pointLights[i].color,       1, &lights[i].color[0]);
        glUniform3fv(u.pointLights[i].attenuation, 1, &lights[i].attenuation[0]);
    }

    // Toon
    glUniform1i(u.toonBands,        settings.toonBands);
    glUniform3f(u.rimColor,         0.35f, 1.2f, 1.6f);
    glUniform1f(u.rimPower,         3.0f);
    glUniform1f(u.rimStrength,      settings.rimStrength);
    glUniform1f(u.emissiveStrength, settings.emissiveStrength);

    // Shadows
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, m_shadowMap.depthTexture());
    glUniform1i(u.shadowMap, 0);
    glUniform1i(u.shadowsEnabled,  settings.shadowsEnabled ? 1 : 0);
    glUniform1i(u.pcfRadius,       std::clamp(settings.pcfRadius, 0, 4));
    glUniform1f(u.shadowBiasMin,   settings.shadowBiasMin);
    glUniform1f(u.shadowBiasSlope, settings.shadowBiasSlope);

    drawGeometry(u.geom);

    glBindTexture(GL_TEXTURE_2D, 0);
    glUseProgram(0);
}

void Realtime::renderSky() {
    // Fullscreen pass drawn first; it never writes depth, so all geometry covers it.
    glDisable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);
    glUseProgram(m_skyShader);

    const glm::mat4 invViewProj = glm::inverse(m_camera.getProjectionMatrix() * m_camera.getViewMatrix());
    const glm::vec3 camPos = m_camera.getPosition();
    const glm::vec3 toSun  = -m_lightDir;
    glUniformMatrix4fv(m_skyU.invViewProj, 1, GL_FALSE, &invViewProj[0][0]);
    glUniform3fv(m_skyU.camPos, 1, &camPos[0]);
    glUniform3fv(m_skyU.toSun,  1, &toSun[0]);
    glUniform3f(m_skyU.bgColor,  0.02f, 0.01f, 0.05f);   // same as SceneTarget::clear
    glUniform3f(m_skyU.sunColor, 6.0f, 5.0f, 3.6f);      // HDR: well above the bloom threshold
    glUniform1f(m_skyU.sunCosRadius, std::cos(glm::radians(3.f)));
    glUniform1i(m_skyU.showSun, settings.showSun ? 1 : 0);
    m_quad.draw();

    glUseProgram(0);
    glDepthMask(GL_TRUE);
}

void Realtime::renderComposite(GLuint bloomTex, GLuint targetFbo, int w, int h) {
    glBindFramebuffer(GL_FRAMEBUFFER, targetFbo);
    glViewport(0, 0, w, h);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_BLEND);
    glClearColor(0.f, 0.f, 0.f, 1.f);
    glClear(GL_COLOR_BUFFER_BIT);

    const CompositeUniforms &u = m_compositeU;
    glUseProgram(m_compositeShader);

    auto bindTex = [](int unit, GLuint tex, GLint location) {
        glActiveTexture(GL_TEXTURE0 + unit);
        glBindTexture(GL_TEXTURE_2D, tex);
        glUniform1i(location, unit);
    };
    bindTex(0, m_sceneTarget.colorTexture(),  u.scene);
    bindTex(1, bloomTex,                      u.bloom);
    bindTex(2, m_sceneTarget.depthTexture(),  u.depth);
    bindTex(3, m_sceneTarget.normalTexture(), u.normal);
    bindTex(4, m_shadowMap.depthTexture(),    u.shadowMap);

    glUniform1i(u.bloomEnabled,  settings.bloomEnabled ? 1 : 0);
    glUniform1f(u.bloomStrength, settings.bloomStrength);
    glUniform1f(u.exposure,      settings.exposure);
    glUniform1i(u.tonemapper,    settings.tonemapper);
    glUniform1i(u.debugView,     settings.debugView);
    glUniform1f(u.nearPlane,     settings.nearPlane);
    glUniform1f(u.farPlane,      settings.farPlane);

    m_quad.draw();

    for (int unit = 4; unit >= 0; --unit) {
        glActiveTexture(GL_TEXTURE0 + unit);
        glBindTexture(GL_TEXTURE_2D, 0);
    }
    glUseProgram(0);
    glEnable(GL_DEPTH_TEST);
}

// ============================================================================
// Saving images + test cases
// ============================================================================

bool Realtime::saveImage(const QString &filePath, int w, int h) {
    if (!m_glReady || w <= 0 || h <= 0) return false;
    makeCurrent();

    // [From Lab 11] FBO creation pattern (gen texture, attach, check completeness).
    // Offscreen LDR target (same idea as Lab 11's FBO, but with a color texture we read back).
    GLuint fbo = 0, tex = 0;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glBindTexture(GL_TEXTURE_2D, 0);
    glGenFramebuffers(1, &fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tex, 0);

    bool ok = glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
    if (!ok) std::cerr << "saveImage: framebuffer incomplete" << std::endl;

    if (ok) {
        // Render at exactly w x h, independent of the window size.
        m_sceneTarget.resize(w, h);
        m_bloom.resize(w, h);
        m_camera.setAspectRatio(float(w) / float(h));

        renderFrame(fbo, w, h);

        std::vector<unsigned char> pixels(size_t(w) * h * 4);
        glBindFramebuffer(GL_FRAMEBUFFER, fbo);
        glPixelStorei(GL_PACK_ALIGNMENT, 1);
        glReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());

        QImage image(pixels.data(), w, h, QImage::Format_RGBA8888);
#if QT_VERSION >= QT_VERSION_CHECK(6, 9, 0)
        QImage flipped = image.flipped(Qt::Vertical);   // GL origin is bottom-left
#else
        QImage flipped = image.mirrored();
#endif
        ok = flipped.save(filePath);
        if (!ok) std::cerr << "Failed to save image to " << filePath.toStdString() << std::endl;

        // Restore the on-screen sizes.
        m_sceneTarget.resize(fbWidth(), fbHeight());
        m_bloom.resize(fbWidth(), fbHeight());
        m_camera.setAspectRatio(float(width()) / float(std::max(height(), 1)));
    }

    glBindFramebuffer(GL_FRAMEBUFFER, defaultFramebufferObject());
    glDeleteFramebuffers(1, &fbo);
    glDeleteTextures(1, &tex);
    doneCurrent();
    update();
    return ok;
}

int Realtime::renderTestCases(const QString &outputDir) {
    if (!m_glReady) { std::cerr << "GL not ready; cannot render tests" << std::endl; return -1; }
    QDir().mkpath(outputDir);

    const Settings saved = settings;
    const CameraMode savedMode = m_camera.getMode();
    int failures = 0;

    for (const TestCase &tc : testCases()) {
        settings = Settings{};       // every case starts from the defaults
        settings.autoSpin = false;
        tc.apply(settings);

        m_camera.setMode(CameraMode::Orbit);
        m_camera.setOrbitDistance(tc.camDistance);
        m_camera.setOrbitAngles(glm::radians(tc.camYawDeg), glm::radians(tc.camPitchDeg));

        const QString path = QDir(outputDir).filePath(QString::fromStdString(tc.name) + ".png");
        QElapsedTimer t; t.start();
        bool ok = saveImage(path, 960, 600);

        makeCurrent();                       // any GL error during the frame also fails the case
        for (GLenum e = glGetError(); e != GL_NO_ERROR; e = glGetError()) {
            std::cerr << "  GL error 0x" << std::hex << e << std::dec << " in " << tc.name << std::endl;
            ok = false;
        }
        doneCurrent();

        std::cout << (ok ? "[ok]   " : "[FAIL] ") << tc.name << "  (" << t.elapsed() << " ms)" << std::endl;
        if (!ok) ++failures;
    }

    settings = saved;
    m_camera.setMode(savedMode);
    settingsChanged();
    return failures;
}

// ============================================================================
// Input
// ============================================================================

glm::vec2 Realtime::toNdc(const glm::vec2 &p) const {
    float s = float(std::max(1, std::min(width(), height())));   // keep arcball circular
    return glm::vec2((2.f * p.x - width()) / s, (height() - 2.f * p.y) / s);
}

// [From Project 5 / CS1230 lab stencil] key/mouse/timer event handlers (m_keyMap,
// m_mouseDown, m_prev_mouse_pos, deltaTime from m_elapsedTimer). Sun controls,
// arcball and debug keys are our own additions.
void Realtime::keyPressEvent(QKeyEvent *event) {
    // Arrow keys move the sun (5 deg per press, Shift = 1 deg). Auto-repeat is fine here: hold to sweep.
    const float step = event->modifiers().testFlag(Qt::ShiftModifier) ? 1.f : 5.f;
    switch (event->key()) {
    case Qt::Key_Left:  moveSun(-step, 0.f); return;
    case Qt::Key_Right: moveSun( step, 0.f); return;
    case Qt::Key_Up:    moveSun(0.f,  step); return;
    case Qt::Key_Down:  moveSun(0.f, -step); return;
    default: break;
    }
    if (event->isAutoRepeat()) return;   // OS key-repeat would otherwise toggle the key state
    m_keyMap[Qt::Key(event->key())] = true;

    if (event->key() == Qt::Key_C) m_camera.toggleMode();          // Orbit <-> First person
    if (event->key() >= Qt::Key_0 && event->key() <= Qt::Key_4)    // debug views
        settings.debugView = event->key() - Qt::Key_0;
    update();
}

void Realtime::keyReleaseEvent(QKeyEvent *event) {
    if (event->isAutoRepeat()) return;   // otherwise holding W "releases" it on every repeat
    m_keyMap[Qt::Key(event->key())] = false;
}

void Realtime::focusOutEvent(QFocusEvent *event) {
    // A key released while another window has focus never sends a release event;
    // without this the camera would keep sliding forever.
    for (auto &entry : m_keyMap) entry.second = false;
    m_mouseDown = false;
    m_sunDrag   = false;
    QOpenGLWidget::focusOutEvent(event);
}

void Realtime::mousePressEvent(QMouseEvent *event) {
    if (event->button() == Qt::LeftButton)  m_mouseDown = true;
    if (event->button() == Qt::RightButton) m_sunDrag   = true;
    m_prev_mouse_pos = glm::vec2(event->position().x(), event->position().y());
}

void Realtime::mouseReleaseEvent(QMouseEvent *event) {
    if (!event->buttons().testFlag(Qt::LeftButton))  m_mouseDown = false;
    if (!event->buttons().testFlag(Qt::RightButton)) m_sunDrag   = false;
}

void Realtime::mouseMoveEvent(QMouseEvent *event) {
    glm::vec2 curr(event->position().x(), event->position().y());

    // Right-drag: move the sun (left/right = azimuth, up/down = elevation, 0.3 deg per pixel).
    if (m_sunDrag && !m_mouseDown) {
        glm::vec2 d = curr - m_prev_mouse_pos;
        m_prev_mouse_pos = curr;
        moveSun(d.x * 0.3f, -d.y * 0.3f);
        return;
    }
    if (!m_mouseDown) return;

    if (m_camera.getMode() == CameraMode::Orbit) {
        m_camera.arcballRotate(toNdc(m_prev_mouse_pos), toNdc(curr));
    } else {
        glm::vec2 d = curr - m_prev_mouse_pos;
        m_camera.mouseLook(d.x, d.y);
    }
    m_prev_mouse_pos = curr;
    update(); // asks for a PaintGL() call to occur
}

void Realtime::wheelEvent(QWheelEvent *event) {
    m_camera.zoom(event->angleDelta().y() / 120.f);
    update();
}

// [From Project 5 / CS1230 lab stencil] timerEvent: deltaTime + WASD/Space/Ctrl movement.
void Realtime::timerEvent(QTimerEvent *event) {
    (void)event;
    int elapsedms   = m_elapsedTimer.elapsed();
    float deltaTime = elapsedms * 0.001f;
    m_elapsedTimer.restart();

    glm::vec3 dir(0.f);   // x = right, y = up, z = forward
    if (m_keyMap[Qt::Key_W])     dir.z += 1.f;
    if (m_keyMap[Qt::Key_S])     dir.z -= 1.f;
    if (m_keyMap[Qt::Key_D])     dir.x += 1.f;
    if (m_keyMap[Qt::Key_A])     dir.x -= 1.f;
    if (m_keyMap[Qt::Key_Space]) dir.y += 1.f;
    // On macOS Qt reports Cmd as Key_Control and Ctrl as Key_Meta: accept both.
    if (m_keyMap[Qt::Key_Control] || m_keyMap[Qt::Key_Meta]) dir.y -= 1.f;
    m_camera.moveLocal(dir, deltaTime);

    if (settings.autoSpin && !m_mouseDown) m_camera.autoSpin(deltaTime, 0.15f);

    update();   // schedule paintGL (auto spin animates every frame)
}
