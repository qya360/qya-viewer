cmake_minimum_required(VERSION 3.24)
project(qya_viewer LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    add_compile_options(/utf-8 /W4 /permissive- /Zc:__cplusplus /external:anglebrackets /external:W0)
    add_compile_definitions(UNICODE _UNICODE NOMINMAX WINVER=0x0A00 _WIN32_WINNT=0x0A00)
endif()

set(CMAKE_WINDOWS_EXPORT_ALL_SYMBOLS ON)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")

function(qya_add_ui_dll target output_name)
    add_library(${target} SHARED ${ARGN})
    set_target_properties(${target} PROPERTIES OUTPUT_NAME "${output_name}")
    target_include_directories(${target} PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}"
        "${CMAKE_CURRENT_SOURCE_DIR}/include"
    )
    target_compile_features(${target} PUBLIC cxx_std_17)
endfunction()

file(GLOB QYA_UI_BASE_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/base/*.cpp")
qya_add_ui_dll(qya_ui_base "QYaUI.Base" ${QYA_UI_BASE_SOURCES})

file(GLOB QYA_UI_THEME_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/theme/*.cpp")
qya_add_ui_dll(qya_ui_theme "QYaUI.Theme" ${QYA_UI_THEME_SOURCES})
target_link_libraries(qya_ui_theme PUBLIC qya_ui_base)

file(GLOB QYA_UI_RENDER_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/render/*.cpp")
qya_add_ui_dll(qya_ui_render "QYaUI.Render" ${QYA_UI_RENDER_SOURCES})
target_link_libraries(qya_ui_render PUBLIC qya_ui_base qya_ui_theme PRIVATE gdiplus)

file(GLOB QYA_UI_LAYOUT_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/layout/*.cpp")
qya_add_ui_dll(qya_ui_layout "QYaUI.Layout" ${QYA_UI_LAYOUT_SOURCES})
target_link_libraries(qya_ui_layout PUBLIC qya_ui_base qya_ui_theme qya_ui_render)

file(GLOB QYA_UI_WINDOW_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/window/*.cpp")
qya_add_ui_dll(qya_ui_window "QYaUI.Window" ${QYA_UI_WINDOW_SOURCES})
target_link_libraries(qya_ui_window PUBLIC qya_ui_base qya_ui_theme qya_ui_render PRIVATE gdiplus user32 gdi32 imm32 dwmapi)

file(GLOB_RECURSE QYA_UI_CONTROLS_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/controls/*.cpp")
qya_add_ui_dll(qya_ui_controls "QYaUI.Controls" ${QYA_UI_CONTROLS_SOURCES})
target_link_libraries(qya_ui_controls PUBLIC qya_ui_base qya_ui_theme qya_ui_render qya_ui_layout qya_ui_window)

file(GLOB QYA_UI_EXT_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/ext/*.cpp")
qya_add_ui_dll(qya_ui_ext "QYaUI.Ext" ${QYA_UI_EXT_SOURCES})
target_link_libraries(qya_ui_ext PUBLIC qya_ui_base qya_ui_theme qya_ui_render qya_ui_window qya_ui_controls)

add_executable(qya_ui_tests "${CMAKE_CURRENT_SOURCE_DIR}/tests/ui_tests.cpp")
target_link_libraries(qya_ui_tests PRIVATE
    qya_ui_base qya_ui_theme qya_ui_render qya_ui_layout qya_ui_window qya_ui_controls qya_ui_ext gdiplus)

enable_testing()
add_test(NAME qya_ui_tests COMMAND qya_ui_tests)