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
// C++ Interface: hmgUnstructuredGrid
//

#include "hmgUnstructuredGrid.h"

#include <cstdio>
#include <string>
#include <sstream>
#include "vtkIdList.h"
#include "vtkCellType.h"
#include "vtkCellLinks.h"
#include "vtkPointData.h"
#include "vtkCellData.h"
#include "vtkPoints.h"
#include "vtkUnsignedShortArray.h"
#include "vtkDataArray.h"
#include "vtkIdTypeArray.h"
#include "vtkCellArray.h"
#include "vtkDoubleArray.h"
#include "vtkSetGet.h"
#include "vtkObjectFactory.h"
#ifndef NDEBUG
#include "hmgCheckMeshIntegrity.h"
#endif

#include "hmgMeshViewer.h"

#include "hmgSortArray.h"

#define HMG_POINT_DELETED     '1'
#define HMG_POINT_NOT_DELETED '0'

vtkStandardNewMacro(hmgUnstructuredGrid);

hmgUnstructuredGrid::hmgUnstructuredGrid(): vtkUnstructuredGrid()
{
	NumUsedPoints = 0;
	NumDeletedPoints = 0;
	NumUsedCells   = 0;
	TempCellIds = vtkIdList::New();
	TempCellIds ->Allocate(40);
	TempCellIdsTwo = vtkIdList::New();
	TempCellIdsTwo ->Allocate(40);
	CellPointIds = vtkIdList::New();
	CellPointIds ->Allocate(20);

	PointsDeletedMarker              = NULL;
	PointsDeletedMarkerName          = "PointsDeletedMarkerData";
	RecyclePointIds                  = NULL;
	RecyclePointIdsName              = "RecyclePointIds";

	std::string       tempName = "RecycleCellIds_";

	for (int index = 0; index <= HMG_MAX_ELEMENT_NUM_POINTS; ++index)
	{
		std::stringstream ss;
		ss << tempName << index;
		this ->RecycleCellIds[index] = NULL;
		RecycleCellIdsNames[index]   = ss.str();
	}

	PointsLinksMaxSize     = NULL;
	PointsLinksMaxSizeName = "PointsLinksMaxSize";

	LinksOverallocatFactor = 2;

	CheckMeshIntegrity     = NULL;

#ifndef NDEBUG
	CheckMeshIntegrity     = new hmgCheckMeshIntegrity;
#endif

	this ->Initialize();
}

hmgUnstructuredGrid::~hmgUnstructuredGrid()
{
	this ->Initialize();

	if(TempCellIds)
	{
		TempCellIds ->Delete();
		TempCellIds = NULL;
	}

	if(TempCellIdsTwo)
	{
		TempCellIdsTwo ->Delete();
		TempCellIdsTwo = NULL;
	}

	if(CellPointIds)
	{
		CellPointIds ->Delete();
		CellPointIds = NULL;
	}

#ifndef NDEBUG
	if(this ->CheckMeshIntegrity)
	{
		delete this ->CheckMeshIntegrity;
		this ->CheckMeshIntegrity = NULL;
	}
#endif
}

void hmgUnstructuredGrid::PrintSelf(ostream& os, vtkIndent indent)
{
    os << indent << "Number Of vtk Points: "    << this->GetNumberOfPoints() << endl;
    os << indent << "Number of vtk Cells: "     << this ->GetNumberOfCells() << endl;

    if(this ->GetNumberOfPoints() < 50)
    {
    	//Print points
    	hmgCoords pointCoords;

	    for (int pointId = 0; pointId < this ->GetNumberOfPoints(); ++pointId)
	    {
	    	os << indent << "PointId : " << pointId << " : ";

	    	this ->GetPoint(pointId, pointCoords.GetPointer());

	    	for (int coordIndex = 0; coordIndex < 3; ++coordIndex)
			{
				os << indent << pointCoords[coordIndex] << " ";
			}

	    	os << indent << endl;
	    }

	    //Print cells
	    vtkIdType   numCellPoints;
	    vtkIdType * cellPointIds = NULL;

	    for (int cellId = 0; cellId < this ->GetNumberOfCells(); ++cellId)
		{
			if(this ->GetCellType(cellId) == VTK_EMPTY_CELL)
			{
				continue;
			}

			os << indent << "Cell Id " << cellId << " : ";

			this ->GetCellPoints(cellId, numCellPoints, cellPointIds);

			for (int pointIndex = 0; pointIndex < numCellPoints; ++pointIndex)
			{
				os << indent << cellPointIds[pointIndex] << ", ";
			}

			os << indent << endl;
		}
    }
}

void hmgUnstructuredGrid::Initialize()
{
	this ->FreeDeletedPoints();
	this ->FreeDeletedCells();

	//Set reasonnable default
	Dim                       = 3;
	PointGlobalIdsDataName    = "PointGlobalIdsDataName";
	CoordinateNames           = "CoordNames";
	CoordinateUnit            = "CoordUnits";
	CoordinateType            = 0;
	ElementsGlobalIdsDataName = "ElementsGlobalIdsDataName";
	MeshName                  = "MeshName";
	MeshDescription           = "MeshDescription";

	vtkUnstructuredGrid::Initialize();

	this ->NumUsedPoints = this ->GetNumberOfPoints();
	this ->NumDeletedPoints = 0;
	this ->NumUsedCells  = this ->GetNumberOfCells();
}

void hmgUnstructuredGrid::Initialize(vtkUnstructuredGrid * iMesh)
{
	hmgErrorMacro(<<"Verify if this is the logic that you want");

	vtkUnstructuredGrid::DeepCopy(iMesh);

	hmgUnstructuredGrid::BuildLinks();

	//TODO Decide what method would best inlined
}

void hmgUnstructuredGrid::Initialize(hmgUnstructuredGrid * iMesh)
{
	hmgUnstructuredGrid::Initialize((vtkUnstructuredGrid *) iMesh);

	//Copy the rest of the info
	this ->Dim             = iMesh ->Dim;
	this ->CoordinateNames = iMesh->CoordinateNames;
	this ->CoordinateUnit  = iMesh->CoordinateUnit;
	this ->CoordinateType  = iMesh->CoordinateType;
	this ->MeshName        = iMesh->MeshName;
	this ->MeshDescription = iMesh->MeshDescription;
}

void hmgUnstructuredGrid::BuildLinks()
{
	this ->BuildDeletedPoints();

	this ->BuildDeletedCells();

	this ->RemoveEmptyCellsFromCellLinks();

	HMG_ASSERT((this ->NumUsedPoints + this ->NumDeletedPoints) == this ->GetNumberOfPoints());
}

