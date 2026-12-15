// Fuzzes vtkMRMLTransformStorageNode::ReadData: ITK text transform files (.tfm) read through ITK transform IO and converted to VTK transforms by vtkITKTransformConverter (linear, B-spline, grid, composite).
#include "fuzz_common.h"

#include <vtkMRMLTransformNode.h>
#include <vtkMRMLTransformStorageNode.h>

extern "C" int LLVMFuzzerInitialize(int*, char***)
{
  SlicerFuzzInit();
  return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
  const std::string name = "input.tfm";
  std::string path = WriteScratch(name, data, size);
  vtkNew<vtkMRMLScene> scene;
  vtkNew<vtkMRMLTransformNode> node;
  vtkNew<vtkMRMLTransformStorageNode> storage;
  ReadWithStorageNode(scene, node, storage, path);
  return 0;
}
