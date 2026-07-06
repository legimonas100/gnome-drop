
find_package(Qt6 REQUIRED COMPONENTS
    Core
    Network
    HttpServer
    DBus
    Widgets
)

find_package(PkgConfig REQUIRED)

pkg_check_modules(AVAHI REQUIRED IMPORTED_TARGET avahi-client)

qt_standard_project_setup()

set(SOURCES
    src/main.cpp
    src/DropServer.cpp
    src/FileStorage.cpp
    src/FileWriter.cpp
    src/Notifier.cpp
    src/Config.cpp
    src/DiscoveryPublisher.cpp
    src/ProgressWindowController.cpp
)

set(HEADERS
    src/DropServer.h
    src/FileStorage.h
    src/FileWriter.h
    src/Notifier.h
    src/Config.h
    src/DiscoveryPublisher.h
    src/ProgressWindowController.h
)

add_executable(gnome-dropd
    ${SOURCES}
    ${HEADERS}
)

target_link_libraries(gnome-dropd
    PRIVATE
        Qt6::Core
        Qt6::Network
        Qt6::HttpServer
        Qt6::DBus
        Qt6::Widgets
        PkgConfig::AVAHI
)

target_compile_options(gnome-dropd
    PRIVATE
        -Wall
        -Wextra
        -Wpedantic
)

install(TARGETS gnome-dropd
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
