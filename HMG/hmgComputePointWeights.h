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

#ifndef HMGCOMPUTEPOINTWEIGHTS_H_
#define HMGCOMPUTEPOINTWEIGHTS_H_

#include "hmgComputeWeights.h"

#include "vtkIdList.h"
#include "vtkDoubleArray.h"

class hmgMeshViewer;

/*! \brief Provide methods to select points and edges around point to generate a coarse mesh.
 *
 *   Select points based on an Maximal Independent Set algorithm
 *   or based on a criteria that is inspired from AMG.
 *
 *   A method is provided to traverse points in a sorted order and to select the edges around a
 *   point to collapse in a preferred order (for best mesh quality or/and a little bit of
 *   anisotropy in some cases).
 *
 *   Several loops on points can be done with the AMG criteria.
 *
 */

class HMG_EXPORT hmgComputePointWeights : public hmgComputeWeights
{
public:
	hmgComputePointWeights();
	virtual ~hmgComputePointWeights();

	/*! Initialize
	 *
	 */
	virtual void Initialize(hmgUnstructuredGrid * iMesh);

	/*! ComputeWeightsMIS
	 *
	 */
	virtual void ComputeWeightsMIS();

	/*! ComputeWeightsHMG
	 *
	 */
	virtual void ComputeWeightsHMG(Mat iSystemMatrix, hmgUnknownsPerNode * iUnknownsPerNode,
			       				   vtkIdTypeArray * iCoarseToFineMeshPointIdMapping);

	/*! InitializePointTraversal
	 *
	 */
	void InitializePointTraversal(bool iReverse = false);

	/*! NextPointIndex
	 *
	 *  Deleted points are skipped
	 */
	int NextPointIndex(int & oNextPointId);

	/*! PreviousPointIndex
	 *
	 *  Deleted points are skipped
	 */
	int PreviousPointIndex(int & oNextPointId);

	/*! GetPointWeight
	 *
	 */
	float GetPointWeight(int iPointIndex);

	/*! FindSortedEdgeToCollapse
	 *
	 *  The first edge in the list is the one that is the most desirable to collapse (most aligned
	 *  with strong connection and also relatively short ...)
	 */
	void FindSortedEdgeToCollapse(int iPointId, vtkIdList * iSortedPointId);

protected:
	hmgComputePointWeights(const hmgComputePointWeights&){};
	void operator=(const hmgComputePointWeights&){};

	void CreatePointsWeights();
	void ResetPointsWeights();
	void SetPointWeight(int iPointId, float iEdgeWeight);

	void SortPointsByWeight();

	void ComputeWeightAtPoint(int iPointId, vtkIdTypeArray * iCoarseToFineMeshPointIdMapping,
	                          float & oPointMaxConnectionWeight,
	                          hmgCoords & oMaxConnectionDirection, float & oDegreeAnisotropy);

	void VisualizeMaxDirections();
	void VisualizePointsWeights();
	void VisualizeMeshPoints();

	vtkFloatArray  * PointsWeights;
	vtkIdTypeArray * PointsIdsSorted;
	vtkFloatArray  * PointsDegreeAnisotropy;
	vtkDoubleArray * PointsMaxDirection;
	vtkIdList      * PointIdsAround;
	vtkIdList      * TempCellIds;
	vtkDoubleArray * EdgesWeights;
	vtkDoubleArray * EdgesDirections;
	vtkIdType        CurrentPointOffset;
	hmgMeshViewer  * MeshViewer;
};

inline void hmgComputePointWeights::InitializePointTraversal(bool iReverse)
{
	this ->CurrentPointOffset = -1;

	if(iReverse == true)
	{
		this ->CurrentPointOffset = this ->PointsIdsSorted ->GetNumberOfTuples();
	}
}

inline int hmgComputePointWeights::NextPointIndex(int & oNextPointId)
{
	oNextPointId = -1;

	int numPoints = this ->PointsIdsSorted ->GetNumberOfTuples();

	while(++this ->CurrentPointOffset < numPoints)
	{
		HMG_ASSERT2(this ->CurrentPointOffset >= 0, this ->CurrentPointOffset < numPoints);

		oNextPointId = this ->PointsIdsSorted ->GetValue(this ->CurrentPointOffset);

		if(this ->Mesh ->IsPointDeleted(oNextPointId) == true)
		{
			continue;
		}

		return this ->CurrentPointOffset;
	}

	return -1;
}

inline int hmgComputePointWeights::PreviousPointIndex(int & oNextPointId)
{
	oNextPointId = -1;

	while (--this ->CurrentPointOffset >= 0)
	{
		HMG_ASSERT2(this ->CurrentPointOffset >= 0, this ->CurrentPointOffset < this ->PointsIdsSorted ->GetNumberOfTuples());

		oNextPointId = this ->PointsIdsSorted ->GetValue(this ->CurrentPointOffset);

		if (this ->Mesh ->IsPointDeleted(oNextPointId) == true)
		{
			continue;
		}

		return this ->CurrentPointOffset;
	}

	return -1;
}

inline float hmgComputePointWeights::GetPointWeight(int iPointId)
{
	return this ->PointsWeights ->GetValue(iPointId);
}

inline void hmgComputePointWeights::SetPointWeight(int iPointId, float iEdgeWeight)
{
	this ->PointsWeights ->SetValue(iPointId, iEdgeWeight);
}


#endif /* HMGCOMPUTEPOINTWEIGHTS_H_ */
