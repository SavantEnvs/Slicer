// Known-answer oracle for mayhem/test.sh: reads Slicer's own MRML test data through the
// same entry points the fuzz harnesses use and prints what was parsed. test.sh diffs
// the output against oracle/expected.txt.
#include <iostream>
#include <string>

#include <vtkAbstractArray.h>
#include <vtkLookupTable.h>
#include <vtkMRMLColorTableNode.h>
#include <vtkMRMLColorTableStorageNode.h>
#include <vtkMRMLMarkupsFiducialNode.h>
#include <vtkMRMLMarkupsFiducialStorageNode.h>
#include <vtkMRMLScene.h>
#include <vtkMRMLTableNode.h>
#include <vtkMRMLTableStorageNode.h>
#include <vtkNew.h>
#include <vtkObject.h>
#include <vtkTable.h>

int main(int argc, char** argv)
{
  if (argc != 3)
  {
    std::cerr << "usage: mrml_oracle <Libs/MRML/Core/Testing/TestData dir> <scratch dir>\n";
    return 2;
  }
  vtkObject::GlobalWarningDisplayOff();
  const std::string data = argv[1];
  const std::string scratch = argv[2];

  {
    vtkNew<vtkMRMLScene> scene;
    vtkNew<vtkMRMLTableNode> node;
    vtkNew<vtkMRMLTableStorageNode> storage;
    scene->AddNode(node);
    scene->AddNode(storage);
    node->SetAndObserveStorageNodeID(storage->GetID());
    storage->SetFileName((data + "/table.csv").c_str());
    int ok = storage->ReadData(node);
    vtkTable* t = node->GetTable();
    std::cout << "table read=" << ok << " rows=" << t->GetNumberOfRows() << " cols=" << t->GetNumberOfColumns() << "\n";
    for (int c = 0; c < t->GetNumberOfColumns(); ++c)
    {
      vtkAbstractArray* a = t->GetColumn(c);
      std::cout << "  col " << a->GetName() << " type=" << a->GetDataTypeAsString()
                << " r0=" << t->GetValue(0, c).ToString() << " longName=" << node->GetColumnLongName(a->GetName()) << "\n";
    }
    vtkNew<vtkMRMLTableStorageNode> writer;
    scene->AddNode(writer);
    writer->SetFileName((scratch + "/out.csv").c_str());
    std::cout << "table write=" << writer->WriteData(node) << "\n";
  }
  {
    vtkNew<vtkMRMLScene> scene;
    vtkNew<vtkMRMLColorTableNode> node;
    vtkNew<vtkMRMLColorTableStorageNode> storage;
    scene->AddNode(node);
    scene->AddNode(storage);
    node->SetAndObserveStorageNodeID(storage->GetID());
    storage->SetFileName((data + "/ColorTest.ctbl").c_str());
    int ok = storage->ReadData(node);
    std::cout << "ctbl read=" << ok << " colors=" << node->GetNumberOfColors() << "\n";
    for (int i = 0; i < node->GetNumberOfColors(); ++i)
    {
      double rgba[4] = { 0, 0, 0, 0 };
      node->GetColor(i, rgba);
      std::cout << "  " << i << " " << (node->GetColorName(i) ? node->GetColorName(i) : "(null)") << " " << rgba[0] << " " << rgba[1] << " "
                << rgba[2] << " " << rgba[3] << "\n";
    }
  }
  {
    vtkNew<vtkMRMLScene> scene;
    scene->SetLoadFromXMLString(1);
    scene->SetSceneXMLString("<MRML version=\"Slicer4.4.0\" userTags=\"\">"
                             "<Selection id=\"vtkMRMLSelectionNodeSingleton\" name=\"Selection\" singletonTag=\"Singleton\"/>"
                             "<LinearTransform id=\"vtkMRMLLinearTransformNode1\" name=\"MyTransform\" "
                             "matrixTransformToParent=\"1 0 0 10 0 1 0 20 0 0 1 30 0 0 0 1\"/>"
                             "<Table id=\"vtkMRMLTableNode1\" name=\"MyTable\"/>"
                             "</MRML>");
    int ok = scene->Import();
    std::cout << "scene import=" << ok << " nodes=" << scene->GetNumberOfNodes() << "\n";
    vtkMRMLNode* n = scene->GetFirstNodeByName("MyTransform");
    std::cout << "  MyTransform class=" << (n ? n->GetClassName() : "none") << "\n";
    n = scene->GetFirstNodeByName("MyTable");
    std::cout << "  MyTable class=" << (n ? n->GetClassName() : "none") << "\n";
  }
  return 0;
}
