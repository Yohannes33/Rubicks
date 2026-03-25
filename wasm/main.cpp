#include <emscripten/emscripten.h>
#include <emscripten/html5.h>
#include <cstring>
#include "../core/cube_state.hpp"
#include "renderer_emscripten.hpp"

namespace {

CubeState g_cube;
bool g_auto_rotate = false;
bool g_dragging = false;
double g_last_mouse_x = 0.0;
double g_last_mouse_y = 0.0;

constexpr float kMouseRotateSensitivity = 0.30f;

char toLowerAscii(char c) {
    if (c >= 'A' && c <= 'Z') {
        return static_cast<char>(c - 'A' + 'a');
    }
    return c;
}

bool mapKeyToMove(const EmscriptenKeyboardEvent* keyEvent, CubeState::Move* moveOut) {
    if (keyEvent == nullptr || moveOut == nullptr || keyEvent->key[0] == '\0') {
        return false;
    }

    const bool prime = keyEvent->shiftKey;
    const char key = toLowerAscii(keyEvent->key[0]);

    switch (key) {
    case 'u':
        *moveOut = prime ? CubeState::Move::UPrime : CubeState::Move::U;
        return true;
    case 'd':
        *moveOut = prime ? CubeState::Move::DPrime : CubeState::Move::D;
        return true;
    case 'l':
        *moveOut = prime ? CubeState::Move::LPrime : CubeState::Move::L;
        return true;
    case 'r':
        *moveOut = prime ? CubeState::Move::RPrime : CubeState::Move::R;
        return true;
    case 'f':
        *moveOut = prime ? CubeState::Move::FPrime : CubeState::Move::F;
        return true;
    case 'b':
        *moveOut = prime ? CubeState::Move::BPrime : CubeState::Move::B;
        return true;
    default:
        return false;
    }
}

bool handleViewControls(const EmscriptenKeyboardEvent* keyEvent) {
    if (keyEvent == nullptr) {
        return false;
    }

    if (std::strcmp(keyEvent->key, "ArrowLeft") == 0) {
        renderer::rotateView(-8.0f, 0.0f);
        return true;
    }
    if (std::strcmp(keyEvent->key, "ArrowRight") == 0) {
        renderer::rotateView(8.0f, 0.0f);
        return true;
    }
    if (std::strcmp(keyEvent->key, "ArrowUp") == 0) {
        renderer::rotateView(0.0f, -8.0f);
        return true;
    }
    if (std::strcmp(keyEvent->key, "ArrowDown") == 0) {
        renderer::rotateView(0.0f, 8.0f);
        return true;
    }

    const char key = toLowerAscii(keyEvent->key[0]);
    if (key == 'a') {
        g_auto_rotate = !g_auto_rotate;
        renderer::setAutoRotate(g_auto_rotate);
        return true;
    }

    return false;
}

EM_BOOL onKeyDown(int eventType, const EmscriptenKeyboardEvent* keyEvent, void* userData) {
    (void)eventType;
    (void)userData;

    if (handleViewControls(keyEvent)) {
        return EM_TRUE;
    }

    CubeState::Move move = CubeState::Move::U;
    if (!mapKeyToMove(keyEvent, &move)) {
        return EM_FALSE;
    }

    g_cube.applyMove(move);
    renderer::setCubeState(g_cube);
    return EM_TRUE;
}

EM_BOOL onMouseDown(int eventType, const EmscriptenMouseEvent* mouseEvent, void* userData) {
    (void)eventType;
    (void)userData;

    if (mouseEvent == nullptr || mouseEvent->button != 0) {
        return EM_FALSE;
    }

    g_dragging = true;
    g_last_mouse_x = mouseEvent->targetX;
    g_last_mouse_y = mouseEvent->targetY;
    return EM_TRUE;
}

EM_BOOL onMouseUp(int eventType, const EmscriptenMouseEvent* mouseEvent, void* userData) {
    (void)eventType;
    (void)mouseEvent;
    (void)userData;

    g_dragging = false;
    return EM_TRUE;
}

EM_BOOL onMouseMove(int eventType, const EmscriptenMouseEvent* mouseEvent, void* userData) {
    (void)eventType;
    (void)userData;

    if (!g_dragging || mouseEvent == nullptr) {
        return EM_FALSE;
    }

    const double current_x = mouseEvent->targetX;
    const double current_y = mouseEvent->targetY;
    const float delta_x = static_cast<float>(current_x - g_last_mouse_x);
    const float delta_y = static_cast<float>(current_y - g_last_mouse_y);

    g_last_mouse_x = current_x;
    g_last_mouse_y = current_y;

    renderer::rotateView(delta_x * kMouseRotateSensitivity, delta_y * kMouseRotateSensitivity);
    return EM_TRUE;
}

} // namespace

static void main_loop() {
    renderer::draw();
}

int main() {
    // Create a WebGL context on the canvas with id 'canvas'
    EmscriptenWebGLContextAttributes attrs;
    emscripten_webgl_init_context_attributes(&attrs);
    attrs.alpha = EM_FALSE;
    attrs.depth = EM_TRUE;
    attrs.stencil = EM_FALSE;
    attrs.antialias = EM_TRUE;
    attrs.majorVersion = 1;

    EMSCRIPTEN_WEBGL_CONTEXT_HANDLE ctx = emscripten_webgl_create_context("#canvas", &attrs);
    if (ctx <= 0) {
        emscripten_console_error("Failed to create WebGL context");
        return 1;
    }
    emscripten_webgl_make_context_current(ctx);

    emscripten_set_canvas_element_size("#canvas", 800, 600);

    if (!renderer::init()) {
        emscripten_console_error("renderer:init failed");
        return 1;
    }

    renderer::setAutoRotate(false);

    renderer::setCubeState(g_cube);

    emscripten_set_keydown_callback(EMSCRIPTEN_EVENT_TARGET_WINDOW, nullptr, true, onKeyDown);
    emscripten_set_mousedown_callback("#canvas", nullptr, true, onMouseDown);
    emscripten_set_mouseup_callback(EMSCRIPTEN_EVENT_TARGET_WINDOW, nullptr, true, onMouseUp);
    emscripten_set_mousemove_callback(EMSCRIPTEN_EVENT_TARGET_WINDOW, nullptr, true, onMouseMove);

    // Run the main loop at the browser's requestAnimationFrame rate
    emscripten_set_main_loop(main_loop, 0, true);

    return 0;
}