void hmgUnstructuredGrid::DeepCopy(hmgUnstructuredGrid * iCopyFromMesh)
{
	//TODO: Remove some of the checks ...
#ifndef NDEBUG
	this ->CheckMeshIntegrity ->Initialize(iCopyFromMesh);
	this ->CheckMeshIntegrity ->SetMeshHasBoundaryCells(false);
	this ->CheckMeshIntegrity ->CheckMesh();
#endif

	//STEP 1: Initialize the mesh before copying ...
	hmgUnstructuredGrid::Initialize();

	//STEP 2: Copy the points and the cells and the point and cell data
	vtkUnstructuredGrid::DeepCopy(iCopyFromMesh);

#ifndef NDEBUG
	HMG_ASSERT(this ->GetNumberOfCells() == iCopyFromMesh ->GetNumberOfCells());
	HMG_ASSERT(this ->GetNumberOfPoints() == iCopyFromMesh ->GetNumberOfPoints());

	//Make sure that the cell types match (bug hunting)
	int cellType;
	int copyCellType;
	for (int cellId = 0; cellId < this ->GetNumberOfCells(); ++cellId)
	{
		cellType     = this ->GetCellType(cellId);
		copyCellType = this ->GetCellType(cellId);

		HMG_ASSERT(cellType == copyCellType);
	}
#endif

	//STEP 3: Initialize to build the deleted points and deleted cells info ...
	hmgUnstructuredGrid::BuildLinks();

	//STEP 4: Copy info
	this ->CopyMeshInfoFrom(iCopyFromMesh);

#ifndef NDEBUG
	//Check if the cell connectivity has been properly copied (bug hunting ...)
	for (int cellId = 0; cellId < this ->GetNumberOfCells(); ++cellId)
	{
		int cellType     = this ->GetCellType(cellId);
		int cellTypeCopy = iCopyFromMesh ->GetCellType(cellId);

		HMG_ASSERT(cellType == cellTypeCopy);

		if(this ->IsCellDeleted(cellId))
		{
			continue;
		}

		vtkIdType numCellPoints;
		vtkIdType * cellPointIds;

		this ->GetCellPoints(cellId, numCellPoints, cellPointIds);

		vtkIdType   numCellPointsCopy;
		vtkIdType * cellPointIdsCopy;

		iCopyFromMesh ->GetCellPoints(cellId, numCellPointsCopy, cellPointIdsCopy);

		HMG_ASSERT(numCellPoints == numCellPointsCopy);

		for (int pointIndex = 0; pointIndex < numCellPointsCopy; ++pointIndex)
		{
			if(cellPointIds[pointIndex] != cellPointIdsCopy[pointIndex])
			{
				hmgErrorMacro(<<"Cell point ids do not match with copy after DeepCopy from vtk");
			}
		}
	}

	this ->CheckMeshIntegrity ->Initialize(this);
	this ->CheckMeshIntegrity ->SetMeshHasBoundaryCells(false);
	this ->CheckMeshIntegrity ->CheckMesh();
#endif

#ifndef NDEBUG
	HMG_ASSERT(this ->GetNumberOfUsedPoints() == iCopyFromMesh ->GetNumberOfUsedPoints());

	//Just to make it easy to see in the debugger
	HMG_ASSERT(this ->GetNumberOfUsedPoints() == iCopyFromMesh ->GetNumberOfUsedPoints());
	HMG_ASSERT(this ->GetNumberOfDeletedPoints() == iCopyFromMesh ->GetNumberOfDeletedPoints());
	HMG_ASSERT(this ->GetNumberOfCells()         == iCopyFromMesh ->GetNumberOfCells());

	int numPoints = this ->GetPoints() ->GetNumberOfPoints();
	for (int pointId = 0; pointId < numPoints; ++pointId)
	{
		if(this ->IsPointDeleted(pointId) != iCopyFromMesh ->IsPointDeleted(pointId))
		{
			hmgErrorMacro(<<"Deleted point marker inconsistency after DeepCopy");
		}
	}

	//Verify the deleted cells
	HMG_ASSERT(this ->GetNumberOfUsedCells() == iCopyFromMesh ->GetNumberOfUsedCells());

	int numCells = this ->GetNumberOfCells();
	for (int cellId = 0; cellId < numCells; ++cellId)
	{
		if(this ->IsCellDeleted(cellId) != iCopyFromMesh ->IsCellDeleted(cellId))
		{
			hmgErrorMacro(<<"Deleted cells marker inconsistency after DeepCopy");
		}
	}
#endif
}

void hmgUnstructuredGrid::RemoveEmptyCellsFromCellLinks()
{
	HMG_ASSERT(this ->GetCellLinks() != NULL);

	//This is purely to circumvent a vtk bug.
	//If no VTK_EMPTY_CELL exist in a vtkUnstructuredGrid, then the inverse connectivity (CellLinks) is properly
	//built.
	//Deleting cells after having called vtkUnstructuredGrid::BuildLinks is fine, but if the inverse connectivity is removed
	//and rebuilt after some cells have been marked VTK_EMPTY_CELL, then these empty cells will be
	//present in the inverse connectivity!!!
	//
	int numCells = this ->GetNumberOfCells();

	for (int cellId = 0; cellId < numCells; ++cellId)
	{
		if(this ->GetCellType(cellId) == VTK_EMPTY_CELL)
		{
			this ->DisconnectCell(cellId);
		}
	}
}

int hmgUnstructuredGrid::GetNumberOfUsedPoints()
{
	HMG_ASSERT((this ->NumUsedPoints + this ->NumDeletedPoints) == this ->GetNumberOfPoints());

	return this ->NumUsedPoints;
}

