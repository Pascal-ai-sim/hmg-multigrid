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
// C++ Interface: hmgSwapEdge
//

#include "hmgSwapEdge.h"

#include "hmgUnstructuredGrid.h"
#include "hmgCheckMeshIntegrity.h"
#include "hmgMeshViewer.h"
#include "vtkTriangle.h"

#ifdef HMD_DEBUG_WITH_VIEWER
//#define HMG_DVISU
#endif

#ifndef NDEBUG
//1: Low
//2: Medium
//3: High
#define DEBUG_LEVEL 1
#endif

hmgSwapEdge::hmgSwapEdge()
{
	Mesh                         = NULL;
	EdgeNeighborCellIds          = vtkIdList::New();
	EdgeNeighborCellIds ->Allocate(30);
	PointIds                     = vtkIdList::New();
	PointIds ->Allocate(8);
	TriangleCellIds              = vtkIdList::New();
	TriangleCellIds ->Allocate(5);
	TetraCellIds                 = vtkIdList::New();
	TetraCellIds ->Allocate(5);
	TrianglesPointIds[0]         = vtkIdList::New();
	TrianglesPointIds[0] ->Allocate(3);
	TrianglesPointIds[1]         = vtkIdList::New();
	TrianglesPointIds[1] ->Allocate(3);
	NewTrianglePointIds          = vtkIdTypeArray::New();
	NewTrianglePointIds ->SetNumberOfComponents(3);
	NewTrianglePointIds ->SetNumberOfTuples(2);
	NewTetraPointIds             = vtkIdTypeArray::New();
	NewTetraPointIds ->SetNumberOfComponents(4);
	NewTetraPointIds ->SetNumberOfTuples(2);

	MeshViewer            = new hmgMeshViewer;

	CheckMeshIntegrity    = new hmgCheckMeshIntegrity;
}

hmgSwapEdge::~hmgSwapEdge()
{
	if(Mesh)
	{
		Mesh ->Delete();
		Mesh = NULL;
	}

	if(this ->EdgeNeighborCellIds)
	{
		this ->EdgeNeighborCellIds ->Delete();
		this ->EdgeNeighborCellIds = NULL;
	}

	if(this ->PointIds)
	{
		this ->PointIds ->Delete();
		this ->PointIds = NULL;
	}

	if(this ->TriangleCellIds)
	{
		this ->TriangleCellIds ->Delete();
		this ->TriangleCellIds = NULL;
	}

	if(this ->TetraCellIds)
	{
		this ->TetraCellIds ->Delete();
		this ->TetraCellIds = NULL;
	}

	if(this ->TrianglesPointIds[0])
	{
		this ->TrianglesPointIds[0] ->Delete();
		this ->TrianglesPointIds[0] = NULL;
		this ->TrianglesPointIds[1] ->Delete();
		this ->TrianglesPointIds[1] = NULL;
	}

	if(this ->NewTrianglePointIds)
	{
		this ->NewTrianglePointIds ->Delete();
		this ->NewTrianglePointIds = NULL;
	}

	if(this ->NewTetraPointIds)
	{
		this ->NewTetraPointIds ->Delete();
		this ->NewTetraPointIds = NULL;
	}

	if(this ->MeshViewer)
	{
		delete this ->MeshViewer;
		this ->MeshViewer = NULL;
	}

	if(this ->CheckMeshIntegrity)
	{
		delete this ->CheckMeshIntegrity;
		this ->CheckMeshIntegrity = NULL;
	}
}

void hmgSwapEdge::Initialize(hmgUnstructuredGrid * iMesh)
{
	if(this ->Mesh)
	{
		this ->Mesh ->Delete();
		this ->Mesh = NULL;
	}

	if(iMesh == NULL)
	{
		return;
	}

	this ->Mesh = iMesh;
	this ->Mesh ->Register(NULL);

	if(this ->Mesh ->GetCellLinks() == NULL)
	{
		this ->Mesh ->BuildLinks();
	}

	this ->CellQuality.Initialize(this ->Mesh);

	this ->MeshViewer ->Initialize(iMesh);

#ifndef NDEBUG
	this ->CheckMeshIntegrity ->Initialize(iMesh);
	this ->CheckMeshIntegrity ->SetMeshHasBoundaryCells(false);
	this ->CheckMeshIntegrity ->SetCheckDisconnectedPoints(false);
#endif
}

