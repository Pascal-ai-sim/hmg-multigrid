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
// C++ Interface: hmgComputePointWeights
//

#include "hmgComputePointWeights.h"

#include "hmgMeshViewer.h"

#include "vtkMath.h"

//#define HMG_VISU_EDGE_WEIGHTS
//#define HMG_VISU_POINT_WEIGHTS
//#define HMG_VISU_MAX_DIRECTIONS
//#define HMG_VISU_POINTS_AROUND

hmgComputePointWeights::hmgComputePointWeights() : hmgComputeWeights()
{
	this ->PointsWeights          = vtkFloatArray::New();
	this ->PointsIdsSorted        = vtkIdTypeArray::New();
	this ->PointsDegreeAnisotropy = vtkFloatArray::New();
	this ->PointsMaxDirection     = vtkDoubleArray::New();
	this ->PointsMaxDirection ->SetNumberOfComponents(3);

	this ->PointIdsAround  = vtkIdList::New();
	this ->PointIdsAround ->Allocate(50);
	this ->TempCellIds     = vtkIdList::New();
	this ->TempCellIds ->Allocate(50);

	this ->EdgesWeights    = vtkDoubleArray::New();
	this ->EdgesWeights ->Allocate(30);
	this ->EdgesDirections = vtkDoubleArray::New();
	this ->EdgesDirections ->SetNumberOfComponents(3);
	this ->EdgesDirections ->SetNumberOfTuples(30);

	this ->CurrentPointOffset = 0;

	this ->MeshViewer         = new hmgMeshViewer;
}

hmgComputePointWeights::~hmgComputePointWeights()
{
	if(this ->PointsWeights)
	{
		this ->PointsWeights ->Delete();
		this ->PointsWeights = NULL;
	}

	if(this ->PointsIdsSorted)
	{
		this ->PointsIdsSorted ->Delete();
		this ->PointsIdsSorted = NULL;
	}

	if(this ->PointsDegreeAnisotropy)
	{
		this ->PointsDegreeAnisotropy ->Delete();
		this ->PointsDegreeAnisotropy = NULL;
	}

	if(this ->PointsMaxDirection)
	{
		this ->PointsMaxDirection ->Delete();
		this ->PointsMaxDirection = NULL;
	}

	if(this ->PointIdsAround)
	{
		this ->PointIdsAround ->Delete();
		this ->PointIdsAround = NULL;
	}

	if(this ->TempCellIds)
	{
		this ->TempCellIds ->Delete();
		this ->TempCellIds = NULL;
	}

	if(this ->EdgesWeights)
	{
		this ->EdgesWeights ->Delete();
		this ->EdgesWeights = NULL;
	}

	if(this ->EdgesDirections)
	{
		this ->EdgesDirections ->Delete();
		this ->EdgesDirections = NULL;
	}

	if(this ->MeshViewer)
	{
		delete this ->MeshViewer;
		this ->MeshViewer = NULL;
	}
}

void hmgComputePointWeights::Initialize(hmgUnstructuredGrid * iMesh)
{
	hmgComputeWeights::Initialize(iMesh);

	this ->MeshViewer ->Initialize(iMesh);
}

void hmgComputePointWeights::CreatePointsWeights()
{
	int numPoints = this ->Mesh ->GetNumberOfPoints();

	this ->PointsWeights          ->SetNumberOfValues(numPoints);
	this ->PointsIdsSorted        ->SetNumberOfValues(numPoints);
	this ->PointsDegreeAnisotropy ->SetNumberOfValues(numPoints);
	this ->PointsMaxDirection     ->SetNumberOfTuples(numPoints);

	for (int pointId = 0; pointId < numPoints; ++pointId)
	{
		this ->PointsWeights          ->SetValue(pointId, 0.0);
		this ->PointsIdsSorted        ->SetValue(pointId, pointId);
		this ->PointsDegreeAnisotropy ->SetValue(pointId, 0.0);
	}
}