void hmgUnstructuredGrid::CopyToCompactMesh(hmgUnstructuredGrid * oCompactMesh, vtkIdTypeArray * oPointIdMapping)
{
#ifndef NDEBUG
	this ->CheckMeshIntegrity ->CheckMesh();
#endif

	oCompactMesh ->Initialize();

	//STEP 1: Allocate space for points
	int numCompactPoints = this ->GetNumberOfUsedPoints();
	int numMaxPoints = this ->GetNumberOfPoints();

#ifndef NDEBUG
	//TODO: Remove when bug corrected
	int numUsedPoints = 0;
	int numDeletedPoints = 0;
	for (int pointId = 0; pointId < numMaxPoints; ++pointId)
	{
		if(this ->IsPointDeleted(pointId))
		{
			HMG_ASSERT(this ->GetCellLinks() ->GetNcells(pointId) == 0);
			++numDeletedPoints;
		}
		else
		{
			HMG_ASSERT(this ->GetCellLinks() ->GetNcells(pointId) != 0);
			++numUsedPoints;
		}
	}

	HMG_ASSERT((numUsedPoints + numDeletedPoints) == numMaxPoints);
	HMG_ASSERT(numUsedPoints == numCompactPoints);
#endif

	vtkPoints * compactPoints = vtkPoints::New();
	compactPoints ->Allocate(numCompactPoints, 0.1*numCompactPoints);
	compactPoints ->SetNumberOfPoints(numCompactPoints);

	oPointIdMapping ->Allocate(numMaxPoints, 0.1 * numMaxPoints);
	oPointIdMapping ->SetNumberOfValues(numMaxPoints);

	//STEP 2: Copy points and set the point id mapping
	hmgCoords pointCoords;

	int compactPointId = 0;

	for (int pointId = 0; pointId < numMaxPoints; ++pointId)
	{
		if(this ->IsPointDeleted(pointId) == false)
		{
			//Copy that point
			HMG_ASSERT2(compactPointId >= 0, compactPointId < numCompactPoints);

			compactPoints  ->SetPoint(compactPointId, this ->GetPoint(pointId));

			oPointIdMapping ->SetValue(pointId, compactPointId);

			//Increment count
			++compactPointId;
		}
		else
		{
			oPointIdMapping ->SetValue(pointId, -1);
		}
	}

	oCompactMesh ->SetPoints(compactPoints);

	//STEP 3: Allocate space for cells and copy them
	vtkIdType   numCellPoints;
	vtkIdType * cellPointIds;

	int totalNumberOfElements       = 0;
	int totalNumberOfElementsPoints = 0;

	int numCells = this ->GetNumberOfCells();

	vtkIdTypeArray * cellIdMapping = vtkIdTypeArray::New();
	cellIdMapping ->Allocate(numCells, 0.1 * numCells);

	int compactCellId = 0;
	for (int cellId = 0; cellId < numCells; ++cellId)
	{
		if (this ->IsCellDeleted(cellId) == false)
		{
			cellIdMapping ->SetValue(cellId, compactCellId);

			this ->GetCellPoints(cellId, numCellPoints, cellPointIds);

			++totalNumberOfElements;
			totalNumberOfElementsPoints += (numCellPoints + 1);
		}
		else
		{
			cellIdMapping ->SetValue(cellId, -1);
		}
	}

	vtkUnsignedCharArray * cellTypes         = vtkUnsignedCharArray::New();
	vtkIdTypeArray       * cellLocations     = vtkIdTypeArray::New();
	vtkCellArray         * cellsArray        = vtkCellArray::New();
	vtkIdTypeArray       * cellsPointIds     = vtkIdTypeArray::New();

	cellTypes     ->Allocate(totalNumberOfElements, 0.1 * totalNumberOfElements);
	cellTypes     ->SetNumberOfValues(totalNumberOfElements);

	cellLocations ->Allocate(totalNumberOfElements, 0.1 * totalNumberOfElements);
	cellLocations ->SetNumberOfValues(totalNumberOfElements);
	//cells is not allocated because the SetCells method is used ...
	cellsPointIds ->Allocate(totalNumberOfElementsPoints, 0.1 * totalNumberOfElementsPoints);
	cellsPointIds ->SetNumberOfValues(totalNumberOfElementsPoints);

	int cellType;
	int cellLoc   = 0;
	int cellCompactId = 0;
	for (int cellId = 0; cellId < numCells; ++cellId)
	{
		if(this ->IsCellDeleted(cellId) == true)
		{
			continue;
		}

		this ->GetCellPoints(cellId, numCellPoints, cellPointIds);

		cellType = this ->GetCellType(cellId);

		cellTypes     ->SetValue(cellCompactId, cellType);
		cellLocations ->SetValue(cellCompactId, cellLoc);

		cellsPointIds ->SetValue(cellLoc, numCellPoints);

		for (int pointIndex = 0; pointIndex < numCellPoints; ++pointIndex)
		{
			compactPointId = oPointIdMapping ->GetValue(cellPointIds[pointIndex]);
			HMG_ASSERT2(compactPointId >= 0, compactPointId < numCompactPoints);

			cellsPointIds ->SetValue(cellLoc+1+pointIndex, compactPointId);
		}

		HMG_ASSERT(cellsPointIds ->GetValue(cellLoc) == numCellPoints);

		cellLoc += numCellPoints + 1;
		++cellCompactId;
	}

	cellsArray   ->SetCells(totalNumberOfElements, cellsPointIds);
	oCompactMesh ->SetCells(cellTypes, cellLocations, cellsArray);

	//STEP 4: Copy the point data and remove the point id mapping if it is not stored
	//        Deep copy cannot be used because arrays are no longer of the same size
	vtkPointData * pointData        = this ->GetPointData();
	vtkPointData * compactPointData = oCompactMesh ->GetPointData();

	int numPointDataArrays = pointData ->GetNumberOfArrays();

	compactPointData ->AllocateArrays(numPointDataArrays);

	vtkDataArray * data;
	vtkDataArray * compactData;

	for (int arrayIndex = 0; arrayIndex < numPointDataArrays; ++arrayIndex)
	{
		data = pointData ->GetArray(arrayIndex);

		//Create a new data of the same type
		compactData = data ->NewInstance();

		//Copy the name
		compactData ->SetName(data ->GetName());

		//Copy the value one by one
		//Deep copy cannot be used because delete point ids need to be skipped
		compactData ->SetNumberOfComponents(data ->GetNumberOfComponents());
		compactData ->SetNumberOfTuples(numCompactPoints);

		for (int pointId = 0; pointId < numMaxPoints; ++pointId)
		{
			compactPointId = oPointIdMapping ->GetValue(pointId);

			//Skip deleted points
			if(compactPointId == -1)
			{
				continue;
			}

			compactData ->SetTuple(compactPointId, data ->GetTuple(pointId));
		}

		compactPointData ->AddArray(compactData);
	}

	//STEP 5: Copy cell data ...
	vtkCellData * cellData        = this ->GetCellData();
	vtkCellData * compactCellData = oCompactMesh ->GetCellData();

	int numCellDataArrays = cellData ->GetNumberOfArrays();

	compactCellData ->AllocateArrays(numCellDataArrays);

	int numCompactCells = oCompactMesh ->GetNumberOfCells();

	for (int arrayIndex = 0; arrayIndex < numCellDataArrays; ++arrayIndex)
	{
		data = cellData ->GetArray(arrayIndex);

		//Create a new data of the same type
		compactData = data ->NewInstance();

		//Copy the name
		compactData ->SetName(data ->GetName());

		//Copy the value one by one
		//Deep copy cannot be used because delete point ids need to be skipped
		compactData ->SetNumberOfComponents(data ->GetNumberOfComponents());
		compactData ->SetNumberOfTuples(numCompactCells);

		for (int cellId = 0; cellId < numCells; ++cellId)
		{
			compactCellId = cellIdMapping ->GetValue(cellId);

			//skip deleted cells
			if(compactCellId == -1)
			{
				continue;
			}

			HMG_ASSERT2(compactCellId >= 0, compactCellId < compactData ->GetNumberOfTuples());
			compactData ->SetTuple(compactCellId, data ->GetTuple(cellId));
		}

		compactCellData ->AddArray(compactData);
	}

	compactPoints  ->Delete();
	cellIdMapping  ->Delete();
	cellTypes      ->Delete();
	cellLocations  ->Delete();
	cellsArray     ->Delete();
	cellsPointIds  ->Delete();

	oCompactMesh ->BuildLinks();

	//Copy info ...
	oCompactMesh ->CopyMeshInfoFrom(this);

	HMG_ASSERT(this ->GetNumberOfUsedPoints() == oCompactMesh ->GetNumberOfUsedPoints());
	HMG_ASSERT(this ->GetNumberOfUsedCells()  == oCompactMesh ->GetNumberOfUsedCells());

#if 0
	hmgMeshViewer meshViewer;

	meshViewer.Initialize(oCompactMesh);

	meshViewer.DrawCellsMaxTopoDim(2);
	meshViewer.DrawTextAtPoint(0, "Compact Mesh After Construction", HMG_RED);
	meshViewer.OpenWindow();
	meshViewer.Clear();
#endif

#ifndef NDEBUG
	//TODO: Remove when done ...Make sure that the marking of deleted point has been properly copied (bug hunting)
	vtkUnsignedCharArray * compactPointMarker = vtkUnsignedCharArray::SafeDownCast(oCompactMesh ->GetPointData() ->GetArray(this ->PointsDeletedMarkerName.c_str()));

	for (int pointId = 0; pointId < numMaxPoints; ++pointId)
	{
		compactPointId = oPointIdMapping ->GetValue(pointId);

		if(compactPointId != -1 && (this ->PointsDeletedMarker ->GetValue(pointId) != compactPointMarker ->GetValue(compactPointId)))
		{
			hmgErrorMacro(<<"Point marker not properly copied when compacting the mesh.");
		}
		else if(compactPointId == -1 && this ->IsPointDeleted(pointId) == false)
		{
			hmgErrorMacro(<<"Point should be marked deleted");
		}
	}
#endif

#ifndef NDEBUG

	//No point should be marked as deleted or be disconnected in the compact mesh
	oCompactMesh ->vtkUnstructuredGrid::BuildLinks();

	vtkCellLinks * compactCellLinks = oCompactMesh ->GetCellLinks();

	for (int compactPointId = 0; compactPointId < oCompactMesh ->GetNumberOfPoints(); ++compactPointId)
	{
		if(oCompactMesh ->IsPointDeleted(compactPointId) == true)
		{
			hmgErrorMacro(<<"No point should be marked as deleted in the compact mesh.");
		}

		if (compactCellLinks ->GetNcells(compactPointId) == 0)
		{
#if 1
			hmgMeshViewer meshViewer;

			meshViewer.Initialize(oCompactMesh);

			meshViewer.DrawCellsMaxTopoDim(2);
			meshViewer.DrawTextAtPoint(compactPointId, "Point is disconnected from the mesh", HMG_RED);
			meshViewer.DrawPoint(compactPointId, HMG_RED);
			meshViewer.OpenWindow();
			meshViewer.Clear();
#endif
			hmgErrorMacro(<<"Point should not be disconnected from the mesh in compact mesh.");
		}
	}

	//No cells should be marked as deleted in the compact mesh
	for (int compactCellId = 0; compactCellId < oCompactMesh ->GetNumberOfCells(); ++compactCellId)
	{
		if(oCompactMesh ->IsCellDeleted(compactCellId) == true)
		{
			hmgErrorMacro(<<"No cells should be marked as deleted in the compact mesh .");
		}
	}

	this ->CheckMeshIntegrity ->Initialize(oCompactMesh);
	this ->CheckMeshIntegrity ->SetCheckDisconnectedPoints(true);
	this ->CheckMeshIntegrity ->CheckMesh();
	this ->CheckMeshIntegrity ->Initialize(this);
#endif
}