bool hmgSwapEdge::SwapBoundaryEdge(int iEdgeFirstPointId, int iEdgeSecondPointId, bool iUseDelaunayCriteria)
{
#if DEBUG_LEVEL > 2
	this ->CheckMeshIntegrity ->CheckMesh();
#endif

	//STEP 1: Find edge neighbors
	this ->PointIds ->SetNumberOfIds(2);
	this ->PointIds ->SetId(0, iEdgeFirstPointId);
	this ->PointIds ->SetId(1, iEdgeSecondPointId);

	this ->Mesh ->FindCellNeighbors(this ->PointIds, this ->EdgeNeighborCellIds);

	//STEP 2: Find point ids not on common edge
	hmgArray<int, 2> trianglesOtherPointIds;
	HMG_VSET(trianglesOtherPointIds, -1, 2);

	hmgArray<int, 2> trianglesOtherPointIndicies;
	HMG_VSET(trianglesOtherPointIndicies, -1, 2);

	this ->TriangleCellIds ->Reset();
	this ->TetraCellIds    ->Reset();

	int cellId;
	int cellType;
	int numNeighbors = this ->EdgeNeighborCellIds ->GetNumberOfIds();

	for (int index = 0; index < numNeighbors; ++index)
	{
		cellId   = this ->EdgeNeighborCellIds ->GetId(index);
		cellType = this ->Mesh ->GetCellType(cellId);

		if(cellType == VTK_LINE)
		{
			//This is a topological edge and cannot be swapped
#ifdef HMG_DVISU
			this ->MeshViewer ->DrawCellsMaxTopoDim(2);

			//Draw feature edge in red and write message
			this ->MeshViewer ->DrawEdge(iEdgeFirstPointId, iEdgeSecondPointId, HMG_RED);
			this ->MeshViewer ->DrawTextAtPoint(iEdgeFirstPointId, "Feature or 1-D Topo Edge Cannot be Swapped", HMG_RED);

			this ->MeshViewer ->OpenWindow();
			this ->MeshViewer ->Clear();
#endif
			return false;
		}
		else if(cellType == VTK_TRIANGLE)
		{
			this ->TriangleCellIds ->InsertNextId(cellId);
		}
		else if(cellType == VTK_TETRA)
		{
			this ->TetraCellIds ->InsertNextId(cellId);
		}
	}

	//If this edge is in the 1-D topological domain, a VTK_LINE should have been found
	//so there should always be two triangles to swap an edge.
	//If there is not two triangles, then this boundary swap cannot proceed (it is not
	//a general swap ... it is only meant to swap edges inside the surface mesh)
	if(this ->TriangleCellIds ->GetNumberOfIds() != 2)
	{
		return false;
	}

	HMG_ASSERT(this ->TriangleCellIds ->GetId(0) != this ->TriangleCellIds ->GetId(1));

#ifdef HMG_DVISU
	this ->MeshViewer ->DrawCellsMaxTopoDim(2);

	//Draw edge to swap
	this ->MeshViewer ->DrawEdge(iEdgeFirstPointId, iEdgeSecondPointId, HMG_BLUE);
	this ->MeshViewer ->DrawTextAtPoint(iEdgeFirstPointId, "Edge To Swap", HMG_BLUE);

	//Draw triangles to swap if they are some
	if(this ->TriangleCellIds ->GetNumberOfIds() == 2)
	{
		this ->MeshViewer ->DrawCells(this ->TriangleCellIds, HMG_ORANGE);
	}

	//Draw tetras if they are there
	if(this ->TetraCellIds ->GetNumberOfIds() == 2)
	{
		this ->MeshViewer ->DrawCells(this ->TetraCellIds, HMG_ORANGE);
	}

	this ->MeshViewer ->OpenWindow();
	this ->MeshViewer ->Clear();
#endif

	//STEP 3: Identify the other points that are not on the diagonal
	int pointId;
	for (int triIndex = 0; triIndex < 2; ++triIndex)
	{
		cellId = this ->TriangleCellIds ->GetId(triIndex);

		//Store the triangles point ids to use them after ...
		this ->Mesh ->GetCellPoints(cellId, this ->TrianglesPointIds[triIndex]);

		HMG_ASSERT(this ->TrianglesPointIds[triIndex] ->GetNumberOfIds() == 3);

		for (int pointIndex = 0; pointIndex < 3; ++pointIndex)
		{
			pointId = this ->TrianglesPointIds[triIndex] ->GetId(pointIndex);

			//Look for the tri point that is not on the common edge
			if((trianglesOtherPointIds[triIndex] == -1) && (this ->PointIds ->IsId(pointId) == -1))
			{
				trianglesOtherPointIds[triIndex]      = pointId;
				trianglesOtherPointIndicies[triIndex] = pointIndex;
				break;
			}
		}
	}

	HMG_ASSERT(trianglesOtherPointIds[0] != trianglesOtherPointIds[1]);

	//STEP 4: If there are some tetra cells, find the point that is not one of the boundary point
	vtkIdType   numCellPoints;
	vtkIdType * cellPointIds;

	int numTetras = this ->TetraCellIds ->GetNumberOfIds();

	if(numTetras != 0 && numTetras != 2)
	{
		//Currently only a 2x2 swap is programmed because with Tetgen handling the volume cells
		//will not be necessary ... this may change in the future.
		//TODO: Add general swap if necessary
		return false;
	}

	int tetraAppexPointId = -1;

	for (int tetraIndex = 0; tetraIndex < numTetras; ++tetraIndex)
	{
		cellId = this ->TetraCellIds ->GetId(tetraIndex);

		//Retrieve the cell
		this ->Mesh ->GetCellPoints(cellId, numCellPoints, cellPointIds);

		//Identify the appex point if this has not been done yet
		for (int pointIndex = 0; pointIndex < numCellPoints; ++pointIndex)
		{
			if( this ->TrianglesPointIds[0] ->IsId(cellPointIds[pointIndex]) == -1 &&
				this ->TrianglesPointIds[1] ->IsId(cellPointIds[pointIndex]) == -1 )
			{
				tetraAppexPointId = cellPointIds[pointIndex];
				break;
			}
		}
	}

	//STEP 5: Create the new cell that will exist after the swap if it is accepted
	//

	//To identify the orientation, find out when looping on the points of the first triangle which
	//of the common edge point comes first.
	hmgArray<int, 2> loopingEdgePointIds;

	int loopNextPointIndex  = (trianglesOtherPointIndicies[0]+1)%3;

	loopingEdgePointIds[0]  = this ->TrianglesPointIds[0] ->GetId(loopNextPointIndex);
	loopingEdgePointIds[1]  = iEdgeSecondPointId;
	if(loopingEdgePointIds[0] != iEdgeFirstPointId)
	{
		loopingEdgePointIds[1]  = iEdgeFirstPointId;
	}

	HMG_ASSERT(loopingEdgePointIds[0] != loopingEdgePointIds[1]);

	//For now only two tetras are supported (this is not a general swap ... to be programmed only if necessary)
	for (int index = 0; index < 2; ++index)
	{
		//Create the two triangles and the two tetras
		//First new triangle
		if (index == 0)
		{
			//Triangle point ids
			this ->NewTrianglePointIds ->SetComponent(index, 0, trianglesOtherPointIds[0]);
			this ->NewTrianglePointIds ->SetComponent(index, 1, loopingEdgePointIds[0]);
			this ->NewTrianglePointIds ->SetComponent(index, 2, trianglesOtherPointIds[1]);

			if (tetraAppexPointId != -1)
			{
				//Tetra point ids
				//Because of face orientation the first point needs to go first ...
				this ->NewTetraPointIds ->SetComponent(index, 0, tetraAppexPointId);
				this ->NewTetraPointIds ->SetComponent(index, 1, this ->NewTrianglePointIds ->GetComponent(index, 0));
				this ->NewTetraPointIds ->SetComponent(index, 2, this ->NewTrianglePointIds ->GetComponent(index, 1));
				this ->NewTetraPointIds ->SetComponent(index, 3, this ->NewTrianglePointIds ->GetComponent(index, 2));
			}
		}
		else
		{
			this ->NewTrianglePointIds ->SetComponent(index, 0, trianglesOtherPointIds[0]);
			this ->NewTrianglePointIds ->SetComponent(index, 1, trianglesOtherPointIds[1]);
			this ->NewTrianglePointIds ->SetComponent(index, 2, loopingEdgePointIds[1]);

			if (tetraAppexPointId != -1)
			{
				this ->NewTetraPointIds ->SetComponent(index, 0, tetraAppexPointId);
				this ->NewTetraPointIds ->SetComponent(index, 1, this ->NewTrianglePointIds ->GetComponent(index, 0));
				this ->NewTetraPointIds ->SetComponent(index, 2, this ->NewTrianglePointIds ->GetComponent(index, 1));
				this ->NewTetraPointIds ->SetComponent(index, 3, this ->NewTrianglePointIds ->GetComponent(index, 2));
			}
		}
	}

#if 0
#ifdef HMG_DVISU
	this ->MeshViewer ->DrawCellsMaxTopoDim(1);

	//Draw the two potential new triangles just for debugging
	this ->MeshViewer ->DrawCell(VTK_TRIANGLE, 3, this ->NewTrianglePointIds ->GetPointer(0), HMG_ORANGE);
	this ->MeshViewer ->DrawCell(VTK_TRIANGLE, 3, this ->NewTrianglePointIds ->GetPointer(3), HMG_ORANGE);

	this ->MeshViewer ->OpenWindow();
	this ->MeshViewer ->Clear();
#endif
#endif

	//STEP 6: Check if swapping is necessary and possible
	bool swappingAccepted = this ->DoesSwappingImproveQuality();

	if(swappingAccepted == false)
	{
#ifdef HMG_DVISU
		this ->MeshViewer ->DrawCellsMaxTopoDim(2);

		//Draw edge to swap
		this ->MeshViewer ->DrawEdge(iEdgeFirstPointId, iEdgeSecondPointId, HMG_RED);
		this ->MeshViewer ->DrawTextAtPoint(iEdgeFirstPointId, "Swap Rejected", HMG_RED);

		//Draw triangles to swap if they are some
		if (this ->TriangleCellIds ->GetNumberOfIds() == 2)
		{
			this ->MeshViewer ->DrawCells(this ->TriangleCellIds, HMG_ORANGE);
		}

		//Draw tetras if they are there
		if (this ->TetraCellIds ->GetNumberOfIds() == 2)
		{
			this ->MeshViewer ->DrawCells(this ->TetraCellIds, HMG_ORANGE);
		}

		this ->MeshViewer ->OpenWindow();
		this ->MeshViewer ->Clear();
#endif
		return false;
	}

	//STEP 7: Replace the old cells with the new ones
	for (int index = 0; index < 2; ++index)
	{
		//Disconnect first triangle
		cellId = this ->TriangleCellIds ->GetId(index);

		this ->Mesh ->DisconnectCell(cellId);

		//Replace it (does not modify the inverse connectivity
		//Annoyingly vtkIdTypeArray does not have a GetTuple that returns vtkIdType * !!!
		this ->Mesh ->ReplaceCell(cellId, 3, this ->NewTrianglePointIds ->GetPointer(index*3));

		//Reconnect it
		this ->Mesh ->ConnectCell(cellId);

		//If tetra, add extra point knowing that right hand side rule must be respected for the orientation of faces
		//NOTE: Tetra follows right hand run orientation, but face numbering is such that normals on faces
		//      of tetra point outside of the tetra ...
		if (tetraAppexPointId != -1)
		{
			cellId = this ->TetraCellIds ->GetId(index);

			//Disconnect
			this ->Mesh ->DisconnectCell(cellId);

			//Replace
			this ->Mesh ->ReplaceCell(cellId, 4, this ->NewTetraPointIds ->GetPointer(index*4));

			//Reconnect
			this ->Mesh ->ConnectCell(cellId);
		}
	}

#ifdef HMG_DVISU
	this ->MeshViewer ->DrawCellsMaxTopoDim(2);

	//Draw edge to swap
	this ->MeshViewer ->DrawEdge(iEdgeFirstPointId, iEdgeSecondPointId, HMG_GREEN);
	this ->MeshViewer ->DrawTextAtPoint(iEdgeFirstPointId, "Swap Accepted", HMG_GREEN);

	//Draw triangles to swap if they are some
	if (this ->TriangleCellIds ->GetNumberOfIds() == 2)
	{
		this ->MeshViewer ->DrawCells(this ->TriangleCellIds, HMG_YELLOW);
	}

	//Draw tetras if they are there
	if (tetraAppexPointId != -1)
	{
		//this ->MeshViewer ->DrawCells(this ->TetraCellIds, HMG_GREEN);
	}

	this ->MeshViewer ->OpenWindow();
	this ->MeshViewer ->Clear();
#endif

#if DEBUG_LEVEL > 0
	this ->CheckMeshIntegrity ->CheckCellIntegrity(this ->TriangleCellIds ->GetId(0));
	this ->CheckMeshIntegrity ->CheckCellIntegrity(this ->TriangleCellIds ->GetId(1));

	if( tetraAppexPointId != -1 )
	{
		this ->CheckMeshIntegrity ->CheckCellIntegrity(this ->TetraCellIds ->GetId(0));
		this ->CheckMeshIntegrity ->CheckCellIntegrity(this ->TetraCellIds ->GetId(1));
	}

#elif DEBUG_LEVEL > 2
	this ->CheckMeshIntegrity ->CheckMesh();
#endif

	return true;
}

