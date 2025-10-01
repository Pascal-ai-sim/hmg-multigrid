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

#ifndef HMGCOMPUTEEDGEWEIGHTS_H_
#define HMGCOMPUTEEDGEWEIGHTS_H_

#include "hmgComputeWeights.h"

/*! \brief Create list of edges to collapse to generate a coarse mesh.
 *
 *   Create a list of edges to collapse either based on an Maximal Independent Set algorithm
 *   or based on a criteria that is inspired from AMG.
 *
 *   A method is provided to traverse edges in a sorted order.
 *
 *   Only one loop on edge can be done for the AMG criteria.
 *
 */

class HMG_EXPORT hmgComputeEdgeWeights : public hmgComputeWeights
{
public:
	hmgComputeEdgeWeights();
	virtual ~hmgComputeEdgeWeights();

	/*! Initialize
	 *
	 *  Create the edge table with all the edges of the mesh in it.
	 */
	virtual void Initialize(hmgUnstructuredGrid * iMesh);

	/*! ComputeEdgeWeightsMIS
	 *
	 */
	virtual void ComputeWeightsMIS();

	/*! ComputeEdgeWeightsHMG
	 *
	 */
	virtual void ComputeWeightsHMG(Mat iSystemMatrix, hmgUnknownsPerNode * iUnknownsPerNode,
	                               vtkIdTypeArray * iCoarseToFineMeshPointIdMapping);

	/*! InitializeEdgeTraversal
	 *
	 */
	void InitializeEdgeTraversal(bool iReverse = false);

	/*! NextEdgeIndex
	 *
	 *  Deleted edges are skipped
	 */
	int NextEdgeIndex(int & oEdgeFirstPointId, int & oEdgeSecondPointId);

	/*! PreviousEdgeIndex
	 *
	 *  Deleted edges are skipped
	 */
	int PreviousEdgeIndex(int & oEdgeFirstPointId, int & oEdgeSecondPointId);

	/*! GetEdgePointIds
	 *
	 */
	void GetEdgePointIds(int & iFirstPointId, int & iSecondPointId);

	/*! MarkEdgeDeleted
	 *
	 */
	void MarkEdgeDeleted(int iEdgeIndex);

	/*! GetEdgeWeight
	 *
	 */
	float GetEdgeWeight(int iEdgeIndex);

	/*! GetNumberOfEdges
	 *
	 */
	int GetNumberOfEdges();

protected:
	hmgComputeEdgeWeights(const hmgComputeEdgeWeights& ){};
	void operator=(const hmgComputeEdgeWeights&) {};

	bool  IsEdgeInMesh(int iEdgeFirstPointId, int iEdgeSecondPointId);
	void  CreateAllEdges();
	void  ResetEdges();
	int   InsertNextEdge(int iEdgeFirstPointId, int iEdgeSecondPointId);
	void  SetEdgeWeight(int iEdgeIndex, float iEdgeWeight);

	void  SortEdgesByWeight();

	void VisualizeEdgesWeights();
	void VisualizeMeshPoints();

	vtkIdTypeArray      * EdgesArray;
	vtkFloatArray       * EdgesWeights;
	vtkIdTypeArray      * EdgesIdsSorted;
	vtkIdList           * PointIds;
	vtkIdList           * CellIds;
	vtkIdType             CurrentEdgeOffset;
};

inline int hmgComputeEdgeWeights::InsertNextEdge(int iEdgeFirstPointId, int iEdgeSecondPointId)
{
	vtkIdType edgeIds[2];
	edgeIds[0] = iEdgeFirstPointId;
	edgeIds[1] = iEdgeSecondPointId;

	vtkIdType nextEdgeIndex = this ->EdgesArray ->InsertNextTupleValue(edgeIds);

	this ->EdgesIdsSorted ->InsertTupleValue(nextEdgeIndex, &nextEdgeIndex);

	//Initialize the weights to make the array grow ...
	float weight = 1.0;

	this ->EdgesWeights ->InsertTupleValue(nextEdgeIndex, &weight);

	return nextEdgeIndex;
}

