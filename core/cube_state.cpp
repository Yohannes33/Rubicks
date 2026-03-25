#include "cube_state.hpp"

#include <array>
#include <sstream>
#include <stdexcept>

namespace {

struct Vec3 {
    int x;
    int y;
    int z;
};

struct StickerInfo {
    Vec3 position;
    Vec3 normal;
};

constexpr Vec3 rotateX90(const Vec3& v) { return {v.x, -v.z, v.y}; }
constexpr Vec3 rotateXNeg90(const Vec3& v) { return {v.x, v.z, -v.y}; }
constexpr Vec3 rotateY90(const Vec3& v) { return {v.z, v.y, -v.x}; }
constexpr Vec3 rotateYNeg90(const Vec3& v) { return {-v.z, v.y, v.x}; }
constexpr Vec3 rotateZ90(const Vec3& v) { return {-v.y, v.x, v.z}; }
constexpr Vec3 rotateZNeg90(const Vec3& v) { return {v.y, -v.x, v.z}; }

constexpr bool sameVec(const Vec3& a, const Vec3& b) {
    return a.x == b.x && a.y == b.y && a.z == b.z;
}

constexpr std::array<StickerInfo, 54> buildStickerInfo() {
    std::array<StickerInfo, 54> info{};
    int index = 0;

    auto setFace = [&](CubeState::Face /*face*/, Vec3 normal, auto positionFor) {
        for (int row = 0; row < 3; ++row) {
            for (int col = 0; col < 3; ++col) {
                info[index++] = StickerInfo{positionFor(row, col), normal};
            }
        }
    };

    setFace(CubeState::Face::Up, {0, 1, 0}, [](int row, int col) { return Vec3{col - 1, 1, row - 1}; });
    setFace(CubeState::Face::Down, {0, -1, 0}, [](int row, int col) { return Vec3{col - 1, -1, 1 - row}; });
    setFace(CubeState::Face::Left, {-1, 0, 0}, [](int row, int col) { return Vec3{-1, 1 - row, col - 1}; });
    setFace(CubeState::Face::Right, {1, 0, 0}, [](int row, int col) { return Vec3{1, 1 - row, 1 - col}; });
    setFace(CubeState::Face::Front, {0, 0, 1}, [](int row, int col) { return Vec3{col - 1, 1 - row, 1}; });
    setFace(CubeState::Face::Back, {0, 0, -1}, [](int row, int col) { return Vec3{1 - col, 1 - row, -1}; });

    return info;
}

const std::array<StickerInfo, 54>& stickerInfo() {
    static constexpr auto info = buildStickerInfo();
    return info;
}

int findStickerIndex(const Vec3& position, const Vec3& normal) {
    const auto& info = stickerInfo();
    for (int i = 0; i < static_cast<int>(info.size()); ++i) {
        if (sameVec(info[i].position, position) && sameVec(info[i].normal, normal)) {
            return i;
        }
    }
    return -1;
}

Vec3 rotatePosition(const Vec3& position, CubeState::Face face, int turns) {
    Vec3 result = position;
    for (int i = 0; i < turns; ++i) {
        switch (face) {
        case CubeState::Face::Up: result = rotateY90(result); break;
        case CubeState::Face::Down: result = rotateYNeg90(result); break;
        case CubeState::Face::Left: result = rotateXNeg90(result); break;
        case CubeState::Face::Right: result = rotateX90(result); break;
        case CubeState::Face::Front: result = rotateZ90(result); break;
        case CubeState::Face::Back: result = rotateZNeg90(result); break;
        }
    }
    return result;
}

Vec3 rotateNormal(const Vec3& normal, CubeState::Face face, int turns) {
    return rotatePosition(normal, face, turns);
}

bool isOnLayer(const StickerInfo& info, CubeState::Face face) {
    switch (face) {
    case CubeState::Face::Up: return info.position.y == 1;
    case CubeState::Face::Down: return info.position.y == -1;
    case CubeState::Face::Left: return info.position.x == -1;
    case CubeState::Face::Right: return info.position.x == 1;
    case CubeState::Face::Front: return info.position.z == 1;
    case CubeState::Face::Back: return info.position.z == -1;
    }
    return false;
}

} // namespace

CubeState::CubeState() {
    reset();
}

void CubeState::reset() {
    const char colors[] = {'W', 'Y', 'O', 'R', 'G', 'B'};
    for (int face = 0; face < 6; ++face) {
        const int base = face * 9;
        for (int i = 0; i < 9; ++i) {
            stickers_[base + i] = colors[face];
        }
    }
}

bool CubeState::isSolved() const {
    for (int face = 0; face < 6; ++face) {
        const char color = stickers_[face * 9];
        for (int i = 1; i < 9; ++i) {
            if (stickers_[face * 9 + i] != color) {
                return false;
            }
        }
    }
    return true;
}