bool hmgSwapEdge::DoesSwappingImproveQuality()
{
	//STEP 1: Compute the reference normal and set it to have a signed quality for the triangles
	hmgCoords   referenceNormal;
	vtkIdType   numCellPoints;
	vtkIdType * cellPointIds;
	hmgArray<hmgCoords, 3> trianglePointCoords;

	this ->Mesh ->GetCellPoints(this ->TriangleCellIds ->GetId(0), numCellPoints, cellPointIds);

	for (int pointIndex = 0; pointIndex < numCellPoints; ++pointIndex)
	{
		this ->Mesh ->GetPoint(cellPointIds[pointIndex], trianglePointCoords[pointIndex].GetPointer());
	}

	//Compute normal with length
	vtkTriangle::ComputeNormalDirection(trianglePointCoords[0].GetPointer(),
	                                    trianglePointCoords[1].GetPointer(),
	                                    trianglePointCoords[2].GetPointer(),
	                                    referenceNormal.GetPointer());

	this ->CellQuality.SetReferenceNormalForTriangle(referenceNormal);

	//STEP 2: Compute the minimum quality of elements before
	double quality;
	double minQualityBefore;

	minQualityBefore = this ->CellQuality.ComputeTriangleQuality(this ->TriangleCellIds ->GetId(0));

	quality          = this ->CellQuality.ComputeTriangleQuality(this ->TriangleCellIds ->GetId(1));

	if(quality < minQualityBefore)
	{
		minQualityBefore = quality;
	}

	//STEP 3: Compute the minimum quality of elements after the simulated swap
	//NOTE: Only the triangles are check because only two tetras exist ...
	double minQualityAfter = 1.0;

	for (int index = 0; index < 2; ++index)
	{
		for (int pointIndex = 0; pointIndex < 3; ++pointIndex)
		{
			this ->Mesh ->GetPoint(this ->NewTrianglePointIds ->GetComponent(index, pointIndex), trianglePointCoords[pointIndex].GetPointer());
		}

		quality = this ->CellQuality.ComputeTriangleQuality(trianglePointCoords);

		if(quality < minQualityAfter)
		{
			minQualityAfter = quality;
		}
	}

	if(minQualityAfter < minQualityBefore)
	{
		return false;
	}

	//STEP 4: Make sure none of the tetras would have a negative quality
	hmgArray<hmgCoords, 4> tetraPointCoords;

	if (this ->TetraCellIds ->GetNumberOfIds() == 2)
	{
		for (int index = 0; index < 2; ++index)
		{
			for (int pointIndex = 0; pointIndex < 4; ++pointIndex)
			{
				this ->Mesh ->GetPoint(this ->NewTetraPointIds ->GetComponent(index, pointIndex),
										tetraPointCoords[pointIndex].GetPointer());
			}

			quality = this ->CellQuality.ComputeTetraQuality(tetraPointCoords);

			if (quality < 0.001)
			{
				return false;
			}
		}
	}

	return true;
}


