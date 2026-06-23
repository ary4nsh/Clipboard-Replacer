#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include <cstdio>
#include <string>

namespace {

constexpr wchar_t kWindowClassName[] = L"ClipboardHelloReplacer";

HWND g_listenerWindow = nullptr;
DWORD g_mainThreadId = 0;
bool g_ignoreNextClipboardUpdate = false;

bool openClipboardWithRetry() {
    for (int attempt = 0; attempt < 10; ++attempt) {
        if (OpenClipboard(nullptr)) {
            return true;
        }
        Sleep(10);
    }
    return false;
}

bool getClipboardText(std::wstring& text) {
    if (!openClipboardWithRetry()) {
        return false;
    }

    HANDLE data = GetClipboardData(CF_UNICODETEXT);
    if (!data) {
        CloseClipboard();
        return false;
    }

    const wchar_t* raw = static_cast<const wchar_t*>(GlobalLock(data));
    if (!raw) {
        CloseClipboard();
        return false;
    }

    text = raw;
    GlobalUnlock(data);
    CloseClipboard();
    return true;
}

bool setClipboardText(const std::wstring& text) {
    if (!openClipboardWithRetry()) {
        return false;
    }

    EmptyClipboard();

    const size_t byteSize = (text.size() + 1) * sizeof(wchar_t);
    HGLOBAL memory = GlobalAlloc(GMEM_MOVEABLE, byteSize);
    if (!memory) {
        CloseClipboard();
        return false;
    }

    wchar_t* buffer = static_cast<wchar_t*>(GlobalLock(memory));
    if (!buffer) {
        GlobalFree(memory);
        CloseClipboard();
        return false;
    }

    memcpy(buffer, text.c_str(), byteSize);
    GlobalUnlock(memory);

    if (!SetClipboardData(CF_UNICODETEXT, memory)) {
        GlobalFree(memory);
        CloseClipboard();
        return false;
    }

    CloseClipboard();
    return true;
}

bool shouldReplace(const std::wstring& text) {
    return text == L"hello" || text == L"Hello";
}

LRESULT CALLBACK windowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
    case WM_CLIPBOARDUPDATE: {
        if (g_ignoreNextClipboardUpdate) {
            g_ignoreNextClipboardUpdate = false;
            break;
        }

        std::wstring text;
        if (!getClipboardText(text)) {
            break;
        }

        if (!shouldReplace(text)) {
            break;
        }

        g_ignoreNextClipboardUpdate = true;
        if (setClipboardText(L"goodbye")) {
            std::puts("Replaced clipboard: hello -> goodbye");
            std::fflush(stdout);
        }
        break;
    }

    case WM_DESTROY:
        PostQuitMessage(0);
        break;

    default:
        return DefWindowProcW(hwnd, message, wParam, lParam);
    }

    return 0;
}

BOOL WINAPI consoleCtrlHandler(DWORD ctrlType) {
    switch (ctrlType) {
    case CTRL_C_EVENT:
    case CTRL_BREAK_EVENT:
    case CTRL_CLOSE_EVENT:
        // Handler runs on a separate thread; post WM_QUIT to the main message loop.
        PostThreadMessageW(g_mainThreadId, WM_QUIT, 0, 0);
        return TRUE;
    default:
        return FALSE;
    }
}

}  // namespace

int main() {
    const HINSTANCE instance = GetModuleHandleW(nullptr);

    WNDCLASSEXW windowClass{};
    windowClass.cbSize = sizeof(windowClass);
    windowClass.lpfnWndProc = windowProc;
    windowClass.hInstance = instance;
    windowClass.lpszClassName = kWindowClassName;

    if (!RegisterClassExW(&windowClass)) {
        std::fprintf(stderr, "Failed to register window class (error %lu).\n", GetLastError());
        return 1;
    }

    g_listenerWindow = CreateWindowExW(
        0,
        kWindowClassName,
        L"Clipboard Replacer",
        0,
        0,
        0,
        0,
        0,
        HWND_MESSAGE,
        nullptr,
        instance,
        nullptr);

    if (!g_listenerWindow) {
        std::fprintf(stderr, "Failed to create listener window (error %lu).\n", GetLastError());
        return 1;
    }

    if (!AddClipboardFormatListener(g_listenerWindow)) {
        std::fprintf(stderr, "Failed to listen to clipboard changes (error %lu).\n", GetLastError());
        return 1;
    }

    g_mainThreadId = GetCurrentThreadId();

    if (!SetConsoleCtrlHandler(consoleCtrlHandler, TRUE)) {
        std::fprintf(stderr, "Failed to install console handler (error %lu).\n", GetLastError());
        return 1;
    }

    std::puts("Clipboard replacer is running.");
    std::puts("Copy \"hello\" or \"Hello\" from any app, then paste to get \"goodbye\".");
    std::puts("Press Ctrl+C to stop.");
    std::fflush(stdout);

    MSG message{};
    while (GetMessageW(&message, nullptr, 0, 0) > 0) {
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }

    RemoveClipboardFormatListener(g_listenerWindow);
    DestroyWindow(g_listenerWindow);
    g_listenerWindow = nullptr;

    std::puts("Stopped.");
    return static_cast<int>(message.wParam);
}