void hmgComputePointWeights::ResetPointsWeights()
{
	this ->PointsWeights          ->Resize(0);
	this ->PointsIdsSorted        ->Resize(0);
	this ->PointsDegreeAnisotropy ->Resize(0);
	this ->PointsMaxDirection     ->Resize(0);
}

void hmgComputePointWeights::SortPointsByWeight()
{
	//Radix sort is O(n) ...
	this ->SortArray.SortWithRadix(this ->PointsWeights ->GetNumberOfTuples(), this ->PointsWeights ->GetPointer(0), this ->PointsIdsSorted ->GetPointer(0));
}

void hmgComputePointWeights::VisualizeMaxDirections()
{
	vtkDoubleArray * pointDistance2 = vtkDoubleArray::New();
	pointDistance2 ->Allocate(30);

	this ->InitializePointTraversal();

	int pointIndex;
	int nextPointId;
	std::string degreeAnisotropyString;
	float degreeAnisotropy;
	hmgCoords maxDirection;
	hmgCoords baseCoords;
	hmgCoords tipCoords;
	double    averageEdgeLength;
	double    scale;

	while ((pointIndex = this ->NextPointIndex(nextPointId)) != -1)
	{
		//Find the average length of edges around
		this ->Mesh ->FindPointIdsAroundSortedByDistance(nextPointId, this ->PointIdsAround, pointDistance2);

		averageEdgeLength = 0.0;

		for (int index = 0; index < pointDistance2 ->GetNumberOfTuples(); ++index)
		{
			averageEdgeLength += sqrt(pointDistance2 ->GetValue(index));
		}

		averageEdgeLength /= pointDistance2 ->GetNumberOfTuples();
		scale             = averageEdgeLength * 0.25;

		//Retrieve the point degree of anisotropy and the max direction
		degreeAnisotropy = this ->PointsDegreeAnisotropy ->GetValue(nextPointId);
		this ->MeshViewer ->ConvertFloatToString(degreeAnisotropy, degreeAnisotropyString);

		this ->MeshViewer ->DrawTextAtPoint(nextPointId, degreeAnisotropyString.c_str(), HMG_BLUE);

		this ->PointsMaxDirection ->GetTuple(nextPointId, maxDirection.GetPointer());

		//Draw the maximum direction and the point weight
		this ->Mesh ->GetPoint(nextPointId, baseCoords.GetPointer());

		HMG_VSCALE_ADD(tipCoords, baseCoords, scale, maxDirection, 3);

		this ->MeshViewer ->DrawEdge(baseCoords, tipCoords, HMG_GREEN);
	}

	this ->MeshViewer ->OpenWindow();
	this ->MeshViewer ->Clear();

	pointDistance2 ->Delete();
	pointDistance2 = NULL;
}
void hmgComputePointWeights::VisualizePointsWeights()
{
	this ->MeshViewer ->Initialize(this ->Mesh);

	this ->InitializePointTraversal();

	int pointIndex;
	int nextPointId;
	std::string weightString;
	float weight;

	while ((pointIndex = this ->NextPointIndex(nextPointId)) != -1)
	{
		weight = this ->GetPointWeight(nextPointId);
		this ->MeshViewer ->ConvertFloatToString(weight, weightString);

		this ->MeshViewer ->DrawTextAtPoint(nextPointId, weightString.c_str(), HMG_BLUE);
	}

	this ->MeshViewer ->OpenWindow();
	this ->MeshViewer ->Clear();
}

void hmgComputePointWeights::VisualizeMeshPoints()
{
	this ->MeshViewer ->Initialize(this ->Mesh);

	this ->MeshViewer ->DrawPointIds(HMG_BLUE);

	this ->MeshViewer ->OpenWindow();
	this ->MeshViewer ->Clear();
}

void hmgComputePointWeights::ComputeWeightsMIS()
{
	this ->CreatePointsWeights();

	//Nothing else needed for MIS
}

