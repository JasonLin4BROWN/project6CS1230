#pragma once

// [From Lab 8 / Project 5] tessellation of Sphere/Cube/Cylinder/Cone/Triangle.
// Unit primitives, ported from Lab 8 / Project 5 (shapes.h) so the geometry
// conventions match the rest of the course:
//   Sphere   radius 0.5                     p1 = latitude bands (min 2), p2 = longitude wedges (min 3)
//   Cube     side 1                         p1 = squares per edge (min 1)
//   Cylinder radius 0.5, y in [-0.5, 0.5]   p1 = side bands / cap rings (min 1), p2 = wedges (min 3)
//   Cone     tip (0, 0.5, 0), base y = -0.5 p1 = side bands / cap rings (min 1), p2 = wedges (min 3)
//   Triangle Lab 8 triangle in the z = 0 plane, double sided here so it casts shadows
//
// The only difference from Project 5 is the output format: instead of
// interleaved [pos | normal] floats we write the shared Vertex struct
// (position, normal, color, emissive) used by every shader in this project.

#include <glm/glm.hpp>
#include <glm/gtc/constants.hpp>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

#include "render/mesh.h"

enum class PrimitiveType { Cube = 0, Cone, Cylinder, Sphere, Triangle, Count };

struct SurfacePoint {
    glm::vec3 position;
    glm::vec3 normal;
};

// Collects vertices and triangles. Shapes describe their surfaces as patches
// P(u, v) with u, v in [0, 1], and addGrid turns each patch into triangles.
class MeshBuilder {
public:
    MeshBuilder(std::vector<Vertex> &vertices, std::vector<GLuint> &indices,
                glm::vec3 color = glm::vec3(1.f), float emissive = 0.f)
        : m_vertices(vertices), m_indices(indices), m_color(color), m_emissive(emissive) {}

    GLuint addVertex(const glm::vec3 &p, const glm::vec3 &n) {
        m_vertices.push_back({ p, n, m_color, m_emissive });
        return GLuint(m_vertices.size() - 1);
    }

    // Skips zero-area triangles (rows that collapse at poles and cap centers).
    void addTriangle(GLuint a, GLuint b, GLuint c) {
        const glm::vec3 pa = m_vertices[a].position;
        const glm::vec3 n  = glm::cross(m_vertices[b].position - pa, m_vertices[c].position - pa);
        if (glm::dot(n, n) < 1e-14f) return;
        m_indices.insert(m_indices.end(), { a, b, c });
    }

    // rows x cols grid over the patch f(u, v). Triangles are counter-clockwise
    // when seen from the side dP/du x dP/dv points to, so patches are set up
    // with that cross product pointing outward. Returns the first vertex index.
    template <class SurfaceFn>
    GLuint addGrid(int rows, int cols, SurfaceFn &&f) {
        const GLuint first = GLuint(m_vertices.size());
        const int stride = cols + 1;
        for (int r = 0; r <= rows; ++r) {
            const float v = rows > 0 ? float(r) / float(rows) : 0.f;
            for (int c = 0; c <= cols; ++c) {
                const SurfacePoint s = f(float(c) / float(cols), v);
                addVertex(s.position, s.normal);
            }
        }
        for (int r = 0; r < rows; ++r) {
            for (int c = 0; c < cols; ++c) {
                const GLuint a = first + r * stride + c;  // (u,   v)
                const GLuint b = a + 1;                   // (u+1, v)
                const GLuint d = a + stride;              // (u,   v+1)
                const GLuint e = d + 1;                   // (u+1, v+1)
                addTriangle(a, b, e);
                addTriangle(a, e, d);
            }
        }
        return first;
    }

private:
    std::vector<Vertex> &m_vertices;
    std::vector<GLuint> &m_indices;
    glm::vec3 m_color;
    float     m_emissive;
};

