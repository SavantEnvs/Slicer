// Fuzzes vtkMRMLSegmentationStorageNode::ReadData: the segmentation (.seg.nrrd) reader: NRRD header key/value segment metadata, labelmap layers and conversion via vtkSegmentationCore.
#include "fuzz_common.h"

#include <vtkMRMLSegmentationNode.h>
#include <vtkMRMLSegmentationStorageNode.h>

extern "C" int LLVMFuzzerInitialize(int*, char***)
{
  SlicerFuzzInit();
  return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
  const std::string name = "input.seg.nrrd";
  std::string path = WriteScratch(name, data, size);
  vtkNew<vtkMRMLScene> scene;
  vtkNew<vtkMRMLSegmentationNode> node;
  vtkNew<vtkMRMLSegmentationStorageNode> storage;
  ReadWithStorageNode(scene, node, storage, path);
  return 0;
}
