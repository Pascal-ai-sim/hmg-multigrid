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
// C++ Interface: hmgComputeEdgeWeights
//


#include "hmgComputeEdgeWeights.h"

#include "hmgMeshViewer.h"

hmgComputeEdgeWeights::hmgComputeEdgeWeights() : hmgComputeWeights()
{
	this ->Mesh           = NULL;
	this ->EdgesArray     = vtkIdTypeArray::New();
	this ->EdgesArray ->SetNumberOfComponents(2);
	this ->EdgesWeights   = vtkFloatArray::New();
	this ->EdgesIdsSorted =	vtkIdTypeArray::New();
	this ->PointIds       = vtkIdList::New();
	this ->PointIds ->Allocate(40);
	this ->CellIds        = vtkIdList::New();
	this ->CellIds ->Allocate(40);

	this ->UnknownsPerNode   = NULL;
	this ->CurrentEdgeOffset = 0;
}

hmgComputeEdgeWeights::~hmgComputeEdgeWeights()
{
	if(this ->EdgesArray)
	{
		this ->EdgesArray ->Delete();
		this ->EdgesArray = NULL;
	}

	if(this ->EdgesWeights)
	{
		this ->EdgesWeights ->Delete();
		this ->EdgesWeights = NULL;
	}

	if(this ->EdgesIdsSorted)
	{
		this ->EdgesIdsSorted ->Delete();
		this ->EdgesIdsSorted = NULL;
	}

	if(this ->PointIds)
	{
		this ->PointIds ->Delete();
		this ->PointIds = NULL;
	}

	if(this ->CellIds)
	{
		this ->CellIds ->Delete();
		this ->CellIds = NULL;
	}
}

void hmgComputeEdgeWeights::Initialize(hmgUnstructuredGrid * iMesh)
{
	hmgComputeWeights::Initialize(iMesh);
}

void hmgComputeEdgeWeights::CreateAllEdges()
{
	int numPoints = this ->Mesh ->GetNumberOfPoints();

	//STEP 1: Preallocate
	int numEstimateEdges = 4 * numPoints;

	this ->EdgesArray     ->SetNumberOfTuples(numEstimateEdges);
	this ->EdgesWeights   ->SetNumberOfValues(numEstimateEdges);
	this ->EdgesIdsSorted ->SetNumberOfValues(numEstimateEdges);

	this ->ResetEdges();

	//STEP 2: Create the edges
	int otherPointId = -1;
	for (int pointId = 0; pointId < numPoints; ++pointId)
	{
		this ->Mesh ->FindPointIdsAround(pointId, this ->PointIds);

		for (int index = 0; index < this ->PointIds ->GetNumberOfIds(); ++index)
		{
			otherPointId = this ->PointIds ->GetId(index);

			//Avoid creating edges twice
			if (pointId < otherPointId)
			{
				//Insert next edge
				this ->InsertNextEdge(pointId, otherPointId);
			}
		}
	}
}

void hmgComputeEdgeWeights::ResetEdges()
{
	this ->EdgesArray     ->Resize(0);
	this ->EdgesWeights   ->Resize(0);
	this ->EdgesIdsSorted ->Resize(0);
}

void hmgComputeEdgeWeights::SortEdgesByWeight()
{
	//Radix sort is O(n) ...
	this ->SortArray.SortWithRadix(this ->EdgesWeights ->GetNumberOfTuples(), this ->EdgesWeights ->GetPointer(0), this ->EdgesIdsSorted ->GetPointer(0));
}


void hmgComputeEdgeWeights::ComputeWeightsMIS()
{
	this ->CreateAllEdges();
}

