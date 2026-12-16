# ZhorikDLC — CS2 Bot Box ESP (v0.1)

This first commit adds the **box projection and ImGui drawing module** for a bot-only ESP prototype.

## Included

- Row-major 4x4 world-to-clip projection.
- Projection of all eight corners of a 3D entity AABB.
- 2D rectangle generation.
- ImGui rectangle drawing.
- An explicit `isBot` gate: `DrawBotBox` does not draw unless the caller passes `true`.

## Requirements

- C++20
- Dear ImGui available to the project (the include path must contain `imgui.h`).

## Header

`include/zhorik/box_esp.hpp`

## Integration

For each entity already obtained by your application:

1. Classify it as a bot using a verified entity/controller property. Do not infer bot status from team number.
2. Obtain its world origin and local 3D bounds from verified data.
3. Supply the current world-to-clip matrix and viewport size.
4. Call:

```cpp
zhorik::esp::DrawBotBox(
    ImGui::GetBackgroundDrawList(),
    isBot,
    origin,
    bounds,
    viewMatrix,
    ImGui::GetIO().DisplaySize
);
```

## Important limitations of v0.1

- This repository was empty when work began; there was no existing application or build system to extend.
- This commit implements the projection/drawing function only. It does **not** read CS2 process memory, enumerate entities, classify bots, inject into the game, or bypass anti-cheat.
- No offsets are embedded. Entity layout, bot classification, bounds, and matrix acquisition must be verified against the exact game build before integration.
- The projection assumes a row-major matrix where clip X/Y are rows 0/1 and clip W is row 3. Confirm the matrix convention of the data source before use.
- A box is skipped if any of its eight corners is behind the near-W threshold. Near-plane edge clipping is not implemented in this first pass.

## Status

Projection and drawing module: implemented in source.

CS2 runtime integration and in-game validation: not implemented or tested.
