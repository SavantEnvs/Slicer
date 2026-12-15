# libFuzzer harnesses; each is linked twice: with the fuzzing engine and with the
# standalone run-once driver (FUZZ_STANDALONE_OBJ, compiled by build.sh).
set(FUZZ_ENGINE_FLAGS "-fsanitize=fuzzer" CACHE STRING "")
set(FUZZ_STANDALONE_OBJ "" CACHE FILEPATH "")
set(FUZZ_LSAN_OFF ${CMAKE_CURRENT_SOURCE_DIR}/../lsan_off.cc CACHE FILEPATH "TU that turns LeakSanitizer off")
include(${ITK_USE_FILE})
include_directories(${MRMLCore_INCLUDE_DIRS} ${vtkITK_INCLUDE_DIRS} ${ITKFactoryRegistration_INCLUDE_DIRS}
  ${vtkSegmentationCore_INCLUDE_DIRS} ${vtkTeem_INCLUDE_DIRS})
set(harnesses
  mrml_scene_fuzzer
  table_storage_fuzzer
  fcsv_storage_fuzzer
  color_table_fuzzer
  segmentation_storage_fuzzer
  transform_storage_fuzzer
  transform_sequence_fuzzer
  procedural_color_fuzzer)
foreach(h ${harnesses})
  add_executable(${h} ${h}.cxx ${FUZZ_LSAN_OFF})
  target_link_libraries(${h} MRMLCore ITKFactoryRegistration)
  separate_arguments(_engine UNIX_COMMAND "${FUZZ_ENGINE_FLAGS}")
  target_link_options(${h} PRIVATE ${_engine})
  if(FUZZ_STANDALONE_OBJ)
    add_executable(${h}-standalone ${h}.cxx ${FUZZ_LSAN_OFF} ${FUZZ_STANDALONE_OBJ})
    target_link_libraries(${h}-standalone MRMLCore ITKFactoryRegistration)
  endif()
endforeach()
