# ZhorikDLC — Bot Box ESP module

This repository currently contains a small, bot-gated box projection and drawing module. It is intended for use with an application that already has legitimate access to its own bot/entity data.

## Included

- Row-major 4x4 world-to-clip projection.
- Projection of all eight corners of a 3D axis-aligned bounding box (AABB).
- Clipping of AABB edges against the near-W plane.
- Clipping of the final 2D rectangle to the viewport.
- Dear ImGui rectangle drawing.
- An explicit isBot gate: DrawBotBox does not draw unless the caller passes true.
- CMake unit-test target and GitHub Actions CI for Windows and Linux.

## Requirements

- C++20.
- Dear ImGui in the consuming application's include path.
- CMake 3.20 or newer to build the included tests.

## Build and run tests

The tests use a small ImGui test double in tests/stubs; they do not require the Dear ImGui library and do not connect to or launch CS2.

    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build --config Release
    ctest --test-dir build -C Release --output-on-failure

The GitHub Actions workflow runs the same build and test commands on Windows and Linux for pushes and pull requests.

## Header

include/zhorik/box_esp.hpp

## Integration in an existing ImGui frame

For each entity already supplied by the host application:

1. Set isBot only from a verified bot/controller property. Do not infer bot status from team number.
2. Supply the entity world origin and local-space AABB.
3. Supply the current row-major world-to-clip matrix and viewport size in pixels.
4. Call the drawing function during an active ImGui frame:

    zhorik::esp::DrawBotBox(
        ImGui::GetBackgroundDrawList(),
        isBot,
        origin,
        localBounds,
        viewMatrix,
        ImGui::GetIO().DisplaySize
    );

The matrix convention is specific: clip X comes from row 0, clip Y from row 1, and clip W from row 3. Confirm that convention for the matrix provided by the host application before using it. The default near-W threshold is 0.01f.

## Current scope and limitations

- The projection and draw helper are implemented in source.
- The repository does not read CS2 process memory, enumerate game entities, identify bots, inject code into the game, or bypass anti-cheat.
- No game offsets or entity layouts are included. The caller must provide verified entity data.
- The unit tests validate the math and bot-only draw gate using a test double; they do not validate rendering inside CS2.
- CS2 runtime integration and in-game validation have not been implemented or tested.
