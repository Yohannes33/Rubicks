#include "renderer_emscripten.hpp"

#include <emscripten/emscripten.h>
#include <GLES2/gl2.h>
#include <array>
#include <cmath>
#include <cstdio>
#include <vector>

namespace renderer {

namespace {

struct Mat4 {
    float m[16]{};
};

struct Vertex {
    float position[3];
    float color[3];
};

struct FaceBasis {
    float nx, ny, nz;
    float ux, uy, uz;
    float vx, vy, vz;
};

static GLuint program = 0;
static GLuint vbo = 0;
static GLuint ibo = 0;
static GLint attrib_pos = -1;
static GLint attrib_color = -1;
static GLint uni_mvp = -1;
static std::vector<Vertex> vertices;
static std::vector<GLushort> indices;
static CubeState cube_state;
static float camera_yaw_deg = -35.0f;
static float camera_pitch_deg = 22.0f;
static float auto_angle_deg = 0.0f;
static bool auto_rotate_enabled = false;

constexpr float cubelet_half = 0.335f;
constexpr float cubelet_step = 0.665f;
constexpr float full_cube_half = 1.0f;
constexpr float sticker_half = 0.235f;
constexpr float sticker_offset = 0.0015f;

const float kBlack[3] = {0.08f, 0.08f, 0.08f};
const float kWhite[3] = {0.94f, 0.94f, 0.94f};
const float kYellow[3] = {0.95f, 0.85f, 0.20f};
const float kOrange[3] = {0.95f, 0.50f, 0.10f};
const float kRed[3] = {0.88f, 0.15f, 0.15f};
const float kGreen[3] = {0.18f, 0.70f, 0.25f};
const float kBlue[3] = {0.18f, 0.35f, 0.90f};

const FaceBasis kFaces[6] = {
    {0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f},
    {0.0f, -1.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, -1.0f},
    {-1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f},
    {1.0f, 0.0f, 0.0f, 0.0f, 0.0f, -1.0f, 0.0f, 1.0f, 0.0f},
    {0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f},
    {0.0f, 0.0f, -1.0f, -1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f},
};

const float* colorForSticker(char sticker) {
    switch (sticker) {
    case 'W': return kWhite;
    case 'Y': return kYellow;
    case 'O': return kOrange;
    case 'R': return kRed;
    case 'G': return kGreen;
    case 'B': return kBlue;
    default: return kBlack;
    }
}

const float* faceColor(CubeState::Face face) {
    switch (face) {
    case CubeState::Face::Up: return kWhite;
    case CubeState::Face::Down: return kYellow;
    case CubeState::Face::Left: return kOrange;
    case CubeState::Face::Right: return kRed;
    case CubeState::Face::Front: return kGreen;
    case CubeState::Face::Back: return kBlue;
    }
    return kBlack;
}

Mat4 identity() {
    Mat4 m{};
    m.m[0] = 1.0f;
    m.m[5] = 1.0f;
    m.m[10] = 1.0f;
    m.m[15] = 1.0f;
    return m;
}

Mat4 multiply(const Mat4& a, const Mat4& b) {
    Mat4 r{};
    for (int row = 0; row < 4; ++row) {
        for (int col = 0; col < 4; ++col) {
            float sum = 0.0f;
            for (int k = 0; k < 4; ++k) {
                sum += a.m[k * 4 + row] * b.m[col * 4 + k];
            }
            r.m[col * 4 + row] = sum;
        }
    }
    return r;
}

Mat4 perspective(float fovy_deg, float aspect, float znear, float zfar) {
    const float fovy = fovy_deg * 3.14159265358979323846f / 180.0f;
    const float f = 1.0f / std::tan(fovy * 0.5f);
    Mat4 m{};
    m.m[0] = f / aspect;
    m.m[5] = f;
    m.m[10] = (zfar + znear) / (znear - zfar);
    m.m[11] = -1.0f;
    m.m[14] = (2.0f * zfar * znear) / (znear - zfar);
    return m;
}

Mat4 translate(float x, float y, float z) {
    Mat4 m = identity();
    m.m[12] = x;
    m.m[13] = y;
    m.m[14] = z;
    return m;
}

Mat4 rotate(float angle_deg, float x, float y, float z) {
    const float a = angle_deg * 3.14159265358979323846f / 180.0f;
    const float c = std::cos(a);
    const float s = std::sin(a);
    const float len = std::sqrt(x * x + y * y + z * z);
    if (len > 0.0f) {
        x /= len;
        y /= len;
        z /= len;
    }

    Mat4 m{};
    m.m[0] = x * x * (1 - c) + c;
    m.m[1] = y * x * (1 - c) + z * s;
    m.m[2] = z * x * (1 - c) - y * s;
    m.m[4] = x * y * (1 - c) - z * s;
    m.m[5] = y * y * (1 - c) + c;
    m.m[6] = z * y * (1 - c) + x * s;
    m.m[8] = x * z * (1 - c) + y * s;
    m.m[9] = y * z * (1 - c) - x * s;
    m.m[10] = z * z * (1 - c) + c;
    m.m[15] = 1.0f;
    return m;
}

void pushVertex(float px, float py, float pz, const float* color) {
    vertices.push_back(Vertex{{px, py, pz}, {color[0], color[1], color[2]}});
}

void pushQuad(const std::array<float, 3>& center,
              const std::array<float, 3>& u,
              const std::array<float, 3>& v,
              float half,
              const float* color) {
    const GLushort base = static_cast<GLushort>(vertices.size());

    const auto add = [&](float su, float sv) {
        const float px = center[0] + u[0] * half * su + v[0] * half * sv;
        const float py = center[1] + u[1] * half * su + v[1] * half * sv;
        const float pz = center[2] + u[2] * half * su + v[2] * half * sv;
        pushVertex(px, py, pz, color);
    };

    add(-1.0f, -1.0f);
    add(1.0f, -1.0f);
    add(1.0f, 1.0f);
    add(-1.0f, 1.0f);

    indices.push_back(base + 0);
    indices.push_back(base + 1);
    indices.push_back(base + 2);
    indices.push_back(base + 0);
    indices.push_back(base + 2);
    indices.push_back(base + 3);
}

void pushDoubleSidedQuad(const std::array<float, 3>& center,
                         const std::array<float, 3>& u,
                         const std::array<float, 3>& v,
                         float half,
                         const float* color) {
    pushQuad(center, u, v, half, color);
    pushQuad(center, u, v, half, color);
}

std::array<float, 3> cubeletCenter(int x, int y, int z) {
    return {x * cubelet_step, y * cubelet_step, z * cubelet_step};
}

const float* stickerColorForFace(CubeState::Face face, int x, int y, int z) {
    const auto& stickers = cube_state.stickers();
    int row = 0;
    int col = 0;

    switch (face) {
    case CubeState::Face::Up:
        row = z + 1;
        col = x + 1;
        break;
    case CubeState::Face::Down:
        row = 1 - z;
        col = x + 1;
        break;
    case CubeState::Face::Left:
        row = 1 - y;
        col = z + 1;
        break;
    case CubeState::Face::Right:
        row = 1 - y;
        col = 1 - z;
        break;
    case CubeState::Face::Front:
        row = 1 - y;
        col = x + 1;
        break;
    case CubeState::Face::Back:
        row = 1 - y;
        col = 1 - x;
        break;
    }

    const char sticker = stickers[static_cast<int>(face) * 9 + row * 3 + col];
    return colorForSticker(sticker);
}

void rebuildGeometry() {
    vertices.clear();
    indices.clear();
    vertices.reserve(27 * 12 * 4);
    indices.reserve(27 * 12 * 6);

    for (int z = 1; z >= -1; --z) {
        for (int y = 1; y >= -1; --y) {
            for (int x = -1; x <= 1; ++x) {
                const auto center = cubeletCenter(x, y, z);
                const float dark[3] = {0.10f, 0.10f, 0.10f};

                for (int faceIndex = 0; faceIndex < 6; ++faceIndex) {
                    const CubeState::Face face = static_cast<CubeState::Face>(faceIndex);
                    const FaceBasis& basis = kFaces[faceIndex];
                    const std::array<float, 3> faceCenter = {
                        center[0] + basis.nx * cubelet_half,
                        center[1] + basis.ny * cubelet_half,
                        center[2] + basis.nz * cubelet_half,
                    };

                    const bool outward =
                        (face == CubeState::Face::Up && y == 1) ||
                        (face == CubeState::Face::Down && y == -1) ||
                        (face == CubeState::Face::Left && x == -1) ||
                        (face == CubeState::Face::Right && x == 1) ||
                        (face == CubeState::Face::Front && z == 1) ||
                        (face == CubeState::Face::Back && z == -1);

                    pushQuad(faceCenter, {basis.ux, basis.uy, basis.uz}, {basis.vx, basis.vy, basis.vz}, cubelet_half, dark);

                    if (outward) {
                        const std::array<float, 3> stickerCenter = {
                            faceCenter[0] + basis.nx * sticker_offset,
                            faceCenter[1] + basis.ny * sticker_offset,
                            faceCenter[2] + basis.nz * sticker_offset,
                        };

                        pushDoubleSidedQuad(
                            stickerCenter,
                            {basis.ux, basis.uy, basis.uz},
                            {basis.vx, basis.vy, basis.vz},
                            sticker_half,
                            stickerColorForFace(face, x, y, z));
                    }
                }
            }
        }
    }
}

GLuint compileShader(GLenum type, const char* source) {
    const GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);

