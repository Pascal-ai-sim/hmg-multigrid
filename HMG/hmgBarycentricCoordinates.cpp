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
// C++ Interface: hmgBarycentricCoordinates
//


#include "hmgBarycentricCoordinates.h"
#include "hmgMeshViewer.h"
#include "vec.h"
#include "vtkUnstructuredGrid.h"
#include "vtkGenericCell.h"


#ifdef HMG_DEBUG_WITH_VIEWER
//#define HMG_DVISU
#endif

hmgBarycentricCoordinates::hmgBarycentricCoordinates()
{
	this ->Mesh                       = NULL;
	this ->NumberOfCoordinates        = -1;
	this ->Tolerance                  = 1.0e-3;
	this ->VisitedCellIds             = vtkIdList::New();
	this ->VisitedCellIds ->Allocate(50);
	this ->MaxPointLocationIterations = 2000; //We have to search a looooong time for the right element!
	this ->ExitFacesUsed              = vtkIdList::New();
	this ->ExitFacesUsed ->Allocate(8);
	this ->GenericCell                = vtkGenericCell::New();
	this ->FacePointIds               = vtkIdList::New();
	this ->FacePointIds ->Allocate(4);
	this ->CellIds                    = vtkIdList::New();
	this ->CellIds ->Allocate(20);
	this ->MeshViewer                 = new hmgMeshViewer;
}

hmgBarycentricCoordinates::~hmgBarycentricCoordinates()
{
	if(this ->MeshViewer)
	{
		delete this ->MeshViewer;
		this ->MeshViewer = NULL;
	}

	if(this ->Mesh)
	{
		this ->Mesh ->Delete();
		this ->Mesh = NULL;
	}

	if(this ->VisitedCellIds)
	{
		this ->VisitedCellIds ->Delete();
		this ->VisitedCellIds = NULL;
	}

	if(this ->ExitFacesUsed)
	{
		this ->ExitFacesUsed ->Delete();
		this ->ExitFacesUsed = NULL;
	}

	if(this ->GenericCell)
	{
		this ->GenericCell ->Delete();
		this ->GenericCell = NULL;
	}

	if(this ->FacePointIds)
	{
		this ->FacePointIds ->Delete();
		this ->FacePointIds = NULL;
	}

	if(this ->CellIds)
	{
		this ->CellIds ->Delete();
		this ->CellIds = NULL;
	}
}

void hmgBarycentricCoordinates::Initialize(hmgUnstructuredGrid * iMesh)
{
	if(this ->Mesh)
	{
		this ->Mesh ->Delete();
		this ->Mesh = NULL;
	}

	this ->Mesh = iMesh;
	this ->Mesh ->Register(NULL);

	this ->NumberOfCoordinates = -1;

	this ->MeshViewer ->Initialize(this ->Mesh);
}

double hmgBarycentricCoordinates::ComputeDotProduct(int iFirstPointIndex, int iSecondPointIndex)
{
	hmgCoords firstVector;
	hmgCoords secondVector;

	HMG_VSUB(firstVector, GlobalPointsCoords[iFirstPointIndex], GlobalPointsCoords[0], 3);
	HMG_VSUB(secondVector, GlobalPointsCoords[iSecondPointIndex], GlobalPointsCoords[0], 3);

	double dotProduct = 0.0;

	HMG_VDOT(dotProduct, firstVector, secondVector, 3);

	return dotProduct;
}

double hmgBarycentricCoordinates::ComputeDeterminant(int iMatrixSize, double iMatrix[4][4])
{
	HMG_ASSERT(iMatrixSize < 4);

	//TODO Pick a library that you can use for small matricies, such as Blitz++ or boost ...
	//     to replace this (although it would create a dependance to yet another librairie!)
	double determinant = 0.0;

	if(iMatrixSize == 4)
	{
		determinant = DET4(iMatrix);
	}
	else if(iMatrixSize == 3)
	{
		determinant = DET3(iMatrix);
	}
	else if(iMatrixSize == 2)
	{
		determinant = DET2(iMatrix);
	}
	else
	{
		determinant = iMatrix[0][0];
	}

	return determinant;
}

//TODO Write unit test for evaluating barycentric coordinate and use Valgrind on it or add
//     a method to an existing unit test ...

