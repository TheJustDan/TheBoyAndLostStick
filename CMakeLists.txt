cmake_minimum_required(VERSION 3.20)
project(LostStick)

set(CMAKE_CXX_STANDARD 17)

add_executable(LostStick
        main.cpp
        Camera.h
        TextureManager.h
        Entities.h
        SoundManager.h
)

file(COPY "${CMAKE_CURRENT_SOURCE_DIR}/textures"
        DESTINATION "${CMAKE_CURRENT_BINARY_DIR}")

add_definitions(-DUNICODE -D_UNICODE)
target_link_libraries(LostStick msimg32 gdi32 user32 kernel32 winmm)

add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/textures"
        "$<TARGET_FILE_DIR:${PROJECT_NAME}>/textures")
