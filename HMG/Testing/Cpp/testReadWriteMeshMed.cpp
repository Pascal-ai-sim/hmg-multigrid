//=======================================================================
//
// BSD 3-Clause License
//
// Copyright (c) 2025, Pascal Tremblay (Pascal-ai-sim: pascal.tremblay.ai@gmail.com)
//
// Redistribution and use in source and binary forms, with or without
// modification, are permitted provided that the following conditions are met:
//
// 1. Redistributions of source code must retain the above copyright notice, this
//    list of conditions and the following disclaimer.
//
// 2. Redistributions in binary form must reproduce the above copyright notice,
//    this list of conditions and the following disclaimer in the documentation
//    and/or other materials provided with the distribution.
//
// 3. Neither the name of the copyright holder nor the names of its
//    contributors may be used to endorse or promote products derived from
//    this software without specific prior written permission.
//
// THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
// AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
// IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
// DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE
// FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
// DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
// SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
// CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
// OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
// OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
//=======================================================================
//
// C++ Interface: testReadWriteMeshMed
//

#include "testReadWriteMeshMed.h"

#include "hmgMacro.h"

#include "vtkIdList.h"
#include "vtkCell.h"
#include "hmgCheckMeshIntegrity.h"
#include "vtkGenericCell.h"
#include "hmgMeshViewer.h"

//#define HMG_VISU

testReadWriteMeshMed::testReadWriteMeshMed():hmgUnitTest()
{
	this ->SetTestName("testReadWriteMeshMed");
	this ->InputMeshPointer = NULL;
	this ->OutputMeshPointer = NULL;
}

testReadWriteMeshMed::~testReadWriteMeshMed()
{
	if(this ->InputMeshPointer)
	{
		HMGFreeMesh(this ->InputMeshPointer);
		this ->InputMeshPointer = NULL;
	}

	if(this ->OutputMeshPointer)
	{
		HMGFreeMesh(this ->OutputMeshPointer);
		this ->OutputMeshPointer = NULL;
	}
}

int testReadWriteMeshMed::CheckElementConversion(hmgElementType iElementType, int * iInputElement, int * iExpectedOutputElement,
		                                         int iPointShift)
{
	int numElementPoints = -1;
	int outputElement[HMG_MAX_ELEMENT_NUM_POINTS];
	char elementName[HMG_SIZE_NAME];

	HMGGetElementNumberOfPoints(iElementType, &numElementPoints);

#ifdef HMG_MED_IO
	hmgMeshIO::ConvertElementConnectivityBetweenMedAndHmg(iElementType, numElementPoints, iInputElement, outputElement, iPointShift);

	for (int pointIndex = 0; pointIndex < numElementPoints; ++pointIndex)
	{
		if (outputElement[pointIndex] != iExpectedOutputElement[pointIndex])
		{
			HMGGetElementTypeName(iElementType, elementName);
			hmgErrorMacro(<<"Conversion failed for element type: " << elementName)
			;
			return 1;
		}
	}
#else
	hmgErrorMacro(<<"hmg must be compiled with MED support to mesh reading");
	return 1;
#endif
	return 0;
}

