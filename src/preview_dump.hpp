#pragma once

#include <string>

namespace lg {

// Renders a full 1440x900 frame offscreen via surfaceless EGL using the real
// GLSL shader pipeline and Cairo UI renderer, writing a PNG for inspection.
// scenario: 0=desktop, 1=apple menu (matching Image 1), 2=dock context menu
bool renderPreviewPng(const std::string& outPath, int width, int height, std::string& outError, int scenario = 0);

} // namespace lg
