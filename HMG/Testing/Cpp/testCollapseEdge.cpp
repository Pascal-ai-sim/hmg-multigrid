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

#include "testCollapseEdge.h"

#include "vtkCell.h"
#include "vtkTriangle.h"
#include "vtkTetra.h"
#include "hmgPrepareFineMesh.h"
#include "hmgConvertQuadraticMesh.h"

testCollapseEdge::testCollapseEdge(): hmgUnitTest()
{
	this ->SetTestName("testCollapseEdge");

	this ->TempCellIds = vtkIdList::New();
	this ->TempCellIds ->Allocate(20);

	this ->CellIds = vtkIdList::New();
	this ->CellIds ->Allocate(20);

	this ->PointIdsAround = vtkIdList::New();
	this ->PointIdsAround ->Allocate(30);

	this ->CellPointIds = vtkIdList::New();
	this ->CellPointIds ->Allocate(2);
	this ->CellPointIds ->SetNumberOfIds(2);
}

testCollapseEdge::~testCollapseEdge()
{
	if(this ->TempCellIds)
	{
		this ->TempCellIds ->Delete();
		this ->TempCellIds = NULL;
	}

	if(this ->CellIds)
	{
		this ->CellIds ->Delete();
		this ->CellIds = NULL;
	}

	if(this ->PointIdsAround)
	{
		this ->PointIdsAround ->Delete();
		this ->PointIdsAround = NULL;
	}

	if(this ->CellPointIds)
	{
		this ->CellPointIds ->Delete();
		this ->CellPointIds = NULL;
	}
}

bool testCollapseEdge::FindCollapsableEdge(int iMeshTopoDim, int iFirstPointTopoDim, int iSecondPointTopoDim, bool iBoundaryEdge,
		                                   int & oFirstEdgePoint, int & oSecondEdgePoint)
{
	oFirstEdgePoint  = -1;
	oSecondEdgePoint = -1;

	//Used to pass edge point ids
	this ->CellPointIds ->SetNumberOfIds(2);

	int       minTopoDimFirst = 3;
	int       minTopoDimSecond = 3;
	int       secondPointId;
	int       tempTopoDim;
	int       edgeTopoDim;

	int numPoints = this ->OutputMesh ->GetPoints() ->GetNumberOfPoints();

	for (int pointId = 0; pointId < numPoints; ++pointId)
	{
		minTopoDimFirst = this ->OutputMesh ->FindPointTopologicalDimension(pointId);

		if(minTopoDimFirst == iFirstPointTopoDim)
		{
			minTopoDimSecond = 3;

			//Found a first point of proper topo dim, so look for the second one
			//by looping over cells at this pint
			this ->OutputMesh ->FindPointIdsAround(pointId, this ->PointIdsAround);

			for (int index = 0; index < this ->PointIdsAround ->GetNumberOfIds(); ++index)
			{
				secondPointId = this ->PointIdsAround ->GetId(index);

				tempTopoDim = this ->OutputMesh ->FindPointTopologicalDimension(secondPointId);

				if(tempTopoDim == iSecondPointTopoDim)
				{
					//Reject edge if a boundary edge is required and this is not one
					if(iBoundaryEdge == true && this ->OutputMesh ->IsBoundaryEdge(pointId, secondPointId) == false)
					{
						continue;
					}

					this ->CellPointIds ->SetId(0, pointId);
					this ->CellPointIds ->SetId(1, secondPointId);

					edgeTopoDim = this ->OutputMesh ->FindMeshTopologicalDimension(this ->CellPointIds);

					if (edgeTopoDim == iMeshTopoDim)
					{
						oFirstEdgePoint = pointId;
						oSecondEdgePoint = secondPointId;
						return true;
					}
				}
			}
		}
	}

	return false;
}

