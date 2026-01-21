cmake_minimum_required(VERSION 3.16)
project(jumping_ball)

set(CMAKE_CXX_STANDARD 17)

# УКАЖИ СВОЙ ПУТЬ:
set(SFML_DIR "C:/Libraries/SFML-2.6.2/lib/cmake/SFML")
find_package(SFML 2.6 COMPONENTS graphics window system audio REQUIRED)

add_executable(sfml_app main.cpp)

target_link_libraries(sfml_app
        sfml-graphics
        sfml-window
        sfml-system
        sfml-audio
)

# --- Копируем assets/ping.wav в папку рядом с exe ---
add_custom_command(TARGET sfml_app POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:sfml_app>/assets"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_SOURCE_DIR}/assets/ping.wav"
        "$<TARGET_FILE_DIR:sfml_app>/assets/ping.wav"
)

# --- Копируем SFML dll рядом с exe (чтобы не было 0xC0000135) ---
foreach(dll sfml-graphics-2.dll sfml-window-2.dll sfml-system-2.dll sfml-audio-2.dll)
    add_custom_command(TARGET sfml_app POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "C:/Libraries/SFML-2.6.2/bin/${dll}"
            "$<TARGET_FILE_DIR:sfml_app>/${dll}"
    )
endforeach()