    GLint ok = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[512];
        glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
        std::printf("Shader compile error: %s\n", log);
        glDeleteShader(shader);
        return 0;
    }

    return shader;
}

bool createProgram() {
    static const char* vertexSource = R"GLSL(
attribute vec3 aPos;
attribute vec3 aColor;
uniform mat4 uMVP;
varying vec3 vColor;
void main() {
    vColor = aColor;
    gl_Position = uMVP * vec4(aPos, 1.0);
}
)GLSL";

    static const char* fragmentSource = R"GLSL(
precision mediump float;
varying vec3 vColor;
void main() {
    gl_FragColor = vec4(vColor, 1.0);
}
)GLSL";

    const GLuint vs = compileShader(GL_VERTEX_SHADER, vertexSource);
    const GLuint fs = compileShader(GL_FRAGMENT_SHADER, fragmentSource);
    if (!vs || !fs) {
        return false;
    }

    program = glCreateProgram();
    glAttachShader(program, vs);
    glAttachShader(program, fs);
    glBindAttribLocation(program, 0, "aPos");
    glBindAttribLocation(program, 1, "aColor");
    glLinkProgram(program);

    GLint ok = 0;
    glGetProgramiv(program, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[512];
        glGetProgramInfoLog(program, sizeof(log), nullptr, log);
        std::printf("Program link error: %s\n", log);
        glDeleteProgram(program);
        program = 0;
        glDeleteShader(vs);
        glDeleteShader(fs);
        return false;
    }

    glDeleteShader(vs);
    glDeleteShader(fs);
    attrib_pos = 0;
    attrib_color = 1;
    uni_mvp = glGetUniformLocation(program, "uMVP");
    return true;
}

} // namespace