void CubeState::rotateFaceClockwise(Face face) {
    const int base = static_cast<int>(face) * 9;
    const char a = stickers_[base + 0];
    const char b = stickers_[base + 1];
    const char c = stickers_[base + 2];
    const char d = stickers_[base + 3];
    const char f = stickers_[base + 5];
    const char g = stickers_[base + 6];
    const char h = stickers_[base + 7];
    const char i = stickers_[base + 8];

    stickers_[base + 0] = g;
    stickers_[base + 1] = d;
    stickers_[base + 2] = a;
    stickers_[base + 3] = h;
    stickers_[base + 5] = b;
    stickers_[base + 6] = i;
    stickers_[base + 7] = f;
    stickers_[base + 8] = c;
}

void CubeState::cycleEdges(const std::array<int, 12>&) {
    // Not used in the coordinate-based implementation.
}

std::array<int, 12> CubeState::reverseCycle(const std::array<int, 12>& indices) {
    return {indices[9], indices[10], indices[11], indices[6], indices[7], indices[8], indices[3], indices[4], indices[5], indices[0], indices[1], indices[2]};
}

void CubeState::applyMove(Move move) {
    auto applyQuarterTurn = [&](Face face) {
        std::array<char, 54> next = stickers_;
        const auto& info = stickerInfo();

        for (int index = 0; index < 54; ++index) {
            const StickerInfo& sticker = info[index];
            if (!isOnLayer(sticker, face)) {
                continue;
            }

            const Vec3 newPosition = rotatePosition(sticker.position, face, 1);
            const Vec3 newNormal = rotateNormal(sticker.normal, face, 1);
            const int destination = findStickerIndex(newPosition, newNormal);
            if (destination >= 0) {
                next[static_cast<std::size_t>(destination)] = stickers_[static_cast<std::size_t>(index)];
            }
        }

        stickers_ = next;
    };

    auto applyTurns = [&](Face face, int turns) {
        for (int turn = 0; turn < turns; ++turn) {
            applyQuarterTurn(face);
        }
    };

    switch (move) {
    case Move::U: applyTurns(Face::Up, 1); break;
    case Move::UPrime: applyTurns(Face::Up, 3); break;
    case Move::U2: applyTurns(Face::Up, 2); break;
    case Move::D: applyTurns(Face::Down, 1); break;
    case Move::DPrime: applyTurns(Face::Down, 3); break;
    case Move::D2: applyTurns(Face::Down, 2); break;
    case Move::L: applyTurns(Face::Left, 1); break;
    case Move::LPrime: applyTurns(Face::Left, 3); break;
    case Move::L2: applyTurns(Face::Left, 2); break;
    case Move::R: applyTurns(Face::Right, 1); break;
    case Move::RPrime: applyTurns(Face::Right, 3); break;
    case Move::R2: applyTurns(Face::Right, 2); break;
    case Move::F: applyTurns(Face::Front, 1); break;
    case Move::FPrime: applyTurns(Face::Front, 3); break;
    case Move::F2: applyTurns(Face::Front, 2); break;
    case Move::B: applyTurns(Face::Back, 1); break;
    case Move::BPrime: applyTurns(Face::Back, 3); break;
    case Move::B2: applyTurns(Face::Back, 2); break;
    }
}

CubeState::Move CubeState::parseMove(const std::string& token) {
    if (token == "U") return Move::U;
    if (token == "U'") return Move::UPrime;
    if (token == "U2") return Move::U2;
    if (token == "D") return Move::D;
    if (token == "D'") return Move::DPrime;
    if (token == "D2") return Move::D2;
    if (token == "L") return Move::L;
    if (token == "L'") return Move::LPrime;
    if (token == "L2") return Move::L2;
    if (token == "R") return Move::R;
    if (token == "R'") return Move::RPrime;
    if (token == "R2") return Move::R2;
    if (token == "F") return Move::F;
    if (token == "F'") return Move::FPrime;
    if (token == "F2") return Move::F2;
    if (token == "B") return Move::B;
    if (token == "B'") return Move::BPrime;
    if (token == "B2") return Move::B2;
    throw std::invalid_argument("Unknown move token: " + token);
}

std::string CubeState::moveToString(Move move) {
    switch (move) {
    case Move::U: return "U";
    case Move::UPrime: return "U'";
    case Move::U2: return "U2";
    case Move::D: return "D";
    case Move::DPrime: return "D'";
    case Move::D2: return "D2";
    case Move::L: return "L";
    case Move::LPrime: return "L'";
    case Move::L2: return "L2";
    case Move::R: return "R";
    case Move::RPrime: return "R'";
    case Move::R2: return "R2";
    case Move::F: return "F";
    case Move::FPrime: return "F'";
    case Move::F2: return "F2";
    case Move::B: return "B";
    case Move::BPrime: return "B'";
    case Move::B2: return "B2";
    }
    return "?";
}

void CubeState::applyAlgorithm(const char* algorithm) {
    std::istringstream stream(algorithm);
    std::string token;
    while (stream >> token) {
        applyMove(parseMove(token));
    }
}
