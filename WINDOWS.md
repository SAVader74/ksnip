# ksnip Modern (Windows)

A fork of [ksnip](https://github.com/ksnip/ksnip) with extra features for Windows.

## What is new
- **Snap to box:** while selecting an area, the selection snaps to the window, panel, picture or button under the mouse. Click to take it, or drag as normal.
- **Modern look** with light and dark mode (sun/moon button), and a small preview in the corner after each capture.
- **Beautify:** live preview with 24 gradients, wallpaper, blurred screenshot or your own picture, plain colours, frame (inset), shadows, rounded corners and shapes (16:9, 9:16, 1:1...).
- **Bottom bar:** Copy, Pin, Save, Upload and a **Drag me** handle that drags the picture into any other program. The corner preview also has Pin and Upload and can be swiped away to the right.
- **Highlighter** draws in strong, true colours like a real highlighter pen.
- **Scrolling capture:** select a scrollable area (web page, document, chat) and ksnip scrolls it and joins the parts into one long image. Toolbar button *Scroll*, the *New* menu, or Ctrl+Shift+L. Esc stops it.
- **OCR:** copy the text out of any image. Uses an offline AI reader (PaddleOCR) when its files are present, otherwise the Windows built-in OCR. Nothing is uploaded.
- The window title shows the version, for example `ksnip 1.11.0-modern16`.

## Install or run
Download from the **Releases** page:
- `ksnip-<version>-setup.exe`: installer (Start menu shortcut, optional desktop shortcut, uninstaller). Needs no administrator rights if you choose "only for me".
- `ksnip-<version>-portable.zip`: unzip anywhere (a USB stick works) and run `ksnip.exe`. Settings are kept in the `data` folder next to the program. Delete `portable.txt` to store settings in Windows instead.

Windows 10 or 11, 64-bit. The AI text reader is included in both downloads (the `models` folder and the two `onnxruntime` files must stay next to `ksnip.exe`).

## Building it yourself
1. Install Visual Studio Build Tools (C++ workload), Qt 5.15.2 `msvc2019_64`, and Git.
2. `git clone --recurse-submodules <this repository>`
3. Optional, for the AI text reader: `powershell -ExecutionPolicy Bypass -File scripts\windows\fetch-ai-files.ps1` (about 125 MB)
4. `set QT_DIR=C:\path\to\Qt\5.15.2\msvc2019_64` then `scripts\windows\build-windows.bat modern`
5. `powershell -ExecutionPolicy Bypass -File scripts\windows\package.ps1 -Version 1.11.0-modern` makes the portable zip, and the installer too if Inno Setup 6 is installed.

Licence: GPL v2 or later, same as ksnip. The AI models are Apache-2.0 (PaddleOCR) and ONNX Runtime is MIT.
