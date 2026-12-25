cmake_minimum_required(VERSION 3.16)
project(game C)

find_package(SDL2 REQUIRED)
add_executable(game main.c)

if(TARGET SDL2::SDL2main)
  target_link_libraries(game PRIVATE SDL2::SDL2main)
endif()
target_link_libraries(game PRIVATE SDL2::SDL2)