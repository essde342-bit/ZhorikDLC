# ZhorikDLC — Offline Bot Box ESP Demo

ZhorikDLC is a self-contained C++20 demo project for projecting 3D bot bounds into a 2D view and drawing box overlays. It includes a command-line scene renderer, editable entity data, a reusable projection module, a Dear ImGui drawing adapter, and automated tests.

**The executable runs only against the local demo CSV file. It does not connect to CS2 or inspect another process.**

## Project layout

    include/zhorik/projection.hpp    Standalone world-to-screen and AABB projection
    include/zhorik/box_esp.hpp       Dear ImGui adapter with a bot-only draw gate
    include/zhorik/entities.hpp      Entity model and explicit bot classification
    include/zhorik/demo_data.hpp     Validated CSV fixture parser
    include/zhorik/ascii_renderer.hpp Terminal box renderer and bot filtering
    src/main.cpp                     Offline demo application entry point
    data/demo_entities.csv           Editable sample scene
    tests/box_esp_tests.cpp          Projection and ImGui adapter tests
    tests/demo_tests.cpp             Parser, filtering, and renderer tests
    tests/stubs/imgui.h              Small ImGui test double for unit tests
    CMakeLists.txt                   Build targets and CTest setup
    .github/workflows/ci.yml         Windows and Linux CI

## Build on Windows (Visual Studio 2022)

Run these commands from the repository root in a Developer PowerShell or a terminal with CMake and the Visual Studio C++ workload installed:

    cmake -S . -B build -A x64
    cmake --build build --config Release
    ctest --test-dir build -C Release --output-on-failure
    .\build\Release\zhorik_demo.exe

## Build on Linux

You need a C++20 compiler and CMake 3.20 or newer:

    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build --parallel
    ctest --test-dir build --output-on-failure
    ./build/zhorik_demo

## Application options

    zhorik_demo --help
    zhorik_demo --no-labels
    zhorik_demo --no-boxes
    zhorik_demo --data data/demo_entities.csv

The default scene is loaded from data/demo_entities.csv relative to the current working directory.

## Editing the demo scene

The CSV has 13 comma-separated columns:

    id,kind,name,alive,x,y,z,min_x,min_y,min_z,max_x,max_y,max_z

- kind must be bot or player.
- alive accepts 1, 0, true, or false.
- x/y/z are the entity origin in the demo world.
- min_* and max_* describe the local-space 3D bounding box.
- Names must not contain commas in this simple CSV format.
- Only living entities whose kind is bot are drawn. Player entities and inactive bots are excluded.

The demo projection uses a simple camera looking along positive Z. It is intentionally easy to understand and replace when embedding the projection module in another application.

## ImGui adapter

A host application that already owns its entity data and an active Dear ImGui frame can call:

    zhorik::esp::DrawBotBox(
        ImGui::GetBackgroundDrawList(),
        isBot,
        origin,
        localBounds,
        viewMatrix,
        ImGui::GetIO().DisplaySize
    );

Pass isBot=true only after the host has explicitly classified the entity as a bot. Do not infer bot status from team number. The adapter returns false for non-bots, invalid input, or boxes that are outside the visible viewport.

## Build and verification status

The CI workflow configures and compiles the project on Windows and Linux, then runs the projection, parser, filtering, and demo smoke tests. Check the Actions tab for the latest run.

## Scope

This repository is a local/offline demonstration and reusable rendering component. It does not include CS2 process-memory reading, entity enumeration from a live game, game injection, anti-cheat bypass, or offsets. Those live-game integration features are not part of this project. The demo proves the projection and bot-only filtering pipeline with controlled sample data; it does not claim to be an in-game CS2 overlay.
