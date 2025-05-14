cmake_minimum_required(VERSION 3.28)

project(engine)

############################################################
# Set compiler flags
############################################################
# If supported by your compiler, you can add the -Wall, -Wextra, –fstack-protector-all and -g3 flags here.
set(OWN_GXX_FLAGS "-std=c++17")
set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} ${OWN_GXX_FLAGS}")
set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} ${OWN_GXX_FLAGS}")
set(CMAKE_CXX_FLAGS  "${CMAKE_CXX_FLAGS} ${OWN_GXX_FLAGS}")

############################################################
# List all sources
############################################################
set(engine_sources
        gegevenClasses/easy_image.cc
        engine.cc
        gegevenClasses/ini_configuration.cc
        gegevenClasses/l_parser.cc
        gegevenClasses/vector3d.cc
        dataStructures.cpp
        dataStructures.h
        3D-lijntekening/Projection.cpp
        3D-lijntekening/Projection.h
        LSystem2D/LSystem2D.cpp
        LSystem2D/LSystem2D.h
        3D-Lichamen/Lichamen.cpp
        3D-Lichamen/Lichamen.h
        Z-Buffering-lines/Zbuf.cpp
        Z-Buffering-lines/Zbuf.h
        ComparingPics/stb_image.h
        ComparingPics/ImageComparator.cpp
        Fractalen/Fractaal.cpp
        Fractalen/Fractaal.h
        LSystem2D/LSystem3D.cpp
        LSystem2D/LSystem3D.h
)

############################################################
# Create an executable
############################################################
set(exe_name "engine")
add_executable( ${exe_name} ${engine_sources} )
install( TARGETS ${exe_name} DESTINATION ${PROJECT_SOURCE_DIR}/ )

