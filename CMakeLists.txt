cmake_minimum_required(VERSION 3.16)
project(kdear VERSION 0.2.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

option(INSTALL_USER "Install to ~/.local instead of /usr" OFF)
if(INSTALL_USER)
    set(CMAKE_INSTALL_PREFIX "$ENV{HOME}/.local" CACHE PATH "Install prefix" FORCE)
endif()

find_package(Qt6 REQUIRED COMPONENTS Core Qml Bluetooth)

# ── QML plugin: exposes the KdearState singleton to the Plasma widget.
#    The widget (plasmoid/) does `import com.kdear 1.0`; the Bluetooth link
#    runs in-process inside plasmashell. No daemon.
add_library(kdear_plugin SHARED
    src/plugin.cpp
    src/state.cpp
    src/bluetooth/device.cpp
    src/bluetooth/protocol.cpp
)

target_include_directories(kdear_plugin PRIVATE src)

target_link_libraries(kdear_plugin PRIVATE
    Qt6::Core
    Qt6::Qml
    Qt6::Bluetooth
)

# Qt Bluetooth pulls transitive system libs (glib->pcre2, libproxy->glib) that
# fail ld's --no-allow-shlib-undefined closure check on some toolchains, even
# though every symbol resolves at runtime. Relax the link-time check.
target_link_options(kdear_plugin PRIVATE -Wl,--allow-shlib-undefined)

# Install the plugin + qmldir into the QML import path.
set(KDEAR_QML_DIR "${CMAKE_INSTALL_PREFIX}/lib/qt6/qml/com/kdear")
install(TARGETS kdear_plugin LIBRARY DESTINATION "${KDEAR_QML_DIR}")
install(FILES src/qmldir DESTINATION "${KDEAR_QML_DIR}")
