#pragma once

#include <GLES2/gl2.h>
#include "../core/cube_state.hpp"

namespace renderer {
    // Initialize renderer; return true on success
    bool init();
    // Update the cube model used for coloring the rendered cubelets
    void setCubeState(const CubeState& cube_state);
    // Rotate the whole-cube view (in degrees)
    void rotateView(float delta_yaw_deg, float delta_pitch_deg);
    // Enable or disable continuous auto-rotation
    void setAutoRotate(bool enabled);
    // Draw one frame (called from main loop)
    void draw();
}
