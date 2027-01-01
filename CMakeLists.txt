cmake_minimum_required(VERSION 3.16)
project(game C)

find_package(SDL2 REQUIRED)
add_executable(game main.c)

if(TARGET SDL2::SDL2main)
  target_link_libraries(game PRIVATE SDL2::SDL2main)
endif()
target_link_libraries(game PRIVATE SDL2::SDL2)

find_package(PkgConfig REQUIRED)
pkg_check_modules(TTF REQUIRED IMPORTED_TARGET SDL2_ttf)
target_link_libraries(game PRIVATE PkgConfig::TTF)

add_custom_command(TARGET game POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E make_directory "${CMAKE_SOURCE_DIR}/galaxy"
  COMMAND ${CMAKE_COMMAND} -E copy_if_different
          "$<TARGET_FILE:game>" "${CMAKE_SOURCE_DIR}/galaxy/game.exe")