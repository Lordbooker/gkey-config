# SPDX-FileCopyrightText: 2026 Lordbooker
# SPDX-License-Identifier: GPL-2.0-only

function(gkey_add_test name)
    cmake_parse_arguments(ARG "" "" "LIBS;WRAPPER" ${ARGN})
    add_executable(${name} ${name}.cpp)
    target_link_libraries(${name} PRIVATE gkey-core Qt6::Test ${ARG_LIBS})
    target_compile_definitions(${name} PRIVATE
        GKEY_SOURCE_MODEL_DIR="${CMAKE_SOURCE_DIR}/data/models"
    )
    add_test(NAME ${name} COMMAND ${ARG_WRAPPER} $<TARGET_FILE:${name}>)
    # Keep the tests away from the user's real configuration and state.
    set_tests_properties(${name} PROPERTIES ENVIRONMENT
        "XDG_CONFIG_HOME=${CMAKE_CURRENT_BINARY_DIR}/xdg/config;XDG_STATE_HOME=${CMAKE_CURRENT_BINARY_DIR}/xdg/state;QT_QPA_PLATFORM=offscreen"
    )
endfunction()

gkey_add_test(tst_devicemodel)
gkey_add_test(tst_profiles)
gkey_add_test(tst_engine)
gkey_add_test(tst_macros)
gkey_add_test(tst_leds LIBS gkeyd-lib)
gkey_add_test(tst_stick)
gkey_add_test(tst_lcd)
gkey_add_test(tst_lcdwriter LIBS gkeyd-lib)
gkey_add_test(tst_lcdcontroller LIBS gkeyd-lib)
gkey_add_test(tst_daemon LIBS gkeyd-lib)
gkey_add_test(tst_session)
gkey_add_test(tst_diagnosis)
gkey_add_test(tst_ctlcommand LIBS gkeyctl-lib)
if(BUILD_GUI)
    gkey_add_test(tst_startmodel)
    target_include_directories(tst_startmodel PRIVATE ${CMAKE_SOURCE_DIR}/src/gui)
endif()
# A stand-in for NVML (libnvidia-ml.so.1), loaded by tst_systemstats.
add_library(fakenvml SHARED fake_nvml.cpp)
set_target_properties(fakenvml PROPERTIES VERSION 1 SOVERSION 1)
gkey_add_test(tst_systemstats)
add_dependencies(tst_systemstats fakenvml)
target_compile_definitions(tst_systemstats PRIVATE GKEY_FAKE_NVML="$<TARGET_FILE_DIR:fakenvml>/fakenvml")

# The D-Bus test needs a private session bus.
find_program(DBUS_RUN_SESSION dbus-run-session)
if(DBUS_RUN_SESSION)
    gkey_add_test(tst_dbus LIBS gkeyd-lib Qt6::DBus WRAPPER ${DBUS_RUN_SESSION} --)
    # The program gkeyctl against a fake daemon.
    gkey_add_test(tst_gkeyctl LIBS Qt6::DBus WRAPPER ${DBUS_RUN_SESSION} --)
    add_dependencies(tst_gkeyctl gkeyctl)
    target_compile_definitions(tst_gkeyctl PRIVATE GKEY_CTL="$<TARGET_FILE:gkeyctl>")
    if(BUILD_GUI)
        # The GUI's D-Bus client against a fake daemon that answers late.
        gkey_add_test(tst_daemonclient LIBS Qt6::DBus Qt6::Gui WRAPPER ${DBUS_RUN_SESSION} --)
        target_sources(tst_daemonclient PRIVATE ${CMAKE_SOURCE_DIR}/src/gui/DaemonClient.cpp)
        target_include_directories(tst_daemonclient PRIVATE ${CMAKE_SOURCE_DIR}/src/gui)
    endif()
else()
    message(STATUS "dbus-run-session not found: D-Bus test disabled")
endif()

# Completeness of the GUI translations (needs lupdate from Qt Linguist).
if(BUILD_GUI)
    gkey_add_test(tst_translations)
    target_compile_definitions(tst_translations PRIVATE
        GKEY_LUPDATE="$<TARGET_FILE:Qt6::lupdate>"
        GKEY_GUI_SOURCE_DIR="${CMAKE_SOURCE_DIR}/src/gui"
        GKEY_TS_DIR="${CMAKE_SOURCE_DIR}/translations"
    )
endif()
