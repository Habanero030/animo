cmake_minimum_required(VERSION 3.21)
project(animo LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

find_package(Qt6 REQUIRED COMPONENTS Core Gui Network Qml Quick QuickControls2 Multimedia Test)
if(UNIX AND NOT APPLE)
  find_package(Qt6 REQUIRED COMPONENTS DBus)
endif()

# Everything but main.cpp, shared by the app and the tests, so each source
# compiles once and a new file in src/ needs no line here.
file(GLOB animo_sources CONFIGURE_DEPENDS src/*.cpp src/*.h)
# main.cpp is the app's own entry point; the picker files are D-Bus only and
# get added back below on the platforms that have it.
list(REMOVE_ITEM animo_sources
  ${CMAKE_SOURCE_DIR}/src/main.cpp
  ${CMAKE_SOURCE_DIR}/src/filepicker.cpp
  ${CMAKE_SOURCE_DIR}/src/filepicker.h
  ${CMAKE_SOURCE_DIR}/src/portalfilepicker.cpp
  ${CMAKE_SOURCE_DIR}/src/portalfilepicker.h)
add_library(animo_core STATIC ${animo_sources})
target_include_directories(animo_core PUBLIC src)
target_link_libraries(animo_core PUBLIC
  Qt6::Core Qt6::Gui Qt6::Network Qt6::Qml Qt6::Quick Qt6::QuickControls2 Qt6::Multimedia)
if(UNIX AND NOT APPLE)
  # The file picker speaks xdg-desktop-portal over D-Bus; elsewhere the Qt dialog is used.
  target_sources(animo_core PRIVATE src/filepicker.cpp src/portalfilepicker.cpp
                                 src/filepicker.h src/portalfilepicker.h)
  target_link_libraries(animo_core PUBLIC Qt6::DBus)
endif()
target_compile_options(animo_core PUBLIC -Wall -Wextra)

add_executable(animo src/main.cpp src/resources.qrc)
target_link_libraries(animo PRIVATE animo_core)

# The tests load the real Main.qml, so they carry the resources too.
enable_testing()
add_executable(animo_tests tests/animo_tests.cpp src/resources.qrc)
target_compile_definitions(animo_tests PRIVATE SRC_DIR="${CMAKE_SOURCE_DIR}/src")
target_link_libraries(animo_tests PRIVATE animo_core Qt6::Test)
add_test(NAME animo_tests COMMAND animo_tests)
set_tests_properties(animo_tests PROPERTIES ENVIRONMENT QT_QPA_PLATFORM=offscreen)

# `cmake --install build --prefix ~/.local` puts the app in the launcher
# before it is packaged; a package installs the same files under /usr.
include(GNUInstallDirs)
install(TARGETS animo RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES share/animo.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES share/animo.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
install(FILES LICENSE DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/animo)

# ── Packaging ───────────────────────────────────────────────────────
# `cpack` in build/ makes a .deb and a .tar.gz from the install rules above;
# bin/appimage makes a portable AppImage; the release workflow adds a
# Windows .exe. Versions come from the project's, so bump it in one place.
set(CPACK_PACKAGE_NAME "animo")
set(CPACK_PACKAGE_VENDOR "Habanero030")
set(CPACK_PACKAGE_VERSION "0.1.0")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Cute ambient animation player")
set(CPACK_PACKAGE_HOMEPAGE_URL "https://github.com/Habanero030/animo")
set(CPACK_PACKAGE_CONTACT "Habanero030 <Habanero030@users.noreply.github.com>")
set(CPACK_RESOURCE_FILE_LICENSE ${CMAKE_SOURCE_DIR}/LICENSE)
set(CPACK_PACKAGE_EXECUTABLES "animo" "Animo")
set(CPACK_GENERATOR "DEB;TGZ")
set(CPACK_DEBIAN_PACKAGE_SECTION "graphics")
set(CPACK_DEBIAN_FILE_NAME DEB-DEFAULT)
set(CPACK_DEBIAN_PACKAGE_MAINTAINER "${CPACK_PACKAGE_CONTACT}")
set(CPACK_PACKAGE_ICON ${CMAKE_SOURCE_DIR}/share/animo.svg)

find_program(DPKG_SHLIBDEPS dpkg-shlibdeps)
if(DPKG_SHLIBDEPS)
  set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)
else()
  # No dpkg on Arch, so spell the architecture and Qt packages out; CI
  # detects the real ones.
  set(CPACK_DEBIAN_PACKAGE_ARCHITECTURE "amd64")
  set(CPACK_DEBIAN_PACKAGE_DEPENDS
      "libc6, libstdc++6, qt6-base-dev | libqt6core6t64, libqt6gui6t64, libqt6qml6, libqt6quick6, libqt6quickcontrols2-6, libqt6multimedia6, qml6-module-qtquick, qml6-module-qtquick-window, qml6-module-qtquick-controls, qml6-module-qtquick-layouts, qml6-module-qtquick-dialogs, qml6-module-qtmultimedia")
endif()
include(CPack)
