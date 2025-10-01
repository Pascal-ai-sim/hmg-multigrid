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
// C++ Interface: testCollapseEdge
//

#include "testCoarsenMesh.h"

#include "hmgPrepareFineMesh.h"
#include "hmgConvertQuadraticMesh.h"
#include "hmgSortArray.h"
#include "hmgCellQuality.h"
#include "hmgMeshIO.h"

#include "vtkIdList.h"
#include "vtkCell.h"
#include "vtkTriangle.h"
#include "vtkFloatArray.h"
#include "vtkIdTypeArray.h"

testCoarsenMesh::testCoarsenMesh(): hmgUnitTest()
{
	this ->SetTestName("testCoarsenMeshEdges");

	this ->CellIds = vtkIdList::New();
	this ->CellIds ->Allocate(20);
	this ->VisitedCellIds = vtkIdList::New();
	this ->VisitedCellIds ->Allocate(20);
	this ->PointIds = vtkIdList::New();
	this ->PointIds ->Allocate(10);
}

testCoarsenMesh::~testCoarsenMesh()
{
	if(this ->CellIds)
	{
		this ->CellIds ->Delete();
		this ->CellIds = NULL;
	}

	if(this ->VisitedCellIds)
	{
		this ->VisitedCellIds ->Delete();
		this ->VisitedCellIds = NULL;
	}

	if(this ->PointIds)
	{
		this ->PointIds ->Delete();
		this ->PointIds = NULL;
	}
}

void testCoarsenMesh::PickNeighboringCell(int iStartCellId, int iNumberOfCellVisited, int & oNeighboringCellId)
{
	this ->VisitedCellIds ->Reset();
	this ->VisitedCellIds ->InsertNextId(iStartCellId);

	int cellTopoDim = this ->OutputMesh ->GetCellTopologicalDimension(iStartCellId);

	vtkIdType   numCellPoints;
	int         cellIdAcrossFace;
	int         cellAcrossFaceTopoDim;
	vtkCell   * cell = NULL;
	int         pointId;

	oNeighboringCellId = iStartCellId;

	for (int index = 0; index < iNumberOfCellVisited; ++index)
	{
		//Retrieve the cell
		cell   = this ->OutputMesh ->GetCell(oNeighboringCellId);

		numCellPoints = cell ->GetNumberOfPoints();

		for (int pointIndex = 0; pointIndex	< numCellPoints; ++pointIndex)
		{
			//Find the face opposing the current point
			pointId = cell ->GetPointId(pointIndex);

			this ->OutputMesh ->FindOpposingFaceIndex(cell, pointId, this ->PointIds);

			//Find a neighbor across one of its face
			cellAcrossFaceTopoDim = this ->OutputMesh ->FindCellAcrossFace(oNeighboringCellId,
																			this ->PointIds,
																			cellIdAcrossFace);

			if (cellAcrossFaceTopoDim == cellTopoDim && this ->VisitedCellIds ->IsId(cellIdAcrossFace) == -1)
			{
				//Found a new cell ...
				oNeighboringCellId = cellIdAcrossFace;
				break;
			}
		}
	}
}

