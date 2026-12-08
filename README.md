# WIGGLE FX — Resolume Arena 7 (Windows x64)

Native FFGL effect plugin source project for Resolume Arena 7. The effect applies smooth, deterministic random transforms to one input texture: X/Y position, rotation, and scale.

> **Build status:** This package contains the complete plugin source, GLSL shaders, CMake project, and Windows build scripts. It does **not** contain a precompiled DLL. The DLL must be built on Windows with the official Resolume FFGL SDK, Visual Studio C++ toolchain, CMake, and GLEW. This environment cannot run the Windows/MSVC build or verify the plugin inside Resolume.

## Features

- Smooth Random position wiggle on X and Y, measured in output pixels.
- Smooth Random rotation wiggle, measured in degrees.
- Smooth Random scale wiggle, as a symmetric percentage around 100%.
- Frequency control (noise target changes per second).
- Smoothness control (linear-to-quintic interpolation).
- Deterministic Random Seed.
- Global Amount and independent enable switches for Position, Rotation, and Scale.
- Uses Resolume's input texture and OpenGL screen-quad helpers.
- Uses scoped OpenGL bindings so the host's GL state is restored after rendering.
- Uses host timeline time when Resolume sends FFGL SetTime; otherwise uses a monotonic clock.

## Plugin controls

| Control | Default | Range | Meaning |
|---|---:|---:|---|
| Position X | 24 px | 0–500 px | Horizontal movement amplitude |
| Position Y | 24 px | 0–500 px | Vertical movement amplitude |
| Rotation | 8 deg | 0–45 deg | Rotation amplitude in either direction |
| Scale | 8% | 0–50% | Scale varies around 100% (e.g. 8% = 92–108%) |
| Frequency | 2.5 Hz | 0.1–20 Hz | Rate of new random target values |
| Smoothness | 90% | 0–100% | Blend from linear to quintic interpolation |
| Random Seed | 1 | 0–9999 | Changes the deterministic motion pattern |
| Global Amount | 100% | 0–100% | Master effect amount |
| Enable Position | On | On/Off | Enables X/Y translation |
| Enable Rotation | On | On/Off | Enables rotation |
| Enable Scale | On | On/Off | Enables scaling |

Parameter names are intentionally short enough for the FFGL parameter-name limit.

## Project layout

```text
WiggleFX_Resolume_Arena7/
├── CMakeLists.txt
├── vcpkg.json
├── bootstrap.ps1
├── build.ps1
├── install.ps1
├── README.md
├── cmake/
│   └── WiggleShaders.h.in
├── src/
│   ├── WiggleFX.h
│   ├── WiggleFX.cpp
│   ├── WiggleFX.vert
│   └── WiggleFX.frag
└── vendor/
    └── ffgl/              (downloaded by bootstrap.ps1)
```

## Requirements (Windows)

1. Windows 10/11, 64-bit.
2. Resolume Arena 7. The plugin targets the FFGL 2.1 interface used by Resolume 7.
3. Visual Studio 2022 with **Desktop development with C++** and a Windows 10/11 SDK.
4. CMake 3.21 or newer.
5. Git and Microsoft's vcpkg package manager.
6. An OpenGL 4.1-capable GPU/driver (the SDK shaders use GLSL `#version 410 core`).

## Build instructions

### 1. Install vcpkg

Open PowerShell and run (or use your existing vcpkg installation):

```powershell
git clone https://github.com/microsoft/vcpkg $env:USERPROFILE\vcpkg
& "$env:USERPROFILE\vcpkg\bootstrap-vcpkg.bat"
$env:VCPKG_ROOT = "$env:USERPROFILE\vcpkg"
```

For future PowerShell sessions, add `VCPKG_ROOT` to your Windows user environment variables.

### 2. Download the official Resolume FFGL SDK

From the project folder:

```powershell
Set-ExecutionPolicy -Scope Process Bypass
.\bootstrap.ps1
```

This downloads the official `resolume/ffgl` master archive into `vendor\ffgl`. The SDK is kept separate from this plugin's source and is not repackaged in this ZIP.

### 3. Build the x64 DLL

