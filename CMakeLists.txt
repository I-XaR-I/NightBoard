cmake_minimum_required(VERSION 3.18)
project(NightBoard VERSION 0.1.0 LANGUAGES CXX)

include(GNUInstallDirs)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(NIGHTBOARD_BUILD_TESTS "Build headless core unit tests" ON)
option(NIGHTBOARD_BUILD_GUI "Build GTK 4 + Cairo GUI application when GTK 4 is available" ON)

# Common compiler warnings
add_library(nightboard_warnings INTERFACE)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang|AppleClang")
    target_compile_options(nightboard_warnings INTERFACE
        -Wall
        -Wextra
        -Wpedantic
        -Wconversion
        -Wno-sign-conversion
    )
endif()

# ------------------------------------------------------------------------------
# Target 1: nightboard_core (pure C++20, zero GTK/Cairo dependencies)
# ------------------------------------------------------------------------------
add_library(nightboard_core STATIC
    src/core/stroke.cpp
    src/core/document.cpp
    src/core/viewport.cpp
    src/core/input_router.cpp
    src/core/hex_palette.cpp
    src/core/app_state.cpp
)
target_include_directories(nightboard_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)
target_link_libraries(nightboard_core PRIVATE nightboard_warnings)

# ------------------------------------------------------------------------------
# Target 2: nightboard_tests (headless unit tests, runs on macOS & Linux)
# ------------------------------------------------------------------------------
if(NIGHTBOARD_BUILD_TESTS)
    enable_testing()
    add_executable(nightboard_tests
        tests/test_main.cpp
        tests/test_palm_rejection.cpp
        tests/test_document_eraser.cpp
        tests/test_stroke_smoothing.cpp
        tests/test_hex_and_state.cpp
    )
    target_link_libraries(nightboard_tests PRIVATE
        nightboard_core
        nightboard_warnings
    )
    add_test(NAME nightboard_tests COMMAND nightboard_tests)
endif()

# ------------------------------------------------------------------------------
# Target 3: nightboard (full GTK 4.6+ & Cairo application)
# ------------------------------------------------------------------------------
if(NIGHTBOARD_BUILD_GUI)
    find_package(PkgConfig QUIET)
    if(PkgConfig_FOUND)
        pkg_check_modules(GTK4 QUIET IMPORTED_TARGET gtk4>=4.6)
        pkg_check_modules(CAIRO QUIET IMPORTED_TARGET cairo)
    endif()

    if(GTK4_FOUND AND CAIRO_FOUND)
        message(STATUS "NightBoard: Found GTK ${GTK4_VERSION} and Cairo ${CAIRO_VERSION} — enabling GUI target 'nightboard'")

        add_executable(nightboard
            src/main.cpp
            src/render/canvas_renderer.cpp
            src/render/icon_renderer.cpp
            src/ui/main_window.cpp
            src/ui/canvas_widget.cpp
            src/ui/hex_picker_widget.cpp
            src/ui/settings_modal.cpp
            src/ui/toolbar.cpp
        )

        target_include_directories(nightboard PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/src
        )

        target_compile_definitions(nightboard PRIVATE
            NIGHTBOARD_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}"
            NIGHTBOARD_INSTALL_DATA_DIR="${CMAKE_INSTALL_FULL_DATADIR}/nightboard"
        )

        target_link_libraries(nightboard PRIVATE
            nightboard_core
            nightboard_warnings
            PkgConfig::GTK4
            PkgConfig::CAIRO
        )

        # Copy style.css next to the built binary for clean local dev runs
        add_custom_command(TARGET nightboard POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                ${CMAKE_CURRENT_SOURCE_DIR}/src/ui/style.css
                $<TARGET_FILE_DIR:nightboard>/style.css
        )

        # ----------------------------------------------------------------------
        # Install rules (Linux FHS / .deb layout)
        # ----------------------------------------------------------------------
        install(TARGETS nightboard
            RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
        )
        install(FILES src/ui/style.css
            DESTINATION ${CMAKE_INSTALL_DATADIR}/nightboard
        )
        install(FILES packaging/nightboard.svg
            DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps
        )
        install(FILES packaging/nightboard.desktop
            DESTINATION ${CMAKE_INSTALL_DATADIR}/applications
        )

        # ----------------------------------------------------------------------
        # CPack Debian (.deb) packaging configuration
        # ----------------------------------------------------------------------
        set(CPACK_GENERATOR "DEB")
        set(CPACK_PACKAGE_NAME "nightboard")
        set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
        set(CPACK_PACKAGE_FILE_NAME "nightboard_amd64")
        set(CPACK_PACKAGE_CONTACT "Aakash <aakashdubey9989@gmail.com>")
        set(CPACK_PACKAGE_HOMEPAGE_URL "https://github.com/I-XaR-I/NightBoard")
        set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Lightweight low-latency teacher blackboard with stylus and palm rejection")
        set(CPACK_PACKAGE_DESCRIPTION
            "NightBoard is a lightweight, low-latency blackboard application for teachers targeting Linux Mint (x86_64) on older hardware, with full stylus/touch input and layered software palm rejection across X11 and Wayland.")
        set(CPACK_PACKAGING_INSTALL_PREFIX "/usr")
        set(CPACK_STRIP_FILES ON)

        set(CPACK_DEBIAN_PACKAGE_ARCHITECTURE "amd64")
        set(CPACK_DEBIAN_PACKAGE_SECTION "education")
        set(CPACK_DEBIAN_PACKAGE_PRIORITY "optional")
        set(CPACK_DEBIAN_PACKAGE_DEPENDS "libgtk-4-1 (>= 4.6), libcairo2")
        set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)

        include(CPack)
    else()
        message(STATUS "NightBoard: GTK 4 (>= 4.6) / Cairo not found via pkg-config — skipping GUI target 'nightboard' (building core + tests only)")
    endif()
endif()
