#pragma once
#include <GL/glew.h>

// Draws a single triangle that covers the whole screen.
// No VBO needed: positions/UVs are generated from gl_VertexID in fullscreen.vert.
// (Core profile still requires *a* VAO to be bound, so we keep an empty one.)
class FullscreenQuad {
public:
    void init()    { if (!m_vao) glGenVertexArrays(1, &m_vao); }
    void cleanup() { if (m_vao) { glDeleteVertexArrays(1, &m_vao); m_vao = 0; } }
    void draw() const {
        glBindVertexArray(m_vao);
        glDrawArrays(GL_TRIANGLES, 0, 3);
        glBindVertexArray(0);
    }
private:
    GLuint m_vao = 0;
};
