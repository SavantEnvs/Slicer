// Fuzzes vtkMRMLLinearTransformSequenceStorageNode::ReadData: the hand-written MetaImage sequence header parser (.seq.mha) with per-frame transform fields.
#include "fuzz_common.h"

#include <vtkMRMLSequenceNode.h>
#include <vtkMRMLLinearTransformSequenceStorageNode.h>

extern "C" int LLVMFuzzerInitialize(int*, char***)
{
  SlicerFuzzInit();
  return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
  const std::string name = "input.seq.mha";
  std::string path = WriteScratch(name, data, size);
  vtkNew<vtkMRMLScene> scene;
  vtkNew<vtkMRMLSequenceNode> node;
  vtkNew<vtkMRMLLinearTransformSequenceStorageNode> storage;
  ReadWithStorageNode(scene, node, storage, path);
  return 0;
}
