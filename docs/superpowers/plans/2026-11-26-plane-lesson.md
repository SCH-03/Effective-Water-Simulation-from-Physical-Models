# Plane Lesson Implementation Plan

> **For agentic workers:** Use superpowers:executing-plans for this small inline lesson. User explicitly approved completing this step after a temporary pause.

**Goal:** Run a four-vertex, six-index plane and explain how CPU data reaches the screen.
**Architecture:** Reuse the window/camera/output system. A dedicated PlaneLesson draw path has only POSITION, one 64-byte view/projection CB, and a constant-color PS. Default is lesson; 0 selects lesson and 1–4 restore existing ocean modes.
**Spec:** ../../lessons/01-plane.md
**Tech Stack:** Existing C++17 / D3D11 / HLSL / x64 project.

## Constraints

- Only this first teaching step. No UV, bump image, waves, lighting or buoyancy in lesson draw.
- Preserve existing ocean functionality and unrelated user edits.
- No parent Desktop git mutation; simulator files are untracked under the Desktop repository.

## Steps and progress

- [x] RED: add plane coverage/winding test and observe missing BuildLessonPlane compile failure.
- [x] GREEN: implement explicit four positions and six indices; CPU tests pass.
- [x] Add focused PlaneLesson resources/draw and VSMain/PSMain; verify 64-byte HLSL camera layout.
- [x] Connect default lesson, 0/1–4 selection, W and mode-local F5.
- [x] Debug build and smoke: existing ocean captures plus plane fill/wire, reload failure preservation and return to ocean pass with hardware debug layer and no warnings/errors. Inspect both lesson captures.
- [x] Write focused Korean lesson and small experiments; update README and existing guide.
- [x] Release CPU/GPU tests and renderer smoke: PASS, hardware debug layer enabled, no warnings/errors. Both configurations retain all existing ocean checks and add lesson fill/wire/reload/return checks.

Independent read-only review: no important defects. Ocean shader compilation still occurs during startup even in lesson mode; document this shared-startup dependency rather than adding lazy initialization in this teaching step.
