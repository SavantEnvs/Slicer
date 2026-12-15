// Shared helpers for the Slicer MRML fuzz harnesses.
// Storage nodes read from a path and pick the format from the file extension, so each
// input is written to a scratch file (under $TMPDIR, created once per process) with the
// extension the reader expects. The files are overwritten for every input; each input
// gets a fresh vtkMRMLScene, so nothing an input changes outlives it.
#ifndef SLICER_FUZZ_COMMON_H
#define SLICER_FUZZ_COMMON_H

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>

#include <vtkMRMLScene.h>
#include <vtkMRMLStorableNode.h>
#include <vtkMRMLStorageNode.h>
#include <vtkNew.h>
#include <vtkObject.h>
#include <vtkOutputWindow.h>

#include "itkFactoryRegistration.h"

static std::string g_scratch_dir;

static void SlicerFuzzInit()
{
  // Global, set once and never changed by an input: silence VTK/MRML error logging
  // (every malformed input logs), and register ITK's image/transform IO factories the
  // way Slicer's application does at startup.
  vtkObject::GlobalWarningDisplayOff();
  vtkOutputWindow::GetInstance()->SetDisplayModeToNever();
  itk::itkFactoryRegistration();
  const char* tmp = getenv("TMPDIR");
  std::string templ = std::string(tmp && *tmp ? tmp : "/tmp") + "/slicerfuzzXXXXXX";
  if (!mkdtemp(&templ[0]))
  {
    perror("mkdtemp");
    abort();
  }
  g_scratch_dir = templ;
}

// Writes data to <scratch>/<name> and returns the path.
static std::string WriteScratch(const std::string& name, const uint8_t* data, size_t size)
{
  std::string path = g_scratch_dir + "/" + name;
  FILE* f = fopen(path.c_str(), "wb");
  if (!f)
  {
    perror("fopen");
    abort();
  }
  if (size && fwrite(data, 1, size, f) != size)
  {
    perror("fwrite");
    abort();
  }
  fclose(f);
  return path;
}

static void RemoveScratch(const std::string& name)
{
  std::string path = g_scratch_dir + "/" + name;
  remove(path.c_str());
}

// Adds node + storage node to scene, points the storage node at path and reads it,
// the way vtkMRMLStorableNode loading does in Slicer.
static int ReadWithStorageNode(vtkMRMLScene* scene, vtkMRMLStorableNode* node, vtkMRMLStorageNode* storage,
                               const std::string& path)
{
  scene->AddNode(node);
  scene->AddNode(storage);
  node->SetAndObserveStorageNodeID(storage->GetID());
  storage->SetFileName(path.c_str());
  return storage->ReadData(node);
}

#endif
