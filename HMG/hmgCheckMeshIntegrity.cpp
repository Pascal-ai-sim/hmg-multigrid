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
// C++ Interface: hmgCheckMeshIntegrity
//
// Description:
//

#include "hmgCheckMeshIntegrity.h"

#include "vtkIdList.h"
#include "vtkPoints.h"
#include "vtkGenericCell.h"
#include "vtkTetra.h"
#include "vtkCellLinks.h"
#include "hmgMeshViewer.h"
#include "hmgMeshIO.h"
#include "hmgExternalAPI.h"
#include "vtkCellArray.h"
#include "vtkMath.h"
#include "hmgConvertQuadraticMesh.h"

hmgCheckMeshIntegrity::hmgCheckMeshIntegrity()
{
	InputMesh                = NULL;
	MeshHasBoundaryCells     = true;
	CheckTopology            = true;
	CheckFaceOrientation     = true;
	CheckVolumes             = true;
	CheckDisconnectedPoints  = true;
	DrawMeshOnError          = true;
	DrawErrorFaceOrientation = false;
	NeighborCellIds          = vtkIdList::New();
	NeighborCellIds ->Allocate(50);
	GenericCell              = vtkGenericCell::New();
	GenericCellTwo           = vtkGenericCell::New();
	TetrasPointIds           = vtkIdList::New();
	TetrasPointIds ->Allocate(20);
	TetrasPoints             = vtkPoints::New();
	TetrasPoints ->Allocate(80);
	CountNumPoints           = 0;
	CountNumUsedPoints       = 0;
	CountNumDeletedPoints    = 0;
	CountNumCells            = 0;
	CountNumUsedCells        = 0;
	CountNumDeletedCells     = 0;
}

hmgCheckMeshIntegrity::~hmgCheckMeshIntegrity()
{
	if(this ->InputMesh)
	{
		this ->InputMesh ->Delete();
		this ->InputMesh = NULL;
	}

	if(this ->NeighborCellIds)
	{
		this ->NeighborCellIds ->Delete();
		this ->NeighborCellIds = NULL;
	}

	if(this ->GenericCell)
	{
		this ->GenericCell ->Delete();
		this ->GenericCell = NULL;
	}

	if(this ->GenericCellTwo)
	{
		this ->GenericCellTwo ->Delete();
		this ->GenericCellTwo = NULL;
	}

	if(this ->TetrasPointIds)
	{
		this ->TetrasPointIds ->Delete();
		this ->TetrasPointIds = NULL;
	}

	if(this ->TetrasPoints)
	{
		this ->TetrasPoints ->Delete();
		this ->TetrasPoints = NULL;
	}
}

void hmgCheckMeshIntegrity::Initialize(hmgUnstructuredGrid * iMesh)
{
	if (this ->InputMesh )
	{
		this ->InputMesh ->Delete();
		this ->InputMesh = NULL;
	}

	this ->InputMesh = iMesh;
	this ->InputMesh ->Register(NULL);

	if(this ->InputMesh ->GetCellLinks() == NULL)
	{
		this ->InputMesh ->BuildLinks();
	}
}

int hmgCheckMeshIntegrity::CheckPointIntegrity(int iPointId)
{
	HMG_ASSERT(this ->InputMesh != NULL);

	if (this ->InputMesh ->IsPointDeleted(iPointId) == false)
	{
		++this ->CountNumUsedPoints;

		//Make sure the point is not disconnected from the mesh
		if (this ->InputMesh ->GetCellLinks() ->GetNcells(iPointId) == 0)
		{
			this ->DisplayPointError(iPointId, "Non-deleted point is disconnected from the mesh.");
			return 1;
		}

		//Make sure that none of the cells in the inverse connectivity list are deleted
		int cellId = -1;
		int cellType = -1;
		this ->InputMesh ->GetPointCells(iPointId, this ->NeighborCellIds);

		HMG_ASSERT(this ->InputMesh ->GetCellLinks() ->GetNcells(iPointId) == this ->NeighborCellIds ->GetNumberOfIds());

		for (int index = 0; index < this ->NeighborCellIds ->GetNumberOfIds(); ++index)
		{
			cellId   = this ->NeighborCellIds ->GetId(index);
			cellType = this ->InputMesh ->GetCellType(cellId);

			if(this ->InputMesh ->IsCellDeleted(cellId) == true)
			{
				hmgMessageMacro(<<"Deleted cell type : " << cellType << endl);
				this ->DisplayPointError(iPointId, "Point has a deleted cell in its inverse connectivity.");
				return 1;
			}
		}
	}
	else
	{
		++this ->CountNumDeletedPoints;

		//Make sure the point is disconnected from the mesh
		if (this ->InputMesh ->GetCellLinks() ->GetNcells(iPointId) != 0)
		{
			this ->DisplayPointError(iPointId, "Deleted point is not disconnected from the mesh.");
			return 1;
		}
	}

	return 0;
}

