// Fuzzes vtkMRMLTableStorageNode (.csv/.tsv table + .schema.csv column schema),
// including column type conversion from the schema, then writes the table back out
// (upstream fix fa035b39c1 covered both reading variant columns and saving the schema).
// Input layout: byte 0 bit 0 picks .csv or .tsv; the rest is the table text, and an
// optional schema follows the first NUL byte.
#include "fuzz_common.h"

#include <cstring>

#include <vtkMRMLTableNode.h>
#include <vtkMRMLTableStorageNode.h>

extern "C" int LLVMFuzzerInitialize(int*, char***)
{
  SlicerFuzzInit();
  return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
  if (size < 1)
  {
    return -1;
  }
  const std::string ext = (data[0] & 1) ? ".tsv" : ".csv";
  data++;
  size--;
  const uint8_t* nul = static_cast<const uint8_t*>(memchr(data, 0, size));
  size_t tableSize = nul ? static_cast<size_t>(nul - data) : size;

  std::string tablePath = WriteScratch("table" + ext, data, tableSize);
  RemoveScratch("table.schema" + ext);
  RemoveScratch("out.schema.csv");
  std::string schemaPath;
  if (nul)
  {
    schemaPath = WriteScratch("table.schema" + ext, nul + 1, size - tableSize - 1);
  }

  vtkNew<vtkMRMLScene> scene;
  vtkNew<vtkMRMLTableNode> node;
  vtkNew<vtkMRMLTableStorageNode> storage;
  storage->SetAutoFindSchema(false);
  if (!schemaPath.empty())
  {
    storage->SetSchemaFileName(schemaPath.c_str());
  }
  if (ReadWithStorageNode(scene, node, storage, tablePath))
  {
    vtkNew<vtkMRMLTableStorageNode> writer;
    scene->AddNode(writer);
    writer->SetFileName((g_scratch_dir + "/out.csv").c_str());
    writer->WriteData(node);
  }
  return 0;
}
