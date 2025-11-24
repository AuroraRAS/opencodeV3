cmake_minimum_required(VERSION 3.16)

project(opencodeV3 LANGUAGES C)

add_library(opencodeV3 SHARED opencodeV3.c
    opencodeV3.h
    aes.h
    aes.c)

include(GNUInstallDirs)
install(TARGETS opencodeV3
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