int testReadWriteMeshMed::RunTestConvertElementConnectivity()
{
	int            pointShift = -1; //Med to hmg

	int inputElementVertex_1[1]    = {1};
	int expectedElementVertex_1[1] = {0};

	if(this ->CheckElementConversion(VERTEX_1, inputElementVertex_1, expectedElementVertex_1, pointShift))
	{
		return 1;
	}

	int inputElementEdge_2[2]    = {1,2};
	int expectedElementEdge_2[2] = {0,1};

	if(this ->CheckElementConversion(EDGE_2, inputElementEdge_2, expectedElementEdge_2, pointShift))
	{
		return 1;
	}

	int inputElementEdge_3[3]    = {1,2,3};
	int expectedElementEdge_3[3] = {0,1,2};

	if(this ->CheckElementConversion(EDGE_3, inputElementEdge_3, expectedElementEdge_3, pointShift))
	{
		return 1;
	}

	int inputElementTriangle_3[3]    = {1,2,3};
	int expectedElementTriangle_3[3] = {0,2,1};

	if(this ->CheckElementConversion(TRIANGLE_3, inputElementTriangle_3, expectedElementTriangle_3, pointShift))
	{
		return 1;
	}

	int inputElementTriangle_6[6]    = {1,2,3,4,5,6};
	int expectedElementTriangle_6[6] = {0,2,1,5,4,3};

	if(this ->CheckElementConversion(TRIANGLE_6, inputElementTriangle_6, expectedElementTriangle_6, pointShift))
	{
		return 1;
	}

	int inputElementTetra_4[4]    = {1,2,3,4};
	int expectedElementTetra_4[4] = {0,2,1,3};

	if(this ->CheckElementConversion(TETRA_4, inputElementTetra_4, expectedElementTetra_4, pointShift))
	{
		return 1;
	}

	int inputElementTetra_10[10]    = {1,2,3,4,5,6,7,8,9,10};
	int expectedElementTetra_10[10] = {0,2,1,3,5,6,4,7,9,8};

	if(this ->CheckElementConversion(TETRA_10, inputElementTetra_10, expectedElementTetra_10, pointShift))
	{
		return 1;
	}

	int inputElementQuad_4[4]    = {1,2,3,4};
	int expectedElementQuad_4[4] = {0,3,2,1};

	if(this ->CheckElementConversion(QUAD_4, inputElementQuad_4, expectedElementQuad_4, pointShift))
	{
		return 1;
	}

	int inputElementQuad_8[8]    = {1,2,3,4,5,6,7,8};
	int expectedElementQuad_8[8] = {0,3,2,1,7,6,5,4};

	if(this ->CheckElementConversion(QUAD_8, inputElementQuad_8, expectedElementQuad_8, pointShift))
	{
		return 1;
	}

	int inputElementHexa_8[8]    = {1,2,3,4,5,6,7,8};
	int expectedElementHexa_8[8] = {0,3,2,1,4,7,6,5};

	if(this ->CheckElementConversion(HEXA_8, inputElementHexa_8, expectedElementHexa_8, pointShift))
	{
		return 1;
	}

	int inputElementHexa_20[20]    = {1,2,3,4,5,6,7,8, 9,10,11,12,13,14,15,16,17,18,19,20};
	int expectedElementHexa_20[20] = {0,3,2,1,4,7,6,5,11,10, 9, 8,15,14,13,12,16,19,18,17};

	if(this ->CheckElementConversion(HEXA_20, inputElementHexa_20, expectedElementHexa_20, pointShift))
	{
		return 1;
	}

	int inputElementPyra_5[5]    = {1,2,3,4,5};
	int expectedElementPyra_5[5] = {0,3,2,1,4};

	if(this ->CheckElementConversion(PYRA_5, inputElementPyra_5, expectedElementPyra_5, pointShift))
	{
		return 1;
	}

	int inputElementPyra_13[13]    = {1,2,3,4,5,6,7,8,9,10,11,12,13};
	int expectedElementPyra_13[13] = {0,3,2,1,4,8,7,6,5, 9,12,11,10};

	if(this ->CheckElementConversion(PYRA_13, inputElementPyra_13, expectedElementPyra_13, pointShift))
	{
		return 1;
	}

	int inputElementPenta_6[6]    = {1,2,3,4,5,6};
	int expectedElementPenta_6[6] = {0,1,2,3,4,5};

	if(this ->CheckElementConversion(PENTA_6, inputElementPenta_6, expectedElementPenta_6, pointShift))
	{
		return 1;
	}

	int inputElementPenta_15[15]    = {1,2,3,4,5,6,7,8,9,10,11,12,13,14,15};
	int expectedElementPenta_15[15] = {0,1,2,3,4,5,6,7,8,9,10,11,12,13,14};

	if(this ->CheckElementConversion(PENTA_15, inputElementPenta_15, expectedElementPenta_15, pointShift))
	{
		return 1;
	}

	return 0;
}

