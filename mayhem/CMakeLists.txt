# Builds Slicer's non-GUI MRML libraries (ITKFactoryRegistration, vtkTeem, vtkITK,
# vtkSegmentationCore, MRMLCore and the Markups module MRML classes) standalone,
# against Debian's VTK/ITK/teem and a prebuilt vtkAddon, plus the libFuzzer harnesses.
cmake_minimum_required(VERSION 3.28)
project(SlicerMayhem C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
set(BUILD_TESTING OFF CACHE BOOL "" FORCE)
set(VTK_WRAP_PYTHON OFF CACHE BOOL "" FORCE)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
set(Slicer_BUILD_vtkAddon OFF)
# Debian ITK lacks some optional IO modules (MGHIO, IOScanco); upstream supports skipping them.
set(ITKFactoryRegistration_SKIP_IO_MODULES ON)
get_filename_component(SLICER_SRC ${CMAKE_CURRENT_SOURCE_DIR}/.. ABSOLUTE)
list(APPEND CMAKE_MODULE_PATH ${SLICER_SRC}/CMake)

# Debian VTK is built with Python wrapping, and every find_package(ITK) re-loads
# vtk-config through ITKVtkGlue, which turns VTK_WRAP_PYTHON back on. The fuzz build
# does not wrap, so force it off after every find_package.
macro(find_package)
  _find_package(${ARGV})
  set(VTK_WRAP_PYTHON OFF)
endmacro()
find_package(VTK REQUIRED)
find_package(vtkAddon REQUIRED)
find_package(ITK REQUIRED)
find_package(GDCM REQUIRED)
# Debian's TeemLibraryDepends.cmake points the "teem" target at the package's build
# directory. TeemConfig.cmake only creates the target when it does not exist yet, so
# define it here with the installed library.
# MRMLCore links a "RapidJSON" target (Slicer's RapidJSON build exports one); Debian's
# header-only rapidjson-dev does not, so provide it.
find_package(RapidJSON REQUIRED)
add_library(RapidJSON INTERFACE IMPORTED GLOBAL)
set_target_properties(RapidJSON PROPERTIES INTERFACE_INCLUDE_DIRECTORIES "${RapidJSON_INCLUDE_DIRS}")
add_library(teem SHARED IMPORTED GLOBAL)
set_target_properties(teem PROPERTIES
  IMPORTED_LOCATION /usr/lib/libteem.so
  INTERFACE_LINK_LIBRARIES "bz2;z;png;m")
# Slicer's ITK fork extends itk::NrrdImageIO (AxesReorder), which vtkITK's sequence
# reader uses and Debian's ITK 5.4.3 lacks. The Dockerfile builds the fork's
# NrrdImageIO into a static library; its header goes first on the include path and
# the library is linked ahead of Debian's libITKIONRRD, so every NrrdImageIO call
# resolves to the fork's implementation.
set(ITKIONRRD_SLICER_DIR /opt/toolchains/deps/ITKIONRRD-slicer CACHE PATH "")
include_directories(BEFORE ${ITKIONRRD_SLICER_DIR}/include)
include_directories(${vtkAddon_INCLUDE_DIRS} ${GDCM_INCLUDE_DIRS} ${CMAKE_CURRENT_BINARY_DIR}/generated)

# Headers Slicer's superbuild generates outside these libraries:
# - itkNamespace.h comes from Slicer's ITK fork (Modules/Core/Common/src/itkNamespace.h.in);
#   Debian's ITK uses the plain "itk" namespace, so it configures to ITK_NAMESPACE itk.
# file(CONFIGURE) only rewrites it when the content changes, so a re-run does not recompile.
file(CONFIGURE OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/generated/itkNamespace.h
  CONTENT "#ifndef itkNamespace_h\n#define itkNamespace_h\n#define ITK_NAMESPACE itk\n#endif\n")
# - vtkSlicerVersionConfigureMinimal.h from Slicer's own template, with the top-level
#   CMakeLists.txt's version numbers.
set(Slicer_VERSION_MAJOR 5)
set(Slicer_VERSION_MINOR 13)
set(Slicer_VERSION_PATCH 0)
set(Slicer_VERSION "${Slicer_VERSION_MAJOR}.${Slicer_VERSION_MINOR}")
set(Slicer_RELEASE_TYPE "Experimental")
set(Slicer_MAIN_PROJECT_VERSION_MAJOR ${Slicer_VERSION_MAJOR})
set(Slicer_MAIN_PROJECT_VERSION_MINOR ${Slicer_VERSION_MINOR})
set(Slicer_MAIN_PROJECT_VERSION_PATCH ${Slicer_VERSION_PATCH})
set(Slicer_MAIN_PROJECT_VERSION ${Slicer_VERSION})
set(Slicer_OS_LINUX_NAME linux)
set(Slicer_OS_MAC_NAME macosx)
set(Slicer_OS_WIN_NAME win)
set(Slicer_OS linux)
set(Slicer_ARCHITECTURE amd64)
configure_file(${SLICER_SRC}/CMake/vtkSlicerVersionConfigureMinimal.h.in
  ${CMAKE_CURRENT_BINARY_DIR}/generated/vtkSlicerVersionConfigureMinimal.h)

add_subdirectory(${SLICER_SRC}/Libs/ITKFactoryRegistration ITKFactoryRegistration)
add_subdirectory(${SLICER_SRC}/Libs/vtkTeem vtkTeem)
add_subdirectory(vtkITK)
add_subdirectory(${SLICER_SRC}/Libs/vtkSegmentationCore vtkSegmentationCore)
add_subdirectory(${SLICER_SRC}/Libs/MRML/Core MRMLCore)

option(SLICER_ORACLE "Build the test.sh oracle" OFF)
if(SLICER_ORACLE)
  include(${ITK_USE_FILE})
  include_directories(${MRMLCore_INCLUDE_DIRS} ${vtkITK_INCLUDE_DIRS} ${vtkSegmentationCore_INCLUDE_DIRS})
  add_executable(mrml_oracle oracle/mrml_oracle.cxx)
  target_link_libraries(mrml_oracle MRMLCore)
endif()
option(SLICER_FUZZ_HARNESSES "Build the fuzz harnesses" ON)
if(SLICER_FUZZ_HARNESSES)
  add_subdirectory(harnesses)
endif()
