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

#ifndef HMGBARYCENTRICCOORDINATES_H_
#define HMGBARYCENTRICCOORDINATES_H_

#include "hmgConfigure.h"
#include "hmgMacro.h"
#include "hmgArray.h"
#include "vtkIdList.h"
#include "hmgUnstructuredGrid.h"

class vtkUnstructuredGrid;
class vtkGenericCell;
class hmgMeshViewer;

typedef hmgArray  <double, 5> hmgSimplexBaryCoords;

/*! \brief Compute barycentric coordinates of a point and locate a point in a mesh.
 *
 *  This search routine is used to locate a point of the fine mesh in the coarse mesh
 *  when building the prolongation operator.
 */

class HMG_EXPORT hmgBarycentricCoordinates
{
public:
	hmgBarycentricCoordinates();
	virtual ~hmgBarycentricCoordinates();

	/*! Initialize
	 *
	 */
	void Initialize(hmgUnstructuredGrid * iMesh);

	/*! EvaluateAtPoint
	 *
	 *  Evaluate the barycentric coordinates for the cell iCellId at the specificed global point.
	 */
	void EvaluateAtPoint(int iCellId, hmgCoords & iGlobalPointCoords);

	/*! GetNumberOfCoordinates
	 *
	 *  Returns the number of barycentric coordinates, which is equal to the number of points in the
	 *  cell for simplicial cells (non-simplicial cells are not supported).
	 */
	int GetNumberOfCoordinates();

	/*! GetCoordinate
	 *
	 *  Get the coordinate at the index iCoordIndex, which also corresponds to the point index.
	 */
	double GetCoordinate(int iCoordIndex);

	/*! EvaluatePoint
	 *
	 */
	void EvaluatePoint(int iCellId, hmgSimplexBaryCoords & iBaryCoords, hmgCoords & oGlobalPointCoords);

	/*! Set/GetTolerance
	 *
	 *  Adjust the tolerance used in the containment ...
	 */
	hmgSetMacro(Tolerance, double);
	hmgGetMacro(Tolerance, double);

	/*! Set/GetMaxPointLocationIterations
	 *  Default is 20
	 */
	hmgSetMacro(MaxPointLocationIterations, int);
	hmgGetMacro(MaxPointLocationIterations, int);

	/*! IsPointInsideCell
	 *
	 *  Returns true if the point is inside the cell.
	 */
	bool IsPointInsideCell(int & oMostNegativeCoordIndex);


	/*! LocatePoint
	 *
	 *  Locate point using a walkthrough search routine to find the cell containing the TargetPointCoords
	 *  starting from the initial cell iStartCellId.
	 *  Return true if the containing cell was found or false otherwise.
	 *
	 */
	bool LocatePoint(hmgCoords & iTargetPointCoords, int iStartCellId, int & oContainingCellId);

protected:
	hmgBarycentricCoordinates(const hmgBarycentricCoordinates& ){};
	void operator=(const hmgBarycentricCoordinates&) {};

	double ComputeDotProduct(int iFirstPointIndex, int iSecondPointIndex);
	double ComputeDeterminant(int iMatrixSize, double iMatrix[4][4]);

	void ResetCellVisited();
	bool IsCellVisited(int iCellId);
	void MarkCellVisited(int iCellId);

	void InitializeExitFaces();
	int  GetNextExitFace();
	void GetCellThroughExitFace(int iCurrentCellId, int iExitFaceIndex, int & oNeighborCellId);

	hmgUnstructuredGrid          * Mesh;
	int                            NumberOfCoordinates;
	hmgSimplexBaryCoords           BarycentricCoordinates;
	hmgArray<hmgCoords, 5>         GlobalPointsCoords;
	double                         Tolerance;
	vtkIdList                    * VisitedCellIds;
	int                            MaxPointLocationIterations;
	vtkIdList                    * ExitFacesUsed;
	vtkGenericCell               * GenericCell;
	vtkIdList                    * FacePointIds;
	vtkIdList                    * CellIds;
	hmgMeshViewer                * MeshViewer;
};

inline int hmgBarycentricCoordinates::GetNumberOfCoordinates()
{
	return this ->NumberOfCoordinates;
}

inline double hmgBarycentricCoordinates::GetCoordinate(int iCoordIndex)
{
	HMG_ASSERT2(iCoordIndex >= 0, iCoordIndex < this ->NumberOfCoordinates);

	return this ->BarycentricCoordinates[iCoordIndex];
}

inline bool hmgBarycentricCoordinates::IsPointInsideCell(int & oMostNegativeCoordIndex)
{
	double lowInCoord  = 0.0 - this ->Tolerance;
	double highInCoord = 1.0 + this ->Tolerance;

	for(int indexCoord = 0; indexCoord < this ->NumberOfCoordinates; ++indexCoord)
	{
		double coord = this ->GetCoordinate(indexCoord);
		if(HMG_OUT(coord, lowInCoord, highInCoord))
		{
			return false;
		}
	}

	return true;
}

inline void hmgBarycentricCoordinates::ResetCellVisited()
{
	this ->VisitedCellIds ->Reset();
}

inline bool hmgBarycentricCoordinates::IsCellVisited(int iCellId)
{
	if(this ->VisitedCellIds ->IsId(iCellId) != -1)
	{
		return true;
	}

	return false;
}

inline void hmgBarycentricCoordinates::MarkCellVisited(int iCellId)
{
	this ->VisitedCellIds ->InsertNextId(iCellId);
}

#endif /* HMGBARYCENTRICCOORDINATES_H_ */
