cmake_minimum_required(VERSION 3.21)
project(animo LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

find_package(Qt6 REQUIRED COMPONENTS Core Gui Network Qml Quick QuickControls2 DBus Multimedia Test)

# Everything but main.cpp, shared by the app and the tests, so each source
# compiles once and a new file in src/ needs no line here.
file(GLOB animo_sources CONFIGURE_DEPENDS src/*.cpp src/*.h)
list(REMOVE_ITEM animo_sources ${CMAKE_SOURCE_DIR}/src/main.cpp)
add_library(animo_core STATIC ${animo_sources})
target_include_directories(animo_core PUBLIC src)
target_link_libraries(animo_core PUBLIC
  Qt6::Core Qt6::Gui Qt6::Network Qt6::Qml Qt6::Quick Qt6::QuickControls2 Qt6::DBus Qt6::Multimedia)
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
