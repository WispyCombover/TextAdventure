cmake_minimum_required(VERSION 3.16)
project(MimirOS LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

# Force MSVC to treat all .cpp/.h source files as UTF-8 (fixes æ, ø, å mojibake)
add_compile_options($<$<CXX_COMPILER_ID:MSVC>:/utf-8>)

if(MSVC)
    add_compile_options(/FS)
endif()

option(BUILD_GUI "Build graphical raylib version for Steam" ON)

file(GLOB_RECURSE SOURCES "src/*.cpp")

if(WIN32)
    list(APPEND SOURCES "${CMAKE_SOURCE_DIR}/app.rc")
endif()

if(BUILD_GUI)
    include(FetchContent)
    FetchContent_Declare(
        raylib
        GIT_REPOSITORY https://github.com/raysan5/raylib
        GIT_TAG 5.5
    )
    set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(raylib)

    add_executable(${PROJECT_NAME} ${SOURCES})
    target_include_directories(${PROJECT_NAME} PRIVATE include)
    target_link_libraries(${PROJECT_NAME} PRIVATE raylib)
     if(APPLE)
        target_link_libraries(${PROJECT_NAME} PRIVATE
            "-framework IOKit"
            "-framework Cocoa"
            "-framework OpenGL"
            "-framework CoreVideo"
            "-framework CoreAudio"
            "-framework AudioToolbox"
        )
    endif()
        target_compile_definitions(${PROJECT_NAME} PRIVATE USE_RAYLIB_GUI)

    # Skjul konsollvinduet i Release-modus på Windows, men behold vanlig int main()
    if(WIN32 AND MSVC)
        set_target_properties(${PROJECT_NAME} PROPERTIES
            WIN32_EXECUTABLE $<$<CONFIG:Release>:TRUE>
        )
        target_link_options(${PROJECT_NAME} PRIVATE
            $<$<CONFIG:Release>:/ENTRY:mainCRTStartup>
        )
    endif()
else()
    add_executable(${PROJECT_NAME} ${SOURCES})
    target_include_directories(${PROJECT_NAME} PRIVATE include)
endif()

# Copy assets, lang, and music next to the compiled executable
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_SOURCE_DIR}/assets" "$<TARGET_FILE_DIR:${PROJECT_NAME}>/assets"
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_SOURCE_DIR}/lang"   "$<TARGET_FILE_DIR:${PROJECT_NAME}>/lang"
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_SOURCE_DIR}/music"  "$<TARGET_FILE_DIR:${PROJECT_NAME}>/music"
)

option(USE_STEAMWORKS "Link Steamworks SDK for Steam Achievements & Cloud" OFF)

if(USE_STEAMWORKS)
    set(STEAMWORKS_DIR "${CMAKE_SOURCE_DIR}/third_party/steamworks")
    target_include_directories(${PROJECT_NAME} PRIVATE "${STEAMWORKS_DIR}/public")
    target_compile_definitions(${PROJECT_NAME} PRIVATE USE_STEAMWORKS)

    if(WIN32)
        target_link_libraries(${PROJECT_NAME} PRIVATE "${STEAMWORKS_DIR}/redistributable_bin/win64/steam_api64.lib")
        add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${STEAMWORKS_DIR}/redistributable_bin/win64/steam_api64.dll"
            $<TARGET_FILE_DIR:${PROJECT_NAME}>)
    elseif(APPLE)
        target_link_libraries(${PROJECT_NAME} PRIVATE "${STEAMWORKS_DIR}/redistributable_bin/osx/libsteam_api.dylib")
        add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${STEAMWORKS_DIR}/redistributable_bin/osx/libsteam_api.dylib"
            $<TARGET_FILE_DIR:${PROJECT_NAME}>)
    elseif(UNIX)
        target_link_libraries(${PROJECT_NAME} PRIVATE "${STEAMWORKS_DIR}/redistributable_bin/linux64/libsteam_api.so")
        add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${STEAMWORKS_DIR}/redistributable_bin/linux64/libsteam_api.so"
            $<TARGET_FILE_DIR:${PROJECT_NAME}>)
    endif()
endif()
