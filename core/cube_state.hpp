#pragma once

#include <array>
#include <string>

class CubeState {
public:
    enum class Face : int {
        Up = 0,
        Down = 1,
        Left = 2,
        Right = 3,
        Front = 4,
        Back = 5,
    };

    enum class Move : int {
        U,
        UPrime,
        U2,
        D,
        DPrime,
        D2,
        L,
        LPrime,
        L2,
        R,
        RPrime,
        R2,
        F,
        FPrime,
        F2,
        B,
        BPrime,
        B2,
    };

    CubeState();

    void reset();
    void applyMove(Move move);
    void applyAlgorithm(const char* algorithm);
    bool isSolved() const;

    const std::array<char, 54>& stickers() const { return stickers_; }

    static Move parseMove(const std::string& token);
    static std::string moveToString(Move move);

private:
    std::array<char, 54> stickers_{};

    void rotateFaceClockwise(Face face);
    void cycleEdges(const std::array<int, 12>& indices);
    static std::array<int, 12> reverseCycle(const std::array<int, 12>& indices);
};
