#pragma once

#include <functional>
#include <string>
#include <vector>
#include "settings.h"

// One reproducible render used as a test case in README.md.
// Every case starts from the default Settings{}, applies `apply`, places the
// orbit camera at (yaw, pitch, distance) and is saved as <name>.png.
//
// Run all of them with:   StarBirbs --render-tests <output dir>
struct TestCase {
    std::string feature;       // "depth", "bloom", "shadow", "scene"
    std::string name;          // output file name (without .png)
    std::string description;   // what to look for
    std::function<void(Settings &)> apply;
    float camYawDeg   = 25.f;
    float camPitchDeg = 20.f;  // > 0 = camera above the equator, looking down
    float camDistance = 6.f;
};

const std::vector<TestCase> &testCases();