void hmgUnstructuredGrid::BuildDeletedPoints()
{
	if(this ->RecyclePointIds)
	{
		return;
	}

	int numPoints = this ->GetNumberOfPoints();

	//Try to recover marker for deleted points
	this ->PointsDeletedMarker = vtkUnsignedCharArray::SafeDownCast(this ->GetPointData() ->GetArray(this ->PointsDeletedMarkerName.c_str()));

	if(this ->PointsDeletedMarker)
	{
		this ->GetPointData() ->RemoveArray(this ->PointsDeletedMarkerName.c_str());
		this ->PointsDeletedMarker = NULL;
	}

	//Allocate storage for marking deleted points
	this ->PointsDeletedMarker = vtkUnsignedCharArray::New();
	this ->PointsDeletedMarker   ->Allocate(1.1 * numPoints, 0.1 * numPoints);
	this ->PointsDeletedMarker   ->Resize(numPoints);
	this ->PointsDeletedMarker   ->SetName(this ->PointsDeletedMarkerName.c_str());
	this ->GetPointData()        ->AddArray(this ->PointsDeletedMarker);

	//Allocate storage for points to recycle. This one is not stored on the mesh because it is
	//not of size equal to the number of mesh points
	this ->RecyclePointIds = vtkIdTypeArray::New();
	this ->RecyclePointIds ->Allocate(0.1 * numPoints);
	this ->RecyclePointIds ->Resize(0);
	this ->RecyclePointIds ->SetName(this ->RecyclePointIdsName.c_str());

	//Allocate storage to know the maximum number of links per point
	this ->PointsLinksMaxSize = vtkUnsignedShortArray::New();
	this ->PointsLinksMaxSize ->Allocate(numPoints, 0.1 * numPoints);
	this ->PointsLinksMaxSize ->Resize(numPoints);
	this ->PointsLinksMaxSize ->SetName(this ->PointsLinksMaxSizeName.c_str());
	this ->GetPointData() ->AddArray(this ->PointsLinksMaxSize);

	if (this ->GetCellLinks() == NULL)
	{
		vtkUnstructuredGrid::BuildLinks();
	}

	unsigned char pointIsDeleted;
	vtkCellLinks * cellLinks = this ->GetCellLinks();

	this ->NumUsedPoints = 0;
	this ->NumDeletedPoints = 0;
	for (int pointId = 0; pointId < numPoints; ++pointId)
	{
		pointIsDeleted = HMG_POINT_NOT_DELETED;

		int numLinks = cellLinks ->GetNcells(pointId);

		if (numLinks == 0)
		{
			pointIsDeleted = HMG_POINT_DELETED;
			this ->RecyclePointIds ->InsertNextValue(pointId);
			++this ->NumDeletedPoints;
		}
		else
		{
			++this ->NumUsedPoints;
		}

		this ->PointsDeletedMarker ->SetValue(pointId, pointIsDeleted);

		this ->PointsLinksMaxSize ->SetValue(pointId, numLinks);
	}

	HMG_ASSERT((this ->NumUsedPoints + this ->NumDeletedPoints) == numPoints);
}

void hmgUnstructuredGrid::FreeDeletedPoints()
{
	if(this ->PointsDeletedMarker == NULL)
	{
		return;
	}

	HMG_ASSERT(this ->PointsDeletedMarker ->GetReferenceCount() >= 2);

	this ->PointsDeletedMarker ->Delete();
	this ->RecyclePointIds     ->Delete();
	this ->PointsLinksMaxSize  ->Delete();

	//If no other instance of hmgUnstructuredGrid points to the data on the mesh,
	//then release it.
	if(this ->PointsDeletedMarker ->GetReferenceCount() == 1)
	{
		this ->GetPointData() ->RemoveArray(this ->PointsDeletedMarkerName.c_str());
		this ->GetPointData() ->RemoveArray(this ->PointsLinksMaxSizeName.c_str());
	}

	this ->PointsDeletedMarker = NULL;
	this ->RecyclePointIds     = NULL;
	this ->PointsLinksMaxSize  = NULL;

	this ->NumUsedPoints = this ->GetNumberOfPoints();
	this ->NumDeletedPoints = 0;

	HMG_ASSERT((this ->NumUsedPoints + this ->NumDeletedPoints) == this ->GetNumberOfPoints());
}

void hmgUnstructuredGrid::BuildDeletedCells()
{
	//Try to recover the data from the mesh
	if(this ->RecycleCellIds[0])
	{
		return;
	}

	//Allocate
	for (int index = 0; index <= HMG_MAX_ELEMENT_NUM_POINTS; ++index)
	{
		HMG_ASSERT(this ->RecycleCellIds[index] == NULL);

		this ->RecycleCellIds[index] = vtkIdTypeArray::New();
		this ->RecycleCellIds[index] ->Allocate(10);
		this ->RecycleCellIds[index] ->Reset();
		this ->RecycleCellIds[index] ->SetName(this ->RecycleCellIdsNames[index].c_str());

		HMG_ASSERT(this ->RecycleCellIds[index] ->GetReferenceCount() == 1);
	}

	hmgArray<bool, HMG_MAX_ELEMENT_NUM_POINTS+1> firstVisit;
	HMG_VSET(firstVisit, true, HMG_MAX_ELEMENT_NUM_POINTS+1);

	int         cellType;
	vtkIdType   numCellPoints;
	vtkIdType * cellPointIds;

	int numCells = this ->GetNumberOfCells();

	this ->NumUsedCells = 0;
	for (int cellId = 0; cellId < numCells; ++cellId)
	{
		cellType = this ->GetCellType(cellId);

		this ->GetCellPoints(cellId, numCellPoints, cellPointIds);

		if (cellType == VTK_EMPTY_CELL)
		{
			//Found one to recycle
			this ->RecycleCellIds[numCellPoints] ->InsertNextValue(cellId);

			//Store the number of points for this cell and overwrite in the vtk cell connectivity
			//to prevent the BuildLinks from adding deleted cells to the inverse connectivity.
			//Vtk does not skip VTK_EMPTY_CELL when it builds the inverse connectivity,
			//it uses the number of points in the cell

			continue;
		}

		++this ->NumUsedCells;

		if(firstVisit[numCellPoints] == true)
		{
			//Recycle to avoid to many resize operation if these cells are deleted
			int cellTopoDim = hmgUnstructuredGrid::GetCellTypeTopologicalDimension(cellType) + 1;

			int previousSize = this ->RecycleCellIds[numCellPoints] ->GetNumberOfTuples();
			int estimatedSize = cellTopoDim * 0.05 * numCells;
			this ->RecycleCellIds[numCellPoints] ->Resize(estimatedSize);
			this ->RecycleCellIds[numCellPoints] ->Resize(previousSize);
		}
	}
}

