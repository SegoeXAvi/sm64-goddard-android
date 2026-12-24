# SM64 Goddard Android (Flet Edition)

A standalone Android port of the **Super Mario 64** interactive Mario head engine (`src/goddard`), stripped of all gameplay, level, and ROM dependencies, compiled as a headless C shared library (`libgoddard.so`) with a custom software RGBA8888 triangle rasterizer, and wrapped in a Python **Flet** touchscreen UI.

Forked and adapted from [izzy2fancy/sm64-izzys-port-android](https://github.com/izzy2fancy/sm64-izzys-port-android).

---

## Features

- **Zero ROM Required:** All Mario head geometry, joint hierarchies, skin weights, and facial animations are compiled directly from `src/goddard/dynlists/`.
- **Headless Software Rasterizer (`src/goddard/renderer.c`):** Replaces Nintendo 64 Fast3D (`Gfx`) microcode and OpenGL/SDL2 dependencies with a self-contained C Z-buffered Gouraud triangle rasterizer (`320x240` RGBA8888), avoiding surface conflicts with Flutter/Flet on Android.
- **Python + Flet Touchscreen UI (`flet_app/main.py`):**
  - Touch and drag anywhere on Mario's face to grab, pull, and stretch vertices in real time.
  - **Pin / Freeze Stretch (R):** Locks stretched facial features in place (emulating the N64 `R` trigger).
  - **Rotate Head Mode:** Toggle between grabbing facial features and rotating Mario's head around on a touchscreen.
- **Cloud-Built via GitHub Actions:** Automatically cross-compiles `libgoddard.so` (`arm64-v8a`) with the Android NDK and packages the installable `.apk` using `flet build apk`.

---

## Repository Structure

```text
sm64-goddard-android/
├── .github/workflows/
│   ├── auto-setup-flet.yml     # Strips unused SM64 game files and scaffolds flet_app/
│   ├── patch-renderer.yml      # Installs N64 header stubs & software RGBA8888 renderer
│   └── build-flet-apk.yml      # Compiles libgoddard.so and builds the Android APK
├── flet_app/
│   ├── c_src/
│   │   └── gd_bridge.c         # C ABI bridge between Goddard physics and Python ctypes
│   ├── jniLibs/
│   │   └── arm64-v8a/          # Output directory for compiled libgoddard.so
│   ├── main.py                 # Flet touchscreen UI & 30 FPS framebuffer loop
│   └── pyproject.toml          # Flet & Pillow dependencies + Android jniLibs config
├── include/                    # Standalone N64 type & controller compatibility headers
└── src/goddard/                # Extracted SM64 face engine, physics, joints, & dynlists
```

---

## Building & Downloading the APK (Android-Only Workflow)

You do not need a PC or local Android SDK to build this project:

1. Open the **Actions** tab in this GitHub repository.
2. Select **Build Goddard Flet APK** and click **Run workflow** (or push any commit to `ex/nightly` / `main`).
3. Once the workflow finishes with a green checkmark, open the completed run and scroll down to **Artifacts**.
4. Download **`sm64-mario-head-apk`**, extract the `.zip` on your Android device, and install the `.apk`.

---

## Credits & Acknowledgments

- **Giles Goddard & Nintendo EAD** — Original *Super Mario 64* interactive face subsystem (`src/goddard`).
- **sm64-port / sm64ex contributors** — Decompilation and portable C refactoring.
- **izzy2fancy** — Base Android port repository (`sm64-izzys-port-android`).
- **Flet** — Python/Flutter UI framework used for the Android frontend.