int testCoarsenMesh::RunTestRadixSort()
{
	const int numValues = 5;

	//STEP 1: Allocate
	vtkFloatArray * floatValues = vtkFloatArray::New();
	floatValues ->Allocate(numValues);
	floatValues ->SetNumberOfValues(numValues);

	vtkIdTypeArray * offsetSorted = vtkIdTypeArray::New();
	offsetSorted ->Allocate(numValues);
	offsetSorted ->SetNumberOfValues(numValues);

	//STEP 2: Set values and expected order
	hmgArray<float, numValues> valuesUnsorted;
	valuesUnsorted[0] = 3.0;
	valuesUnsorted[1] = 1.0;
	valuesUnsorted[2] = 5.0;
	valuesUnsorted[3] = 2.0;
	valuesUnsorted[4] = 4.0;

	for (int index = 0; index < numValues; ++index)
	{
		floatValues ->SetValue(index, valuesUnsorted[index]);
	}

	hmgArray<float, numValues> expectedValuesSorted;
	expectedValuesSorted[0] = 1.0;
	expectedValuesSorted[1] = 2.0;
	expectedValuesSorted[2] = 3.0;
	expectedValuesSorted[3] = 4.0;
	expectedValuesSorted[4] = 5.0;

	hmgArray<int, numValues> expectedOffsetSorted;
	expectedOffsetSorted[0] = 1;
	expectedOffsetSorted[1] = 3;
	expectedOffsetSorted[2] = 0;
	expectedOffsetSorted[3] = 4;
	expectedOffsetSorted[4] = 2;

	//STEP 3: Sort
	HMG_ASSERT(floatValues ->GetNumberOfTuples() == numValues);

	hmgSortArray sortArray;

	sortArray.SortWithRadix(numValues, floatValues ->GetPointer(0), offsetSorted ->GetPointer(0));

	//STEP 4: Verify that the desired order is expected
	int sortedIndex;
	float floatValue;
	for (int index = 0; index < numValues; ++index)
	{
		sortedIndex = offsetSorted ->GetValue(index);

		if(sortedIndex != expectedOffsetSorted[index])
		{
			hmgErrorMacro(<<"Sorted offset is wrong.");
			return 1;
		}

		floatValue = floatValues ->GetValue(sortedIndex);

		if(!HMG_SAME_TOL(floatValue, expectedValuesSorted[index], 0.001))
		{
			hmgErrorMacro(<<"Sorted offset problem when reading floatValues");
			return 1;
		}
	}

	floatValues  ->Delete();
	offsetSorted ->Delete();

	return 0;
}