```powershell
.\build.ps1 -Configuration Release
```

The build script installs the SDK's GLEW dependency through vcpkg, configures CMake for x64, and builds the `WiggleFX` target. If the default Visual Studio generator is unavailable, install the Visual Studio 2022 C++ workload before retrying.

Expected output:

```text
build\dist\Release\WiggleFX.dll
```

To make a Debug build:

```powershell
.\build.ps1 -Configuration Debug
```

Expected output:

```text
build\dist\Debug\WiggleFX.dll
```

## Install in Resolume Arena 7

1. Close Resolume Arena.
2. Run:

   ```powershell
   .\install.ps1 -Configuration Release
   ```

   Or copy `WiggleFX.dll` manually to:

   ```text
   %USERPROFILE%\Documents\Resolume Arena\Extra Effects\
   ```

3. Start Resolume Arena again. If the effect is not listed, open Resolume Preferences → Video and confirm that the folder is included in the Extra Effects search paths.
4. Find **Wiggle FX** in the Effects list and apply it to a clip or layer.

If your Documents folder is redirected (for example to OneDrive), use the actual Documents path shown by Windows. You can also specify a custom folder:

```powershell
.\install.ps1 -Configuration Release -TargetFolder "D:\Resolume\Extra Effects"
```

## How the motion works

The fragment shader generates four independent deterministic 1D value-noise streams from time and the Random Seed. Each stream is smoothly interpolated between pseudo-random values. The streams drive X, Y, rotation, and scale independently.

The image transform is applied by inverse-mapping output UV coordinates back to the source image:

1. Convert centered UV coordinates to pixel coordinates using the output resolution.
2. Subtract the position offset.
3. Apply inverse rotation and inverse scale.
4. Convert back to normalized UV coordinates and sample the input texture.

Using pixel coordinates for rotation keeps the rotation circular on non-square compositions. Pixels outside the transformed source image are transparent rather than stretched.

## Troubleshooting

- **SDK not found:** run `.\bootstrap.ps1` from the project folder.
- **GLEW not found:** confirm `VCPKG_ROOT` points to the vcpkg folder, then rerun `.\build.ps1 -Configuration Release`.
- **Plugin does not appear:** make sure the DLL is 64-bit, the file is in `Extra Effects`, and Resolume was fully restarted.
- **Shader compile failure:** update the GPU driver and confirm the GPU supports OpenGL 4.1 / GLSL 4.10.
- **Black/transparent edges:** this is expected when the image is translated/rotated/scaled beyond the source bounds. Increase clip scale or reduce Position/Rotation/Scale amplitudes.
- **Motion does not follow the timeline:** if the host does not send FFGL SetTime, the plugin falls back to its own monotonic clock. In that case the wiggle continues while the effect is processing.

## Source references

- Official Resolume FFGL SDK: https://github.com/resolume/ffgl
- Official SDK build notes and examples: https://github.com/resolume/ffgl#readme

The official SDK is distributed under its own BSD-3-Clause license. This project downloads the SDK at build time rather than copying SDK source files into this package.

## Build without installing Visual Studio on your own PC (GitHub Actions)

This repository includes `.github/workflows/build-windows.yml`. It uses a GitHub-hosted Windows 2022 runner, which already includes the Visual Studio 2022 C++ build tools, to compile the DLL in the cloud.

1. Create a GitHub repository and upload the **contents** of this project folder (including the hidden `.github` folder).
2. Open the repository's **Actions** tab.
3. Select **Build WiggleFX for Resolume Arena 7**.
4. Click **Run workflow** and wait for the run to finish.
5. Open the completed run and download the artifact named `WiggleFX-Installer-Windows-x64`.
6. Extract `WiggleFX_Installer.zip`, close Resolume, and double-click `Install.bat`.
7. Restart Resolume Arena. The plugin should appear in the Effects list if the build succeeds and the host accepts the plugin.

No Visual Studio installation is required on your personal computer. GitHub account access and an available GitHub Actions runner are required. This workflow is a cloud-build route, not a guarantee that the source compiles or loads; inspect the Actions log if the build fails.