int testReadWriteMeshMed::CompareInputAndOutputMesh(hmgMeshPointer iInputMeshPointer, hmgMeshPointer iOutputMeshPointer,
		                                            hmgUnstructuredGrid * iInputMeshVtk, hmgUnstructuredGrid * iOutputMeshVtk)
{
	//STEP 1: Compare hmgMesh
	if(iInputMeshPointer ->Dim != iOutputMeshPointer ->Dim)
	{
		hmgErrorMacro(<<"Mesh dimension do not match.");
		return 1;
	}

	if(iInputMeshPointer ->NumberOfPoints != iOutputMeshPointer ->NumberOfPoints)
	{
		hmgErrorMacro(<<"Number of mesh points do not match.");
		return 1;
	}

	for (int pointIndex = 0; pointIndex < iInputMeshPointer ->NumberOfPoints; ++pointIndex)
	{
		if(iInputMeshPointer ->PointGlobalIds[pointIndex] != iOutputMeshPointer ->PointGlobalIds[pointIndex])
		{
			hmgErrorMacro(<<"PointGlobalIds do not match.");
			return 1;
		}

		for (int coordIndex = 0; coordIndex < iInputMeshPointer ->Dim; ++coordIndex)
		{
			if (!HMG_SAME_TOL(iInputMeshPointer ->PointCoords[pointIndex+coordIndex], iOutputMeshPointer ->PointCoords[pointIndex+coordIndex], 0.0001))
			{
				hmgErrorMacro(<<"PointCoords do not match");
				return 1;
			}
		}
	}

	if(strcmp(iInputMeshPointer ->CoordinateNames, iOutputMeshPointer ->CoordinateNames))
	{
		hmgErrorMacro(<<"CoordinateNames do not match");
		return 1;
	}

	if(strcmp(iInputMeshPointer ->CoordinateUnit, iOutputMeshPointer ->CoordinateUnit))
	{
		hmgErrorMacro(<<"CoordinateUnit do not match");
		return 1;
	}

	if(iInputMeshPointer ->CoordinateType != iOutputMeshPointer ->CoordinateType)
	{
		hmgErrorMacro(<<"CoordinateType do not match.");
		return 1;
	}

	if(strlen(iInputMeshPointer ->MeshName) == 0)
	{
		hmgErrorMacro(<<"Input mesh name should not be null.");
		return 1;
	}

	if (strlen(iOutputMeshPointer ->MeshName) == 0)
	{
		hmgErrorMacro(<<"Output mesh name should not be null.");
		return 1;
	}

	if(strcmp(iInputMeshPointer ->MeshName, iOutputMeshPointer ->MeshName))
	{
		hmgErrorMacro(<<"MeshName do not match");
		return 1;
	}

#if 1
	if (strlen(iInputMeshPointer ->MeshDescription) == 0)
	{
		hmgErrorMacro(<<"Input mesh description should not be null.");
		return 1;
	}

	if (strlen(iOutputMeshPointer ->MeshDescription) == 0)
	{
		hmgErrorMacro(<<"Output mesh description should not be null.");
		return 1;
	}
#endif

	if(strcmp(iInputMeshPointer ->MeshDescription, iOutputMeshPointer ->MeshDescription))
	{
		hmgErrorMacro(<<"MeshDescription do not match");
		return 1;
	}

	if(iInputMeshPointer ->NumberOfTypes != iOutputMeshPointer ->NumberOfTypes)
	{
		hmgErrorMacro(<<"Number of element types do not match.");
		return 1;
	}

	for (int elementTypeIndex = 0; elementTypeIndex < HMG_NUM_ELEMENT_TYPES; ++elementTypeIndex)
	{
		if(iInputMeshPointer ->ElementTypes[elementTypeIndex] != iOutputMeshPointer ->ElementTypes[elementTypeIndex])
		{
			hmgErrorMacro(<<"Element types do not match.");
			return 1;
		}

		if (iInputMeshPointer ->NumberOfElements[elementTypeIndex] != iOutputMeshPointer ->NumberOfElements[elementTypeIndex])
		{
			hmgErrorMacro(<<"Number of elements do not match.");
			return 1;
		}

		int numElementPoints = hmgElementTypeNumberOfPoints[iInputMeshPointer ->ElementTypes[elementTypeIndex]];

		for (int elementIndex = 0; elementIndex < iInputMeshPointer ->NumberOfElements[elementTypeIndex]; ++elementIndex)
		{
			for (int pointIndex = 0; pointIndex < numElementPoints; ++pointIndex)
			{
				int connectivityIndex = elementIndex*numElementPoints+pointIndex;

				if(iInputMeshPointer ->ElementsConnectivity[elementTypeIndex][connectivityIndex] != iOutputMeshPointer ->ElementsConnectivity[elementTypeIndex][connectivityIndex])
				{
					hmgErrorMacro(<<"Element connectivity do not match.");
					return 1;
				}
			}

			if(iInputMeshPointer ->ElementsGlobalIds[elementTypeIndex][elementIndex] != iOutputMeshPointer ->ElementsGlobalIds[elementTypeIndex][elementIndex])
			{
				hmgErrorMacro(<<"Element global ids do not match.");
				return 1;
			}
		}
	}

	//STEP 2: Compare the two vtk meshes
	vtkPoints * inputPoints  = iInputMeshVtk  ->GetPoints();
	vtkPoints * outputPoints = iOutputMeshVtk ->GetPoints();

	if(inputPoints ->GetNumberOfPoints() != outputPoints ->GetNumberOfPoints())
	{
		hmgErrorMacro(<<"Number of vtk points do not match.");
		return 1;
	}

	hmgArray<double, 3> inputCoords;
	hmgArray<double, 3> outputCoords;

	for (int pointId = 0; pointId < inputPoints ->GetNumberOfPoints(); ++pointId)
	{
		inputPoints ->GetPoint(pointId, inputCoords.GetPointer());
		outputPoints ->GetPoint(pointId, outputCoords.GetPointer());

		for (int coordIndex = 0; coordIndex < 3; ++coordIndex)
		{
			if(!HMG_SAME_TOL(inputCoords[coordIndex], outputCoords[coordIndex], 0.001))
			{
				hmgErrorMacro(<<"Point coords in vtk mesh do not match.");
				return 1;
			}
		}
	}

	vtkCell * inputCell  = NULL;
	vtkCell * outputCell = NULL;

	for (int cellId = 0; cellId < this ->InputMesh ->GetNumberOfCells(); ++cellId)
	{
		inputCell  = iInputMeshVtk  ->GetCell(cellId);
		outputCell = iOutputMeshVtk ->GetCell(cellId);

		if(inputCell ->GetCellType() != outputCell ->GetCellType())
		{
			hmgErrorMacro(<<"Vtk cell type do not match.");
			return 1;
		}

		for (int pointIndex = 0; pointIndex < inputCell ->GetNumberOfPoints(); ++pointIndex)
		{
			if(inputCell ->GetPointId(pointIndex) != outputCell ->GetPointId(pointIndex))
			{
				hmgMessageMacro(<<"Input  cell point Id : " << inputCell ->GetPointId(pointIndex));
				hmgMessageMacro(<<"Output cell point Id : " << outputCell ->GetPointId(pointIndex));
				hmgErrorMacro(<<"Vtk cell point ids do not match");
				return 1;
			}
		}
	}

	if(iInputMeshVtk ->GetDim() != iOutputMeshVtk ->GetDim())
	{
		hmgErrorMacro(<<"MeshInfo Dim do not match.");
		return 1;
	}

	if(iInputMeshVtk ->GetPointGlobalIdsDataName() != iOutputMeshVtk ->GetPointGlobalIdsDataName())
	{
		hmgErrorMacro(<<"MeshInfo PointGlobalIdsDataName do not match.");
		return 1;
	}

	if(iInputMeshVtk ->GetCoordinateNames() != iOutputMeshVtk ->GetCoordinateNames())
	{
		hmgErrorMacro(<<"MeshInfo CoordinateNames do not match.");
		return 1;
	}

	if(iInputMeshVtk ->GetCoordinateUnit() != iOutputMeshVtk ->GetCoordinateUnit())
	{
		hmgErrorMacro(<<"MeshInfo CoordinateUnit do not match.");
		return 1;
	}

	if(iInputMeshVtk ->GetCoordinateType() != iOutputMeshVtk ->GetCoordinateType())
	{
		hmgErrorMacro(<<"MeshInfo CoordinateType do not match.");
		return 1;
	}

	if(iInputMeshVtk ->GetElementsGlobalIdsDataName() != iOutputMeshVtk ->GetElementsGlobalIdsDataName())
	{
		hmgErrorMacro(<<"MeshInfo ElementsGlobalIdsDataName do not match.");
		return 1;
	}

	if(strcmp(iInputMeshPointer ->MeshName, iInputMeshVtk ->GetMeshName().c_str()))
	{
		hmgErrorMacro(<<"Mesh name not properly copied from mesh pointer to vtk mesh.");
		return 1;
	}

	if(iInputMeshVtk ->GetMeshName() != iOutputMeshVtk ->GetMeshName())
	{
		hmgErrorMacro(<<"MeshInfo MeshName do not match.");
		return 1;
	}

	if (strcmp(iInputMeshPointer ->MeshDescription, iInputMeshVtk ->GetMeshDescription().c_str()))
	{
		hmgErrorMacro(<<"Mesh description not properly copied from mesh pointer to vtk mesh.");
		return 1;
	}

	if(iInputMeshVtk ->GetMeshDescription() != iOutputMeshVtk ->GetMeshDescription())
	{
		hmgErrorMacro(<<"MeshInfo MeshDescription do not match.");
		return 1;
	}

	//STEP 3: Check if all volumes are positive. Topology is not checked because it might be incorrect at this point
#if 1
	hmgCheckMeshIntegrity checkMeshIntegrity;

	checkMeshIntegrity.Initialize(iInputMeshVtk);
	checkMeshIntegrity.SetMeshHasBoundaryCells(false);
	checkMeshIntegrity.SetCheckTopology(false);
	checkMeshIntegrity.SetCheckFaceOrientation(false);
	checkMeshIntegrity.SetCheckVolumes(false);

	checkMeshIntegrity.SetDrawMeshOnError(true);//Need to pass a global option for this ... batch more or interactive debugging?

	if(checkMeshIntegrity.CheckMesh())
	{
		hmgErrorMacro(<<"Check input mesh failed.");
		return 1;
	}

	checkMeshIntegrity.Initialize(iOutputMeshVtk);
	checkMeshIntegrity.SetMeshHasBoundaryCells(false);
	checkMeshIntegrity.SetCheckTopology(false);
	checkMeshIntegrity.SetCheckFaceOrientation(false);
	checkMeshIntegrity.SetCheckVolumes(false);

	checkMeshIntegrity.SetDrawMeshOnError(true);//Need to pass a global option for this ... batch more or interactive debugging?

	if(checkMeshIntegrity.CheckMesh())
	{
		hmgErrorMacro(<<"Check output mesh failed.");
		return 1;
	}
#endif

	return 0;
}