int hmgCheckMeshIntegrity::CheckCellIntegrity(int iCellId)
{
	HMG_ASSERT(this ->InputMesh != NULL);

	this ->DrawErrorFaceOrientation = false;

	//STEP 1: Retrieve a copy of the cell to avoid conflict with GetCell in algorithm
	this ->InputMesh ->GetCell(iCellId, this ->GenericCell);

	int cellTypeVTK = this ->GenericCell ->GetCellType();

	if(cellTypeVTK == VTK_EMPTY_CELL)
	{
		this ->DisplayCellError(iCellId, "Empty cell.");
		return 1;
	}

	int cellTopoDim = this ->GenericCell ->GetCellDimension();

	//STEP 2: Check if the cell has duplicate points
	int cellNumPoints = this ->GenericCell ->GetNumberOfPoints();

	//Just to hunt for bugs in vtk check if the number of points in the cell array is what is expected
	vtkIdType   cellLocFromArray       = -1;
	vtkIdType   cellNumPointsFromArray = -1;
	vtkIdType * cellPointIdsFromArray  = NULL;

	vtkIdTypeArray * cellLocations    = this ->InputMesh ->GetCellLocationsArray();
	vtkCellArray   * cellConnectivity = this ->InputMesh ->GetCells();

	cellLocFromArray = cellLocations ->GetValue(iCellId);
	cellConnectivity ->GetCell(cellLocFromArray, cellNumPointsFromArray, cellPointIdsFromArray);

	if(cellNumPointsFromArray != cellNumPoints || cellNumPoints > HMG_MAX_ELEMENT_NUM_POINTS)
	{
		this ->DisplayCellError(iCellId, "Cell number of points is invalid ");
		return 1;
	}

	for (int pointIndex = 0; pointIndex < cellNumPoints; ++pointIndex)
	{
		int cellPointId = this ->GenericCell ->GetPointId(pointIndex);

		//check for duplicate points
		for (int pointIndex2 = 0; pointIndex2 < cellNumPoints; ++pointIndex2)
		{
			int cellPointId2 = this ->GenericCell ->GetPointId(pointIndex2);

			if(cellPointId2 == cellPointId && pointIndex2 != pointIndex)
			{
				this ->DisplayCellError(iCellId, "Cell has duplicate point ids.");
				return 1;
			}
		}
	}

	//STEP 3: Check if the cell is present in the inverse connectivity at each point
	if(this ->CheckTopology)
	{
		for (int pointIndex = 0; pointIndex < cellNumPoints; ++pointIndex)
		{
			int cellPointId = this ->GenericCell ->GetPointId(pointIndex);

			this ->InputMesh ->GetPointCells(cellPointId, this ->NeighborCellIds);

			if(this ->NeighborCellIds ->IsId(iCellId) == -1)
			{
				this ->DisplayCellError(iCellId, "Cell is missing in the inverse connectivity of one of its point.");
				return 1;
			}
		}
	}

	//STEP 4: Check for holes in the mesh
	if(this ->CheckTopology && cellTopoDim > 0)
	{
		if(cellTopoDim == 1)
		{
			//Not done yet ...
		}
		else
		{
			int numFaces = this ->GenericCell ->GetNumberOfFaces();

			bool neighborFound;
			int  neighborTopoDim;
			for (int faceIndex = 0; faceIndex < numFaces; ++faceIndex)
			{
				vtkCell * faceCell = this ->GenericCell ->GetFace(faceIndex);

				this ->InputMesh ->GetCellNeighbors(iCellId, faceCell ->GetPointIds(), this ->NeighborCellIds);

				neighborFound = false;
				for (int index = 0; index < this ->NeighborCellIds ->GetNumberOfIds(); ++index)
				{
					int neighborCellId = this ->NeighborCellIds ->GetId(index);

					if(neighborCellId == iCellId)
					{
						continue;
					}

					this ->InputMesh ->GetCell(neighborCellId, this ->GenericCellTwo);

					neighborTopoDim = this ->GenericCellTwo ->GetCellDimension();

					if( (neighborTopoDim == cellTopoDim) || (neighborTopoDim == (cellTopoDim -1)))
					{
						neighborFound = true;
						break;
					}
				}

				if(neighborFound == false)
				{
					this ->DisplayCellError(iCellId, "Cell is missing a neighbor across its face.", faceIndex);
					return 1;
				}
			}
		}
	}

	//STEP 5: If it is a volume cell, check if its volume is positive
	//This is for a 3D mesh ... which is always the case with vtk
	if(cellTopoDim == 3 && this ->CheckVolumes)
	{
		//NOTE: Integration rules are not available yet in hmg, so the volume is approximately computed
		//      by splitting the cell into linear simplicial cells and computing its volume. This is
		//
		hmgConvertQuadraticMesh convertQuadraticMesh;

		double volume = convertQuadraticMesh.ComputeLinearVolume(iCellId, this ->InputMesh);

		if(volume <= 0.0)
		{
			cout << "Volume was = " << volume << endl;
			this ->DisplayCellError(iCellId, "Element volume is negative");
			return 1;
		}
	}

	//STEP 6: If it is a face, check its orientation
	if(cellTopoDim == 2 && this ->CheckFaceOrientation)
	{
		bool volumeNeighborFound = false;
		bool faceOrientationOk = this ->CheckFaceOrientationIntegrity(iCellId, this ->GenericCell ->GetPointIds(), volumeNeighborFound);

		if(volumeNeighborFound == false && this ->MeshHasBoundaryCells == false)
		{
			//This is the face of a 2D domain so its orientation is not important
			return 0;
		}

		if(faceOrientationOk == false)
		{
			this ->DrawErrorFaceOrientation = true;

			this ->DisplayCellError(iCellId, "Face is not properly oriented");
			return 1;
		}

		//If there is not tetra neighbor, a check could be done by using the neighbors, but it
		//is not really necessary so it is skipped
	}

	return 0;
}

