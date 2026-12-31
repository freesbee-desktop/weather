cmake_minimum_required(VERSION 3.21)
project(freesbee-weather VERSION 0.45.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(CTest)

# ---------------------------------------------------------------- Qt 6
find_package(Qt6 6.5 REQUIRED COMPONENTS Core Gui Network Qml Quick)
qt_standard_project_setup(REQUIRES 6.5)

if(QT_KNOWN_POLICY_QTP0004)
    qt_policy(SET QTP0004 NEW)
endif()
if(QT_KNOWN_POLICY_QTP0005)
    qt_policy(SET QTP0005 NEW)
endif()

# ---------------------------------------------------------------- Pure data & parser library
add_library(weather_core STATIC
    src/weather_data.h
    src/weather_data.cpp
)
target_include_directories(weather_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(weather_core PUBLIC Qt6::Core)

if(BUILD_TESTING)
    add_executable(test_weather tests/test_weather.cpp)
    target_link_libraries(test_weather PRIVATE weather_core)
    add_test(NAME weather_data COMMAND test_weather)
endif()

# ---------------------------------------------------------------- FreesbeeUI
# An installed Freesbee first (its port installs FreesbeeUI's package, so a
# port of this app downloads nothing while building); without one, fetch
# freesbee and build FreesbeeUI into this app.
if(NOT TARGET FreesbeeUI::FreesbeeUI)
    find_package(FreesbeeUI 0.45 QUIET)
endif()
if(NOT TARGET FreesbeeUI::FreesbeeUI)
    set(FREESBEE_GIT_REPOSITORY "https://github.com/freesbee-desktop/freesbee.git"
        CACHE STRING "Freesbee git repository")
    set(FREESBEE_GIT_TAG "v0.45.0"
        CACHE STRING "Freesbee branch or tag")

    include(FetchContent)
    FetchContent_Declare(freesbee
        GIT_REPOSITORY ${FREESBEE_GIT_REPOSITORY}
        GIT_TAG        ${FREESBEE_GIT_TAG}
    )
    FetchContent_MakeAvailable(freesbee)
endif()

# ---------------------------------------------------------------- Application
qt_add_executable(freesbee-weather
    src/main.cpp
    src/weather_store.h
    src/weather_store.cpp
    src/controller.h
    src/controller.cpp
)

set(WEATHER_QML_FILES
    qml/Main.qml
    qml/WeatherView.qml
    qml/CitySidebar.qml
    qml/WeatherDetail.qml
    qml/EmptyCitiesView.qml
    qml/AboutDialog.qml
)
foreach(_qml IN LISTS WEATHER_QML_FILES)
    get_filename_component(_qml_name "${_qml}" NAME)
    set_source_files_properties("${_qml}" PROPERTIES QT_RESOURCE_ALIAS "${_qml_name}")
endforeach()

# The QML modules this app's QML imports: the targets when FreesbeeUI is
# built here, the installed modules (by URI) otherwise.
if(TARGET FreesbeeUI)
    set(_freesbee_qml_dependencies TARGET FreesbeeUI TARGET Mahina)
else()
    set(_freesbee_qml_dependencies Freesbee.UI Mahina)
endif()
qt_add_qml_module(freesbee-weather
    URI Freesbee.Weather
    VERSION 1.0
    DEPENDENCIES ${_freesbee_qml_dependencies}
    QML_FILES ${WEATHER_QML_FILES}
    RESOURCES
        assets/icons/freesbee-weather.svg
)

include(GNUInstallDirs)

target_include_directories(freesbee-weather PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_compile_definitions(freesbee-weather PRIVATE
    WEATHER_VERSION="${PROJECT_VERSION}"
    WEATHER_BUILD_TRANSLATIONS="${CMAKE_BINARY_DIR}/translations"
    WEATHER_INSTALL_TRANSLATIONS="${CMAKE_INSTALL_FULL_DATADIR}/freesbee-weather/translations"
)
target_link_libraries(freesbee-weather PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Network
    Qt6::Qml
    Qt6::Quick
    FreesbeeUI::FreesbeeUI
    weather_core
)

add_subdirectory(translations)

# ---------------------------------------------------------------- Install
install(TARGETS freesbee-weather RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES freesbee-weather.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES assets/icons/freesbee-weather.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
install(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/docs/help/
        DESTINATION ${CMAKE_INSTALL_DATADIR}/freesbee/help)
