## Windows (`windows/main.cpp`)

### What the program does

1. Creates a hidden **message-only window** (`HWND_MESSAGE`). The window is never shown; it exists only to receive Windows messages.
2. Registers that window as a **clipboard format listener** with `AddClipboardFormatListener`.
3. Runs a standard Win32 **message loop** (`GetMessage` / `DispatchMessage`).
4. On each clipboard change (`WM_CLIPBOARDUPDATE`), reads the clipboard text. If it is exactly `hello` or `Hello`, writes `goodbye` back to the clipboard.
5. Uses a one-shot ignore flag so the program does not react to its own clipboard write.

### Clipboard functions used

| Function | Role |
|----------|------|
| `OpenClipboard` | Opens the clipboard so this process can read or write it. Must be paired with `CloseClipboard`. |
| `CloseClipboard` | Releases clipboard access. |
| `GetClipboardData(CF_UNICODETEXT)` | Returns a handle to Unicode text currently on the clipboard. `CF_UNICODETEXT` is the standard wide-character text format on Windows. |
| `GlobalLock` / `GlobalUnlock` | Locks the global memory block returned by `GetClipboardData` so its bytes can be read safely. |
| `EmptyClipboard` | Clears all formats from the clipboard before placing new data. |
| `GlobalAlloc(GMEM_MOVEABLE, …)` | Allocates movable global memory for the new clipboard payload. |
| `SetClipboardData(CF_UNICODETEXT, …)` | Places Unicode text on the clipboard and gives ownership of the memory block to the system. |
| `AddClipboardFormatListener` | Subscribes the hidden window to `WM_CLIPBOARDUPDATE` whenever any application changes the clipboard. |
| `RemoveClipboardFormatListener` | Unsubscribes on shutdown when the program exits. |

### Build (Windows)

Requirements: CMake 3.16+, MSVC (Visual Studio or Build Tools).

The executable is written to `windows/Clipboard.exe`:

```powershell
cmake -S windows -B windows/build
cmake --build windows/build --config Release
```

If `cmake` is not on your PATH, use the copy bundled with Visual Studio (version path may differ):

```powershell
& "C:\Program Files\Microsoft Visual Studio\18\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe" -S windows -B windows/build
& "C:\Program Files\Microsoft Visual Studio\18\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe" --build windows/build --config Release
```

Run from PowerShell or Command Prompt (the terminal stays open while it runs):

```powershell
cd windows
.\Clipboard.exe
```

You should see:

```
Clipboard replacer is running.
Copy "hello" or "Hello" from any app, then paste to get "goodbye".
Press Ctrl+C to stop.
```

When a replacement happens, it prints `Replaced clipboard: hello -> goodbye`. Press **Ctrl+C** to stop.

**Note:** The program is a console app so the terminal blocks and you get visible feedback. A GUI-only (`WIN32`) build would return to the prompt immediately while still running in the background, which can look like it did nothing.

### Test

1. Start `Clipboard.exe`.
2. Copy `hello` or `Hello` from any app.
3. Paste into Notepad — you should see `goodbye`.

Only exact matches are replaced. `HELLO`, ` hello `, and `hello world` are left unchanged.