cmake_minimum_required(VERSION 3.22)
set(TARGET RoNBlackPlus)
project(${TARGET})

file(GLOB_RECURSE FUENTES CONFIGURE_DEPENDS src/*.cpp)
add_library(${TARGET} SHARED ${FUENTES})

target_include_directories(${TARGET} PRIVATE src)
target_compile_features(${TARGET} PRIVATE cxx_std_23)
target_compile_definitions(${TARGET} PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
target_link_libraries(${TARGET} PUBLIC UE4SS)

# La DLL publicada solo guarda el nombre del .pdb, no la ruta de la carpeta donde se compiló.
target_link_options(${TARGET} PRIVATE "/PDBALTPATH:%_PDB%")