bool hmgCheckMeshIntegrity::CheckFaceOrientationIntegrity(int iCellId, vtkIdList * iFacePointIds, bool & oVolumeNeighborFound)
{
	oVolumeNeighborFound = false;

	if(iFacePointIds ->GetNumberOfIds() < 3)
	{
		return true;
	}

	//Check if the face has a volume neighbor
	//If yes, check that the point order matches

	this ->InputMesh ->GetCellNeighbors(iCellId, iFacePointIds, this ->NeighborCellIds);

	for (int index = 0; index < this ->NeighborCellIds ->GetNumberOfIds(); ++index)
	{
		int neighborCellId = this ->NeighborCellIds ->GetId(index);

		if (neighborCellId == iCellId)
		{
			continue;
		}

		this ->InputMesh ->GetCell(neighborCellId, this ->GenericCellTwo);

		if (this ->GenericCellTwo ->GetCellDimension() == 3)
		{
			oVolumeNeighborFound = true;

			//Find the cell that match the current one
			int numFaces = this ->GenericCellTwo ->GetNumberOfFaces();

			for (int faceIndex = 0; faceIndex < numFaces; ++faceIndex)
			{
				vtkCell * face = this ->GenericCellTwo ->GetFace(faceIndex);

				//Make sure this face has all the same point ids
				bool foundFace = true;
				int numFacePoints = face ->GetNumberOfPoints();
				for (int facePointIndex = 0; facePointIndex < numFacePoints; ++facePointIndex)
				{
					int facePointId = face ->GetPointId(facePointIndex);

					if(iFacePointIds ->IsId(facePointId) == -1)
					{
						foundFace = false;
						break;
					}
				}

				//If this is the correct face, check the point ordering
				if(foundFace)
				{
					//Find first point
					int facePointId = face ->GetPointId(0);

					int firstPointIndex = iFacePointIds ->IsId(facePointId);

					int otherPointIndex = -1;
					for (int facePointIndex = 1; facePointIndex < numFacePoints; ++facePointIndex)
					{
						facePointId = face ->GetPointId(facePointIndex);

						otherPointIndex = (++firstPointIndex)%numFacePoints;

						HMG_ASSERT2(otherPointIndex >= 0, otherPointIndex < numFacePoints);
						int otherPointId = iFacePointIds ->GetId(otherPointIndex);

						if( otherPointId != facePointId)
						{
							return false;
						}
					}
				}
			}
		}
	}

	return true;
}

void hmgCheckMeshIntegrity::DisplayPointError(int iPointId, const char * iErrorMessage)
{
	if(!this ->DrawMeshOnError)
	{
		hmgErrorMacro(<<"hmgCheckMeshIntegrity found error at point id:" << iPointId << "  " << iErrorMessage);
		return;
	}

	hmgMessageMacro(<<"hmgCheckMeshIntegrity found error at point id:" << iPointId << "  " << iErrorMessage);

#ifdef HMD_DEBUG_WITH_VIEWER
	hmgMeshViewer meshViewer;
	meshViewer.Initialize(this ->InputMesh);

	meshViewer.DrawMesh();
	meshViewer.DrawPoint(iPointId, HMG_RED);
	meshViewer.DrawTextAtPoint(iPointId, iErrorMessage, HMG_RED);

	meshViewer.OpenWindow();
	meshViewer.Clear();
#endif

	hmgErrorMacro(<<"Terminating.");
}