int testCoarsenMesh::RunTestBarycentricCoordinates()
{
	this ->BarycentricCoordinates.Initialize(this ->OutputMesh);

	//STEP 1: Test barycentric coordinate computation

	//Pick an edge and test at both end points and mid-point
	int                    simplexCellId;
	int                    pointId;
	hmgCoords              pointCoords;
	vtkCell              * cell = NULL;
	double                 baryValue;
	hmgSimplexBaryCoords   simplexBaryCoords;
	hmgCoords              centerCoords;
	hmgCoords              expectedCenterCoords;

	hmgArray<int, 3> cellTypes;
	cellTypes[0] = VTK_LINE;
	cellTypes[1] = VTK_TRIANGLE;
	cellTypes[2] = VTK_TETRA;

	for (int cellTypeIndex = 0; cellTypeIndex < 3; ++cellTypeIndex)
	{
		//Pick a cell of proper type
		simplexCellId = -1;
		for (int cellId = 0; cellId < this ->OutputMesh ->GetNumberOfCells(); ++cellId)
		{
			if(this ->OutputMesh ->GetCellType(cellId) == cellTypes[cellId])
			{
				simplexCellId = cellId;
				break;
			}
		}

		//Loop over all its point and verify that the barycentric coordinate at that point are as expected
		cell = this ->OutputMesh ->GetCell(simplexCellId);

		for (int pointIndex = 0; pointIndex < cell ->GetNumberOfPoints(); ++pointIndex)
		{
			pointId = cell ->GetPointId(pointIndex);
			this ->OutputMesh ->GetPoint(pointId, pointCoords.GetPointer());

			this ->BarycentricCoordinates.EvaluateAtPoint(simplexCellId, pointCoords);

			for (int coordIndex = 0; coordIndex < this ->BarycentricCoordinates.GetNumberOfCoordinates(); ++coordIndex)
			{
				baryValue = this ->BarycentricCoordinates.GetCoordinate(coordIndex);

				if( (coordIndex == pointIndex && !HMG_SAME_TOL(baryValue, 1.0, 0.001)) ||
					(coordIndex != pointIndex && !HMG_SAME_TOL(baryValue, 0.0, 0.001))   )
				{
					hmgErrorMacro(<<"Barycentric coordinate invalid at cell vertex");
					return 1;
				}
			}
		}

		//Verify the barycentric coordinate at the center of the cell
		baryValue = 1.0 / cell ->GetNumberOfPoints();

		HMG_VSET(simplexBaryCoords, baryValue, cell ->GetNumberOfPoints());

		this ->BarycentricCoordinates.EvaluatePoint(simplexCellId, simplexBaryCoords, centerCoords);

		this ->BarycentricCoordinates.EvaluateAtPoint(simplexCellId, centerCoords);

		for (int coordIndex = 0; coordIndex < this ->BarycentricCoordinates.GetNumberOfCoordinates(); ++coordIndex)
		{
			baryValue = this ->BarycentricCoordinates.GetCoordinate(coordIndex);

			if(!HMG_SAME_TOL(baryValue, simplexBaryCoords[coordIndex], 0.001))
			{
				hmgErrorMacro(<<"Barycentric coordinate at center does not match expected value");
				return 1;
			}
		}

		hmgUnstructuredGrid::ComputeCellCenter(this ->OutputMesh, simplexCellId, expectedCenterCoords);

		for (int coord = 0; coord < 3; ++coord)
		{
			if(!HMG_SAME_TOL(centerCoords[coord], expectedCenterCoords[coord], 0.001))
			{
				hmgErrorMacro(<<"Computation of center with barycoordinate is wrong.");
				return 1;
			}
		}
	}

	//STEP 2: Test point location
	int       startCellId;
	int       targetCellId;
	hmgCoords targetCoords;
	int       containingCellId;

	//STEP 2.1: Locate a point inside a tetrahedra, triangle, then edge inside the volume mesh
	for (int cellTypeIndex = 0; cellTypeIndex < 3; ++cellTypeIndex)
	{
		startCellId = -1;
		for (int cellId = 0; cellId < this ->OutputMesh ->GetNumberOfCells(); ++cellId)
		{
			if (this ->OutputMesh ->GetCellType(cellId) == cellTypes[cellTypeIndex])
			{
				startCellId = cellId;
				break;
			}
		}

		this ->PickNeighboringCell(startCellId, 3, targetCellId);

		hmgUnstructuredGrid::ComputeCellCenter(this ->OutputMesh, targetCellId, targetCoords);

		if (this ->BarycentricCoordinates.LocatePoint(targetCoords, startCellId, containingCellId) == false)
		{
			hmgErrorMacro(<<"Search got lost.");
			return 1;
		}

		if (containingCellId != targetCellId)
		{
			hmgErrorMacro(<<"Target cell is wrong.");
			return 1;
		}
	}

	//STEP 2.2: Locate a point that is outside of the mesh domain

	//Pick a triangle on the boundary and find a bound on the other side as the target point
	vtkIdType                numCellPoints;
	vtkIdType              * cellPointIds;
	hmgCoords                faceNormal;
	hmgArray<hmgCoords, 3>   cellPoints;
	int                      tempCellId;

	startCellId = -1;
	targetCellId = -1;
	for (int cellId = 0; cellId < this ->OutputMesh ->GetNumberOfCells(); ++cellId)
	{
		if (this ->OutputMesh ->GetCellType(cellId) == VTK_TRIANGLE)
		{
			//Check if there is a tetra neighbor
			this ->OutputMesh ->GetCellPoints(cellId, this ->CellIds);
			this ->OutputMesh ->GetCellNeighbors(cellId, this ->CellIds, this ->VisitedCellIds);

			for (int index = 0; index < this ->VisitedCellIds ->GetNumberOfIds(); ++index)
			{
				tempCellId = this ->VisitedCellIds ->GetId(index);

				if(this ->OutputMesh ->GetCellType(tempCellId) == VTK_TETRA)
				{
					targetCellId = tempCellId;

					//Compute the target point coordinates as on the other side ...
					this ->OutputMesh ->GetCellPoints(cellId, numCellPoints, cellPointIds);

					for (int pointIndex = 0; pointIndex < numCellPoints; ++pointIndex)
					{
						this ->OutputMesh ->GetPoint(cellPointIds[pointIndex], cellPoints[pointIndex].GetPointer());
					}

					//Compute the unit normal, which is pointing inside the mesh ...
					vtkTriangle::ComputeNormal(cellPoints[0].GetPointer(), cellPoints[1].GetPointer(),
											    cellPoints[2].GetPointer(), faceNormal.GetPointer());

					hmgUnstructuredGrid::ComputeCellCenter(this ->OutputMesh, cellId, centerCoords);

					HMG_VSUB(targetCoords, centerCoords, faceNormal, 3);

					break;
				}
			}
		}

		if(targetCellId != -1)
		{
			break;
		}
	}

	if(targetCellId == -1)
	{
		hmgMessageMacro(<<"Did not find a cell to test point location outside the mesh");
		return 0;
	}

	//Pick a start cell key
	this ->PickNeighboringCell(targetCellId, 3, startCellId);

	if (this ->BarycentricCoordinates.LocatePoint(targetCoords, startCellId, containingCellId) == false)
	{
		hmgErrorMacro(<<"Search got lost.");
		return 1;
	}

	if (containingCellId != targetCellId)
	{
		hmgErrorMacro(<<"Target cell is wrong.");
		return 1;
	}

	return 0;
}