// Reference: Graphics Gems IV p.162
void hmgBarycentricCoordinates::EvaluateAtPoint(int iCellId, hmgCoords & iGlobalPointCoords)
{
	//NOTE: This is for simplicial cells only ...

	HMG_ASSERT(this ->Mesh != NULL);

	//Copy the global point at the last point in GlobalPointCoords
	HMG_VCOPY(this ->GlobalPointsCoords[4], iGlobalPointCoords, 3);

	//Copy the point coordinates for each point of the cell
	vtkIdType * cellPointIds = NULL;
	double    * pointCoordsPointer = NULL;


	this ->Mesh ->GetCellPoints(iCellId, this ->NumberOfCoordinates, cellPointIds);

	for (int cellPointIndex = 0; cellPointIndex < this ->NumberOfCoordinates; ++cellPointIndex)
	{
		pointCoordsPointer = this ->Mesh ->GetPoint(cellPointIds[cellPointIndex]);

		HMG_VCOPY(this ->GlobalPointsCoords[cellPointIndex].GetPointer(), pointCoordsPointer, 3);
	}

	this ->BarycentricCoordinates[0] = 1.0;

	if(this ->NumberOfCoordinates == 1)
	{
		return;
	}

	//Create the denominator, which is always symmetric
	double denominatorMatrix[4][4];
	double numeratorMatrix[4][4];

	HMG_ASSERT(this ->NumberOfCoordinates <= 4);

	for(int i = 0; i < this ->NumberOfCoordinates -1; ++i)
	{
		for (int j = 0; j < this ->NumberOfCoordinates; ++j)
		{
			denominatorMatrix[i][j] = this ->ComputeDotProduct(i+1, j+1);

			if(i != j)
			{
				denominatorMatrix[j][i] = denominatorMatrix[i][j];
			}
		}
	}

	//Compute determinant of denominator. We are done if it is too small (point is very fare)
	double detDenominator = this ->ComputeDeterminant(this ->NumberOfCoordinates-1, denominatorMatrix);

	//Compute column vector to substitute when using Carmer's rule
	hmgArray<double, 4> columnVector;

	for (int i = 0;  i < this ->NumberOfCoordinates -1; ++i)
	{
		//The last point 4+1 is the one that is not in the cell points
		columnVector[i] = this ->ComputeDotProduct(4, i+1);
	}

	for(int indexCoord = 1; indexCoord < this ->NumberOfCoordinates; ++indexCoord)
	{
		//Compute numerator
		for(int j = 0; j < this ->NumberOfCoordinates -1; ++j)
		{
			if(indexCoord -1 == j)
			{
				for(int i = 0; i < this ->NumberOfCoordinates -1; ++i)
				{
					numeratorMatrix[i][j] = columnVector[i];
				}
			}
			else
			{
				for(int i = 0; i < this ->NumberOfCoordinates -1; ++i)
				{
					numeratorMatrix[i][j] = denominatorMatrix[i][j];
				}
			}
		}

		double detNumerator = this ->ComputeDeterminant(this ->NumberOfCoordinates -1, numeratorMatrix);

		//Avoid division by zero
		if(detDenominator < 1.0e-40)
		{
			hmgMessageMacro(<<"Argh! detDenominator ="<<detDenominator);
			detDenominator = 1.0e-40;

		}

		this ->BarycentricCoordinates[indexCoord] = detNumerator / detDenominator;

		HMG_ASSERT(HMG_ABS(this ->BarycentricCoordinates[indexCoord]) < 10e10);

		//t0 = 1 - t1 - t2 etc.
		this ->BarycentricCoordinates[0] -= BarycentricCoordinates[indexCoord];
	}
}

void hmgBarycentricCoordinates::EvaluatePoint(int iCellId, hmgSimplexBaryCoords & iBaryCoords,
                                              hmgCoords & oGlobalPointCoords)
{
	HMG_VZERO(oGlobalPointCoords, 3);

	hmgCoords pointCoords;

	vtkIdType   numCellPoints;
	vtkIdType * cellPointIds;
	this ->Mesh ->GetCellPoints(iCellId, numCellPoints, cellPointIds);

	for(int indexCoord = 0; indexCoord < numCellPoints; ++indexCoord)
	{
		this ->Mesh ->GetPoint(cellPointIds[indexCoord], pointCoords.GetPointer());

		HMG_VSCALE_ADD(oGlobalPointCoords, oGlobalPointCoords, iBaryCoords[indexCoord],
			            pointCoords, 3);
	}
}

void hmgBarycentricCoordinates::InitializeExitFaces()
{
	double lowInCoord = 0.0 - this ->Tolerance;

	int numBaryCoords = this ->GetNumberOfCoordinates();

	//This is for simplicial cells ...
	this ->ExitFacesUsed ->SetNumberOfIds(numBaryCoords);

	for (int baryIndex = 0; baryIndex < numBaryCoords; ++baryIndex)
	{
		if(this ->GetCoordinate(baryIndex) < lowInCoord)
		{
			//Set as unused negative value
			this ->ExitFacesUsed ->SetId(baryIndex, -1);
		}
		else
		{
			//Set as used since it is not negative
			this ->ExitFacesUsed ->SetId(baryIndex, 0);
		}
	}
}

int  hmgBarycentricCoordinates::GetNextExitFace()
{
	double mostNegativeValue = 1.0;
	int    mostNegativeIndex = -1;
	int    numBaryCoords     = this ->GetNumberOfCoordinates();

	for (int baryIndex = 0; baryIndex < numBaryCoords; ++baryIndex)
	{
		//Skip the ones that have already been used
		if(this ->ExitFacesUsed ->GetId(baryIndex) == 0)
		{
			continue;
		}

		double baryValue = this ->GetCoordinate(baryIndex);
		if(baryValue < mostNegativeValue)
		{
			mostNegativeValue = baryValue;
			mostNegativeIndex = baryIndex;
		}
	}

	//If one negative exist face was found, mark it as used
	if(mostNegativeIndex != -1)
	{
		this ->ExitFacesUsed ->SetId(mostNegativeIndex, 0);
	}

	return mostNegativeIndex;
}

