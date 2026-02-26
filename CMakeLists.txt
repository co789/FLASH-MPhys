# $Id: CMakeLists.txt 86065 2014-11-07 08:51:15Z gcosmo $

#----------------------------------------------------------------------------
# Setup the project
cmake_minimum_required(VERSION 2.6 FATAL_ERROR) # Reverted to version 2.6
project(NucTech)

#----------------------------------------------------------------------------
# Find Geant4 package, activating all available UI and Vis drivers by default
# You can set WITH_GEANT4_UIVIS to OFF via the command line or ccmake/cmake-gui
# to build a batch mode only executable
#
option(WITH_GEANT4_UIVIS "Build example with Geant4 UI and Vis drivers" ON)
if(WITH_GEANT4_UIVIS)
  find_package(Geant4 REQUIRED ui_all vis_all)
else()
  find_package(Geant4 REQUIRED)
endif()

#----------------------------------------------------------------------------
# Setup Geant4 include directories and compile definitions
# Setup include directory for this project
#
include(${Geant4_USE_FILE})
include_directories(${PROJECT_SOURCE_DIR}/include)

#----------------------------------------------------------------------------
# Locate sources and headers for this project
# NB: headers are included so they will show up in IDEs
#
file(GLOB sources ${PROJECT_SOURCE_DIR}/src/*.cc)
file(GLOB headers ${PROJECT_SOURCE_DIR}/include/*.hh)

#----------------------------------------------------------------------------
# Add the executable, and link it to the Geant4 libraries
#
add_executable (nucTech nucTech.cc ${sources} ${headers})
target_link_libraries(nucTech ${Geant4_LIBRARIES})

# Add crossSections executable  
add_executable (crossSections crossSections.cc ${sources} ${headers})
target_link_libraries(crossSections ${Geant4_LIBRARIES})

# Add simple crossSections executable  
add_executable (crossSections_simple crossSections_simple.cc ${sources} ${headers})
target_link_libraries(crossSections_simple ${Geant4_LIBRARIES})

#----------------------------------------------------------------------------
# Integrate clang-tidy for static code analysis
#
find_program(CLANG_TIDY_EXECUTABLE NAMES clang-tidy)
if(CLANG_TIDY_EXECUTABLE)
  set(CMAKE_CXX_CLANG_TIDY "${CLANG_TIDY_EXECUTABLE}")
endif()

#----------------------------------------------------------------------------
# Enable maximum warnings for different compilers
#
if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
  target_compile_options(nucTech PRIVATE -Wall -Wextra -pedantic -Wconversion -Wshadow -Wnon-virtual-dtor -Wunused -Woverloaded-virtual -Wold-style-cast)
elseif(CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
  target_compile_options(nucTech PRIVATE -Wall -Wextra -pedantic -Wconversion -Wshadow -Wnon-virtual-dtor -Wunused -Woverloaded-virtual -Wold-style-cast -Wdouble-promotion -Wnull-dereference -Wdocumentation)
elseif(CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
  target_compile_options(nucTech PRIVATE /Wall /WX /permissive-)
endif()

#----------------------------------------------------------------------------
# Copy all scripts to the build directory, i.e. the directory in which we
# build "nucTech". This is so that we can run the executable directly because it
# relies on these scripts being in the current working directory.
#
set(nucTech_SCRIPTS
  quiet.mac
  vis.mac
  run.mac
  beam.mac
  ionBeam.mac
  radioactiveSrc.mac
  processSim.C
  )

foreach(_script ${nucTech_SCRIPTS})
    configure_file(
    ${PROJECT_SOURCE_DIR}/${_script}
    ${PROJECT_BINARY_DIR}/${_script}
    COPYONLY
  )
endforeach()

#----------------------------------------------------------------------------
# For internal Geant4 use - but has no effect if you build this
# example standalone
#
add_custom_target(nucTech_exec DEPENDS nucTech)

#----------------------------------------------------------------------------
# Install the executable to 'bin' directory under CMAKE_INSTALL_PREFIX
#
install(TARGETS nucTech DESTINATION bin)