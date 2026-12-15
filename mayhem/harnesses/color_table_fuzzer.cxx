// Fuzzes vtkMRMLColorTableStorageNode::ReadData: the colour table readers: .ctbl/.txt text tables and .csv tables with terminology columns.
#include "fuzz_common.h"

#include <vtkMRMLColorTableNode.h>
#include <vtkMRMLColorTableStorageNode.h>

extern "C" int LLVMFuzzerInitialize(int*, char***)
{
  SlicerFuzzInit();
  return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
  // Byte 0 bit 0 picks the format: .ctbl (space-separated) or .csv (with terminology columns).
  if (size < 1)
  {
    return -1;
  }
  const std::string name = (data[0] & 1) ? "input.csv" : "input.ctbl";
  data++;
  size--;
  std::string path = WriteScratch(name, data, size);
  vtkNew<vtkMRMLScene> scene;
  vtkNew<vtkMRMLColorTableNode> node;
  vtkNew<vtkMRMLColorTableStorageNode> storage;
  ReadWithStorageNode(scene, node, storage, path);
  return 0;
}
