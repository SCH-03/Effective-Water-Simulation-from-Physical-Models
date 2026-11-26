# UV and Texture Lesson Implementation Plan

**Goal:** Four existing corner positions gain UVs in a separate lesson 5. Display the supplied WaterBumps2.tga and provide reproducible debugging exercises rather than a finished water material.

**Scope:** CPU vertex layout, two input semantics, VS-to-PS UV interpolation, Texture2D/SRV/Sampler, UV debug mode. No moving UV, bump normals, lighting or buoyancy yet. Lesson 0 and ocean 1–4 remain available.

**User edits:** Keep BuildLessonPlane's edited Y coordinates and the original PlaneLesson.hlsl color. New lesson copies these four positions and adds UVs. Existing plane tests should check projected XZ coverage, finite heights and upward winding instead of requiring Y=0; the prior lesson explicitly invited height edits.

**Architecture:** Dedicated TextureLesson with 20-byte position/UV vertices and a 64-byte camera CB. Reuse the existing camera/output and mesh connectivity. Read source HLSL and a project-local copy of the original TGA. Small uncompressed true-color TGA reader in graphics/TgaImage; this avoids adding a large image library for the verified 256×256, 24-bit source. Missing/malformed assets produce readable errors.

## Tasks

- [x] RED/GREEN: missing-loader build failure observed; implemented BGR/origin/truncation fixtures and obtained PASS. Shader/resource reflection and edited-geometry tests pass.
- [x] Add local asset, loader and focused texture renderer; mip generation and explicit t0/s0 binding. Source/copy SHA256 matches.
- [x] Default lesson 5, 0 previous lesson, U selects UV debug. Debug and Release normal-case smoke pass all prior views plus texture/UV and source reload. Debug source-copy regression also passes.
- [x] Korean lesson with raw red-channel observation, separate problem prompts and answers. Case=1..3 selects real stale-stride, wrong-slot and CLAMP setups. Normal Case=0 tested; deliberate failure cases are for the learner to run and were not claimed as a passing production configuration. Read-only review found no important issues.

Final evidence: both configurations pass native CPU/TGA/actual HLSL GPU tests and hardware renderer smoke with debug layer enabled, no warnings/errors in Case=0. Texture and UV captures inspected. Legacy user corner height/color and original TGA bytes preserved. The prior Y=0 test requirement was replaced by finite-height and projected XZ-area checks because changing Y was an explicitly invited learning exercise.

## Verification rules

Normal reference mode must pass tests. Deliberately modified practice states may fail; do not weaken production checks to hide those symptoms. Do not change user source to create failure screenshots. TGA test fixtures use generated files under the test executable directory. No parent Desktop git changes.