void hmgCheckMeshIntegrity::DisplayCellError(int iCellId,   const char * iErrorMessage, int iFaceIndex)
{
	//Retrieve the element type name for display
	int            cellTypeVTK = this ->InputMesh ->GetCellType(iCellId);
	hmgElementType elementType;
	char           elementName[HMG_SIZE_NAME];

	hmgMeshIO::ConvertElementTypeVtkToHmg(cellTypeVTK, elementType);
	HMGGetElementTypeName(elementType, elementName);

	if (!this ->DrawMeshOnError || elementType == NONE )
	{
		hmgErrorMacro(<<"hmgCheckMeshIntegrity found error at cell id:" << iCellId << " cell type name : " << elementName << "  " << iErrorMessage);
		return;
	}

	hmgMessageMacro(<<"hmgCheckMeshIntegrity found error at cell id:" << iCellId << " cell type name : " << elementName << "  " << iErrorMessage);

#ifdef HMD_DEBUG_WITH_VIEWER
	hmgMeshViewer meshViewer;
	meshViewer.Initialize(this ->InputMesh);

	meshViewer.DrawCellsMaxTopoDim(2);
	meshViewer.DrawCell(iCellId, HMG_RED);
	meshViewer.DrawTextAtCell(iCellId, iErrorMessage, HMG_RED);

	this ->InputMesh ->GetCell(iCellId, this ->GenericCell);

#if 1
	int genericPointId;
	for (int pointIndex = 0; pointIndex < this ->GenericCell ->GetNumberOfPoints(); ++pointIndex)
	{
		genericPointId = this ->GenericCell ->GetPointId(pointIndex);

		meshViewer.DrawPointId(genericPointId, HMG_RED);
	}

#endif

	if(iFaceIndex != -1)
	{
		vtkCell * faceCell = this ->GenericCell ->GetFace(iFaceIndex);
		HMG_ASSERT(faceCell != NULL);

		meshViewer.DrawCell(faceCell, HMG_YELLOW);
	}

	if(this ->CheckFaceOrientation && this ->GenericCell ->GetCellDimension() == 2 && this ->DrawErrorFaceOrientation)
	{
		meshViewer.DrawFaceOrientation(this ->GenericCell ->GetPointIds(), HMG_RED);
	}

	meshViewer.OpenWindow();
	meshViewer.Clear();
#endif

	hmgErrorMacro(<<"Terminating.");
}

int hmgCheckMeshIntegrity::CheckMesh()
{
	int errorCode = 0;

	hmgMessageMacro(<<"Checking mesh integrity");

	//Check all cells
	hmgMessageMacro(<<"  Checking Cell Integrity ...");
	this ->CountNumCells        = this ->InputMesh ->GetNumberOfCells();
	this ->CountNumUsedCells    = 0;
	this ->CountNumDeletedCells = 0;
	for (int cellId = 0; cellId < this ->CountNumCells; ++cellId)
	{
		if(this ->InputMesh ->GetCellType(cellId) == VTK_EMPTY_CELL)
		{
			++this ->CountNumUsedCells;
			continue;
		}

		++this ->CountNumUsedCells;

		errorCode = this ->CheckCellIntegrity(cellId);
		if(errorCode)
		{
			hmgMessageMacro(<<"Failed CheckCellIntegrity");
			return 1;
		}
	}

	HMG_ASSERT((this ->CountNumUsedCells + this ->CountNumDeletedCells) == this ->CountNumCells);

	//Check all points
	if (this ->CheckDisconnectedPoints)
	{
		hmgMessageMacro(<<"   Checking Point Integrity ...");


		this ->CountNumPoints           = this ->InputMesh ->GetNumberOfPoints();
		this ->CountNumUsedPoints       = 0;
		this ->CountNumDeletedPoints    = 0;

		for (int pointId = 0; pointId < this ->CountNumPoints; ++pointId)
		{
			errorCode = this ->CheckPointIntegrity(pointId);

			if (errorCode)
			{
				hmgMessageMacro(<<"Failed CheckPointIntegrity");
				return 1;
			}
		}

		HMG_ASSERT((this ->CountNumUsedPoints + this ->CountNumDeletedPoints) == this ->CountNumPoints);
	}

	hmgMessageMacro(<<"Checking mesh integrity passed successfully.");

	return 0;
}
