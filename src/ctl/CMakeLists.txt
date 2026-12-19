# SPDX-FileCopyrightText: 2026 Lordbooker
# SPDX-License-Identifier: GPL-2.0-only

# gkeyctl: command line client of the daemon's D-Bus API (Qt6 Core + DBus only).
# The library holds the parts without D-Bus, for the tests.
add_library(gkeyctl-lib STATIC
    CtlCommand.cpp
    CtlCommand.h
)
target_include_directories(gkeyctl-lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(gkeyctl-lib PUBLIC gkey-core Qt6::Core)

add_executable(gkeyctl main.cpp)
target_link_libraries(gkeyctl PRIVATE gkeyctl-lib Qt6::DBus)

install(TARGETS gkeyctl RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
