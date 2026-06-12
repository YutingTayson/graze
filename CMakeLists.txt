cmake_minimum_required(VERSION 3.16)

project(Graze VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Qt Auto features
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

# ==================== COMPILER SETTINGS ====================
if(MSVC)
    message(STATUS "=== MSVC COMPILER DETECTED ===")
    add_compile_definitions(
        _CRT_SECURE_NO_WARNINGS
        _SCL_SECURE_NO_WARNINGS
        NOMINMAX
    )

    # Базовые опции
    add_compile_options(/utf-8 /MP /W3 /EHsc)

    # Настройка runtime библиотек
    if(CMAKE_BUILD_TYPE STREQUAL "Debug")
        message(STATUS "DEBUG build configuration")
        add_compile_definitions(_DEBUG)
        set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreadedDebugDLL")
        add_compile_options(/MDd /Zi /Od /RTC1)
    else()
        message(STATUS "RELEASE build configuration")
        set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreadedDLL")
        add_compile_options(/MD /O2 /Ob2 /Gy /GL)
        set(CMAKE_EXE_LINKER_FLAGS_RELEASE "${CMAKE_EXE_LINKER_FLAGS_RELEASE} /LTCG")
    endif()

    # Отключаем предупреждения
    add_compile_options(/wd4996)
endif()

# ==================== FIND QT ====================
message(STATUS "=== FINDING QT ===")

# Ищем Qt6
find_package(Qt6 COMPONENTS Core Gui Widgets REQUIRED)
message(STATUS "Qt6 found, version: ${Qt6_VERSION}")

# ==================== SOURCE FILES ====================
message(STATUS "=== CONFIGURING SOURCE FILES ===")

set(SOURCES
    main.cpp
    mainwindow.cpp
    secondwindow.cpp
    block.cpp
    imagefinder.cpp
)

set(HEADERS
    mainwindow.h
    secondwindow.h
    block.h
    imagefinder.h
)

set(FORMS
    mainwindow.ui
    secondwindow.ui
)

set(RESOURCES
    resources.qrc
)

# Проверяем наличие файлов
foreach(FILE ${SOURCES})
    if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/${FILE}")
        message(WARNING "Source file not found: ${FILE}")
    endif()
endforeach()

# ==================== CREATE EXECUTABLE ====================
qt_add_executable(Graze
    MANUAL_FINALIZATION
    ${SOURCES}
    ${HEADERS}
    ${FORMS}
    ${RESOURCES}
)

# ==================== TARGET CONFIGURATION ====================
# Include directories
target_include_directories(Graze PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
)

# Qt libraries
target_link_libraries(Graze PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
)

# ==================== WINDOWS SPECIFIC ====================
if(WIN32)
    message(STATUS "=== WINDOWS CONFIGURATION ===")

    # Системные библиотеки Windows
    target_link_libraries(Graze PRIVATE
        user32
        gdi32
        shell32
        advapi32
        ole32
        oleaut32
        gdiplus
        winmm
        ws2_32
        comctl32
        comdlg32
        shlwapi
        uuid
        imm32
        winspool
        dwmapi
        psapi
    )

    # Windows версия и Unicode
    add_compile_definitions(
        UNICODE
        _UNICODE
        _WIN32_WINNT=0x0A00
        WINVER=0x0A00
        NTDDI_VERSION=0x0A000000
    )

    # Создаём папку для отладочных файлов
    add_custom_command(TARGET Graze POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:Graze>/debug"
        COMMENT "Creating debug directory"
    )

    # Копирование ресурсов
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/resources")
        add_custom_command(TARGET Graze POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_directory
                "${CMAKE_CURRENT_SOURCE_DIR}/resources"
                "$<TARGET_FILE_DIR:Graze>/resources"
            COMMENT "Copying resource files"
        )
    endif()
endif()

# ==================== ADDITIONAL SETTINGS ====================
# Включаем RTTI
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} /GR")

# Отладочная информация
if(MSVC AND CMAKE_BUILD_TYPE STREQUAL "Debug")
    set_target_properties(Graze PROPERTIES
        COMPILE_PDB_NAME "Graze"
        COMPILE_PDB_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
    )
endif()

# ==================== FINALIZATION ====================
# Qt сам добавит нужный манифест
qt_finalize_executable(Graze)

# ==================== CUSTOM TARGETS ====================
add_custom_target(clean-debug
    COMMAND ${CMAKE_COMMAND} -E remove_directory "${CMAKE_CURRENT_BINARY_DIR}/debug"
    COMMAND ${CMAKE_COMMAND} -E remove -f debug_*.png debug_*.jpg debug_*.bmp
    COMMENT "Cleaning debug files"
)

add_custom_target(clean-all
    COMMAND ${CMAKE_COMMAND} -E echo "Use 'rmdir /s /q build' or delete build directory manually"
    COMMENT "To clean everything, delete the build directory"
)

# ==================== SUMMARY ====================
message(STATUS "")
message(STATUS "========================================")
message(STATUS "PROJECT CONFIGURATION SUMMARY")
message(STATUS "========================================")
message(STATUS "Project:          Graze v${PROJECT_VERSION}")
message(STATUS "Build type:       ${CMAKE_BUILD_TYPE}")
message(STATUS "Compiler:         ${CMAKE_CXX_COMPILER_ID}")
message(STATUS "C++ Standard:     ${CMAKE_CXX_STANDARD}")
message(STATUS "Qt version:       ${Qt6_VERSION}")
message(STATUS "Platform:         ${CMAKE_SYSTEM_NAME}")
message(STATUS "========================================")
message(STATUS "To build: cmake --build . --config ${CMAKE_BUILD_TYPE}")
message(STATUS "========================================")