namespace shapes {

constexpr float kRadius = 0.5f;
constexpr float kTwoPi  = 2.f * glm::pi<float>();

// Flat disk of radius 0.5 at height y facing +y (up) or -y.
inline void addCap(MeshBuilder &b, float y, bool up, int rings, int wedges) {
    const glm::vec3 n(0.f, up ? 1.f : -1.f, 0.f);
    b.addGrid(rings, wedges, [&](float u, float v) {
        const float theta = kTwoPi * u;
        const float r = kRadius * (up ? v : 1.f - v);
        return SurfacePoint{ glm::vec3(r * std::cos(theta), y, r * std::sin(theta)), n };
    });
}

// Gradient of the cone x^2 + z^2 = ((0.5 - y) / 2)^2 on its slanted side.
inline glm::vec3 coneSideNormal(float theta) {
    return glm::normalize(glm::vec3(std::cos(theta), 0.5f, std::sin(theta)));
}

inline void sphere(MeshBuilder &b, int p1, int p2) {
    const int bands  = std::max(2, p1);
    const int wedges = std::max(3, p2);
    b.addGrid(bands, wedges, [](float u, float v) {
        const float theta = kTwoPi * u;              // longitude
        const float phi   = glm::pi<float>() * v;    // 0 = north pole, pi = south pole
        const glm::vec3 n(std::sin(phi) * std::cos(theta), std::cos(phi), std::sin(phi) * std::sin(theta));
        return SurfacePoint{ kRadius * n, n };       // normal = p / r
    });
}

inline void cube(MeshBuilder &b, int p1) {
    const int n = std::max(1, p1);
    struct Face { glm::vec3 normal, vAxis; };
    static const Face faces[6] = {
        {{ 1, 0, 0}, {0, 1, 0}}, {{-1, 0, 0}, {0, 1, 0}},
        {{ 0, 1, 0}, {0, 0, 1}}, {{ 0,-1, 0}, {0, 0, 1}},
        {{ 0, 0, 1}, {0, 1, 0}}, {{ 0, 0,-1}, {0, 1, 0}},
    };
    for (const Face &f : faces) {
        // uAxis = vAxis x normal guarantees uAxis x vAxis = normal (outward)
        const glm::vec3 uAxis  = glm::cross(f.vAxis, f.normal);
        const glm::vec3 origin = 0.5f * (f.normal - uAxis - f.vAxis);
        b.addGrid(n, n, [&](float u, float v) {
            return SurfacePoint{ origin + u * uAxis + v * f.vAxis, f.normal };
        });
    }
}

inline void cylinder(MeshBuilder &b, int p1, int p2) {
    const int bands  = std::max(1, p1);
    const int wedges = std::max(3, p2);
    b.addGrid(bands, wedges, [](float u, float v) {
        const float theta = kTwoPi * u;
        const glm::vec3 radial(std::cos(theta), 0.f, std::sin(theta));
        return SurfacePoint{ kRadius * radial + glm::vec3(0.f, 0.5f - v, 0.f), radial };
    });
    addCap(b,  0.5f, true,  bands, wedges);
    addCap(b, -0.5f, false, bands, wedges);
}

inline void cone(MeshBuilder &b, int p1, int p2) {
    const int bands  = std::max(1, p1);
    const int wedges = std::max(3, p2);

    // Side without the tip row: s goes from 1/bands (just below the tip) to 1 (base).
    const GLuint first = b.addGrid(bands - 1, wedges, [&](float u, float v) {
        const float s = (1.f + v * float(bands - 1)) / float(bands);
        const float theta = kTwoPi * u;
        return SurfacePoint{ glm::vec3(kRadius * s * std::cos(theta), 0.5f - s, kRadius * s * std::sin(theta)),
                             coneSideNormal(theta) };
    });
    // Lab 8 convention: one tip vertex per wedge, normal = average of the wedge's side normals.
    for (int c = 0; c < wedges; ++c) {
        const float midTheta = kTwoPi * (float(c) + 0.5f) / float(wedges);
        const GLuint tip = b.addVertex(glm::vec3(0.f, 0.5f, 0.f), coneSideNormal(midTheta));
        b.addTriangle(tip, first + c + 1, first + c);
    }
    addCap(b, -0.5f, false, bands, wedges);
}

// Lab 8 Triangle (top-left, bottom-left, bottom-right in z = 0), emitted twice
// with opposite winding / normals so it is visible and casts shadows from both sides.
inline void triangle(MeshBuilder &b) {
    const glm::vec3 tl(-0.5f, 0.5f, 0.f), bl(-0.5f, -0.5f, 0.f), br(0.5f, -0.5f, 0.f);
    const glm::vec3 n = glm::normalize(glm::cross(bl - tl, br - tl));   // (0, 0, 1)
    GLuint a = b.addVertex(tl, n), c = b.addVertex(bl, n), d = b.addVertex(br, n);
    b.addTriangle(a, c, d);
    a = b.addVertex(tl, -n); c = b.addVertex(bl, -n); d = b.addVertex(br, -n);
    b.addTriangle(a, d, c);
}

inline void build(PrimitiveType type, MeshBuilder &b, int p1, int p2) {
    switch (type) {
    case PrimitiveType::Cube:     cube(b, p1);         break;
    case PrimitiveType::Cone:     cone(b, p1, p2);     break;
    case PrimitiveType::Cylinder: cylinder(b, p1, p2); break;
    case PrimitiveType::Sphere:   sphere(b, p1, p2);   break;
    case PrimitiveType::Triangle: triangle(b);         break;
    default: break;
    }
}

} // namespace shapes