bool testCollapseEdge::FindSwappableEdge(int iMeshTopoDim, int & oFirstEdgePoint, int & oSecondEdgePoint)
{
	int cellType;
	int triangleCellId = -1;
	int tempCellId = -1;
	int tetraCellId  = -1;

	vtkCell * triCell  = NULL;
	vtkCell * edgeCell = NULL;
	int       edgeCellId = -1;
	int       longestEdgeIndex = -1;
	double    edgeLength2;
	double    longestEdgeLength2;
	hmgCoords firstPointCoords;
	hmgCoords secondPointCoords;
	for (int cellId = 0; cellId < this ->OutputMesh ->GetNumberOfCells(); ++cellId)
	{
		cellType = this ->OutputMesh ->GetCellType(cellId);

		if(cellType != VTK_TRIANGLE )
		{
			continue;
		}

		triangleCellId = cellId;

		//If iMeshTopoDim == 3, check if the triangle has a tetra neighbor
		this ->OutputMesh ->GetCellPoints(triangleCellId, this ->CellPointIds);

		this ->OutputMesh ->GetCellNeighbors(triangleCellId, this ->CellPointIds, this ->TempCellIds);

		tetraCellId = -1;
		for (int index = 0; index < this ->TempCellIds ->GetNumberOfIds(); ++index)
		{
			tempCellId = this ->TempCellIds ->GetId(index);

			if(this ->OutputMesh ->GetCellType(tempCellId) == VTK_TETRA)
			{
				tetraCellId = tempCellId;
				break;
			}
		}

		if( (tetraCellId == -1 && iMeshTopoDim == 3) ||
			(tetraCellId != -1 && iMeshTopoDim == 2)   )
		{
			continue;
		}

		//Pick the longest edge that is not a topological edge
		triCell = this ->OutputMesh ->GetCell(triangleCellId);

		longestEdgeIndex  = -1;
		longestEdgeLength2 = 0.0;
		for (int edgeIndex = 0; edgeIndex < triCell ->GetNumberOfEdges(); ++edgeIndex)
		{
			edgeCell = triCell ->GetEdge(edgeIndex);

			this ->OutputMesh ->GetPoint(edgeCell ->GetPointId(0), firstPointCoords.GetPointer());
			this ->OutputMesh ->GetPoint(edgeCell ->GetPointId(1), secondPointCoords.GetPointer());

			HMG_VDISTSQRD(edgeLength2, firstPointCoords, secondPointCoords, 3);

			if(edgeLength2 > longestEdgeLength2)
			{
				longestEdgeLength2 = edgeLength2;
				longestEdgeIndex   = edgeIndex;
			}
		}

		edgeCell = triCell ->GetEdge(longestEdgeIndex);

		if(this ->OutputMesh ->IsCellInMesh(edgeCell ->GetPointIds(), edgeCellId) == false)
		{
			oFirstEdgePoint  = edgeCell ->GetPointId(0);
			oSecondEdgePoint = edgeCell ->GetPointId(1);
			return true;
		}
	}

	return false;
}

int testCollapseEdge::RunTestEdgeCollapsing()
{
	struct testEdgeType
	{
		int MeshTopoDim;
		bool BoundaryEdge;
		int FirstPointTopoDim;
		int SecondPointTopoDim;
		int NumTestsToDo;
		int NumTestsDone;
	};

	//Tests to do
	//NOTE: Note all possibilities are covered, but this will do for now!!!
	const int numTests = 7;
	testEdgeType testEdgeTypes[numTests];

	//3D
	testEdgeTypes[0].MeshTopoDim = 3;
	testEdgeTypes[0].BoundaryEdge = false;
	testEdgeTypes[0].FirstPointTopoDim = 3;
	testEdgeTypes[0].SecondPointTopoDim = 3;
	testEdgeTypes[0].NumTestsToDo = 1;
	testEdgeTypes[0].NumTestsDone = 0;

	testEdgeTypes[1].MeshTopoDim = 3;
	testEdgeTypes[1].BoundaryEdge = true;
	testEdgeTypes[1].FirstPointTopoDim = 2;
	testEdgeTypes[1].SecondPointTopoDim = 2;
	testEdgeTypes[1].NumTestsToDo = 1;
	testEdgeTypes[1].NumTestsDone = 0;

	testEdgeTypes[2].MeshTopoDim = 3;
	testEdgeTypes[2].BoundaryEdge = true;
	testEdgeTypes[2].FirstPointTopoDim = 1;
	testEdgeTypes[2].SecondPointTopoDim = 1;
	testEdgeTypes[2].NumTestsToDo = 1;
	testEdgeTypes[2].NumTestsDone = 0;

	testEdgeTypes[3].MeshTopoDim = 3;
	testEdgeTypes[3].BoundaryEdge = false;
	testEdgeTypes[3].FirstPointTopoDim = 3;
	testEdgeTypes[3].SecondPointTopoDim = 2;
	testEdgeTypes[3].NumTestsToDo = 1;
	testEdgeTypes[3].NumTestsDone = 0;

	testEdgeTypes[4].MeshTopoDim = 3;
	testEdgeTypes[4].BoundaryEdge = false;
	testEdgeTypes[4].FirstPointTopoDim = 3;
	testEdgeTypes[4].SecondPointTopoDim = 1;
	testEdgeTypes[4].NumTestsToDo = 1;
	testEdgeTypes[4].NumTestsDone = 0;

	//2D
	testEdgeTypes[5].MeshTopoDim = 2;
	testEdgeTypes[5].BoundaryEdge = false;
	testEdgeTypes[5].FirstPointTopoDim = 2;
	testEdgeTypes[5].SecondPointTopoDim = 1;
	testEdgeTypes[5].NumTestsToDo = 1;
	testEdgeTypes[5].NumTestsDone = 0;

	//1D
	testEdgeTypes[6].MeshTopoDim = 1;
	testEdgeTypes[6].BoundaryEdge = false;
	testEdgeTypes[6].FirstPointTopoDim = 1;
	testEdgeTypes[6].SecondPointTopoDim = 1;
	testEdgeTypes[6].NumTestsToDo = 1;
	testEdgeTypes[6].NumTestsDone = 0;

	this ->CollapseEdge.Initialize(this ->OutputMesh);

	int  firstEdgePointId;
	int  secondEdgePointId;

	for (int testIndex = 0; testIndex < numTests; ++testIndex)
	{
		//NOTE: for now FindCollapseEdge will return the first one available, so if one edge is not
		//      found there is no point trying a second time ...
		this ->FindCollapsableEdge(testEdgeTypes[testIndex].MeshTopoDim, testEdgeTypes[testIndex].FirstPointTopoDim,
									testEdgeTypes[testIndex].SecondPointTopoDim, testEdgeTypes[testIndex].BoundaryEdge,
									firstEdgePointId, secondEdgePointId);

		//Test does not necessarily succeed because edge may not be collapsible ...
		//Useful for visual debugging anyway ...
		this ->CollapseEdge.Collapse(firstEdgePointId, secondEdgePointId);

		testEdgeTypes[testIndex].NumTestsDone++;
	}

	return 0;
}

