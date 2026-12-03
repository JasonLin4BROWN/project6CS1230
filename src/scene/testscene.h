#pragma once

#include <array>
#include <cstdint>
#include <vector>
#include <glm/glm.hpp>

#include "render/mesh.h"
#include "scene/shapes.h"

// ============================================================================
// TEST SCENE for the Project 6 rendering features (depth buffer, bloom, shadows).
//
// A simple tessellated sphere ("planet") with randomly placed primitives
// (cube / cone / cylinder / sphere / triangle) standing on its surface, plus a
// handful of colored point lights hovering above it. Each point light is drawn
// as a small emissive sphere so it shows up in the bloom pass.
//
// The renderer only needs:
//   drawPlanet()     – non-instanced draw (uses u_model)
//   drawProps()      – instanced draws, one per primitive type (+ lamps)
//   lights()         – point lights for the toon shader
//   boundingRadius() – for fitting the shadow map
// ============================================================================

struct PointLight {
    glm::vec3 position;
    glm::vec3 color;
    glm::vec3 attenuation;   // (c1, c2, c3): f_att = min(1, 1 / (c1 + c2 d + c3 d^2)), as in Project 5
};

class TestScene {
public:
    static constexpr int kMaxLights = 8;   // must match MAX_LIGHTS in toon.frag

    struct Params {
        uint32_t seed           = 1230;
        int   planetParam1      = 40;      // sphere latitude bands
        int   planetParam2      = 60;      // sphere longitude wedges
        float planetRadius      = 1.6f;
        int   primitiveCount    = 40;      // cubes, cones, cylinders, spheres
        int   triangleCount     = 20;
        int   lightCount        = 4;       // clamped to [0, kMaxLights]
        bool operator==(const Params &) const = default;
    };

    void generate(const Params &params);
    void drawPlanet() const;
    void drawProps() const;
    void cleanup();

    const std::vector<PointLight> &lights() const { return m_lights; }
    float boundingRadius() const { return m_boundingRadius; }
    float planetRadius()   const { return m_params.planetRadius; }

private:
    void buildMeshes(int p1, int p2);

    static constexpr int kPrimTypes = int(PrimitiveType::Count);
    Mesh m_planet;
    std::array<Mesh, kPrimTypes> m_props;   // one instanced Mesh per primitive type
    Mesh m_lamps;                           // small emissive spheres at each point light

    std::vector<PointLight> m_lights;
    Params m_params;
    float  m_boundingRadius = 2.f;
};
