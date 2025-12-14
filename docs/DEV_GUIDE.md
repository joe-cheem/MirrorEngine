# MirrorEngine - Developer Guide (The Reminder)

## 1. Overview
MirrorEngine is a custom, lightweight C++ game engine designed for low-resource environments. It creates a "Dissociative Dungeon Crawler" targeting the **Sony PSP** and **PC**.

## 2. Project Structure
/MIRRORENGINE
├── Makefile              # PSP Build Configuration (Bakes Assets)
├── ICON0.PNG             # Game Icon (144x80) - Baked into EBOOT
├── PIC1.PNG              # Game Background (480x272) - Baked into EBOOT
├── SND0.AT3              # Game XMB Music - Baked into EBOOT
├── font.bmp              # Bitmap Font (Loaded at runtime)
├── include/              # Header files
├── src/                  # Source files
├── convert_sprite.py     # Asset Baker
├── dump_code.py          # AI Context Tool
└── pc_build.bat          # PC Build Script

3. The Save System
Architecture: Uses sceUtilitySavedata (Official Sony Menu).
Asset Management: The Makefile bakes ICON0.PNG and PIC1.PNG directly into EBOOT.PBP.
Logic: save.cpp passes NULL for the icon buffers. The PSP OS automatically extracts the baked-in assets from the EBOOT to create the save file. This ensures the save icon always matches the game icon without redundant file loading.
Safety: Audio is strictly shut down before saving to prevent hardware deadlocks.

4. Build Instructions
PSP (Hardware/PPSSPP)
Prerequisites: PSPDEV Toolchain.
Verify Assets: Ensure ICON0.PNG, PIC1.PNG, and SND0.AT3 are in the root directory.
Compile:
code
Bash
make
Deploy:
Copy EBOOT.PBP to PSP/GAME/TheReminder/.
Copy font.bmp to the same folder (it is loaded at runtime).
PC (Windows)
Run pc_build.bat.

5. Troubleshooting
Console Freezes on Save: Ensure SDL_QuitSubSystem is called in save.cpp.
Missing Icon in Save: Ensure ICON0.PNG exists in the root folder when running make. The pack-pbp command in the Makefile must succeed.
"Corrupted Data" on XMB: Check PARAM.SFO generation in the Makefile. Ensure MEMSIZE=1.