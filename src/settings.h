#ifndef SETTINGS_H
#define SETTINGS_H

// Global settings shared between the UI (MainWindow) and the renderer (Realtime).
// Default values here are also the baseline every test case starts from
// (see tests/testcases.cpp).
struct Settings {
    // ---- Camera ----
    float nearPlane = 0.1f;
    float farPlane  = 30.f;
    bool  autoSpin  = true;

    // ---- Test scene (sphere + primitives + triangles + point lights) ----
    int   seed           = 1230;
    int   planetParam1   = 40;     // sphere latitude bands  (Lab 8 / Project 5 param 1)
    int   planetParam2   = 60;     // sphere longitude wedges (param 2)
    int   primitiveCount = 40;
    int   triangleCount  = 20;
    int   lightCount     = 4;      // point lights (0-8)

    // ---- Sun (directional light that casts the shadow map) ----
    float sunAzimuth   = 310.f;    // degrees around +y
    float sunElevation = 30.f;     // degrees above the horizon
    bool  showSun      = true;     // draw the sun disc in the sky

    // ---- Shadow mapping ----
    bool  shadowsEnabled  = true;
    int   shadowMapSize   = 2048;
    int   pcfRadius       = 1;     // 0 = hard, 1 = 3x3, 2 = 5x5, 3 = 7x7
    bool  shadowCullFront = true;  // render back faces into the map (acne fix)
    float shadowBiasMin   = 0.0005f;
    float shadowBiasSlope = 0.005f;

    // ---- HDR + bloom ----
    bool  bloomEnabled   = true;
    float bloomThreshold = 1.5f;
    float bloomKnee      = 0.3f;
    float bloomStrength  = 0.8f;
    float bloomRadius    = 0.005f;  // tent filter radius (UV)
    float bloomScatter   = 0.7f;    // how far the glow spreads (0..1)
    float exposure       = 1.0f;
    int   tonemapper     = 0;       // 0 ACES, 1 Reinhard

    // ---- Toon (Project 7) ----
    int   toonBands        = 3;
    float rimStrength      = 0.6f;
    float emissiveStrength = 4.0f;

    // ---- Debug ----
    int   debugView = 0;            // 0 final, 1 depth, 2 normals, 3 bloom, 4 shadow map
};

// The global Settings object, initialized by MainWindow
extern Settings settings;

#endif // SETTINGS_H
