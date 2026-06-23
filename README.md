# Clipboard Replacer

A small background program that watches the system clipboard. When you copy exactly `hello` or `Hello`, it replaces the clipboard contents with `goodbye`. Pasting afterward (for example in Notepad or gedit) yields `goodbye` instead. This is related to [Transmitted Data Manipulation](https://attack.mitre.org/techniques/T1565/002) subtechnique of [Data Manipulation](https://attack.mitre.org/techniques/T1565/) technique

This repository contains two platform-specific implementations:

| Platform | Source | Build output |
|----------|--------|--------------|
| Windows  | `windows/main.cpp` | `Clipboard.exe` |
| Linux (X11) | `linux/main.cpp` | `clipboard` |

Both programs do the same thing but use different operating-system clipboard APIs.