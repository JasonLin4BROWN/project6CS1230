#pragma once

// Defined before including GLEW to suppress deprecation messages on macOS
#ifdef __APPLE__
#define GL_SILENCE_DEPRECATION
#endif
#include <GL/glew.h>
#include <glm/glm.hpp>
#include <vector>

// Shared vertex layout used by toon.vert and shadow.vert:
//   location 0 : position  (vec3)
//   location 1 : normal    (vec3)
//   location 2 : color     (vec3)
//   location 3 : emissive  (float, 0..1 mask)
//   location 4-7 : per-instance model matrix (mat4, divisor 1) – instanced meshes only
//   location 8   : per-instance tint (vec4, divisor 1): rgb multiplies the vertex
//                  color, a is added to the emissive mask (lamps glow)
struct Vertex {
    glm::vec3 position;
    glm::vec3 normal;
    glm::vec3 color;
    float     emissive = 0.f;
};

struct Instance {
    glm::mat4 model = glm::mat4(1.f);
    glm::vec4 tint  = glm::vec4(1.f, 1.f, 1.f, 0.f);
};

// GPU mesh (one VAO + VBO + EBO, like GLMesh in Project 5).
// If setInstances() is called, draw() uses glDrawElementsInstanced.
class Mesh {
public:
    Mesh() = default;
    Mesh(const Mesh &) = delete;              // owns GL handles: no accidental copies
    Mesh &operator=(const Mesh &) = delete;

    void upload(const std::vector<Vertex> &vertices, const std::vector<GLuint> &indices);
    void setInstances(const std::vector<Instance> &instances);
    void draw() const;
    void cleanup();

    bool isInstanced()  const { return m_instanceVbo != 0; }
    GLsizei indexCount() const { return m_indexCount; }
    GLsizei instanceCount() const { return m_instanceCount; }

private:
    GLuint  m_vao = 0, m_vbo = 0, m_ebo = 0, m_instanceVbo = 0;
    GLsizei m_indexCount = 0, m_instanceCount = 0;
};