void hmgComputePointWeights::ComputeWeightsHMG(Mat iSystemMatrix, hmgUnknownsPerNode * iUnknownsPerNode,
							                   vtkIdTypeArray * iCoarseToFineMeshPointIdMapping)
{
	this ->A                     = iSystemMatrix;
	this ->UnknownsPerNode       = iUnknownsPerNode;

	//STEP 1: Create edges
	this ->CreatePointsWeights();

	//STEP 2: Compute weights inspired from AMG
	float     pointMaxConnectionWeight;
	hmgCoords maxConnectionDirection;
	float     degreeAnisotropy;

	int numPoints = this ->Mesh ->GetNumberOfPoints();

	for (int pointId = 0; pointId < numPoints; ++pointId)
	{
		if(this ->Mesh ->IsPointDeleted(pointId) == true)
		{
			continue;
		}

		this ->ComputeWeightAtPoint(pointId, iCoarseToFineMeshPointIdMapping, pointMaxConnectionWeight, maxConnectionDirection, degreeAnisotropy);

		this ->PointsWeights          ->SetValue(pointId, pointMaxConnectionWeight);
		this ->PointsDegreeAnisotropy ->SetValue(pointId, degreeAnisotropy);
		this ->PointsMaxDirection     ->SetTuple(pointId, maxConnectionDirection.GetPointer());
	}

	//STEP 3: Sort points by weights
	this ->SortPointsByWeight();

	this ->A                     = NULL;
	this ->UnknownsPerNode       = NULL;

#ifdef HMG_VISU_EDGE_WEIGHTS
	this ->MeshViewer ->OpenWindow();
	this ->MeshViewer ->Clear();
#endif

#ifdef HMG_VISU_POINT_WEIGHTS
	this ->VisualizePointsWeights();
#endif

#ifdef HMG_VISU_MAX_DIRECTIONS
	this ->VisualizeMaxDirections();
#endif
}

