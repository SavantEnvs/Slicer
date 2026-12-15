// Fuzzes vtkMRMLMarkupsFiducialStorageNode::ReadData: the Slicer markups fiducial CSV (.fcsv) reader (header comments incl. coordinate system, per-point columns).
#include "fuzz_common.h"

#include <vtkMRMLMarkupsFiducialNode.h>
#include <vtkMRMLMarkupsFiducialStorageNode.h>

extern "C" int LLVMFuzzerInitialize(int*, char***)
{
  SlicerFuzzInit();
  return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
  const std::string name = "input.fcsv";
  std::string path = WriteScratch(name, data, size);
  vtkNew<vtkMRMLScene> scene;
  vtkNew<vtkMRMLMarkupsFiducialNode> node;
  vtkNew<vtkMRMLMarkupsFiducialStorageNode> storage;
  ReadWithStorageNode(scene, node, storage, path);
  return 0;
}
