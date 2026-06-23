## Linux (`linux/main.cpp`)

### What the program does

On Linux with an **X11** session, the clipboard is not a single global buffer owned by the OS (as on Windows). Applications **own** a *selection* and answer requests for its data. This program:

1. Connects to the X server with `XOpenDisplay`.
2. Creates a small hidden X11 window.
3. Uses the **XFixes** extension to get notified when the `CLIPBOARD` selection owner changes.
4. When another app copies text, requests the selection data with `XConvertSelection`.
5. When the data arrives (`SelectionNotify`), checks whether it is `hello` or `Hello` and, if so, becomes the clipboard owner with `goodbye`.
6. While it owns the clipboard, answers `SelectionRequest` events from other apps that want to paste.

### Clipboard concepts and functions used

On X11, the clipboard used by Ctrl+C / Ctrl+V is the **`CLIPBOARD`** selection (not `PRIMARY`, which is the middle-click selection).

| Function / concept | Role |
|--------------------|------|
| `XOpenDisplay` | Connects to the X server. Requires a running X11 or XWayland session and a valid `DISPLAY`. |
| `XInternAtom(..., "CLIPBOARD", …)` | Gets the atom that identifies the clipboard selection. |
| `XInternAtom(..., "UTF8_STRING", …)` | Gets the atom for UTF-8 text, the usual modern text format. |
| `XFixesQueryExtension` | Checks that the XFixes extension is available (needed for change notifications). |
| `XFixesSelectSelectionInput` | Subscribes to notifications when the `CLIPBOARD` owner changes. |
| `XGetSelectionOwner` | Returns which window currently owns the clipboard. |
| `XConvertSelection` | Asks the current owner to send its `CLIPBOARD` data to this program’s window. |
| `SelectionNotify` (event) | Fired when converted clipboard data has been written to a window property. |
| `XGetWindowProperty` | Reads the UTF-8 text from the property where the selection data was stored. |
| `XSetSelectionOwner` | Makes this program the `CLIPBOARD` owner so paste operations receive our text. |
| `SelectionRequest` (event) | Sent when another app wants to read the clipboard while we own it. |
| `XChangeProperty` | Writes `goodbye` (or supported format list) in response to a paste request. |
| `XSendEvent` | Sends `SelectionNotify` back to the requesting application. |

### Requirements

Install the **development headers** for X11 and Xfixes. The compiler error `X11/extensions/Xfixes.h: No such file or directory` means these packages are missing.

| Distro | Install command |
|--------|-----------------|
| Debian / Ubuntu | `sudo apt install build-essential libx11-dev libxfixes-dev` |
| Fedora | `sudo dnf install gcc-c++ libX11-devel libXfixes-devel` |
| Arch | `sudo pacman -S base-devel libx11 libxfixes` |

You also need an X11 or XWayland desktop session (`DISPLAY` must be set).

**Note:** Pure Wayland sessions without XWayland are not supported by this code. A native Wayland version would need a different API (for example the `wl_data_device` protocol or a helper like `wl-clipboard`).

### Build (Linux)

**Option A — CMake (recommended)**

```bash
sudo apt install build-essential cmake libx11-dev libxfixes-dev   # Debian/Ubuntu
cmake -S linux -B linux/build
cmake --build linux/build
./linux/build/clipboard
```

**Option B — compile directly with g++**

From the `linux/` directory, after installing the dev packages above:

```bash
g++ -std=c++17 main.cpp -o clipboard -lX11 -lXfixes
./clipboard
```

Use `g++` (not `gcc`) because the source is C++.

Run:

```bash
cd linux
./clipboard
```

You should see:

```
Clipboard replacer is running.
Copy "hello" or "Hello" from any app, then paste to get "goodbye".
Press Ctrl+C to stop.
```

When a replacement happens, it prints `Replaced clipboard: hello -> goodbye`. Press **Ctrl+C** to stop (prints `Stopped.`).

### Test

1. Start `clipboard`.
2. Copy `hello` or `Hello` from any app.
3. Paste into gedit, xterm, Firefox, etc. — you should see `goodbye`.