void hmgUnstructuredGrid::FreeDeletedCells()
{
	if(this ->RecycleCellIds[0] == NULL)
	{
		return;
	}

	for (int index = 0; index <= HMG_MAX_ELEMENT_NUM_POINTS; ++index)
	{
		HMG_ASSERT(this ->RecycleCellIds[index] ->GetReferenceCount() >= 1);

		this ->RecycleCellIds[index] ->Delete();
		this ->RecycleCellIds[index] = NULL;
	}

	this ->NumUsedCells = this ->GetNumberOfCells();
}
//TODO Decide what method to inline ...
void hmgUnstructuredGrid::DeletePoint(int iPointId)
{
	HMG_ASSERT(this ->PointsDeletedMarker != NULL);
	HMG_ASSERT(this ->FindPointTopologicalDimension(iPointId) != 0);

	//In debug mode make sure it has not cell references ...
	HMG_ASSERT(this ->GetCellLinks() ->GetLink(iPointId).ncells == 0);

	this ->PointsDeletedMarker ->SetValue(iPointId, HMG_POINT_DELETED);
	this ->RecyclePointIds ->InsertNextValue(iPointId);

	--this ->NumUsedPoints;
	++this ->NumDeletedPoints;

	HMG_ASSERT(this ->GetNumberOfPoints() == (this ->NumUsedPoints + this ->NumDeletedPoints));
}

bool hmgUnstructuredGrid::IsPointDeleted(int iPointId)
{
	if(this ->PointsDeletedMarker != NULL && this ->PointsDeletedMarker ->GetValue(iPointId) == HMG_POINT_DELETED)
	{
		return true;
	}

	return false;
}


int hmgUnstructuredGrid::InsertNextLinkedPoint(hmgCoords & iPointCoords, int iNumAllocateLinks, vtkIdList * iCellIdsLinks)
{
	int newPointId = -1;
	int numRecyclePointIds;

	//Avoid as much as possible doing to memory reallocation for the inverse connectivity
	int overAllocateMaxSize = this ->LinksOverallocatFactor * iNumAllocateLinks;

	if(this ->RecyclePointIds != NULL && (numRecyclePointIds = this ->RecyclePointIds ->GetNumberOfTuples()) > 0 )
	{
		newPointId = this ->RecyclePointIds ->GetValue(numRecyclePointIds-1);
		this ->RecyclePointIds ->Resize(numRecyclePointIds-1);

		//Resize the inverse connectivity list if it is not large enough
		int currentMaxLinkSize = this ->PointsLinksMaxSize ->GetValue(newPointId);

		if(currentMaxLinkSize < iNumAllocateLinks)
		{
			this ->GetCellLinks() ->ResizeCellList(newPointId, iNumAllocateLinks);

			this ->PointsLinksMaxSize ->SetValue(newPointId, overAllocateMaxSize);
		}

		//Set the point coordinates
		this ->GetPoints() ->SetPoint(newPointId, iPointCoords.GetPointer());

		--this ->NumDeletedPoints;
	}
	else
	{

		newPointId = this ->GetCellLinks() ->InsertNextPoint(overAllocateMaxSize);

		this ->GetPoints() ->InsertPoint(newPointId, iPointCoords.GetPointer());

		this ->PointsLinksMaxSize ->InsertValue(newPointId, overAllocateMaxSize);
	}

	//Mark the point as not deleted
	this ->PointsDeletedMarker ->InsertValue(newPointId, HMG_POINT_NOT_DELETED);

	//Add the linked cells to it in one shot
	vtkCellLinks::Link & pointLinks = this ->GetCellLinks() ->GetLink(newPointId);

	pointLinks.ncells = iCellIdsLinks ->GetNumberOfIds();

	for (int linkIndex = 0; linkIndex < pointLinks.ncells; ++linkIndex)
	{
		pointLinks.cells[linkIndex] = iCellIdsLinks ->GetId(linkIndex);
	}

	++this ->NumUsedPoints;

	HMG_ASSERT((this ->NumUsedPoints + this ->NumDeletedPoints) == this ->GetNumberOfPoints());

	return newPointId;
}

void hmgUnstructuredGrid::DeleteCell(int iCellId)
{
	//Disconnect it
	int numCellPoints = this ->DisconnectCell(iCellId);

	HMG_ASSERT(this ->RecycleCellIds[numCellPoints] != NULL);

	//Recycle id
	this ->RecycleCellIds[numCellPoints] ->InsertNextValue(iCellId);

	//Mark it as deleted
	this ->GetCellTypesArray() ->SetValue(iCellId, VTK_EMPTY_CELL);

	--this ->NumUsedCells;
}

bool hmgUnstructuredGrid::IsCellDeleted(int iCellId)
{
	if(this ->GetCellType(iCellId) == VTK_EMPTY_CELL)
	{
		return true;
	}

	return false;
}

int hmgUnstructuredGrid::GetNumberOfUsedCells()
{
	return this ->NumUsedCells;
}

int hmgUnstructuredGrid::InsertNextLinkedCell(int iCellType, int iNumberOfCellPoints, vtkIdType * iCellPointIds)
{
	//Try to find a recycle cell id
	int newCellId = -1;
	int numCellsToRecycle = 0;

	if(this ->RecycleCellIds[iNumberOfCellPoints] != NULL && (numCellsToRecycle = this ->RecycleCellIds[iNumberOfCellPoints] ->GetNumberOfTuples()) > 0)
	{
		newCellId = this ->RecycleCellIds[iNumberOfCellPoints] ->GetValue(numCellsToRecycle - 1);
		this ->RecycleCellIds[iNumberOfCellPoints] ->Resize(numCellsToRecycle - 1);

		//Reset the cell type (some cells of different type have the same number of points)
		this ->GetCellTypesArray() ->SetValue(newCellId, iCellType);

		//Connect it
		this ->ConnectCell(newCellId);

		return newCellId;
	}

	++this ->NumUsedCells;

	//Insert a new cell
	return vtkUnstructuredGrid::InsertNextLinkedCell(iCellType, iNumberOfCellPoints, iCellPointIds);
}

int hmgUnstructuredGrid::InsertNextLinkedCell(int iCellType, vtkIdList * iCellPointIds)
{
	return this ->InsertNextLinkedCell(iCellType, iCellPointIds ->GetNumberOfIds(), iCellPointIds ->GetPointer(0));
}

int hmgUnstructuredGrid::DisconnectCell(int iCellId)
{
	vtkIdType numCellPoints;
	vtkIdType * cellPointIds;

	this ->GetCellPoints(iCellId, numCellPoints, cellPointIds);

	//Disconnect it
	for (int pointIndex = 0; pointIndex < numCellPoints; ++pointIndex)
	{
		this ->RemoveReferenceToCell(cellPointIds[pointIndex], iCellId);
	}

	return numCellPoints;
}

