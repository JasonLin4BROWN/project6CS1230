#include "mesh.h"
#include <cstddef>

// [From Lab 8 / Project 5] VAO + VBO setup: glGen*, glBufferData, glVertexAttribPointer.
// (EBO and the extra color/emissive attributes are our own.)
void Mesh::upload(const std::vector<Vertex> &vertices, const std::vector<GLuint> &indices) {
    if (!m_vao) {
        glGenVertexArrays(1, &m_vao);
        glGenBuffers(1, &m_vbo);
        glGenBuffers(1, &m_ebo);
    }
    m_indexCount = (GLsizei)indices.size();

    glBindVertexArray(m_vao);

    glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex), vertices.data(), GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(GLuint), indices.data(), GL_STATIC_DRAW);

    const GLsizei stride = sizeof(Vertex);


    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, (void *)offsetof(Vertex, position));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, stride, (void *)offsetof(Vertex, normal));
    glEnableVertexAttribArray(2);

    glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, stride, (void *)offsetof(Vertex, color));
    glEnableVertexAttribArray(3);
    glVertexAttribPointer(3, 1, GL_FLOAT, GL_FALSE, stride, (void *)offsetof(Vertex, emissive));

    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}

void Mesh::setInstances(const std::vector<Instance> &instances) {
    if (!m_vao) return;                  // upload() first
    m_instanceCount = (GLsizei)instances.size();
    if (!m_instanceVbo) glGenBuffers(1, &m_instanceVbo);

    glBindVertexArray(m_vao);
    glBindBuffer(GL_ARRAY_BUFFER, m_instanceVbo);
    glBufferData(GL_ARRAY_BUFFER, instances.size() * sizeof(Instance),
                 instances.data(), GL_DYNAMIC_DRAW);

    // A mat4 attribute takes 4 consecutive locations (one vec4 column each).
    const GLsizei stride = sizeof(Instance);
    for (int i = 0; i < 4; ++i) {
        GLuint loc = 4 + i;
        glEnableVertexAttribArray(loc);
        glVertexAttribPointer(loc, 4, GL_FLOAT, GL_FALSE, stride,
                              (void *)(offsetof(Instance, model) + sizeof(glm::vec4) * i));
        glVertexAttribDivisor(loc, 1);   // advance once per instance, not per vertex
    }
    glEnableVertexAttribArray(8);
    glVertexAttribPointer(8, 4, GL_FLOAT, GL_FALSE, stride, (void *)offsetof(Instance, tint));
    glVertexAttribDivisor(8, 1);

    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}

void Mesh::draw() const {
    if (!m_vao || m_indexCount == 0) return;
    glBindVertexArray(m_vao);
    if (isInstanced()) {
        if (m_instanceCount > 0)
            glDrawElementsInstanced(GL_TRIANGLES, m_indexCount, GL_UNSIGNED_INT, nullptr, m_instanceCount);
    } else {
        glDrawElements(GL_TRIANGLES, m_indexCount, GL_UNSIGNED_INT, nullptr);
    }
    glBindVertexArray(0);
}

void Mesh::cleanup() {
    if (m_instanceVbo) glDeleteBuffers(1, &m_instanceVbo);
    if (m_ebo)         glDeleteBuffers(1, &m_ebo);
    if (m_vbo)         glDeleteBuffers(1, &m_vbo);
    if (m_vao)         glDeleteVertexArrays(1, &m_vao);
    m_vao = m_vbo = m_ebo = m_instanceVbo = 0;
    m_indexCount = m_instanceCount = 0;
}
