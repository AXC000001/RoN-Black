# RoN Black Plus: compila UE4SS (de tools\RE-UE4SS) y el mod.
# Uso: tools\scripts\build-plus.ps1
cmake_minimum_required(VERSION 3.22)
project(RoNBlackPlusBuild)

add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../tools/RE-UE4SS ${CMAKE_BINARY_DIR}/RE-UE4SS)
add_subdirectory(RoNBlackPlus)
