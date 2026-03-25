#include <iostream>
#include <string>

#include "../core/cube_state.hpp"

static bool expect(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAIL: " << message << '\n';
        return false;
    }
    return true;
}

static bool expectSolvedAfter(const char* algorithm) {
    CubeState cube;
    cube.applyAlgorithm(algorithm);
    return expect(cube.isSolved(), "Cube should be solved after the provided algorithm");
}

int main() {
    bool ok = true;

    CubeState cube;
    ok &= expect(cube.isSolved(), "Fresh cube should start solved");

    ok &= expectSolvedAfter("U U'");
    ok &= expectSolvedAfter("D D'");
    ok &= expectSolvedAfter("L L'");
    ok &= expectSolvedAfter("R R'");
    ok &= expectSolvedAfter("F F'");
    ok &= expectSolvedAfter("B B'");

    CubeState scramble;
    scramble.applyAlgorithm("R U");
    ok &= expect(!scramble.isSolved(), "A short scramble should not leave the cube solved");

    CubeState fourTurns;
    fourTurns.applyAlgorithm("U U U U");
    ok &= expect(fourTurns.isSolved(), "Four U turns should return the cube to solved state");

    if (ok) {
        std::cout << "cube_state_test passed\n";
        return 0;
    }

    return 1;
}