void hmgComputeEdgeWeights::ComputeWeightsHMG(Mat iSystemMatrix, hmgUnknownsPerNode * iUnknownsPerNode,
                                              vtkIdTypeArray * iCoarseToFineMeshPointIdMapping)
{
	this ->A                     = iSystemMatrix;
	this ->UnknownsPerNode       = iUnknownsPerNode;

#if 0
	MatView(this ->A, PETSC_VIEWER_DRAW_WORLD);
	MatView(this ->A, PETSC_VIEWER_STDOUT_SELF);
#endif

	//STEP 1: Create edges
	this ->CreateAllEdges();

	//STEP 2: Compute weights inspired from AMG
	int numEdges = this ->EdgesArray ->GetNumberOfTuples();

	vtkIdType coarseMeshEdgeIds[2];
	vtkIdType fineMeshEdgeIds[2];

	float normAij;
	float normAji;
	float normAii;
	float normAjj;
	float weight;
	float denominator;

	for (int edgeIndex = 0; edgeIndex < numEdges; ++edgeIndex)
	{
		this ->EdgesArray ->GetTupleValue(edgeIndex, coarseMeshEdgeIds);

		fineMeshEdgeIds[0] = iCoarseToFineMeshPointIdMapping ->GetValue(coarseMeshEdgeIds[0]);
		fineMeshEdgeIds[1] = iCoarseToFineMeshPointIdMapping ->GetValue(coarseMeshEdgeIds[1]);

		normAij = this ->ComputeSubMatrixNorm(fineMeshEdgeIds[0], fineMeshEdgeIds[1], this ->NormType);
		normAji = this ->ComputeSubMatrixNorm(fineMeshEdgeIds[1], fineMeshEdgeIds[0], this ->NormType);
		normAii = this ->ComputeSubMatrixNorm(fineMeshEdgeIds[0], fineMeshEdgeIds[0], this ->NormType);
		normAjj = this ->ComputeSubMatrixNorm(fineMeshEdgeIds[1], fineMeshEdgeIds[1], this ->NormType);

		//ABS has already been taken ...
		denominator = sqrt(normAii * normAjj);

		weight = 0.0;

		if(denominator > 1.0e-100)
		{
			weight = (normAij + normAji) / (2.0 * denominator);
		}

		this ->SetEdgeWeight(edgeIndex, weight);
	}

	//STEP 3: Sort the edges in ascending order
	//Weights could be normalized, but it is not necessary ...
	this ->SortEdgesByWeight();

#if 0
	this ->VisualizeEdgesWeights();
	this->VisualizeMeshPoints();
#endif

	//STEP 4: Mark as deleted the edges that are not to be removed to only
	//        coarsen edges that are "strongly connected" (AMG criteria)
#if 0
	int edgeIndexHalf = numEdges / 2;
	vtkIdType edgeIdSorted;
	for (int edgeIndex = 0; edgeIndex < edgeIndexHalf; ++edgeIndex)
	{
		edgeIdSorted = this->EdgesIdsSorted->GetValue(edgeIndex);
#if 0
		cout << " EdgeIdSorted : " << edgeIdSorted << " weight = " << this ->GetEdgeWeight(edgeIdSorted) << endl;
#endif
		this ->MarkEdgeDeleted(edgeIdSorted);
	}
#endif

#if 0
	vtkIdType edgeIdSorted;
	for (int edgeIndex = 0; edgeIndex < numEdges; ++edgeIndex)
	{
		edgeIdSorted = this->EdgesIdsSorted->GetValue(edgeIndex);
		weight = this->GetEdgeWeight(edgeIdSorted);
#if 0
		cout << " EdgeIdSorted : " << edgeIdSorted << " weight = " << this ->GetEdgeWeight(edgeIdSorted) << endl;
#endif
		if ( weight < 0.08 )
		{
			this ->MarkEdgeDeleted(edgeIdSorted);
		} else
		{
			break;
		}
	}
#endif


	this ->A                     = NULL;
	this ->UnknownsPerNode       = NULL;

}

void hmgComputeEdgeWeights::VisualizeEdgesWeights()
{
	hmgMeshViewer meshViewer;
	meshViewer.Initialize(this ->Mesh);

	this ->InitializeEdgeTraversal();

	int edgeIndex;
	int edgeFirstPointId;
	int edgeSecondPointId;
	std::string weightString;
	float weight;

	while ((edgeIndex = this ->NextEdgeIndex(edgeFirstPointId, edgeSecondPointId)) != -1)
	{
		meshViewer.DrawEdge(edgeFirstPointId, edgeSecondPointId, HMG_BLUE);

		weight = this ->GetEdgeWeight(edgeIndex);
		meshViewer.ConvertFloatToString(weight, weightString);

		meshViewer.DrawTextAtEdge(edgeFirstPointId, edgeSecondPointId, weightString.c_str(), HMG_BLUE);
	}

	meshViewer.DrawPointIds(HMG_GREEN);

	meshViewer.OpenWindow();
	meshViewer.Clear();
}
void hmgComputeEdgeWeights::VisualizeMeshPoints()
{
	hmgMeshViewer meshViewer;
	meshViewer.Initialize(this ->Mesh);

	this ->InitializeEdgeTraversal();

	int edgeIndex;
	int edgeFirstPointId;
	int edgeSecondPointId;
	std::string pointString;

	while ((edgeIndex = this ->NextEdgeIndex(edgeFirstPointId, edgeSecondPointId)) != -1)
	{
		meshViewer.DrawEdge(edgeFirstPointId, edgeSecondPointId, HMG_BLUE);
	}

	for (int pointId = 0; pointId < this->Mesh->GetNumberOfPoints(); ++pointId)
	{
		int unknownId = this->UnknownsPerNode->GetUnknownGlobalId(pointId, 0);
		meshViewer.ConvertIntToString(unknownId, pointString);
		meshViewer.DrawTextAtPoint(pointId, pointString.c_str(), HMG_BLUE);
	}

	meshViewer.OpenWindow();
	meshViewer.Clear();
}
int hmgComputeEdgeWeights::GetNumberOfEdges()
{
	return this ->EdgesArray ->GetNumberOfTuples();
}