int testCoarsenMesh::RunTestSimplexQuality()
{
	hmgCellQuality cellQuality;
	cellQuality.Initialize();

	//STEP 1: Test with unit triangle
	hmgArray<hmgCoords, 3> unitTriangle;

	unitTriangle[0][0] = -0.5;
	unitTriangle[0][1] = -1.0 / (2.0 * sqrt(3.0));
	unitTriangle[0][2] = 0.0;

	unitTriangle[1][0] = 0.5;
	unitTriangle[1][1] = -1.0 / (2.0 * sqrt(3.0));
	unitTriangle[1][2] = 0.0;

	unitTriangle[2][0] = 0.0;
	unitTriangle[2][1] = 1.0 / sqrt(3.0);
	unitTriangle[2][2] = 0.0;

	double triangleQuality = cellQuality.ComputeTriangleQuality(unitTriangle);

	if(!HMG_SAME_TOL(triangleQuality, 1.0, 0.001))
	{
		hmgErrorMacro(<<"Triangle quality should be one.");
		return 1;
	}

	//STEP 2: Test with unit tetra
	hmgArray<hmgCoords, 4> unitTetra;

	unitTetra[0][0]     =  -0.5;
	unitTetra[0][1]     =  -1.0 / ( 2.0 * sqrt(3.0) );
	unitTetra[0][2]     =  0.0;

	unitTetra[1][0]     =  0.5;
	unitTetra[1][1]     =  -1.0 / ( 2.0 * sqrt(3.0) );
	unitTetra[1][2]     =  0.0;

	unitTetra[2][0]     =  0.0;
	unitTetra[2][1]     =  1.0 / sqrt(3.0);
	unitTetra[2][2]     =  0.0;

	unitTetra[3][0]     =  0.0;
	unitTetra[3][1]     =  0.0;
	unitTetra[3][2]     =  sqrt(2.0 / 3.0);

	double tetraQuality = cellQuality.ComputeTetraQuality(unitTetra);

	if (!HMG_SAME_TOL(tetraQuality, 1.0, 0.001))
	{
		hmgErrorMacro(<<"Tettra quality should be one.");
		return 1;
	}

	return 0;
}

