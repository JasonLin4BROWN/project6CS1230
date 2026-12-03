#pragma once
#include <GL/glew.h>
#include <glm/glm.hpp>
#include <vector>
#include "fullscreenquad.h"

// Progressive downsample / upsample bloom
// (Jimenez 2014 "CoD: Advanced Warfare"; LearnOpenGL "Physically Based Bloom").
//
//   HDR scene ──prefilter+down──▶ mip0 ─down─▶ mip1 ─down─▶ ... mipN
//                                 mip0 ◀─up+mix── mip1 ◀─up+mix── ... mipN
//
// Upsampling is an energy-conserving LERP, not an add:
//   mip[i-1] = mix(mip[i-1], upsample(mip[i]), scatter)
// so the per-level weights sum to 1 and the bloom can never be brighter than the
// thresholded input, no matter how many mips there are. (The old GL_ONE/GL_ONE
// chain summed every level, i.e. ~mipCount x too bright.)
//
// Result is mip0 (half resolution). Composite adds it to the HDR scene
// BEFORE tonemapping: hdr += bloom * strength.
class Bloom {
public:
    void init(int width, int height, int mipCount = 6);
    void resize(int width, int height);
    void cleanup();

    struct Params {
        float threshold    = 1.5f;    // brightness where bloom starts (HDR units)
        float knee         = 0.3f;    // soft-threshold width
        float filterRadius = 0.005f;  // upsample tent radius in UV
        float scatter      = 0.7f;    // 0 = tight glow (mip0 only) .. 1 = widest glow (smallest mip only)
    };

    // Returns the bloom texture. Leaves its own FBO bound; caller rebinds.
    GLuint render(GLuint hdrSceneTexture, const Params &params, const FullscreenQuad &quad);

    GLuint bloomTexture() const { return m_mips.empty() ? 0 : m_mips[0].tex; }

private:
    struct Mip { GLuint tex = 0; glm::ivec2 size; };
    void createMips();
    void deleteMips();

    GLuint m_fbo = 0;
    GLuint m_downShader = 0, m_upShader = 0;
    std::vector<Mip> m_mips;
    int m_width = 0, m_height = 0, m_mipCount = 6;
};
