// Fuzzes MRML scene XML (.mrml): vtkMRMLScene::Import() from an XML string parses the
// document with vtkMRMLParser, instantiates every registered node class, calls each
// node's ReadXMLAttributes and resolves node references. Storage nodes in the scene
// point at files that do not exist, which Import tolerates.
#include "fuzz_common.h"

extern "C" int LLVMFuzzerInitialize(int*, char***)
{
  SlicerFuzzInit();
  return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
  std::string xml(reinterpret_cast<const char*>(data), size);
  vtkNew<vtkMRMLScene> scene;
  scene->SetRootDirectory(g_scratch_dir.c_str());
  scene->SetLoadFromXMLString(1);
  scene->SetSceneXMLString(xml);
  scene->Import();
  scene->Clear(1);
  return 0;
}