void hmgUnstructuredGrid::ResizeLinkAtPoint(int iPointId, int iNewMaxLinksSize)
{
	if( iNewMaxLinksSize > this ->PointsLinksMaxSize ->GetValue(iPointId) )
	{
		int overAllocateMaxSize = this ->LinksOverallocatFactor * iNewMaxLinksSize;

		//This also recopies the current links to the new allocated array
		this ->GetCellLinks() ->ResizeCellList(iPointId, overAllocateMaxSize);

		this ->PointsLinksMaxSize ->SetValue(iPointId, overAllocateMaxSize);
	}
}

void hmgUnstructuredGrid::ConnectCell(int iCellId)
{
	vtkIdType numCellPoints;
	vtkIdType * cellPointIds;

	this ->GetCellPoints(iCellId, numCellPoints, cellPointIds);

	//Connect it
	int pointId;

	vtkCellLinks * cellLinks = this ->GetCellLinks();

	int currentLinkSize;

	for (int pointIndex = 0; pointIndex < numCellPoints; ++pointIndex)
	{
		pointId = cellPointIds[pointIndex];

		//Resize the list if necessary
		currentLinkSize = cellLinks ->GetNcells(pointId);

		this ->ResizeLinkAtPoint(pointId, currentLinkSize+1);

		//Increments ncells and add the cell reference to the list (does not reallocate)
		this ->AddReferenceToCell(pointId, iCellId);
	}
}

void hmgUnstructuredGrid::DisconnectCellsFromPoint(int iPointId, vtkIdList * iCellIds)
{
	int cellId;
	for (int index = 0; index < iCellIds ->GetNumberOfIds(); ++index)
	{
		cellId = iCellIds ->GetId(index);

		this ->RemoveReferenceToCell(iPointId, cellId);
	}
}

void hmgUnstructuredGrid::ConnectCellsToPoint(int iPointId, vtkIdList * iCellIds)
{
	//Resize
	int totalNeededLinkSize = this ->GetCellLinks() ->GetNcells(iPointId) + iCellIds ->GetNumberOfIds();

	this ->ResizeLinkAtPoint(iPointId, totalNeededLinkSize);

	//Add all the links knowing that the array is large enough
	int cellId;
	for (int index = 0; index < iCellIds ->GetNumberOfIds(); ++index)
	{
		cellId = iCellIds ->GetId(index);

		this ->AddReferenceToCell(iPointId, cellId);
	}
}

static hmgArray<int, VTK_HIGHER_ORDER_HEXAHEDRON+1> VtkCellTopoDimension;

void hmgUnstructuredGrid::PrepareVtkCellTopoDimension()
{
	HMG_VSET(VtkCellTopoDimension, -1, VTK_HIGHER_ORDER_HEXAHEDRON+1);

	//Add supported type only
	VtkCellTopoDimension[VTK_VERTEX]               = 0;
	VtkCellTopoDimension[VTK_LINE]                 = 1;
	VtkCellTopoDimension[VTK_TRIANGLE]             = 2;
	VtkCellTopoDimension[VTK_QUAD]                 = 2;
	VtkCellTopoDimension[VTK_TETRA]                = 3;
	VtkCellTopoDimension[VTK_VOXEL]                = 3;
	VtkCellTopoDimension[VTK_HEXAHEDRON]           = 3;
	VtkCellTopoDimension[VTK_WEDGE]                = 3;
	VtkCellTopoDimension[VTK_PYRAMID]              = 3;
	VtkCellTopoDimension[VTK_PENTAGONAL_PRISM]     = 3;
	VtkCellTopoDimension[VTK_HEXAGONAL_PRISM]      = 3;
	VtkCellTopoDimension[VTK_QUADRATIC_EDGE]       = 1;
	VtkCellTopoDimension[VTK_QUADRATIC_TRIANGLE]   = 2;
	VtkCellTopoDimension[VTK_QUADRATIC_QUAD]       = 2;
	VtkCellTopoDimension[VTK_QUADRATIC_TETRA]      = 3;
	VtkCellTopoDimension[VTK_QUADRATIC_HEXAHEDRON] = 3;
	VtkCellTopoDimension[VTK_QUADRATIC_WEDGE]      = 3;
	VtkCellTopoDimension[VTK_QUADRATIC_PYRAMID]    = 3;
}


int hmgUnstructuredGrid::GetCellTypeTopologicalDimension(int iCellType)
{
	static bool firstTime = true;
	if(firstTime)
	{
		hmgUnstructuredGrid::PrepareVtkCellTopoDimension();
		firstTime = false;
	}

	HMG_ASSERT(VtkCellTopoDimension[iCellType] != -1);

	return VtkCellTopoDimension[iCellType];
}

int hmgUnstructuredGrid::GetCellTopologicalDimension(int iCellId)
{
	int cellType = this ->GetCellType(iCellId);

	return this ->GetCellTypeTopologicalDimension(cellType);
}

int hmgUnstructuredGrid::FindPointTopologicalDimension(int iPointId)
{
	int cellId;
	int cellTopoDim;

	int minTopoDim = 3;
	this ->GetPointCells(iPointId, this ->TempCellIds);

	for (int pointIndex = 0; pointIndex < this ->TempCellIds ->GetNumberOfIds(); ++pointIndex)
	{
		cellId = this ->TempCellIds ->GetId(pointIndex);

		HMG_ASSERT(this ->IsCellDeleted(cellId) == false);

		cellTopoDim = this ->GetCellTopologicalDimension(cellId);

		minTopoDim = HMG_MIN(minTopoDim, cellTopoDim);
	}

	HMG_ASSERT2(minTopoDim >= 0, minTopoDim <= 3);

	return minTopoDim;
}

int hmgUnstructuredGrid::FindPointIdsAround(int iPointId, vtkIdList * iPointIdsAround)
{
	HMG_ASSERT(iPointId != -1);

	int pointTopoDim = 3;
	int tempTopoDim ;

	iPointIdsAround ->Reset();

	this ->GetPointCells(iPointId, this ->TempCellIds);

	int         cellId;
	vtkIdType   numCellPoints;
	vtkIdType * cellPointIds;

	for (int index = 0; index < this ->TempCellIds ->GetNumberOfIds(); ++index)
	{
		cellId = this ->TempCellIds ->GetId(index);

		tempTopoDim = this ->GetCellTopologicalDimension(cellId);

		if(tempTopoDim < pointTopoDim)
		{
			pointTopoDim = tempTopoDim;
		}

		this ->GetCellPoints(cellId, numCellPoints, cellPointIds);

		for (int pointIndex = 0; pointIndex < numCellPoints; ++pointIndex)
		{
			if(cellPointIds[pointIndex] != iPointId)
			{
				iPointIdsAround ->InsertUniqueId(cellPointIds[pointIndex]);
			}
		}
	}

	return pointTopoDim;
}

int hmgUnstructuredGrid::FindPointIdsAroundSortedByDistance(int iPointId, vtkIdList * iPointIdsAroundSorted,
                                                                      vtkDoubleArray * iPointDistance2)
{
	//STEP 1: Find the point ids around
	int pointTopoDim = this ->FindPointIdsAround(iPointId, iPointIdsAroundSorted);

	//STEP 2: Compute the distance squared of points around
	int numEdges = iPointIdsAroundSorted ->GetNumberOfIds();

	iPointDistance2 ->SetNumberOfValues(numEdges);

	double length;
	hmgCoords pointCoords;
	hmgCoords otherPointCoords;
	int       otherPointId;

	this ->GetPoint(iPointId, pointCoords.GetPointer());

	for (int index = 0; index < numEdges; ++index)
	{
		otherPointId = iPointIdsAroundSorted ->GetId(index);

		this ->GetPoint(otherPointId, otherPointCoords.GetPointer());

		HMG_VDISTSQRD(length, otherPointCoords, pointCoords, 3);

		iPointDistance2 ->SetValue(index, length);
	}

	//STEP 3: Sort it
	hmgSortArray::SortWithInsertion(numEdges, iPointDistance2 ->GetPointer(0), iPointIdsAroundSorted ->GetPointer(0));

	return pointTopoDim;
}

