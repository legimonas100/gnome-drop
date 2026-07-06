cmake_minimum_required(VERSION 3.20)

project(gnome-drop
    VERSION 0.1.0
    LANGUAGES CXX
)

include(GNUInstallDirs)

if(CMAKE_INSTALL_PREFIX_INITIALIZED_TO_DEFAULT)
    set(CMAKE_INSTALL_PREFIX "/usr" CACHE PATH "Install prefix" FORCE)
endif()

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_subdirectory(daemon)

configure_file(
    packaging/gnome-dropd.service.in
    ${CMAKE_CURRENT_BINARY_DIR}/packaging/gnome-dropd.service
    @ONLY
)

install(
    FILES ${CMAKE_CURRENT_BINARY_DIR}/packaging/gnome-dropd.service
    DESTINATION lib/systemd/user
)

install(
    FILES packaging/gnome-dropd-autostart.desktop
    DESTINATION /etc/xdg/autostart
)

set(CPACK_PACKAGE_NAME "gnome-drop")
set(CPACK_PACKAGE_VENDOR "Gnome Drop")
set(CPACK_PACKAGE_CONTACT "Gnome Drop Maintainers")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Local network file receiver for GNOME")
set(CPACK_PACKAGE_VERSION ${PROJECT_VERSION})
set(CPACK_PACKAGE_INSTALL_DIRECTORY "gnome-drop")

set(CPACK_DEBIAN_PACKAGE_MAINTAINER "Gnome Drop Maintainers")
set(CPACK_DEBIAN_PACKAGE_SECTION "utils")
set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)

if(CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|AMD64)$")
    set(CPACK_DEBIAN_PACKAGE_ARCHITECTURE "amd64")
elseif(CMAKE_SYSTEM_PROCESSOR MATCHES "^(aarch64|arm64)$")
    set(CPACK_DEBIAN_PACKAGE_ARCHITECTURE "arm64")
endif()

set(CPACK_RPM_PACKAGE_LICENSE "MIT")
set(CPACK_RPM_PACKAGE_GROUP "Applications/File")
set(CPACK_RPM_PACKAGE_AUTOREQ ON)

include(CPack)

# позже:
# add_subdirectory(app)