void hmgComputePointWeights::FindSortedEdgeToCollapse(int iPointId, vtkIdList * iSortedPointId)
{
	//STEP 1: If point is anistropic, just sort points around to collapse the shortest edge first

	float     degreeAnisotropy = this ->PointsDegreeAnisotropy ->GetValue(iPointId);
	hmgCoords maxConnectionDirection;
	this ->PointsMaxDirection ->GetTuple(iPointId, maxConnectionDirection.GetPointer());

	bool pointIsAnisotropic = false;

	if(degreeAnisotropy > 0.3)
	{
		pointIsAnisotropic = true;
	}

	//STEP 2: Find points around only for edges that are of the same topological dimension as the point
	//        since the edge collapsing is only for such edges.
	this ->PointIdsAround ->Reset();

	//Find the min topo dim
	int cellId;
	int cellTopoDim;

	int minTopoDim = 3;
	this ->Mesh ->GetPointCells(iPointId, this ->TempCellIds);

	for (int pointIndex = 0; pointIndex < this ->TempCellIds ->GetNumberOfIds(); ++pointIndex)
	{
		cellId = this ->TempCellIds ->GetId(pointIndex);

		HMG_ASSERT(this ->Mesh ->IsCellDeleted(cellId) == false);

		cellTopoDim = this ->Mesh ->GetCellTopologicalDimension(cellId);

		minTopoDim = HMG_MIN(minTopoDim, cellTopoDim);
	}

	HMG_ASSERT2(minTopoDim >= 0, minTopoDim <= 3);

	//Find the end point ids by using only cells of the same topological dimension as the point
	int       tempTopoDim;
	vtkIdType numCellPoints;
	vtkIdType * cellPointIds;

	for (int index = 0; index < this ->TempCellIds ->GetNumberOfIds(); ++index)
	{
		cellId = this ->TempCellIds ->GetId(index);

		tempTopoDim = this ->Mesh ->GetCellTopologicalDimension(cellId);

		if (tempTopoDim != minTopoDim)
		{
			continue;
		}

		this ->Mesh ->GetCellPoints(cellId, numCellPoints, cellPointIds);

		for (int pointIndex = 0; pointIndex < numCellPoints; ++pointIndex)
		{
			if (cellPointIds[pointIndex] != iPointId)
			{
				this ->PointIdsAround ->InsertUniqueId(cellPointIds[pointIndex]);
			}
		}
	}

	//STEP 3: Compute edge weights
	hmgCoords pointCoords;
	hmgCoords pointAroundCoords;
	hmgCoords edgeDirection;
	double    edgeProjection;
	double    edgeWeight;
	double    edgeLength;
	double    scale;
	int       endPointId;

	int numEdges = this ->PointIdsAround ->GetNumberOfIds();

	//Reset to zero to only include points that are sufficiently aligned with the preferred direction
	this ->EdgesWeights ->SetNumberOfValues(0);
	iSortedPointId      ->SetNumberOfIds(0);

	this ->Mesh ->GetPoint(iPointId, pointCoords.GetPointer());

#ifdef HMG_VISU_POINTS_AROUND
	double averageEdgeLength = 0.0;
#endif

	for (int edgeIndex = 0; edgeIndex < numEdges; ++edgeIndex)
	{
		endPointId = this ->PointIdsAround ->GetId(edgeIndex);
		this ->Mesh ->GetPoint(endPointId, pointAroundCoords.GetPointer());

		HMG_VSUB(edgeDirection, pointAroundCoords, pointCoords, 3);
		HMG_VDOT(edgeLength, edgeDirection, edgeDirection, 3);
		edgeLength = sqrt(edgeLength);
		scale = 1.0 / edgeLength;

		HMG_VSCALE(edgeDirection, scale, edgeDirection, 3);

#ifdef HMG_VISU_POINTS_AROUND
	    averageEdgeLength += edgeLength;
#endif

		if (pointIsAnisotropic)
		{
			HMG_VDOT(edgeProjection, edgeDirection, maxConnectionDirection, 3);
			edgeProjection = HMG_ABS(edgeProjection);

			edgeWeight = 10e10;

			if (edgeProjection > 10e-10)
			{
				edgeWeight = HMG_ABS(1.0 - edgeProjection) * edgeLength;
			}
		}
		else
		{
			edgeProjection = 1.0;
			edgeWeight     = edgeLength;
		}

		this ->EdgesWeights ->InsertNextValue(edgeWeight);
		iSortedPointId ->InsertNextId(endPointId);

		HMG_ASSERT(this ->EdgesWeights ->GetNumberOfTuples() == iSortedPointId ->GetNumberOfIds());
	}

	//STEP 4: Sort the edge based on edge selection weight so collapse the one with the min inverse edge connection weight first
	//        In other words, try to collapse the edge with the maximum edge connection first
	//
	hmgSortArray::SortWithInsertion(this ->EdgesWeights ->GetNumberOfTuples(), this ->EdgesWeights ->GetPointer(0), iSortedPointId ->GetPointer(0));

	if(pointIsAnisotropic)
	{
		//Only keep the best two edges (most likely to be aligned with the max connection direction)
		int newMaxEdges = HMG_MIN(this ->EdgesWeights ->GetNumberOfTuples(), 2);
		this ->EdgesWeights ->Resize(newMaxEdges);
		iSortedPointId      ->SetNumberOfIds(newMaxEdges);
	}

#ifdef HMG_VISU_POINTS_AROUND

	//Draw outline of mesh
	this ->MeshViewer ->DrawCellsMaxTopoDim(1, false);

	//Draw maximum direction
	hmgCoords tipCoords;
	std::string maxDirString = "Max Direction";

	averageEdgeLength /= numEdges;

	//Max connection is unit normal ...
	scale = averageEdgeLength * 2.0;
	hmgCoords maxDirScaled;

	HMG_VSCALE(maxDirScaled, scale, maxConnectionDirection, 3);

	HMG_VADD(tipCoords, pointCoords, maxDirScaled, 3);
	this ->MeshViewer ->DrawEdge(pointCoords, tipCoords, HMG_GREEN);

	this ->MeshViewer ->DrawText(tipCoords, maxDirString.c_str(), HMG_GREEN);

	//Draw edges
	std::string edgeIndexString;
	std::string edgeWeightString;
	std::string edgeLabelString;

	for (int index = 0; index < this ->EdgesWeights ->GetNumberOfTuples(); ++index)
	{
		cout << " Edge Index : " << index << " Edge Weight : " << this ->EdgesWeights ->GetValue(index) << endl;

		this ->MeshViewer ->ConvertFloatToString(this ->EdgesWeights ->GetValue(index), edgeWeightString);
		this ->MeshViewer ->ConvertIntToString(index, edgeIndexString);

		edgeLabelString = edgeIndexString + " , " + edgeWeightString;

		this ->MeshViewer ->DrawEdge(iPointId, iSortedPointId ->GetId(index), HMG_YELLOW);
		this ->MeshViewer ->DrawTextAtPoint(iSortedPointId ->GetId(index), edgeLabelString.c_str(), HMG_YELLOW);
	}

	//Draw other edges around
	for (int edgeIndex = 0; edgeIndex < this ->PointIdsAround ->GetNumberOfIds(); ++edgeIndex)
	{
		endPointId = this ->PointIdsAround ->GetId(edgeIndex);

		if(iSortedPointId ->IsId(endPointId) == -1)
		{
			this ->MeshViewer ->DrawEdge(iPointId, endPointId, HMG_ORANGE);
		}
	}

	this ->MeshViewer ->OpenWindow();
	this ->MeshViewer ->Clear();

#endif
}