void hmgUnstructuredGrid::FindCellNeighbors(vtkIdList * iPointIds, vtkIdList * oNeighborCellIds)
{
	oNeighborCellIds ->Reset();

	//STEP 1: Loop over the cells that are connected to the first point
	int iFirstPointId = iPointIds ->GetId(0);
	int otherPointId;
	int numPointIds   = iPointIds ->GetNumberOfIds();

	this ->GetPointCells(iFirstPointId, this ->TempCellIds);

	int numTempCells = this ->TempCellIds ->GetNumberOfIds();

	//STEP 2: Only copy the cells that have all other iPointIds in them
	bool copyCell;
	int cellId = 0;
	for (int index = 0; index < numTempCells; ++index)
	{
		cellId   = this ->TempCellIds ->GetId(index);
		copyCell = true;

		this ->GetCellPoints(cellId, this ->CellPointIds);

		for (int pointIndex = 0; pointIndex < numPointIds; ++pointIndex)
		{
			otherPointId = iPointIds ->GetId(pointIndex);

			if(this ->CellPointIds ->IsId(otherPointId) == -1)
			{
				//Don't copy a cell that does not have all the points in iPointIds
				copyCell = false;
				break;
			}
		}

		if(copyCell)
		{
			//Avoid duplicate cells in the list
			oNeighborCellIds ->InsertNextId(cellId);
		}
	}
}

int hmgUnstructuredGrid::FindMeshTopologicalDimension(vtkIdList * iCellPointIds)
{
	this ->GetPointCells(iCellPointIds ->GetId(0), this ->TempCellIds);

	int         cellId;
	int         cellTopoDim;
	int         inputCellPointId;
	int         maxTopoDim = 0;
	bool        cellValid;

	for (int index = 0; index < this ->TempCellIds ->GetNumberOfIds(); ++index)
	{
		cellId = this ->TempCellIds ->GetId(index);

		//Only consider this cell if it has all the points in iCellPointIds (of course it might have more points ...)
		this ->GetCellPoints(cellId, this ->CellPointIds);

		cellValid = true;
		for (int inputPointIndex = 0; inputPointIndex < iCellPointIds ->GetNumberOfIds(); ++inputPointIndex)
		{
			inputCellPointId = iCellPointIds ->GetId(inputPointIndex);

			if(this ->CellPointIds ->IsId(inputCellPointId) == -1)
			{
				cellValid = false;
				break;
			}
		}

		if(cellValid)
		{
			cellTopoDim = this ->GetCellTopologicalDimension(cellId);
			maxTopoDim = HMG_MAX(maxTopoDim, cellTopoDim);
		}
	}

	return maxTopoDim;
}

int hmgUnstructuredGrid::FindMeshTopologicalDimensionAtPoint(int iPointId, int & oCellId)
{
	oCellId = -1;

	int cellId;
	int cellTopoDim;

	int maxTopoDim = 0;
	this ->GetPointCells(iPointId, this ->TempCellIds);

	for (int pointIndex = 0; pointIndex < this ->TempCellIds ->GetNumberOfIds(); ++pointIndex)
	{
		cellId = this ->TempCellIds ->GetId(pointIndex);

		HMG_ASSERT(this ->IsCellDeleted(cellId) == false);

		cellTopoDim = this ->GetCellTopologicalDimension(cellId);

		if(cellTopoDim > maxTopoDim)
		{
			maxTopoDim = cellTopoDim;
			oCellId    = cellId;
		}
	}

	HMG_ASSERT2(maxTopoDim >= 0, maxTopoDim <= 3);

	return maxTopoDim;
}

bool hmgUnstructuredGrid::IsBoundaryEdge(int iFirstEdgePointId, int iSecondEdgePointId)
{
	//STEP 1: Find first point topo dim and cells that are neighbors of edge
	this ->GetPointCells(iFirstEdgePointId, this ->TempCellIds);

	int cellId;
	int cellTopoDim;
	int firstPointMinTopoDim = 3;
	int neighborMinTopoDim  = 3;
	int neighborMaxTopoDim  = 0;
	for (int index = 0; index < this ->TempCellIds ->GetNumberOfIds(); ++index)
	{
		cellId = this ->TempCellIds ->GetId(index);

		cellTopoDim = this ->GetCellTopologicalDimension(cellId);

		firstPointMinTopoDim = HMG_MIN(firstPointMinTopoDim, cellTopoDim);

		this ->GetCellPoints(cellId, this ->CellPointIds);

		if(this ->CellPointIds ->IsId(iSecondEdgePointId) != -1)
		{
			neighborMinTopoDim = HMG_MIN(neighborMinTopoDim, cellTopoDim);
			neighborMaxTopoDim = HMG_MAX(neighborMinTopoDim, cellTopoDim);
		}
	}

	if(firstPointMinTopoDim == 3)
	{
		return false;
	}

	//STEP 2: Check the topological dimension of the second point
	int secondPointMinTopoDim = this ->FindPointTopologicalDimension(iSecondEdgePointId);

	if(secondPointMinTopoDim == 3)
	{
		return false;
	}

	//STEP 3: Evaluate topo dim ...
	int maxEdgePointTopoDim = HMG_MAX(firstPointMinTopoDim, secondPointMinTopoDim);

	if(neighborMinTopoDim < neighborMaxTopoDim && maxEdgePointTopoDim == neighborMinTopoDim)
	{
		return true;
	}

	return false;
}

bool hmgUnstructuredGrid::IsCellInMesh(vtkIdList * iCellPointIds, int & oCellId)
{
	oCellId = -1;

	//FindCellNeighbors uses this ->TempCellIds so it cannot be used here ...
	this ->FindCellNeighbors(iCellPointIds, this ->TempCellIdsTwo);

	int numCellPoints = iCellPointIds ->GetNumberOfIds();
	int tempCellId;
	int pointId;
	for (int index = 0; index < this ->TempCellIdsTwo ->GetNumberOfIds(); ++index)
	{
		tempCellId = this ->TempCellIdsTwo ->GetId(index);

		this ->GetCellPoints(tempCellId, this ->CellPointIds);

		if(this ->CellPointIds ->GetNumberOfIds() != numCellPoints)
		{
			continue;
		}

		for (int pointIndex = 0; pointIndex < numCellPoints; ++pointIndex)
		{
			pointId = this ->CellPointIds ->GetId(pointIndex);

			if(iCellPointIds ->IsId(pointId) == -1)
			{
				break;
			}
		}

		if(oCellId != -1)
		{
			return true;;
		}
	}

	return false;
}

