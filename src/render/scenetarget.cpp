#include "scenetarget.h"
#include <iostream>

namespace {
GLuint makeTexture(GLint internalFormat, GLenum format, GLenum type, int w, int h) {
    GLuint tex;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glTexImage2D(GL_TEXTURE_2D, 0, internalFormat, w, h, 0, format, type, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glBindTexture(GL_TEXTURE_2D, 0);
    return tex;
}
}

// [From Lab 11] FBO setup (gen framebuffer, attach textures, completeness check).
// Differences: depth is a texture (not a renderbuffer) and there are 2 color attachments (MRT).
void SceneTarget::init(int width, int height) {
    m_width = width; m_height = height;
    glGenFramebuffers(1, &m_fbo);
    createAttachments();
}

void SceneTarget::createAttachments() {
    m_color  = makeTexture(GL_RGBA16F, GL_RGBA, GL_FLOAT, m_width, m_height);
    m_normal = makeTexture(GL_RGBA16F, GL_RGBA, GL_FLOAT, m_width, m_height);
    m_depth  = makeTexture(GL_DEPTH_COMPONENT24, GL_DEPTH_COMPONENT, GL_FLOAT, m_width, m_height);
    // Depth is read with plain texture() later, so use NEAREST.
    glBindTexture(GL_TEXTURE_2D, m_depth);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glBindTexture(GL_TEXTURE_2D, 0);

    glBindFramebuffer(GL_FRAMEBUFFER, m_fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, m_color, 0);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT1, GL_TEXTURE_2D, m_normal, 0);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT,  GL_TEXTURE_2D, m_depth, 0);

    GLenum bufs[2] = { GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1 };
    glDrawBuffers(2, bufs);

    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
        std::cerr << "[SceneTarget] framebuffer incomplete!" << std::endl;
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void SceneTarget::deleteAttachments() {
    GLuint texs[3] = { m_color, m_normal, m_depth };
    glDeleteTextures(3, texs);
    m_color = m_normal = m_depth = 0;
}

void SceneTarget::resize(int width, int height) {
    if (width == m_width && height == m_height) return;
    m_width = width; m_height = height;
    deleteAttachments();
    createAttachments();
}

void SceneTarget::cleanup() {
    deleteAttachments();
    if (m_fbo) { glDeleteFramebuffers(1, &m_fbo); m_fbo = 0; }
}

void SceneTarget::bind() const {
    glBindFramebuffer(GL_FRAMEBUFFER, m_fbo);
    glViewport(0, 0, m_width, m_height);
}

void SceneTarget::clear() const {
    // Background = deep space color in HDR (index 0), normals cleared to 0 (index 1).
    const GLfloat bg[4]     = { 0.002f, 0.001f, 0.05f, 1.f };
    const GLfloat zero[4]   = { 0.f, 0.f, 0.f, 0.f };
    const GLfloat one       = 1.f;
    glClearBufferfv(GL_COLOR, 0, bg);
    glClearBufferfv(GL_COLOR, 1, zero);
    glClearBufferfv(GL_DEPTH, 0, &one);
}
