#include "bloom.h"
#include "utils/shaderloader.h"
#include <algorithm>
#include <iostream>

void Bloom::init(int width, int height, int mipCount) {
    m_width = width; m_height = height; m_mipCount = mipCount;

    m_downShader = ShaderLoader::createShaderProgram(":/resources/shaders/fullscreen.vert",
                                                     ":/resources/shaders/bloom_down.frag");
    m_upShader   = ShaderLoader::createShaderProgram(":/resources/shaders/fullscreen.vert",
                                                     ":/resources/shaders/bloom_up.frag");
    glGenFramebuffers(1, &m_fbo);
    createMips();
}

void Bloom::createMips() {
    glm::ivec2 size(std::max(1, m_width / 2), std::max(1, m_height / 2));
    for (int i = 0; i < m_mipCount; ++i) {
        Mip mip;
        mip.size = size;
        glGenTextures(1, &mip.tex);
        glBindTexture(GL_TEXTURE_2D, mip.tex);
        // R11G11B10F is the classic bloom format: HDR, half the memory of RGBA16F.
        glTexImage2D(GL_TEXTURE_2D, 0, GL_R11F_G11F_B10F, size.x, size.y, 0, GL_RGB, GL_FLOAT, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        m_mips.push_back(mip);
        size = glm::max(size / 2, glm::ivec2(1));
    }
    glBindTexture(GL_TEXTURE_2D, 0);

    glBindFramebuffer(GL_FRAMEBUFFER, m_fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, m_mips[0].tex, 0);
    GLenum buf = GL_COLOR_ATTACHMENT0;
    glDrawBuffers(1, &buf);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
        std::cerr << "[Bloom] framebuffer incomplete!" << std::endl;
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void Bloom::deleteMips() {
    for (Mip &m : m_mips) glDeleteTextures(1, &m.tex);
    m_mips.clear();
}

void Bloom::resize(int width, int height) {
    if (width == m_width && height == m_height) return;
    m_width = width; m_height = height;
    deleteMips();
    createMips();
}

void Bloom::cleanup() {
    deleteMips();
    if (m_fbo) { glDeleteFramebuffers(1, &m_fbo); m_fbo = 0; }
    if (m_downShader) { glDeleteProgram(m_downShader); m_downShader = 0; }
    if (m_upShader)   { glDeleteProgram(m_upShader);   m_upShader = 0; }
}

GLuint Bloom::render(GLuint hdrSceneTexture, const Params &p, const FullscreenQuad &quad) {
    if (m_mips.empty()) return 0;
    glBindFramebuffer(GL_FRAMEBUFFER, m_fbo);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_BLEND);

    // ---------- Downsample chain ----------
    // Each pass overwrites its whole mip, so nothing carries over between frames.
    glUseProgram(m_downShader);
    glUniform1i(glGetUniformLocation(m_downShader, "u_src"), 0);
    glUniform1f(glGetUniformLocation(m_downShader, "u_threshold"), p.threshold);
    glUniform1f(glGetUniformLocation(m_downShader, "u_knee"), std::max(p.knee, 1e-4f));
    const GLint texelLoc     = glGetUniformLocation(m_downShader, "u_srcTexelSize");
    const GLint prefilterLoc = glGetUniformLocation(m_downShader, "u_prefilter");
    glActiveTexture(GL_TEXTURE0);

    GLuint src = hdrSceneTexture;
    glm::ivec2 srcSize(m_width, m_height);
    for (size_t i = 0; i < m_mips.size(); ++i) {
        const Mip &mip = m_mips[i];
        glUniform2f(texelLoc, 1.f / srcSize.x, 1.f / srcSize.y);
        glUniform1i(prefilterLoc, i == 0 ? 1 : 0);

        glViewport(0, 0, mip.size.x, mip.size.y);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, mip.tex, 0);
        glBindTexture(GL_TEXTURE_2D, src);
        quad.draw();

        src = mip.tex;
        srcSize = mip.size;
    }

    // ---------- Upsample chain (energy-conserving lerp) ----------
    // dst = src * scatter + dst * (1 - scatter)   ==   mix(down[i-1], up(mip[i]), scatter)
    // Per-level weights are (1-s), s(1-s), s^2(1-s), ..., s^(N-1): they sum to exactly 1.
    glUseProgram(m_upShader);
    glUniform1i(glGetUniformLocation(m_upShader, "u_src"), 0);
    glUniform1f(glGetUniformLocation(m_upShader, "u_filterRadius"), p.filterRadius);

    const float scatter = std::clamp(p.scatter, 0.f, 1.f);
    glEnable(GL_BLEND);
    glBlendColor(0.f, 0.f, 0.f, scatter);
    glBlendFunc(GL_CONSTANT_ALPHA, GL_ONE_MINUS_CONSTANT_ALPHA);
    glBlendEquation(GL_FUNC_ADD);

    for (int i = (int)m_mips.size() - 1; i > 0; --i) {
        const Mip &small = m_mips[i];
        const Mip &big   = m_mips[i - 1];
        glBindTexture(GL_TEXTURE_2D, small.tex);
        glViewport(0, 0, big.size.x, big.size.y);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, big.tex, 0);
        quad.draw();
    }

    glDisable(GL_BLEND);
    glBlendFunc(GL_ONE, GL_ZERO);
    glBindTexture(GL_TEXTURE_2D, 0);
    glUseProgram(0);
    return m_mips[0].tex;
}
