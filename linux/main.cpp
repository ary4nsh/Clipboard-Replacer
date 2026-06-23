#include <X11/Xatom.h>
#include <X11/Xlib.h>
#include <X11/extensions/Xfixes.h>

#include <climits>
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <csignal>
#include <iostream>
#include <poll.h>
#include <string>
#include <unistd.h>

namespace {

Display* g_display = nullptr;
Window g_window = 0;
Atom g_clipboard = None;
Atom g_utf8String = None;
Atom g_targets = None;
Atom g_property = None;
int g_xfixesEventBase = 0;

std::string g_ownedText;
bool g_ignoreNextClipboardUpdate = false;
volatile std::sig_atomic_t g_running = 1;

void handleStopSignal(int) {
    g_running = 0;
}

bool shouldReplace(const std::string& text) {
    return text == "hello" || text == "Hello";
}

void becomeClipboardOwner(const std::string& text) {
    g_ownedText = text;
    XSetSelectionOwner(g_display, g_clipboard, g_window, CurrentTime);
}

void requestClipboardRead() {
    const Window owner = XGetSelectionOwner(g_display, g_clipboard);
    if (owner == None || owner == g_window) {
        return;
    }

    XConvertSelection(g_display, g_clipboard, g_utf8String, g_property, g_window, CurrentTime);
}

std::string readProperty() {
    Atom actualType = None;
    int actualFormat = 0;
    unsigned long itemCount = 0;
    unsigned long bytesAfter = 0;
    unsigned char* data = nullptr;

    const int status = XGetWindowProperty(
        g_display,
        g_window,
        g_property,
        0,
        LONG_MAX,
        True,
        AnyPropertyType,
        &actualType,
        &actualFormat,
        &itemCount,
        &bytesAfter,
        &data);

    if (status != Success || !data) {
        return {};
    }

    std::string text(reinterpret_cast<char*>(data), itemCount);
    XFree(data);
    return text;
}

void handleSelectionRequest(const XSelectionRequestEvent& request) {
    XSelectionEvent response{};
    response.type = SelectionNotify;
    response.display = request.display;
    response.requestor = request.requestor;
    response.selection = request.selection;
    response.target = request.target;
    response.property = None;
    response.time = request.time;

    if (request.selection == g_clipboard) {
        if (request.target == g_targets) {
            Atom supportedTargets[] = {g_utf8String, XA_STRING};
            XChangeProperty(
                g_display,
                request.requestor,
                request.property,
                XA_ATOM,
                32,
                PropModeReplace,
                reinterpret_cast<unsigned char*>(supportedTargets),
                2);
            response.property = request.property;
        } else if (request.target == g_utf8String || request.target == XA_STRING) {
            const Atom type = request.target == g_utf8String ? g_utf8String : XA_STRING;
            XChangeProperty(
                g_display,
                request.requestor,
                request.property,
                type,
                8,
                PropModeReplace,
                reinterpret_cast<const unsigned char*>(g_ownedText.c_str()),
                g_ownedText.size());
            response.property = request.property;
        }
    }

    XSendEvent(g_display, request.requestor, False, 0, reinterpret_cast<XEvent*>(&response));
}

void handleSelectionNotify(const XSelectionEvent& selection) {
    if (selection.property == None) {
        return;
    }

    const std::string text = readProperty();
    if (!shouldReplace(text)) {
        return;
    }

    g_ignoreNextClipboardUpdate = true;
    becomeClipboardOwner("goodbye");
    std::puts("Replaced clipboard: hello -> goodbye");
    std::fflush(stdout);
}

void handleClipboardOwnerChanged() {
    if (g_ignoreNextClipboardUpdate) {
        g_ignoreNextClipboardUpdate = false;
        return;
    }

    requestClipboardRead();
}

void dispatchEvent(XEvent& event) {
    if (event.type == SelectionRequest) {
        handleSelectionRequest(event.xselectionrequest);
        return;
    }

    if (event.type == SelectionNotify) {
        handleSelectionNotify(event.xselection);
        return;
    }

    if (event.type != GenericEvent) {
        return;
    }

    XGenericEventCookie* cookie = &event.xcookie;
    if (!XGetEventData(g_display, cookie)) {
        return;
    }

    if (cookie->extension == g_xfixesEventBase) {
        const auto* selectionEvent = static_cast<XFixesSelectionNotifyEvent*>(cookie->data);
        if (selectionEvent->subtype == XFixesSetSelectionOwnerNotify &&
            selectionEvent->selection == static_cast<unsigned long>(g_clipboard)) {
            handleClipboardOwnerChanged();
        }
    }

    XFreeEventData(g_display, cookie);
}

}  // namespace

int main() {
    g_display = XOpenDisplay(nullptr);
    if (!g_display) {
        std::cerr << "Failed to open X display. Is DISPLAY set?\n";
        return 1;
    }

    int xfixesErrorBase = 0;
    if (!XFixesQueryExtension(g_display, &g_xfixesEventBase, &xfixesErrorBase)) {
        std::cerr << "XFixes extension is required.\n";
        return 1;
    }

    g_window = XCreateSimpleWindow(g_display, DefaultRootWindow(g_display), 0, 0, 1, 1, 0, 0, 0);
    g_clipboard = XInternAtom(g_display, "CLIPBOARD", False);
    g_utf8String = XInternAtom(g_display, "UTF8_STRING", False);
    g_targets = XInternAtom(g_display, "TARGETS", False);
    g_property = XInternAtom(g_display, "CLIPBOARD_REPLACER", False);

    XFixesSelectSelectionInput(
        g_display,
        g_window,
        g_clipboard,
        XFixesSetSelectionOwnerNotifyMask);

    std::signal(SIGINT, handleStopSignal);
    std::signal(SIGTERM, handleStopSignal);

    std::puts("Clipboard replacer is running.");
    std::puts("Copy \"hello\" or \"Hello\" from any app, then paste to get \"goodbye\".");
    std::puts("Press Ctrl+C to stop.");
    std::fflush(stdout);

    const int connectionFd = ConnectionNumber(g_display);
    XEvent event{};

    while (g_running) {
        while (g_running && XPending(g_display) > 0) {
            XNextEvent(g_display, &event);
            dispatchEvent(event);
        }

        if (!g_running) {
            break;
        }

        pollfd pollFd{};
        pollFd.fd = connectionFd;
        pollFd.events = POLLIN;

        const int pollResult = poll(&pollFd, 1, 100);
        if (pollResult < 0) {
            if (errno == EINTR) {
                continue;
            }
            break;
        }

        if (pollResult > 0 && (pollFd.revents & POLLIN)) {
            XNextEvent(g_display, &event);
            dispatchEvent(event);
        }
    }

    std::puts("Stopped.");
    return 0;
}