void hmgComputePointWeights::ComputeWeightAtPoint(int iPointId, vtkIdTypeArray * iCoarseToFineMeshPointIdMapping,
                                                  float & oPointMaxConnectionWeight,
                                                  hmgCoords & oMaxConnectionDirection, float & oDegreeAnisotropy)
{
	oPointMaxConnectionWeight = 0.0;
	HMG_VZERO(oMaxConnectionDirection, 3);
	oMaxConnectionDirection[0] = 1.0;
	oDegreeAnisotropy = 0.0;

	//STEP 1: Create list of edges around point
	this ->Mesh ->FindPointIdsAround(iPointId, this ->PointIdsAround);

	//STEP 2: Find edge with max connection strength and store that weight as oPointMaxConnectionWeight
	//        and the direction as oMaxConnectionDirection.
	//        Also find the temporary min direction
	vtkIdType fineMeshEdgeIds[2];

	float     normAij;
	float     normAji;
	float     normAii;
	float     normAjj;
	float     denominator;
	hmgCoords pointAroundCoords;
	hmgCoords pointCoords;
	hmgCoords edgeDirection;
	double    edgeWeight;
	float     minConnectionWeight = 1.0;
	hmgCoords minConnectionDirection;
	HMG_VZERO(minConnectionDirection, 3);
	minConnectionDirection[1] = 1.0;
	int       coarseEndPointId;

	int numEdges = this ->PointIdsAround ->GetNumberOfIds();

	fineMeshEdgeIds[0] = iCoarseToFineMeshPointIdMapping ->GetValue(iPointId);

	this ->Mesh ->GetPoint(iPointId, pointCoords.GetPointer());

	this ->EdgesWeights    ->SetNumberOfValues(numEdges);
	this ->EdgesDirections ->SetNumberOfTuples(numEdges);

	for (int edgeIndex = 0; edgeIndex < numEdges; ++edgeIndex)
	{
		coarseEndPointId = this ->PointIdsAround ->GetId(edgeIndex);

		fineMeshEdgeIds[1] = iCoarseToFineMeshPointIdMapping ->GetValue(coarseEndPointId);

		normAij = this ->ComputeSubMatrixNorm(fineMeshEdgeIds[0], fineMeshEdgeIds[1], this ->NormType);
		normAji = this ->ComputeSubMatrixNorm(fineMeshEdgeIds[1], fineMeshEdgeIds[0], this ->NormType);
		normAii = this ->ComputeSubMatrixNorm(fineMeshEdgeIds[0], fineMeshEdgeIds[0], this ->NormType);
		normAjj = this ->ComputeSubMatrixNorm(fineMeshEdgeIds[1], fineMeshEdgeIds[1], this ->NormType);

		//ABS has already been taken ...
		denominator = sqrt(normAii * normAjj);

		edgeWeight = 0.0;

		if (denominator > 1.0e-100)
		{
			edgeWeight = (normAij + normAji) / (2.0 * denominator);
		}

		//Compute edge direction and store it
		this ->Mesh ->GetPoint(coarseEndPointId, pointAroundCoords.GetPointer());
		HMG_VSUB(edgeDirection, pointAroundCoords, pointCoords, 3);

		this ->EdgesDirections ->SetTuple(edgeIndex, edgeDirection.GetPointer());
		this ->EdgesWeights    ->SetValue(edgeIndex, edgeWeight);

		if(edgeWeight > oPointMaxConnectionWeight)
		{
			oPointMaxConnectionWeight = edgeWeight;

			HMG_VSUB(oMaxConnectionDirection, pointAroundCoords, pointCoords, 3);
		}

		if(edgeWeight < minConnectionWeight)
		{
			minConnectionWeight = edgeWeight;
			HMG_VSUB(minConnectionDirection, pointAroundCoords, pointCoords, 3);
		}

#ifdef HMG_VISU_EDGE_WEIGHTS
		std::string weightString;
		if(iPointId < coarseEndPointId)
		{
			this ->MeshViewer ->DrawEdge(iPointId, coarseEndPointId, HMG_BLUE);

			this ->MeshViewer ->ConvertFloatToString(edgeWeight, weightString);
			this ->MeshViewer ->DrawTextAtEdge(iPointId, coarseEndPointId, weightString.c_str(), HMG_BLUE);
		}
#endif
	}

	//STEP 3: Compute the cross product between the max and the min ... normal
	hmgCoords normal;

	vtkMath::Cross(oMaxConnectionDirection.GetPointer(), minConnectionDirection.GetPointer(), normal.GetPointer());

	//STEP 4: Compute the cross product between the "normal" and the max to find the min direction
	vtkMath::Cross(normal.GetPointer(), oMaxConnectionDirection.GetPointer(), minConnectionDirection.GetPointer());

	//Make the min and max vector unit normal
	double maxDirectionLength;
	double minDirectionLength;

	HMG_VNORMALIZE(oMaxConnectionDirection, maxDirectionLength, oMaxConnectionDirection, 3);
	HMG_VNORMALIZE(minConnectionDirection,  minDirectionLength, minConnectionDirection,  3);

	if(minDirectionLength < 10e-10 || oPointMaxConnectionWeight < 10e-10)
	{
		//We are in the isotropic case for sure
		oDegreeAnisotropy = 0.0;
		return;
	}

	//STEP 5: Project all edges, with direction along edges and length equal to connection weight, on the min
	//       direction to compute the average strength connection in that direction.
	double averageMinWeight = 0.0;
	int numWeights = 0;

	for (int edgeIndex = 0; edgeIndex < numEdges; ++edgeIndex)
	{
		//Retrieve direction for that edge and its weight from the previous computation
		edgeWeight = this ->EdgesWeights ->GetValue(edgeIndex);

		if (edgeWeight > 0.0)
		{
			++numWeights;
			averageMinWeight += edgeWeight;
		}
	}

	averageMinWeight /= numWeights;

	//STEP 6: Compute the degree of anisotropy as the min connection average over the max
	oDegreeAnisotropy = 1.0 - averageMinWeight / oPointMaxConnectionWeight;
	oDegreeAnisotropy = HMG_ABS(oDegreeAnisotropy);

	HMG_ASSERT2(oDegreeAnisotropy >= 0.0, oDegreeAnisotropy <= 1.0);
}