int testCoarsenMesh::RunTestCoarsenMeshEdges()
{
	int errorCode = 0;

	//Make a copy of the mesh to be able to run the same test with the pure edge collapsing option
	//and then the mesh generation option
	hmgUnstructuredGrid * copyOutputMesh = hmgUnstructuredGrid::New();

	copyOutputMesh ->DeepCopy(this ->OutputMesh);

	//STEP 1: Test with pure edge collapse option
	this ->CoarsenMeshEdges.Initialize();
	this ->CoarsenMeshEdges.SetInputMesh(this ->OutputMesh);

	errorCode = this ->CoarsenMeshEdges.Execute();
	if(errorCode)
	{
		hmgErrorMacro(<<"CoarsenMesh in pure edge collapsing mode failed.");
		copyOutputMesh ->Delete();
		return errorCode;
	}

	//STEP 2: Output the coarsen mesh
	hmgMeshIO 			meshIO;
	std::stringstream   fileNameStream;
	std::string         fileName;
	fileNameStream.str("");
	fileNameStream << this ->GetFileNameInputMesh() << "_Coarse.med";
	fileName = fileNameStream.str();

#ifdef HMG_MED_IO
	if(meshIO.WriteMeshMED(fileName, this ->CoarsenMeshEdges.GetOutputMesh()) == false)
	{
		hmgMessageMacro(<<"Could not write the coarse level meshes");
		copyOutputMesh ->Delete();
		return errorCode;
	}
#endif

	copyOutputMesh ->Delete();

	return 0;
}

//#define RUN_TEST_RADIXSORT
//#define RUN_TEST_BARYCOORDS
//#define RUN_TEST_CELLQUALITY
#define RUN_TEST_COARSENMESHEDGES

int testCoarsenMesh::RunTest()
{
	if(this ->InputMesh == NULL)
	{
		hmgMessageMacro(<<"Cannot run testCoarsenMesh without a valid input mesh file.");
		return 1;
	}

	//STEP 1: Convert the quadratic and potentially non-simplicial mesh to a linear simplicial mesh
	hmgConvertQuadraticMesh convertQuadraticMesh;

	hmgUnstructuredGrid * newMesh = hmgUnstructuredGrid::New();
	this ->SetOutputMesh(newMesh);
	newMesh ->Delete();
	newMesh = NULL;
	bool quadraticCellsFound = false;

	vtkIdTypeArray * quadraticToLinearPointIdMapping = vtkIdTypeArray::New();

	if(convertQuadraticMesh.FromQuadraticToLinear(this ->InputMesh, this ->OutputMesh, quadraticCellsFound, quadraticToLinearPointIdMapping) == false)
	{
		hmgErrorMacro(<<"Could not convert input mesh from quadratic to linear");
		quadraticToLinearPointIdMapping ->Delete();
		quadraticToLinearPointIdMapping = NULL;
		return 1;
	}

	quadraticToLinearPointIdMapping ->Delete();
	quadraticToLinearPointIdMapping = NULL;

	//STEP 2: Prepare the mesh
	hmgPrepareFineMesh prepareFineMesh;
	prepareFineMesh.SetInputMesh(this ->OutputMesh);

	if(prepareFineMesh.Execute())
	{
		hmgErrorMacro(<<"Could not prepare the mesh");
		return 1;
	}

#ifdef RUN_TEST_RADIXSORT
	if(this ->RunTestRadixSort())
	{
		hmgErrorMacro(<<"Run test radix sort failed");
		return 1;
	}
#endif

#ifdef RUN_TEST_BARYCOORDS
	if(this ->RunTestBarycentricCoordinates())
	{
		hmgErrorMacro(<<"Barycentric coordinate test failed");
		return 1;
	}
#endif

#ifdef RUN_TEST_CELLQUALITY
	if(this ->RunTestSimplexQuality())
	{
		hmgErrorMacro(<<"Cell quality test failed.");
		return 1;
	}
#endif

#ifdef RUN_TEST_COARSENMESHEDGES
	if(this ->RunTestCoarsenMeshEdges())
	{
		hmgErrorMacro(<<"Coarsening mesh test failed.");
		return 1;
	}
#endif

	return 0;
}