int testCollapseEdge::RunTestEdgeSwapping()
{
	this ->SwapEdge.Initialize(this ->OutputMesh);

	int  firstEdgePointId;
	int  secondEdgePointId;

	//Pick a long edge to make sure it is swappable
	if (this ->FindSwappableEdge(3, firstEdgePointId, secondEdgePointId))
	{
		this ->SwapEdge.SwapBoundaryEdge(firstEdgePointId, secondEdgePointId);
	}

	if (this ->FindSwappableEdge(2, firstEdgePointId, secondEdgePointId))
	{
		this ->SwapEdge.SwapBoundaryEdge(firstEdgePointId, secondEdgePointId);
	}

	//test
	if (this ->FindCollapsableEdge(3, 2, 2, true, firstEdgePointId, secondEdgePointId))
	{
		this ->SwapEdge.SwapBoundaryEdge(firstEdgePointId, secondEdgePointId);
	}

	//test
	if (this ->FindCollapsableEdge(3, 1, 2, true, firstEdgePointId, secondEdgePointId))
	{
		this ->SwapEdge.SwapBoundaryEdge(firstEdgePointId, secondEdgePointId);
	}

	//test
	if (this ->FindCollapsableEdge(3, 1, 1, true, firstEdgePointId, secondEdgePointId))
	{
		this ->SwapEdge.SwapBoundaryEdge(firstEdgePointId, secondEdgePointId);
	}

	//test
	if (this ->FindCollapsableEdge(2, 2, 1, true, firstEdgePointId, secondEdgePointId))
	{
		this ->SwapEdge.SwapBoundaryEdge(firstEdgePointId, secondEdgePointId);
	}

	return 0;
}

#define HMG_TEST_EDGE_SWAP

int testCollapseEdge::RunTest()
{
	//TODO Test this fully with the 3-D, 2-D, 1-D mesh and some others
	if(this ->InputMesh == NULL)
	{
		hmgMessageMacro(<<"Cannot run testCollapseEdge without a valid input mesh file.");
		return 1;
	}

	//STEP 1: Prepare the mesh
	hmgPrepareFineMesh prepareFineMesh;
	prepareFineMesh.SetInputMesh(this ->InputMesh);

	if(prepareFineMesh.Execute())
	{
		hmgErrorMacro(<<"Could not prepare the mesh");
		return 1;
	}

	//STEP 2: Convert the quadratic and potentially non-simplicial mesh to a linear simplicial mesh
	hmgConvertQuadraticMesh convertQuadraticMesh;

	hmgUnstructuredGrid * newMesh = hmgUnstructuredGrid::New();
	this ->SetOutputMesh(newMesh);
	newMesh ->Delete();
	newMesh = NULL;
	bool quadraticCellFound = false;

	vtkIdTypeArray * quadraticToLinearPointIdMapping = vtkIdTypeArray::New();

	if(convertQuadraticMesh.FromQuadraticToLinear(this ->InputMesh, this ->OutputMesh, quadraticCellFound, quadraticToLinearPointIdMapping) == false)
	{
		hmgErrorMacro(<<"Could not convert input mesh from quadratic to linear");
		quadraticToLinearPointIdMapping ->Delete();
		quadraticToLinearPointIdMapping = NULL;
		return 1;
	}

	quadraticToLinearPointIdMapping ->Delete();
	quadraticToLinearPointIdMapping = NULL;

	if(this ->RunTestEdgeCollapsing() != 0)
	{
		hmgErrorMacro(<<"Edge collapsing test failed.");
		return 1;
	}

#ifdef HMG_TEST_EDGE_SWAP
	if(this ->RunTestEdgeSwapping() != 0)
	{
		hmgErrorMacro(<<"Edge swapping test failed.");
		return 1;
	}
#endif

	return 0;
}