void testReadWriteMeshMed::ViewMesh(hmgUnstructuredGrid * iMeshVtk, const char * iMessage)
{
	hmgMeshViewer meshViewer;

	meshViewer.Initialize(iMeshVtk);

	//meshViewer.DrawMesh();
	meshViewer.DrawCellsMaxTopoDim(2);
	meshViewer.DrawTextAtPoint(0,iMessage, HMG_YELLOW);
	meshViewer.OpenWindow();
	meshViewer.Clear();
}

int testReadWriteMeshMed::RunTest()
{
	int errorCode = 0;

#ifdef HMG_VISU
	this ->ViewMesh(InputMeshVtk, "Input Mesh");
#endif

	if(this ->InputMesh == NULL)
	{
		hmgErrorMacro(<<"Missing input file for testReadWriteMeshMed.");
		return 1;
	}

	//Test the conversion first
	if(this ->RunTestConvertElementConnectivity())
	{
		hmgErrorMacro(<<"Conversion of element is incorrect.");
		return 1;
	}

	//STEP 1: Convert the input file and write it as a med file
	hmgMeshIO      meshIO;

	if(HMGAllocateMesh(&this ->InputMeshPointer))
	{
		hmgErrorMacro(<<"Could not allocate mesh.");
		return 1;
	}

	if(meshIO.CopyMeshVtkToHmg(this ->InputMesh, this ->InputMeshPointer) == false)
	{
		hmgErrorMacro(<<"Error converting input mesh from vtk to hmg before writing.");
		return 1;
	}

	std::string tempOutputFileName = this ->FileNameInputMesh;

	//Find location of .
	size_t dotPos = tempOutputFileName.find_first_of(".");

	//Insert _written_back.med
	tempOutputFileName.insert(dotPos, "_written_back");

#ifdef HMG_MED_IO

	if(meshIO.WriteMeshMED(tempOutputFileName, this ->InputMeshPointer) == false)
	{
		hmgErrorMacro(<<"Error writing med file.");
		return 1;
	}
#endif

	//STEP 2: Read it back and store it as the output mesh
	if(HMGAllocateMesh(&this ->OutputMeshPointer))
	{
		hmgErrorMacro(<<"Could not allocate mesh.");
		return 1;
	}

#ifdef HMG_MED_IO

	if(meshIO.ReadMeshMED(tempOutputFileName, 0, this ->OutputMeshPointer) == false)
	{
		hmgErrorMacro(<<"Could not read back the med file that was written. Filename : " << tempOutputFileName);
		return errorCode;
	}
#endif

	//STEP 3: Compare the original file with one that was read back to make sure that they are identical
	hmgUnstructuredGrid * outputMeshVtk = hmgUnstructuredGrid::New();

	if(meshIO.CopyMeshHmgToVtk(this ->OutputMeshPointer, outputMeshVtk) == false)
	{
		hmgErrorMacro(<<"Could not convert output mesh.");
		outputMeshVtk ->Delete();
		return 1;
	}

#ifdef HMG_VISU
	this ->ViewMesh(InputMeshVtk, "Re-Read Written Mesh");
#endif

	//This will compare both input and output mesh in vtk format and hmg format
	//to test both the Read/WriteMeshMed and CopyMeshHmgToVtk/CopyMeshVtkToHmg
	errorCode = this ->CompareInputAndOutputMesh(this ->InputMeshPointer, this ->OutputMeshPointer,
			                                     this ->InputMesh, outputMeshVtk);
	if(errorCode)
	{
		hmgErrorMacro(<<"Mesh that was read, wrote and read back do not match.");
		outputMeshVtk ->Delete();
		return errorCode;
	}

	outputMeshVtk ->Delete();
	return errorCode;
}