bool init() {
    if (!createProgram()) {
        return false;
    }

    rebuildGeometry();

    glGenBuffers(1, &vbo);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(vertices.size() * sizeof(Vertex)), vertices.data(), GL_STATIC_DRAW);

    glGenBuffers(1, &ibo);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, static_cast<GLsizeiptr>(indices.size() * sizeof(GLushort)), indices.data(), GL_STATIC_DRAW);

    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);

    return true;
}

void setCubeState(const CubeState& cube_state_in) {
    cube_state = cube_state_in;
    rebuildGeometry();

    if (vbo != 0) {
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(vertices.size() * sizeof(Vertex)), vertices.data(), GL_STATIC_DRAW);
    }

    if (ibo != 0) {
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, static_cast<GLsizeiptr>(indices.size() * sizeof(GLushort)), indices.data(), GL_STATIC_DRAW);
    }
}

void rotateView(float delta_yaw_deg, float delta_pitch_deg) {
    camera_yaw_deg += delta_yaw_deg;
    camera_pitch_deg += delta_pitch_deg;

    if (camera_pitch_deg > 89.0f) {
        camera_pitch_deg = 89.0f;
    } else if (camera_pitch_deg < -89.0f) {
        camera_pitch_deg = -89.0f;
    }
}

void setAutoRotate(bool enabled) {
    auto_rotate_enabled = enabled;
}

void draw() {
    static double last = 0.0;
    const double now = emscripten_get_now() * 0.001;
    const double dt = now - last;
    last = now;

    if (auto_rotate_enabled) {
        auto_angle_deg += 32.0f * static_cast<float>(dt);
    }

    glViewport(0, 0, 800, 600);
    glClearColor(0.945f, 0.925f, 0.885f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glUseProgram(program);

    const Mat4 P = perspective(45.0f, 800.0f / 600.0f, 0.1f, 100.0f);
    const Mat4 T = translate(0.0f, 0.0f, -7.0f);
    const Mat4 Rauto = rotate(auto_angle_deg, 0.0f, 1.0f, 0.0f);
    const Mat4 Ryaw = rotate(camera_yaw_deg, 0.0f, 1.0f, 0.0f);
    const Mat4 Rpitch = rotate(camera_pitch_deg, 1.0f, 0.0f, 0.0f);
    const Mat4 R = multiply(Rauto, multiply(Ryaw, Rpitch));
    const Mat4 MVP = multiply(P, multiply(T, R));

    glUniformMatrix4fv(uni_mvp, 1, GL_FALSE, MVP.m);

    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glVertexAttribPointer(attrib_pos, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<const void*>(0));
    glEnableVertexAttribArray(attrib_pos);
    glVertexAttribPointer(attrib_color, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<const void*>(sizeof(float) * 3));
    glEnableVertexAttribArray(attrib_color);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo);
    glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(indices.size()), GL_UNSIGNED_SHORT, nullptr);

    glDisableVertexAttribArray(attrib_pos);
    glDisableVertexAttribArray(attrib_color);
    glUseProgram(0);
}

} // namespace renderer
