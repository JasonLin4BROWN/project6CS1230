#include "testscene.h"

#include <algorithm>
#include <cmath>
#include <random>
#include <glm/gtc/constants.hpp>

namespace {

using Rng = std::mt19937;

float randf(Rng &rng, float lo, float hi) {
    return std::uniform_real_distribution<float>(lo, hi)(rng);
}

// Uniformly distributed direction on the unit sphere.
glm::vec3 randomDir(Rng &rng) {
    float z   = randf(rng, -1.f, 1.f);
    float phi = randf(rng, 0.f, glm::two_pi<float>());
    float r   = std::sqrt(1.f - z * z);
    return glm::vec3(r * std::cos(phi), r * std::sin(phi), z);
}

// Random direction that keeps at least `minAngle` (radians) from everything in `used`.
// Falls back to the last candidate if the sphere is too crowded.
glm::vec3 spacedDir(Rng &rng, std::vector<glm::vec3> &used, float minAngle) {
    const float cosMin = std::cos(minAngle);
    glm::vec3 d(0.f, 1.f, 0.f);
    for (int tries = 0; tries < 40; ++tries) {
        d = randomDir(rng);
        bool ok = std::none_of(used.begin(), used.end(),
                               [&](const glm::vec3 &u) { return glm::dot(u, d) > cosMin; });
        if (ok) break;
    }
    used.push_back(d);
    return d;
}

// Model matrix that stands a unit primitive (y in [-0.5, 0.5]) on the sphere at `dir`:
// local +y -> surface normal, random yaw about it, non-uniform scale (width, height, width).
glm::mat4 standOnSphere(Rng &rng, const glm::vec3 &dir, float radius, float width, float height) {
    glm::vec3 up     = dir;
    glm::vec3 helper = std::abs(up.y) < 0.9f ? glm::vec3(0, 1, 0) : glm::vec3(1, 0, 0);
    glm::vec3 right  = glm::normalize(glm::cross(helper, up));
    glm::vec3 fwd    = glm::cross(right, up);
    float yaw = randf(rng, 0.f, glm::two_pi<float>());
    glm::vec3 r2 = right * std::cos(yaw) + fwd * std::sin(yaw);
    glm::vec3 f2 = glm::cross(r2, up);

    const float sink = 0.02f;   // bury the base slightly so it never floats on the curved surface
    glm::mat4 m(1.f);
    m[0] = glm::vec4(r2 * width, 0.f);
    m[1] = glm::vec4(up * height, 0.f);
    m[2] = glm::vec4(f2 * width, 0.f);
    m[3] = glm::vec4(dir * (radius + 0.5f * height - sink), 1.f);
    return m;
}

// Soft Kurzgesagt-ish palette for the props and a neon palette for the lights.
const glm::vec3 kPropPalette[] = {
    { 0.35f, 0.85f, 0.90f }, { 1.00f, 0.50f, 0.40f }, { 1.00f, 0.80f, 0.30f },
    { 0.75f, 0.60f, 1.00f }, { 0.50f, 0.95f, 0.60f }, { 0.95f, 0.90f, 0.95f },
};
const glm::vec3 kLightPalette[] = {
    { 1.00f, 0.35f, 0.60f }, { 0.30f, 0.80f, 1.00f }, { 1.00f, 0.75f, 0.25f },
    { 0.45f, 1.00f, 0.50f }, { 0.75f, 0.45f, 1.00f }, { 1.00f, 0.50f, 0.20f },
    { 0.30f, 1.00f, 0.90f }, { 1.00f, 1.00f, 1.00f },
};

} // namespace

// ============================================================================