int hmgUnstructuredGrid::FindOpposingFaceIndex(vtkCell * iCell, int iOpposingPointId, vtkIdList * oFacePointIds)
{
	//TODO It would be faster to use a lookup table for each cell type, but this will do for now

	oFacePointIds ->Reset();

	int cellTopoDim = iCell ->GetCellDimension();

	vtkIdList * pointIds = NULL;
	if(cellTopoDim == 3)
	{
		vtkCell * faceCell = NULL;

		int numFaces = iCell ->GetNumberOfFaces();

		for (int faceIndex = 0; faceIndex < numFaces; ++faceIndex)
		{
			faceCell = iCell ->GetFace(faceIndex);
			pointIds = faceCell ->GetPointIds();

			if(pointIds ->IsId(iOpposingPointId) == -1)
			{
				//Annoyingly vtkIdList::DeepCopy reallocates memory (calls new ...) so copying instead ...
				int numPoints = pointIds ->GetNumberOfIds();
				oFacePointIds ->SetNumberOfIds(numPoints);
				for (int pointIndex = 0; pointIndex < numPoints; ++pointIndex)
				{
					oFacePointIds ->SetId(pointIndex, pointIds ->GetId(pointIndex));
				}
				return faceIndex;
			}
		}
	}
	else if(cellTopoDim == 2)
	{
		vtkCell * edgeCell = NULL;

		int numEdges = iCell ->GetNumberOfEdges();

		for (int edgeIndex = 0; edgeIndex < numEdges; ++edgeIndex)
		{
			edgeCell = iCell ->GetEdge(edgeIndex);
			pointIds = edgeCell ->GetPointIds();

			if(pointIds ->IsId(iOpposingPointId) == -1)
			{
				int numPoints = pointIds ->GetNumberOfIds();
				oFacePointIds ->SetNumberOfIds(numPoints);
				for (int pointIndex = 0; pointIndex < numPoints; ++pointIndex)
				{
					oFacePointIds ->SetId(pointIndex, pointIds ->GetId(pointIndex));
				}
				return edgeIndex;
			}
		}
	}
	else if(cellTopoDim == 1)
	{
		oFacePointIds ->Reset();

		if(iCell ->GetPointId(0) == iOpposingPointId)
		{
			oFacePointIds ->InsertNextId(iCell ->GetPointId(1));
		}
		else if(iCell ->GetPointId(1) == iOpposingPointId)
		{
			oFacePointIds ->InsertNextId(iCell ->GetPointId(0));
		}
	}

	return -1;
}

int hmgUnstructuredGrid::FindCellAcrossFace(int iCellId, vtkIdList * iFacePointIds, int & oCellIdAcrossFace,
                                                     bool iCellOfSameTopoDimOnly)
{
	oCellIdAcrossFace = -1;

	this ->GetCellNeighbors(iCellId, iFacePointIds, this ->TempCellIds);

	int currentCellTopoDim = this ->GetCellTopologicalDimension(iCellId);

	int neighborCellId;
	int neighborCellTopoDim;
	int minCellTopoDim = 4;
	int minCellId      = -1;
	for (int index = 0; index < this ->TempCellIds ->GetNumberOfIds(); ++index)
	{
		neighborCellId      = this ->TempCellIds ->GetId(index);
		neighborCellTopoDim = this ->GetCellTopologicalDimension(neighborCellId);

		if(iCellOfSameTopoDimOnly == true && neighborCellTopoDim == currentCellTopoDim)
		{
			oCellIdAcrossFace = neighborCellId;
			return neighborCellTopoDim;
		}
		else if(iCellOfSameTopoDimOnly == false && neighborCellTopoDim < minCellTopoDim)
		{
			minCellId      = neighborCellId;
			minCellTopoDim = neighborCellTopoDim;
		}
	}

	oCellIdAcrossFace = minCellId;

	return minCellTopoDim;
}

void hmgUnstructuredGrid::ComputeCellCenter(vtkUnstructuredGrid * iMesh, int iCellId, hmgCoords & iCellCenter)
{
	vtkIdType   numCellPoints;
	vtkIdType * cellPointIds;
	hmgCoords   pointCoords;

	iMesh ->GetCellPoints(iCellId, numCellPoints, cellPointIds);

	HMG_VZERO(iCellCenter, 3);

	for (int pointIndex = 0; pointIndex < numCellPoints; ++pointIndex)
	{
		iMesh ->GetPoint(cellPointIds[pointIndex], pointCoords.GetPointer());

		HMG_VADD(iCellCenter, iCellCenter, pointCoords, 3);
	}

	double scale = 1.0 / numCellPoints;

	HMG_VSCALE(iCellCenter, scale, iCellCenter, 3);

	return;
}

void hmgUnstructuredGrid::CopyMeshInfoFrom(hmgMeshPointer iMesh)
{
	HMG_ASSERT(iMesh ->Dim == 2 || iMesh ->Dim == 3);

	this ->Dim             = iMesh ->Dim;
	this ->CoordinateNames = iMesh->CoordinateNames;
	this ->CoordinateUnit  = iMesh->CoordinateUnit;
	this ->CoordinateType  = iMesh->CoordinateType;
	this ->MeshName        = iMesh->MeshName;
	this ->MeshDescription = iMesh->MeshDescription;
}

void hmgUnstructuredGrid::CopyMeshInfoFrom(hmgUnstructuredGrid * iMesh)
{
	HMG_ASSERT(iMesh ->Dim == 2 || iMesh ->Dim == 3);

	this ->SetDim(            iMesh ->GetDim());
	this ->SetCoordinateNames(iMesh ->GetCoordinateNames());
	this ->SetCoordinateUnit( iMesh ->GetCoordinateUnit());
	this ->SetCoordinateType( iMesh ->GetCoordinateType());
	this ->SetMeshName(       iMesh ->GetMeshName());
	this ->SetMeshDescription(iMesh ->GetMeshDescription());
}

void hmgUnstructuredGrid::CopyMeshInfoTo(hmgMeshPointer oMesh)
{
	HMG_ASSERT(this ->Dim == 2 || this ->Dim == 3);

	oMesh ->Dim            = this ->Dim;

	HMG_VSET(oMesh ->CoordinateNames, '\0', HMG_SIZE_NAME_LONG+1);
	int length = HMG_MIN(this ->CoordinateNames.length(), HMG_SIZE_NAME_LONG);
    strncpy(oMesh ->CoordinateNames, this ->CoordinateNames.c_str(), length);

    HMG_VSET(oMesh ->CoordinateUnit, '\0', HMG_SIZE_NAME_LONG+1);
    length     = HMG_MIN(this ->CoordinateUnit.length(), HMG_SIZE_NAME_LONG);
    strncpy(oMesh ->CoordinateUnit, this ->CoordinateUnit.c_str(), length);

    oMesh ->CoordinateType = this ->CoordinateType;

    HMG_VSET(oMesh ->MeshName, '\0', HMG_SIZE_NAME+1);
    length     = HMG_MIN(this ->MeshName.length(), HMG_SIZE_NAME);
    strncpy(oMesh ->MeshName, this ->MeshName.c_str(), length);

    HMG_VSET(oMesh ->MeshDescription, '\0', HMG_SIZE_DESCRIPTION+1);
    length     = HMG_MIN(this ->MeshDescription.length(), HMG_SIZE_DESCRIPTION);
    strncpy(oMesh ->MeshDescription, this ->MeshDescription.c_str(), length);
}

void hmgUnstructuredGrid::CopyMeshinfoTo(hmgUnstructuredGrid * oMesh)
{
	HMG_ASSERT(this ->Dim == 2 || this ->Dim == 3);

	oMesh ->SetDim(            this ->GetDim());
	oMesh ->SetCoordinateNames(this ->GetCoordinateNames());
	oMesh ->SetCoordinateUnit( this ->GetCoordinateUnit());
	oMesh ->SetCoordinateType( this ->GetCoordinateType());
	oMesh ->SetMeshName(       this ->GetMeshName());
	oMesh ->SetMeshDescription(this ->GetMeshDescription());
}
