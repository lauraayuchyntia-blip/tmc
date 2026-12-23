# Picori Native Launcher (OpenGL ES 3.0 — Infinix Hot 9 Play)

Launcher **native C++17 + OpenGL ES 3.0** untuk *The Legend of Zelda: The Minish Cap* (**bukan emulasi** — menjalankan kode game hasil dekompilasi `zeldaret/tmc` / **Project Picori** `samyost1/tmc-android` langsung sebagai `libmain.so` ARM64).

## Fitur Lengkap
- **LOAD .GBA / .ZIP**: Pilih file `.gba` atau langsung `.zip` berisi ROM *Minish Cap* lewat Android Storage Access Framework (streaming, hemat RAM 4 GB). Otomatis cek header (`BZME`) & SHA-1 (`b4bd50e4131b027c334547b4524e2dbbd4227130`).
- **RUN NATIVE**: Langsung menjalankan engine native `libmain.so` (`GameOverlayActivity` → `dev.picori.tmc.TMCActivity`).
- **SETTINGS**: GPU GLES 3.0 / Software PPU, 3:2 Original / Widescreen / Fill, Filter Nearest/Bilinear, Resolution Scale 1x–3x, FPS Counter, VSync, Audio Enable + Volume, Low-RAM Mode.
- **CONTROLLER**: Overlay virtual on/off, editor posisi drag-and-drop live, skala tombol, transparansi, haptic feedback, D-Pad Cross / Floating Stick, Reset Default.
- **THEME (Custom Theme UI)**: 5 preset (`Picori Dark`, `Obsidian`, `Slate Blue`, `Crimson Night`, `GB Classic`) + RGB slider lengkap untuk Background, Surface, Accent, Text, Border, Corner Radius, Border Width.
- **CTRL THEME (Custom Theme Controller)**: 5 preset (`Matte Dark`, `Picori Green`, `Glass Ghost`, `Retro DMG`, `High Contrast`) + preview langsung + bentuk tombol (`Circle`/`Rounded`/`Square`) + RGB slider lengkap untuk D-Pad, A, B, L/R, Start/Select, Pressed, Border, Label.

## Cara Build APK di GitHub Actions
1. Buat repository baru di GitHub.
2. Upload seluruh isi ZIP ini ke repository tersebut (pastikan `.github/workflows/build-apk.yml` ikut terupload).
3. Buka tab **Actions** → pilih **Build Picori Native Launcher APK (Infinix Hot 9 Play)** → **Run workflow**.
4. Download APK dari **Artifacts** setelah build selesai.

## Catatan Hak Cipta & Penggunaan ROM
- File ROM `.gba` **tidak disertakan** dalam proyek ini.
- Setelah APK terinstall di Infinix Hot 9 Play, buka launcher → tekan **LOAD .GBA / .ZIP** → pilih file `Legend of Zelda, The_ The Minish Cap.zip` (atau `.gba` hasil ekstrak) → tekan **RUN NATIVE**.
