# Translations: one Qt Linguist file per language
# (translations/freesbee-weather_<lang>.ts), compiled to .qm files that
# freesbee-weather loads at startup. Needs Qt LinguistTools (qt6-tools on
# FreeBSD); without it, the app builds in English only.
#
# To refresh strings after editing sources:
#   cmake --build build --target weather_update_translations

find_package(Qt6 6.7 QUIET COMPONENTS LinguistTools)
if(NOT Qt6LinguistTools_FOUND)
    message(STATUS "freesbee-weather: Qt LinguistTools (6.7+) NOT found, building without translations")
    return()
endif()

set(weather_ts_files
    ${CMAKE_CURRENT_SOURCE_DIR}/freesbee-weather_pt_BR.ts
)

qt_add_lupdate(
    SOURCE_TARGETS weather_core freesbee-weather
    TS_FILES ${weather_ts_files}
    NO_GLOBAL_TARGET
    LUPDATE_TARGET weather_update_translations
    OPTIONS -no-obsolete -locations relative
)

qt_add_lrelease(
    TS_FILES ${weather_ts_files}
    QM_FILES_OUTPUT_VARIABLE weather_qm_files
    OPTIONS -silent
)

set_source_files_properties(${weather_qm_files} PROPERTIES GENERATED TRUE)
add_custom_target(weather_translations ALL DEPENDS ${weather_qm_files})
foreach(qm IN LISTS weather_qm_files)
    get_filename_component(name ${qm} NAME)
    add_custom_command(TARGET weather_translations POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different ${qm} ${CMAKE_BINARY_DIR}/translations/${name})
endforeach()

install(FILES ${weather_qm_files}
    DESTINATION ${CMAKE_INSTALL_DATADIR}/freesbee-weather/translations)
