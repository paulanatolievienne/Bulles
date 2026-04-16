cmake_minimum_required(VERSION 4.0)
project(Projet_S2_info C)

set(CMAKE_C_STANDARD 11)

add_executable(Projet_S2_info
        main.c
        jeu.c
        jeu.h
)
target_link_libraries(Projet_S2_info -lmingw32 -lalleg44)