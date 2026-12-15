# Slicer's Libs/vtkITK, built from its own sources with its own settings, minus
# vtkITKGrowCut.cxx and vtkITKMorphologicalContourInterpolator.cxx: they need ITK remote
# modules (GrowCut, MorphologicalContourInterpolation) that Debian's ITK does not
# ship. Both are segmentation-editor logic that no file reader reaches.
project(vtkITK)
set(VTKITK_SRC ${SLICER_SRC}/Libs/vtkITK)
set(vtkITK_ITK_COMPONENTS
  ITKAnisotropicSmoothing ITKCommon ITKConnectedComponents ITKDistanceMap ITKIOGDCM ITKIOGE
  ITKIOImageBase ITKImageCompose ITKImageFilterBase ITKImageFunction ITKImageGrid ITKLabelMap
  ITKPath ITKRegionGrowing ITKThresholding ITKVTK ITKZLIB)
find_package(ITK 5.0 COMPONENTS ${vtkITK_ITK_COMPONENTS} REQUIRED)
foreach(factory_uc IN ITEMS "IMAGEIO" "MESHIO" "TRANSFORMIO")
  set(ITK_NO_${factory_uc}_FACTORY_REGISTER_MANAGER 1)
endforeach()
list(APPEND ITK_LIBRARIES ITKFactoryRegistration)
list(APPEND ITK_INCLUDE_DIRS ${ITKFactoryRegistration_INCLUDE_DIRS})
include(${ITK_USE_FILE})
include_directories(${VTKITK_SRC} ${CMAKE_CURRENT_BINARY_DIR} ${vtkAddon_INCLUDE_DIRS})
set(VTKITK_BUILD_DCMTK_SUPPORT OFF)
configure_file(${VTKITK_SRC}/vtkITKConfigure.h.in ${CMAKE_CURRENT_BINARY_DIR}/vtkITKConfigure.h)
set(names
  vtkITKNumericTraits vtkITKArchetypeDiffusionTensorImageReaderFile vtkITKArchetypeImageSeriesReader
  vtkITKArchetypeImageSeriesScalarReader vtkITKArchetypeImageSeriesVectorReaderFile
  vtkITKArchetypeImageSeriesVectorReaderSeries vtkITKImageThresholdCalculator vtkITKImageWriter
  vtkITKGradientAnisotropicDiffusionImageFilter vtkITKDistanceTransform vtkITKLabelShapeStatistics
  vtkITKLevelTracingImageFilter vtkITKLevelTracing3DImageFilter vtkITKIslandMath vtkITKImageMargin
  vtkITKImageSequenceReader vtkITKImageSequenceWriter)
set(srcs)
foreach(n ${names})
  list(APPEND srcs ${VTKITK_SRC}/${n}.cxx)
endforeach()
add_library(vtkITK ${srcs})
target_link_libraries(vtkITK ${ITKIONRRD_SLICER_DIR}/lib/libITKIONRRDSlicer.a ITKNrrdIO ${ITK_LIBRARIES} ${VTK_LIBRARIES})
include(GenerateExportHeader)
set(configure_include "#include <vtkITKConfigure.h>\n")
generate_export_header(vtkITK
  EXPORT_FILE_NAME ${CMAKE_CURRENT_BINARY_DIR}/vtkITKExport.h
  EXPORT_MACRO_NAME VTK_ITK_EXPORT
  CUSTOM_CONTENT_FROM_VARIABLE configure_include)
set(vtkITK_INCLUDE_DIRS ${VTKITK_SRC} ${CMAKE_CURRENT_BINARY_DIR} CACHE INTERNAL "vtkITK include dirs" FORCE)
