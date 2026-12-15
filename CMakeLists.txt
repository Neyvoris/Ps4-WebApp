cmake_minimum_required(VERSION 3.16)
project(PS4WebApp C)
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

add_executable(ps4-webapp.elf
    src/main.c src/screen.c src/pad.c src/sites.c src/web.c src/ime.c src/log.c)
target_compile_options(ps4-webapp.elf PRIVATE -Wall -Wextra -O2)
target_link_libraries(ps4-webapp.elf PRIVATE
    -lSceVideoOut -lSceGnmDriver -lScePad -lSceUserService -lSceSysmodule
    -lSceSystemService -lSceCommonDialog -lSceImeDialog -lSceWebBrowserDialog)
