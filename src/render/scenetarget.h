#pragma once
#include <GL/glew.h>

// HDR scene framebuffer (the "depth buffers" feature lives here).
//   color0 : RGBA16F  – lit, toon-shaded HDR color (values can exceed 1.0)
//   color1 : RGBA16F  – view-space normal (xyz), used by outlines
//   depth  : DEPTH24  – stored as a *texture* so later passes can sample it
//                       (outlines, fog, depth debug view)
class SceneTarget {
public:
    void init(int width, int height);
    void resize(int width, int height);
    void cleanup();

    void bind() const;          // bind + set viewport + glDrawBuffers(2)
    void clear() const;         // clears color, normal and depth

    GLuint fbo()          const { return m_fbo; }
    GLuint colorTexture() const { return m_color; }
    GLuint normalTexture()const { return m_normal; }
    GLuint depthTexture() const { return m_depth; }
    int width()  const { return m_width; }
    int height() const { return m_height; }

private:
    void createAttachments();
    void deleteAttachments();

    GLuint m_fbo = 0, m_color = 0, m_normal = 0, m_depth = 0;
    int m_width = 0, m_height = 0;
};
