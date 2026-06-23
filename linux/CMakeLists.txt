cmake_minimum_required(VERSION 3.16)
project(ClipboardReplacer LANGUAGES CXX)

find_package(X11 REQUIRED)

add_executable(clipboard_replacer main.cpp)
target_compile_features(clipboard_replacer PRIVATE cxx_std_17)
target_include_directories(clipboard_replacer PRIVATE ${X11_INCLUDE_DIR})
target_link_libraries(clipboard_replacer PRIVATE X11::X11 Xfixes)
