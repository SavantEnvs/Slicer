// Fuzzes vtkMRMLProceduralColorStorageNode::ReadData (the .txt colour transfer function
// reader: "# comment" lines and "x r g b" points), then writes the node back out with
// WriteData so the parsed transfer function is also serialized.
#include "fuzz_common.h"

#include <vtkMRMLProceduralColorNode.h>
#include <vtkMRMLProceduralColorStorageNode.h>

extern "C" int LLVMFuzzerInitialize(int*, char***)
{
  SlicerFuzzInit();
  return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
  std::string path = WriteScratch("input.txt", data, size);
  vtkNew<vtkMRMLScene> scene;
  vtkNew<vtkMRMLProceduralColorNode> node;
  vtkNew<vtkMRMLProceduralColorStorageNode> storage;
  if (ReadWithStorageNode(scene, node, storage, path))
  {
    std::string out = g_scratch_dir + "/output.txt";
    storage->SetFileName(out.c_str());
    storage->WriteData(node);
    RemoveScratch("output.txt");
  }
  return 0;
}