void TestScene::buildMeshes(int p1, int p2) {
    std::vector<Vertex> v;
    std::vector<GLuint> idx;

    // Planet: unit sphere (radius 0.5) scaled up in place so u_model stays the identity.
    {
        MeshBuilder b(v, idx, glm::vec3(0.55f, 0.45f, 0.75f));
        shapes::sphere(b, p1, p2);
        for (Vertex &vert : v) vert.position *= 2.f * m_params.planetRadius;
        m_planet.upload(v, idx);
    }

    // Props: white geometry, the per-instance tint gives each copy its color.
    for (int t = 0; t < kPrimTypes; ++t) {
        v.clear(); idx.clear();
        MeshBuilder b(v, idx);
        shapes::build(PrimitiveType(t), b, 3, 16);
        m_props[t].upload(v, idx);
    }

    // Lamps: small spheres; tint.a = 1 makes them fully emissive.
    v.clear(); idx.clear();
    MeshBuilder b(v, idx);
    shapes::sphere(b, 8, 12);
    m_lamps.upload(v, idx);
}

void TestScene::generate(const Params &params) {
    cleanup();
    m_params = params;
    Rng rng(params.seed);
    const float R = params.planetRadius;

    buildMeshes(params.planetParam1, params.planetParam2);

    std::vector<glm::vec3> used;   // directions already taken (keeps props from overlapping)
    std::array<std::vector<Instance>, kPrimTypes> instances;
    const int paletteSize = int(std::size(kPropPalette));

    // ---------------- Primitives (cube / cone / cylinder / sphere) ----------------
    for (int i = 0; i < std::max(0, params.primitiveCount); ++i) {
        int type = std::uniform_int_distribution<int>(0, int(PrimitiveType::Sphere))(rng);
        glm::vec3 dir = spacedDir(rng, used, 0.16f);

        float width  = randf(rng, 0.12f, 0.22f);
        float height = (PrimitiveType(type) == PrimitiveType::Sphere) ? width : randf(rng, 0.15f, 0.45f);

        Instance inst;
        inst.model = standOnSphere(rng, dir, R, width, height);
        inst.tint  = glm::vec4(kPropPalette[std::uniform_int_distribution<int>(0, paletteSize - 1)(rng)], 0.f);
        instances[type].push_back(inst);
    }

    // ---------------- Triangles (lab 8 triangle, standing up like fins) ----------------
    for (int i = 0; i < std::max(0, params.triangleCount); ++i) {
        glm::vec3 dir = spacedDir(rng, used, 0.12f);
        Instance inst;
        inst.model = standOnSphere(rng, dir, R, randf(rng, 0.15f, 0.3f), randf(rng, 0.2f, 0.4f));
        inst.tint  = glm::vec4(kPropPalette[std::uniform_int_distribution<int>(0, paletteSize - 1)(rng)], 0.f);
        instances[int(PrimitiveType::Triangle)].push_back(inst);
    }

    for (int t = 0; t < kPrimTypes; ++t) m_props[t].setInstances(instances[t]);

    // ---------------- Point lights (+ glowing lamp spheres) ----------------
    const int lightCount = std::clamp(params.lightCount, 0, kMaxLights);
    std::vector<Instance> lamps;
    for (int i = 0; i < lightCount; ++i) {
        glm::vec3 dir = spacedDir(rng, used, 0.3f);
        PointLight light;
        light.position    = dir * (R + 0.35f);
        light.color       = kLightPalette[i % int(std::size(kLightPalette))];
        light.attenuation = glm::vec3(1.f, 0.5f, 4.f);
        m_lights.push_back(light);

        const float s = 0.12f;   // lamp diameter
        Instance inst;
        inst.model = glm::mat4(s);
        inst.model[3] = glm::vec4(light.position, 1.f);
        inst.tint  = glm::vec4(light.color, 1.f);
        lamps.push_back(inst);
    }
    m_lamps.setInstances(lamps);

    m_boundingRadius = R + 0.5f;   // tallest prop (0.45) / lamps (0.35 + 0.04)
}

void TestScene::drawPlanet() const { m_planet.draw(); }

void TestScene::drawProps() const {
    for (const Mesh &m : m_props) m.draw();
    m_lamps.draw();
}

void TestScene::cleanup() {
    m_planet.cleanup();
    for (Mesh &m : m_props) m.cleanup();
    m_lamps.cleanup();
    m_lights.clear();
}