inline void hmgComputeEdgeWeights::InitializeEdgeTraversal(bool iReverse)
{
	this ->CurrentEdgeOffset = -1;

	if (iReverse == true)
	{
		this ->CurrentEdgeOffset = this ->EdgesArray ->GetNumberOfTuples();
	}
}

inline int hmgComputeEdgeWeights::NextEdgeIndex(int & oEdgeFirstPointId, int & oEdgeSecondPointId)
{
	int   tempEdgeIndex  = -1;
	float tempEdgeWeight = -1.0;

	this ->PointIds ->SetNumberOfIds(2);

	int numEdges = this ->EdgesArray ->GetNumberOfTuples();

	while (++this ->CurrentEdgeOffset < numEdges)
	{
		tempEdgeIndex  = this ->EdgesIdsSorted ->GetValue(this ->CurrentEdgeOffset);
		tempEdgeWeight = this ->EdgesWeights ->GetValue(tempEdgeIndex);

		//skip edges marked as deleted
		if(tempEdgeWeight < 0.0)
		{
			continue;
		}

		//Check if edge has already been deleted and not yet marked as such (it happens with edge collapsing)
		this ->EdgesArray ->GetTupleValue(tempEdgeIndex, this ->PointIds ->GetPointer(0));

		this ->Mesh ->FindCellNeighbors(this ->PointIds, this ->CellIds);

		if (this ->CellIds ->GetNumberOfIds() == 0)
		{
			this ->MarkEdgeDeleted(tempEdgeIndex);
			continue;
		}

		oEdgeFirstPointId  = this ->PointIds ->GetId(0);
		oEdgeSecondPointId = this ->PointIds ->GetId(1);

		return tempEdgeIndex;
	}

	return -1;
}

inline int hmgComputeEdgeWeights::PreviousEdgeIndex(int & oEdgeFirstPointId, int & oEdgeSecondPointId)
{
	int   tempEdgeIndex  = -1;
	float tempEdgeWeight = -1.0;

	this ->PointIds ->SetNumberOfIds(2);

	while (--this ->CurrentEdgeOffset >= 0)
	{
		tempEdgeIndex  = this ->EdgesIdsSorted ->GetValue(this ->CurrentEdgeOffset);
		tempEdgeWeight = this ->EdgesWeights ->GetValue(tempEdgeIndex);

		//skip edges marked as deleted
		if(tempEdgeWeight < 0.0)
		{
			continue;
		}

		//Check if edge has already been deleted and not yet marked as such (it happens with edge collapsing)
		this ->EdgesArray ->GetTupleValue(tempEdgeIndex, this ->PointIds ->GetPointer(0));

		this ->Mesh ->FindCellNeighbors(this ->PointIds, this ->CellIds);

		if (this ->CellIds ->GetNumberOfIds() == 0)
		{
			this ->MarkEdgeDeleted(tempEdgeIndex);
			continue;
		}

		oEdgeFirstPointId  = this ->PointIds ->GetId(0);
		oEdgeSecondPointId = this ->PointIds ->GetId(1);

		return tempEdgeIndex;
	}

	return -1;
}

inline void hmgComputeEdgeWeights::MarkEdgeDeleted(int iEdgeIndex)
{
	this ->SetEdgeWeight(iEdgeIndex, -1.0);
}

inline void hmgComputeEdgeWeights::SetEdgeWeight(int iEdgeIndex, float iEdgeWeight)
{
	HMG_ASSERT2(iEdgeIndex >= 0, iEdgeIndex < this ->EdgesWeights ->GetNumberOfTuples());

	this ->EdgesWeights ->SetValue(iEdgeIndex, iEdgeWeight);
}

inline float hmgComputeEdgeWeights::GetEdgeWeight(int iEdgeIndex)
{
	HMG_ASSERT2(iEdgeIndex >= 0, iEdgeIndex < this ->EdgesWeights ->GetNumberOfTuples());

	return this ->EdgesWeights ->GetValue(iEdgeIndex);
}

#endif /* HMGCOMPUTEEDGEWEIGHTS_H_ */