void hmgBarycentricCoordinates::GetCellThroughExitFace(int iCurrentCellId, int iExitFaceIndex, int & oNeighborCellId)
{
	oNeighborCellId = -1;

	//Find the point ids of the exit face
	this ->Mesh ->GetCell(iCurrentCellId, this ->GenericCell);

	int opposingPointId    = this ->GenericCell ->GetPointId(iExitFaceIndex);

	this ->Mesh ->FindOpposingFaceIndex(this ->GenericCell, opposingPointId, this ->FacePointIds);

	this ->Mesh ->FindCellAcrossFace(iCurrentCellId, this ->FacePointIds, oNeighborCellId);
}

bool hmgBarycentricCoordinates::LocatePoint(hmgCoords & iTargetPointCoords, int iStartCellId, int & oContainingCellId)
{
	HMG_ASSERT(this ->Mesh != NULL);

#ifdef HMG_DVISU
	this ->MeshViewer ->DrawCellsMaxTopoDim(1);

	this ->MeshViewer ->DrawCell(iStartCellId, HMG_YELLOW);
	this ->MeshViewer ->DrawTextAtCell(iStartCellId, "Start Cell", HMG_YELLOW);

	this ->MeshViewer ->DrawPoint(iTargetPointCoords, HMG_GREEN);
	this ->MeshViewer ->DrawText(iTargetPointCoords, "Target Point", HMG_GREEN);

	this ->MeshViewer ->OpenWindow();
	this ->MeshViewer ->Clear();
#endif

	oContainingCellId = -1;

	//Reset the list of visited cell
	//NOTE: The walkthrough search routine is design to search for a few cells (10 or so max not 1000 ...)
	this ->ResetCellVisited();

	int  numIterations = 0;
	int  exitFaceIndex;
	int  neighborCellId;
	int  neighborTopoDim = -1;

	int currentCellId = iStartCellId;
	HMG_ASSERT(this ->Mesh ->IsCellDeleted(currentCellId) == false);

	int currentCellTopoDim = this ->Mesh ->GetCellTopologicalDimension(currentCellId);

	while (numIterations++ < this ->MaxPointLocationIterations)
	{
		//Mark the current cell as visited
		this ->MarkCellVisited(currentCellId);

		//Evaluate the barycentric coordinate for the current point in the current containing cell
		this ->EvaluateAtPoint(currentCellId, iTargetPointCoords);

		exitFaceIndex = -1;

		this ->InitializeExitFaces();

		while ((exitFaceIndex = this ->GetNextExitFace()) != -1)
		{
			this ->GetCellThroughExitFace(currentCellId, exitFaceIndex, neighborCellId);

			if (neighborCellId == -1)
			{
				//We are on a wall of the background mesh ...
				neighborTopoDim = -1;
			}
			else
			{
				neighborTopoDim = this ->Mesh ->GetCellTopologicalDimension(neighborCellId);
			}

			if ((neighborTopoDim != -1) && (neighborTopoDim == currentCellTopoDim))
			{
				//We are not on a wall, so we can go ahead and use this neighboring cell
				break;
			}
		}

		if ( exitFaceIndex == -1                  ||
			 neighborCellId == -1                 ||
			 neighborTopoDim < currentCellTopoDim ||
			 this ->IsCellVisited(neighborCellId) == true )
		{
			//The best cell has been found
			//This is either the containing cell, or if the point is outside of the mesh it is a cell
			//close on the boundary (this search routine can walk on the boundary of the mesh, but cannot
			//walk around objects ...)
			oContainingCellId = currentCellId;

#ifdef HMG_DVISU
			this ->MeshViewer ->DrawCellsMaxTopoDim(1);

			this ->MeshViewer ->DrawCell(oContainingCellId, HMG_GREEN);

			this ->MeshViewer ->DrawPoint(iTargetPointCoords, HMG_GREEN);
			this ->MeshViewer ->DrawText(iTargetPointCoords, "Cell Containing Target Point Found!", HMG_GREEN);

			this ->MeshViewer ->OpenWindow();
			this ->MeshViewer ->Clear();
#endif
			return true;
		}

		//Found a next cell to visit
		currentCellId = neighborCellId;

#ifdef HMG_DVISU
		this ->MeshViewer ->DrawCellsMaxTopoDim(1);

		this ->MeshViewer ->DrawCell(iStartCellId, HMG_YELLOW);
		this ->MeshViewer ->DrawTextAtCell(iStartCellId, "Start Cell", HMG_YELLOW);

		this ->MeshViewer ->DrawCell(currentCellId, HMG_ORANGE);

		this ->MeshViewer ->DrawPoint(iTargetPointCoords, HMG_GREEN);
		this ->MeshViewer ->DrawText(iTargetPointCoords, "Target Point", HMG_GREEN);

		this ->MeshViewer ->OpenWindow();
		this ->MeshViewer ->Clear();
#endif

	}

	return false;
}


