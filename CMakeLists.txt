cmake_minimum_required(VERSION 4.0)
project(Projet_S2_info C)

set(CMAKE_C_STANDARD 11)

add_executable(Projet_S2_info cmake-build-debug/main.c)
target_link_libraries(Projet_S2_info -lmingw32 -lalleg44)