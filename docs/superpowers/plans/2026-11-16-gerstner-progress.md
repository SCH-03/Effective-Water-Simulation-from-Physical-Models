# Execution ledger — docs/superpowers/plans/2026-11-16-gerstner-ocean.md

Ruling: implement inline in the explicitly provided simulator workspace. Git root is the parent Desktop, branch master, and simulator is entirely untracked. Moving via git worktree would omit all supplied files and touch unrelated Desktop state. Do not stage/commit or modify the parent repository.

Pre-flight: Tasks 1→2 share device/context; BeginFrame owns output/viewport, Draw owns ocean pipeline state. Tasks 2→3 share FrameConstants (384 bytes) and mesh. Tasks 3→4 share world-space VS output. No remaining interface conflicts.

Verification approach: native C++ grid tests, single-wave fixtures, actual HLSL executed on D3D11 WARP and compared to CPU position finite differences; application smoke mode checks debug messages and captures rendered pixels. Existing buoyancy sources remain unchanged and are not part of the initial renderer.

RED: initial OceanMath build failed because planned mesh/settings/shader modules did not exist. Initial application build reproduced the incomplete main.cpp failure. GREEN: Debug CPU/grid fixtures, HLSL reflection and 36 actual GPU comparisons passed after implementation. Release GPU/math tests passed before review changes; final rerun pending.

Task 1/2: Debug renderer smoke passed hardware+debug layer: zero size/resize, reload, six captures, pause; no warnings/errors. Capture initially failed because WIC PNG negotiated a different format; fixed by converting RGBA into the negotiated encoder format. Captures visually inspected.

Review rulings: callback exceptions are caught at the Win32 boundary and rethrown from DrawFrame/Run; this also covers synchronous smoke resize. Tiny positive wavelength overflow has a new regression (observed FAIL then PASS) and derived-value validation. Added G geometry control independent of material, plus two extra captures. Documentation and Visual Studio filters updated. No changes to legacy buoyancy sources or parent Desktop git state.

Final verification: Debug and Release OceanMath.Tests both PASS, including tiny-wavelength regression, readable shader diagnostics, grid assertions, HLSL reflection and 36 GPU/finite-difference comparisons per configuration. Debug and Release renderer smoke both PASS on hardware with debug layer enabled: zero-size/resize/restore, shader reload success/failure preservation, eight visible captures including G-key geometry isolation, frozen time with movable camera, no D3D warnings/errors. Final water/normal captures visually inspected. Read-only independent review confirmed all findings resolved and no additional blockers.

Task 1: complete — both configurations build and renderer lifecycle smoke passes.
Task 2: complete — grid fixtures and actual plane/wireframe captures pass.
Task 3: complete — CPU fixtures, input validation and actual HLSL normal/position checks pass in Debug/Release.
Task 4: complete — water lighting/ripples, independent geometry control, documentation and captures verified. Deferred foam/refraction/HDR/buoyancy remain outside this implementation.
