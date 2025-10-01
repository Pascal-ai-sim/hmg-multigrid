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
// C++ Interface: hmgCoarsenMeshEdges
//

#include "hmgCoarsenMeshEdges.h"

#include "hmgMeshIO.h"

#include "vtkPoints.h"
#include "vtkFloatArray.h"
#include "vtkDoubleArray.h"
#include "vtkCharArray.h"
#include "vtkCell.h"
#include "vtkIdList.h"
#include "vtkCellData.h"
#include "vtkPointData.h"
#include "hmgCheckMeshIntegrity.h"
#include "hmgMeshViewer.h"
#include "hmgCoarseLevelData.h"
#include "hmgConvertQuadraticMesh.h"
#include "hmgPrepareFineMesh.h"

#ifdef  HMD_DEBUG_WITH_VIEWER
//#define HMG_DVISU
//#define HMG_DVISU_REMOVE_POINT
#endif

hmgCoarsenMeshEdges::hmgCoarsenMeshEdges()
{
	hmgArray<double, 4> defaultRatios;
	defaultRatios[0] = 1;
	defaultRatios[1] = 2;
	defaultRatios[2] = 4;
	defaultRatios[3] = 8;
	this ->SetCoarseningPointRatios(defaultRatios);

	hmgArray<int, 4> minNumberOfPoints;
	minNumberOfPoints[0] = 0;
	minNumberOfPoints[1] = 10;
	minNumberOfPoints[2] = 100;
	minNumberOfPoints[3] = 1000;
	this ->SetMinNumberOfPoints(minNumberOfPoints);

	InputMesh              = NULL;
	OutputMesh             = NULL;
	InputMeshPrepared      = NULL;
	MeshMaximumTopologicalDimension = 0;
	PrepareAndConvertQuadraticMesh = false;
	InputMeshWasQuadratic          = false;
	this ->QuadraticToLinearPointIdMapping = vtkIdTypeArray::New();
	CoarseningType         = mis;
	SystemMatrix      = NULL;
	UnknownsPerNode   = NULL;

	UsePointWeights     = true;
	ComputeWeights      = NULL;

	PointsMarker           = vtkUnsignedCharArray::New();
	PointsMarker ->Allocate(1000);
	TetgenPointIdsMapping            = vtkIdTypeArray::New();
	TetgenPointIdsMapping ->Allocate(1000);
	TetgenCellIdsMapping             = vtkIdTypeArray::New();
	TetgenCellIdsMapping ->Allocate(1000);
	//Set default value
	MeshTopologicalDimensionName = "MeshTopologicalDimensionName";
	MeshTopologicalDimensionMarker = NULL;
	EdgePointIdsSwapList           = vtkIdTypeArray::New();
	EdgePointIdsSwapList ->SetNumberOfComponents(2);
	EdgePointIdsSwapList ->Allocate(1000);
	EdgeLengthSwapList = vtkFloatArray::New();
	EdgeLengthSwapList ->Allocate(1000);
	EdgeSwapListSortedIndicies = vtkIdList::New();
	EdgeSwapListSortedIndicies ->Allocate(1000);
	PointIdsList                   = vtkIdList::New();
	PointIdsList ->Allocate(50);
	PointIdsAround                 = vtkIdList::New();
	PointIdsAround ->Allocate(30);
	EdgeLengths                    = vtkDoubleArray::New();
	EdgeLengths ->Allocate(50);
	EdgeIndiciesSorted             = vtkIdList::New();
	EdgeIndiciesSorted ->Allocate(50);
	CellPointIds                   = vtkIdList::New();
	CellPointIds ->Allocate(10);
	CellIdsList                     = vtkIdList::New();
	CellIdsList ->Allocate(40);
	MeshViewer            = new hmgMeshViewer;

	CheckMeshIntegrity        = new hmgCheckMeshIntegrity;

	NumInitialPoints          = 0;
	NumFinalPoints            = 0;
	NumRemovePointsSuccessful = 0;
	NumRemovePointsTotal      = 0;

	StalledCollapseProcess = false;
}

hmgCoarsenMeshEdges::~hmgCoarsenMeshEdges()
{
	if(this ->InputMesh)
	{
		this ->InputMesh ->Delete();
		this ->InputMesh = NULL;
	}

	if(this ->OutputMesh)
	{
		this ->OutputMesh ->Delete();
		this ->OutputMesh = NULL;
	}

	if(this ->InputMeshPrepared)
	{
		this ->InputMeshPrepared ->Delete();
		this ->InputMeshPrepared = NULL;
	}

	if(this ->QuadraticToLinearPointIdMapping)
	{
		this ->QuadraticToLinearPointIdMapping ->Delete();
		this ->QuadraticToLinearPointIdMapping = NULL;
	}

	//Not managed here
	SystemMatrix    = NULL;
	UnknownsPerNode = NULL;

	if(ComputeWeights)
	{
		delete ComputeWeights;
		ComputeWeights = NULL;
	}

	if(this ->PointsMarker)
	{
		this ->PointsMarker ->Delete();
		this ->PointsMarker = NULL;
	}

	if(this ->TetgenPointIdsMapping)
	{
		this ->TetgenPointIdsMapping ->Delete();
		this ->TetgenPointIdsMapping = NULL;
	}

	if(this ->TetgenCellIdsMapping)
	{
		this ->TetgenCellIdsMapping ->Delete();
		this ->TetgenCellIdsMapping = NULL;
	}

	if(this ->MeshTopologicalDimensionMarker)
	{
		this ->MeshTopologicalDimensionMarker ->Delete();
		this ->MeshTopologicalDimensionMarker = NULL;
	}

	if(this ->EdgePointIdsSwapList)
	{
		this ->EdgePointIdsSwapList ->Delete();
		this ->EdgePointIdsSwapList = NULL;
	}

	if(this ->EdgeLengthSwapList)
	{
		this ->EdgeLengthSwapList ->Delete();
		this ->EdgeLengthSwapList = NULL;
	}

	if(this ->EdgeSwapListSortedIndicies)
	{
		this ->EdgeSwapListSortedIndicies ->Delete();
		this ->EdgeSwapListSortedIndicies = NULL;
	}

	if(this ->PointIdsList)
	{
		this ->PointIdsList ->Delete();
		this ->PointIdsList = NULL;
	}

	if(this ->PointIdsAround)
	{
		this ->PointIdsAround ->Delete();
		this ->PointIdsAround = NULL;
	}

	if(this ->EdgeLengths)
	{
		this ->EdgeLengths ->Delete();
		this ->EdgeLengths = NULL;
	}

	if(this ->EdgeIndiciesSorted)
	{
		this ->EdgeIndiciesSorted ->Delete();
		this ->EdgeIndiciesSorted = NULL;
	}

	if(this ->CellPointIds)
	{
		this ->CellPointIds ->Delete();
		this ->CellPointIds = NULL;
	}

	if(this ->CellIdsList)
	{
		this ->CellIdsList ->Delete();
		this ->CellIdsList = NULL;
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

void hmgCoarsenMeshEdges::Initialize()
{
	if(this ->InputMesh)
	{
		this ->InputMesh ->Delete();
		this ->InputMesh = NULL;
	}

	if(this ->OutputMesh)
	{
		this ->OutputMesh ->Delete();
		this ->OutputMesh = NULL;
	}

	if(this ->InputMeshPrepared)
	{
		this ->InputMeshPrepared ->Delete();
		this ->InputMeshPrepared = NULL;
	}

	this ->PointsMarker  ->Reset();

	this ->CollapseEdge.SetPreservePointTopoDim(true);
}

void hmgCoarsenMeshEdges::SetInputMesh(hmgUnstructuredGrid * iInputMesh)
{
	if(this ->InputMesh)
	{
		this ->InputMesh ->Delete();
		this ->InputMesh = NULL;
	}

	this ->InputMesh = iInputMesh;
	this ->InputMesh ->Register(NULL);
}

hmgUnstructuredGrid * hmgCoarsenMeshEdges::GetInputMesh()
{
	return this ->InputMesh;
}

hmgUnstructuredGrid * hmgCoarsenMeshEdges::GetOutputMesh()
{
	return this ->OutputMesh;
}

bool hmgCoarsenMeshEdges::IsCollapseProcessStalled()
{
	return this ->StalledCollapseProcess;
}

void hmgCoarsenMeshEdges::SetOutputMesh(hmgUnstructuredGrid * iOutputMesh)
{
	if (this ->OutputMesh && this ->OutputMesh ->GetReferenceCount() <= 0)
	{
		hmgErrorMacro(<<"Invalid ref count.");

	}

	if(iOutputMesh == this ->OutputMesh)
	{
		hmgErrorMacro(<<"Invalid SetOutputMesh");
	}

	//Init order changed for reference count bug hunting ...
	this ->CollapseEdge.Initialize(iOutputMesh);
	this ->SwapEdge.Initialize(iOutputMesh);

	if(this ->UsePointWeights)
	{
		if(this ->ComputeWeights != NULL && dynamic_cast<hmgComputePointWeights*>(this ->ComputeWeights) == NULL)
		{
			delete this ->ComputeWeights;
			this ->ComputeWeights = NULL;
		}

		if(this ->ComputeWeights == NULL)
		{
			this ->ComputeWeights = new hmgComputePointWeights;
		}

		this ->ComputeWeights ->Initialize(iOutputMesh);
	}
	else
	{
		if (this ->ComputeWeights != NULL && dynamic_cast<hmgComputeEdgeWeights*> (this ->ComputeWeights) == NULL)
		{
			delete this ->ComputeWeights;
			this ->ComputeWeights = NULL;
		}

		if (this ->ComputeWeights == NULL)
		{
			this ->ComputeWeights = new hmgComputeEdgeWeights;
		}

		this ->ComputeWeights ->Initialize(iOutputMesh);
	}

	this ->MeshViewer ->Initialize(iOutputMesh);

#ifndef NDEBUG
	this ->CheckMeshIntegrity ->Initialize(iOutputMesh);
	this ->CheckMeshIntegrity ->SetMeshHasBoundaryCells(false);
#endif

	if(this ->OutputMesh)
	{
		this ->OutputMesh ->Delete();
		this ->OutputMesh = NULL;

		if(this ->MeshTopologicalDimensionMarker)
		{
			this ->MeshTopologicalDimensionMarker ->Delete();
			this ->MeshTopologicalDimensionMarker = NULL;
		}
	}

	this ->OutputMesh = iOutputMesh;
	this ->OutputMesh ->Register(NULL);

	//Retrieve the marker for the mesh topological dimension
	this ->MeshTopologicalDimensionMarker = vtkUnsignedCharArray::SafeDownCast(this ->OutputMesh ->GetCellData() ->GetArray(this ->MeshTopologicalDimensionName.c_str()));

	if(this ->MeshTopologicalDimensionMarker == NULL)
	{
		hmgErrorMacro(<<"Could not retrieve the marker for the mesh topological dimension");
	}

	//Must increment the reference count because this ->OutputMesh ->GetCellData() ->GetArray does not do that!
	this ->MeshTopologicalDimensionMarker ->Register(NULL);
}

void hmgCoarsenMeshEdges::SetSytemMatrix(Mat iSystemMatrix)
{
	this ->SystemMatrix = iSystemMatrix;
}

void hmgCoarsenMeshEdges::SetUnknownsPerNode(hmgUnknownsPerNode * iUnknownsPerNode)
{
	this ->UnknownsPerNode = iUnknownsPerNode;
}

void hmgCoarsenMeshEdges::SwapMarkedBoundaryEdge()
{
	//this ->PointsMarker ->GetValue(pointId) == HMG_MARKED_ITER;

	//Overallocate just to avoid to many resize operation by vtk
	int numApproximateEdges = 0.2 * this ->OutputMesh ->GetNumberOfCells();

	this ->EdgePointIdsSwapList ->Resize(numApproximateEdges);
	this ->EdgePointIdsSwapList ->Resize(0);

	this ->EdgeLengthSwapList   ->Resize(numApproximateEdges);
	this ->EdgeLengthSwapList   ->Resize(0);
	this ->EdgeSwapListSortedIndicies ->SetNumberOfIds(numApproximateEdges);
	this ->EdgeSwapListSortedIndicies ->SetNumberOfIds(0);

	//STEP 1: Build list of edges to swap
	//NOTE: Only consider edges of triangle that have at least one point marked HMG_MARKED_ITER

	int numPoints = this ->OutputMesh ->GetNumberOfPoints();

	this ->CellPointIds ->SetNumberOfIds(2);

	int pointTopoDim;
	int edgeEndPointId;
	int edgeIndex;
	float edgeLength2;
	hmgCoords pointCoords;
	hmgCoords otherPointCoords;
	for (int pointId = 0; pointId < numPoints; ++pointId)
	{
		//Only skip deleted points ... skipping marked point does not work well
		if( this ->OutputMesh ->IsPointDeleted(pointId) == true)
		{
			continue;
		}

		pointTopoDim = this ->OutputMesh ->FindPointIdsAround(pointId, this ->PointIdsList);

		this ->CellPointIds ->SetId(0, pointId);

		for (int index = 0; index < this ->PointIdsList ->GetNumberOfIds(); ++index)
		{
			edgeEndPointId = this ->PointIdsList ->GetId(index);

			if(pointId < edgeEndPointId)
			{
				//Found an edge to attempt swapping
				this ->CellPointIds ->SetId(1, edgeEndPointId);

				edgeIndex = this ->EdgePointIdsSwapList ->InsertNextTupleValue(this ->CellPointIds ->GetPointer(0));

				//Compute and store that edge length
				this ->OutputMesh ->GetPoint(pointId, pointCoords.GetPointer());
				this ->OutputMesh ->GetPoint(edgeEndPointId, otherPointCoords.GetPointer());

				HMG_VDISTSQRD(edgeLength2, pointCoords, otherPointCoords, 3);

				this ->EdgeLengthSwapList ->InsertValue(edgeIndex, edgeLength2);

				this ->EdgeSwapListSortedIndicies ->InsertId(edgeIndex, edgeIndex);
			}
		}
	}

	//STEP 2: Sort to swap the longest edge first
	int numEdges = this ->EdgePointIdsSwapList ->GetNumberOfTuples();

	this ->SortArray.SortWithRadix(numEdges, this ->EdgeLengthSwapList ->GetPointer(0), this ->EdgeSwapListSortedIndicies ->GetPointer(0));

	//STEP 3: Swap the edges one by one starting with the longest first
	for (int index = numEdges -1; index >= 0; --index)
	{
		edgeIndex = this ->EdgeSwapListSortedIndicies ->GetId(index);

		this ->EdgePointIdsSwapList ->GetTupleValue(edgeIndex, this ->CellPointIds ->GetPointer(0));

		this ->SwapEdge.SwapBoundaryEdge(this ->CellPointIds ->GetId(0), this ->CellPointIds ->GetId(1));
	}
}

int hmgCoarsenMeshEdges::CoarsenMeshWithEdgeCollapsing()
{
#ifndef NDEBUG
	this ->CheckMeshIntegrity ->Initialize(this ->OutputMesh);
	this ->CheckMeshIntegrity ->SetMeshHasBoundaryCells(false);
	this ->CheckMeshIntegrity ->CheckMesh();
#endif

	hmgComputeEdgeWeights * computeEdgeWeights = dynamic_cast<hmgComputeEdgeWeights*>(this ->ComputeWeights);

	//The Mesh is expected to be compact on input. Otherwise, the computation of the point
	//weights and sorting would need to take that into account.
	//NOTE: Since the mesh coarsening process is recursive, this imposes that the mesh
	//      be made compact after it is coarsened since it is going to be used as the fine mesh
	//      for the next coarsening level.
	HMG_ASSERT(this ->OutputMesh ->GetNumberOfDeletedPoints() == 0);

	//STEP 1: Compute the number of points of each dimension and evaluate the point target for topo dim
	//TODO    Currently the point topo dim is selected based on the cells dimensions, not the topological
	//        mesh part. It might be necessary to change this to have a more independent treatment of the
	//        1D, 2D and 3D topological mesh. Testing is necessary ...
	hmgArray<int, 4> numPointsOfTopoDim;
	HMG_VZERO(numPointsOfTopoDim, 4);

	int   pointTopoDim;
	int   numPoints = this ->OutputMesh ->GetNumberOfPoints();
	for (int pointId = 0; pointId < numPoints; ++pointId)
	{
		pointTopoDim = this ->OutputMesh ->FindPointTopologicalDimension(pointId);

		++numPointsOfTopoDim[pointTopoDim];
	}

	hmgArray<int, 4> numPointsTargetPoints;
	HMG_VZERO(numPointsTargetPoints, 4);

	for (int topoDim = 0; topoDim <= 3; ++topoDim)
	{
		numPointsTargetPoints[topoDim] = HMG_MAX(numPointsOfTopoDim[topoDim]/this ->CoarseningPointRatios[topoDim], this ->MinNumberOfPoints[topoDim]);
	}

	//STEP 2: Traverse the points in ascending order so points of lower topological dimensions are given priority
	//        to preserve the surface mesh better.
	int  edgeIndex;
	int  maxIteration = 5;
	int  edgeFirstPointId = -1;
	int  edgeSecondPointId = -1;

	int  numEdgeCollapsingAttempt    = 0;
	int  numEdgeCollapsingSuccessful = 0;
	float percentageCollapseSuccessful;

	for (int iteration = 0; iteration < maxIteration; ++iteration)
	{
		numEdgeCollapsingAttempt    = 0;
		numEdgeCollapsingSuccessful = 0;

		//NOTE: Deleted points are skipped in
		computeEdgeWeights ->InitializeEdgeTraversal( true );

		while( (edgeIndex = computeEdgeWeights ->PreviousEdgeIndex(edgeFirstPointId, edgeSecondPointId)) != -1)
		{
#if 0
			cout << " EdgeIndex : " << edgeIndex << " weight = " << computeEdgeWeights ->GetEdgeWeight(edgeIndex) << endl;
#endif
			//Check if this edge has points that are marked for this iteration
			//If this is the case, it is skipped for this iteration
			if(this ->PointsMarker ->GetValue(edgeFirstPointId)  == HMG_MARKED_ITER ||
			   this ->PointsMarker ->GetValue(edgeSecondPointId) == HMG_MARKED_ITER   )
			{
				continue;
			}

			++numEdgeCollapsingAttempt;

			if(this ->CollapseEdgeAndMarkPointsAround(edgeFirstPointId, edgeSecondPointId) == true)
			{
				++numEdgeCollapsingSuccessful;

				//Mark edge deleted to skip it in the list ...
				computeEdgeWeights ->MarkEdgeDeleted(edgeIndex);
			}
		}

		//Reset point marker for iteration since this is only a strategy to make the edge collapsing work better
		for (int pointId = 0; pointId < numPoints; ++pointId)
		{
			if(this ->PointsMarker ->GetValue(pointId) == HMG_MARKED_ITER)
			{
				this ->PointsMarker ->SetValue(pointId, HMG_UNMARKED_ITER);
			}
		}

		//If the percentage of successful collapsing is too low, stop the processs since not much
		//can be gained anymore
		percentageCollapseSuccessful = 0.0;

		if(numEdgeCollapsingAttempt > 0)
		{
			percentageCollapseSuccessful = float(numEdgeCollapsingSuccessful) / numEdgeCollapsingAttempt * 100.0;
		}
#if 0
		if(percentageCollapseSuccessful < 25.0)
		{
			hmgMessageMacro(<< "Edge collapsing stopped because percentage of successful collapse was : "<< percentageCollapseSuccessful << ", which is below 25%");
			break;
		}
#endif

		if (this ->CoarseningType == mis)
		{
			computeEdgeWeights ->ComputeWeightsMIS();
		}

		cout << "===>>> Edge Iter : " << iteration
		     << " numEdgeCollapsingAttempt     : " << numEdgeCollapsingAttempt
		     << " numEdgeCollapsingSuccessful  : " << numEdgeCollapsingSuccessful
		     << " percentageCollapseSuccessful : " << percentageCollapseSuccessful << endl;
	}

#ifndef NDEBUG
	this ->CheckMeshIntegrity ->Initialize(this ->OutputMesh);
	this ->CheckMeshIntegrity ->SetMeshHasBoundaryCells(false);
	this ->CheckMeshIntegrity ->CheckMesh();
#endif

	this ->NumFinalPoints = this ->OutputMesh ->GetNumberOfUsedPoints();

	//STEP 3: Compact the output mesh to remove all deleted points from the vtk arrays
	this ->ProlongationOperator.CompactOutputMeshAndUpdateMapping();

	//Replace the current output mesh
	this ->SetOutputMesh(this ->ProlongationOperator.GetOutputMesh());

	return 0;
}

int hmgCoarsenMeshEdges::CoarsenMeshWithEdgeCollapsingAndPointWeights()
{
#ifndef NDEBUG
	this ->CheckMeshIntegrity ->Initialize(this ->OutputMesh);
	this ->CheckMeshIntegrity ->SetMeshHasBoundaryCells(false);
	this ->CheckMeshIntegrity ->CheckMesh();
#endif

	HMG_ASSERT(this ->OutputMesh ->GetNumberOfDeletedPoints() == 0);

	hmgComputePointWeights * computePointWeights = dynamic_cast<hmgComputePointWeights*>(this ->ComputeWeights);

	//STEP 1: Determine the threshold number of points below which the coarsening process is done becasue
	//        enough points have been removed.
	int pointIndex;
	int pointId;
	int edgeFirstPointId = -1;
	int edgeSecondPointId = -1;
//	int maxIteration = 50;
	int maxIteration = 500; //niko => we try to coarsen the harder we can
	int maxCollapseEdgeAround = 3;
	int numPoints = this ->OutputMesh ->GetNumberOfPoints();
	float coarseningFactor = 1.0;
//	float minPercentageCollapse = 99;
	float minPercentageCollapse = 0.01; //niko => we try to coarsen the harder we can

	if(this ->MeshMaximumTopologicalDimension == 3)
	{
//		coarseningFactor = 1.0 / 8.0;
		coarseningFactor = 1.0 / 8000.0; //niko => we try to coarsen the harder we can
	}
	else if(this ->MeshMaximumTopologicalDimension == 2)
	{
//		coarseningFactor = 1.0 / 4.0;
		coarseningFactor = 1.0 / 4000.0; //niko => we try to coarsen the harder we can
	}
	else if(this ->MeshMaximumTopologicalDimension == 1)
	{
//		coarseningFactor = 1.0 / 2.0;
		coarseningFactor = 1.0 / 2000.0; //niko => we try to coarsen the harder we can
	}
	else
	{
		hmgErrorMacro(<<"Must properly set mesh maximum topological dimension.");
	}

	int targetNumPoints = coarseningFactor * numPoints;

	int   numEdgeCollapsingAttempt    = 0;
	int   numEdgeCollapsingSuccessful = 0;
	float percentageCollapseSuccessful;

	for (int iteration = 0; iteration < maxIteration; ++iteration)
	{
		numEdgeCollapsingAttempt    = 0;
		numEdgeCollapsingSuccessful = 0;

		computePointWeights ->InitializePointTraversal(true);

		while ((pointIndex = computePointWeights ->PreviousPointIndex(pointId)) != -1)
		{
#if 0
			cout << " PointId : " << pointId << " weight = " << computePointWeights ->GetPointWeight(pointIndex) << endl;
#endif

			edgeFirstPointId  = pointId;

			//Check if this edge has points that are marked for this iteration
			//If this is the case, it is skipped for this iteration
			if (this ->PointsMarker ->GetValue(edgeFirstPointId) == HMG_MARKED_ITER )
			{
				continue;
			}

			//Find list of potential edges to collapse
			computePointWeights ->FindSortedEdgeToCollapse(pointId, this ->PointIdsAround);

			//Try to collapse them in order (see hmgComputePointWeights ... shortest edge first for MIS ...)
			for (int index = 0; index < this ->PointIdsAround ->GetNumberOfIds(); ++index)
			{
				edgeSecondPointId = this ->PointIdsAround ->GetId(index);

#if 1
				if (this ->PointsMarker ->GetValue(edgeSecondPointId) == HMG_MARKED_ITER)
				{
					continue;
				}
#endif

				++numEdgeCollapsingAttempt;

				if (this ->CollapseEdgeAndMarkPointsAround(edgeFirstPointId, edgeSecondPointId) == true)
				{
					++numEdgeCollapsingSuccessful;
					break;
				}
				else if ( index >= maxCollapseEdgeAround )
				{
					break;
				}
			}

			if(this ->OutputMesh ->GetNumberOfUsedPoints() <= targetNumPoints)
			{
				break;
			}
		}

		//Reset point marker for iteration since this is only a strategy to make the edge collapsing work better
		for (int pointId = 0; pointId < numPoints; ++pointId)
		{
			if (this ->PointsMarker ->GetValue(pointId) == HMG_MARKED_ITER)
			{
				this ->PointsMarker ->SetValue(pointId, HMG_UNMARKED_ITER);
			}
		}

		//If the percentage of successful collapsing is too low, stop the processs since not much
		//can be gained anymore
		percentageCollapseSuccessful = 0.0;

		if (numEdgeCollapsingAttempt > 0)
		{
			percentageCollapseSuccessful = float(numEdgeCollapsingSuccessful) / numEdgeCollapsingAttempt * 100.0;
		}
#if 1
	    if(percentageCollapseSuccessful < minPercentageCollapse)
		{
			this ->StalledCollapseProcess = true;
			hmgMessageMacro(<< "Edge collapsing stopped because percentage of successful collapse was : "<< percentageCollapseSuccessful << ", which is below "<<minPercentageCollapse<<"%");
			break;
		}
#endif

		cout << "===>>> Edge Iter : "              << iteration
			 << " numEdgeCollapsingAttempt     : " << numEdgeCollapsingAttempt
			 << " numEdgeCollapsingSuccessful  : " << numEdgeCollapsingSuccessful
			 << " percentageCollapseSuccessful : " << percentageCollapseSuccessful << endl;
        
#if 1
        if (((iteration % 20) == 0) && (iteration > 0))
        { 
            std::cout<<"Processing Boundary Edge Swapping..."<<std::endl;
            this ->SwapMarkedBoundaryEdge();
        }
#endif

#ifdef HMG_DVISU
	this ->MeshViewer ->DrawMesh();
	this ->MeshViewer ->OpenWindow();
	this ->MeshViewer ->Clear();
#endif

		if(this ->OutputMesh ->GetNumberOfUsedPoints() <= targetNumPoints)
		{
			hmgMessageMacro(<<"Edge collapsing stopped because target number of points was reached.");
			break;
		}
	}

#ifndef NDEBUG
	this ->CheckMeshIntegrity ->Initialize(this ->OutputMesh);
	this ->CheckMeshIntegrity ->SetMeshHasBoundaryCells(false);
	this ->CheckMeshIntegrity ->CheckMesh();
#endif

	this ->NumFinalPoints = this ->OutputMesh ->GetNumberOfUsedPoints();

	//STEP 3: Compact the output mesh to remove all deleted points from the vtk arrays
	this ->ProlongationOperator.CompactOutputMeshAndUpdateMapping();

	//Replace the current output mesh
	this ->SetOutputMesh(this ->ProlongationOperator.GetOutputMesh());

	return 0;
}

bool hmgCoarsenMeshEdges::CollapseEdgeAndMarkPointsAround(int iEdgeFirstPointId, int iEdgeSecondPointId)
{
	HMG_ASSERT2(iEdgeFirstPointId != -1, iEdgeSecondPointId != -1);

	++this ->NumRemovePointsTotal;

#ifdef HMG_DVISU_REMOVE_POINT
	this ->MeshViewer ->DrawCellsMaxTopoDim(1);

	this ->MeshViewer ->DrawTextAtPoint(iEdgeFirstPointId, "Edge to remove by collapsing", HMG_YELLOW);
	this ->MeshViewer ->DrawEdge(iEdgeFirstPointId, iEdgeSecondPointId, HMG_YELLOW);

	this ->MeshViewer ->OpenWindow();
	this ->MeshViewer ->Clear();
#endif

	//STEP 1: Try collapsing the edge
	//Try collapsing
	bool edgeCollapseSuccessful = false;
	//NOTE: iEdgeFirstPointId is the point that is going to be removed
	if (this ->CollapseEdge.Collapse(iEdgeFirstPointId, iEdgeSecondPointId))
	{
		HMG_ASSERT(this ->OutputMesh ->IsPointDeleted(iEdgeFirstPointId) == true);
		HMG_ASSERT(this ->OutputMesh ->IsPointDeleted(iEdgeSecondPointId) == false);

		++this ->NumRemovePointsSuccessful;

		this ->ProlongationOperator.UpdateInputToOutputPointMapping(iEdgeFirstPointId, iEdgeSecondPointId);

		this ->PointsMarker ->SetValue(iEdgeFirstPointId, HMG_DELETED_POINT);

		edgeCollapseSuccessful = true;
	}

	//STEP 2: If successful mark the points around
	//NOTE: The input and output mesh point ids are the same until the mesh is compacted ...
	if(edgeCollapseSuccessful == true)
	{
		this ->OutputMesh ->FindPointIdsAround(iEdgeSecondPointId, this ->PointIdsList);

		int pointId;
		int numPointsAround = this ->PointIdsList ->GetNumberOfIds();
		for (int index = 0; index < numPointsAround; ++index)
		{
			pointId = this ->PointIdsList ->GetId(index);
			if(this ->PointsMarker ->GetValue(pointId) == HMG_UNMARKED_ITER)
			{
				this ->PointsMarker ->SetValue(this ->PointIdsList ->GetId(index), HMG_MARKED_ITER);
			}
		}

#ifdef HMG_DVISU_REMOVE_POINT
	this ->MeshViewer ->DrawCellsMaxTopoDim(1);

	this ->MeshViewer ->DrawTextAtPoint(iEdgeSecondPointId, "Remaining point affect edge collapsing", HMG_GREEN);

	this ->MeshViewer ->OpenWindow();
	this ->MeshViewer ->Clear();
#endif

		return true;
	}

#ifdef HMG_DVISU_REMOVE_POINT
	this ->MeshViewer ->DrawCellsMaxTopoDim(1);

	this ->MeshViewer ->DrawTextAtPoint(iEdgeSecondPointId, "Could not remove point by edge collapsing", HMG_RED);

	this ->MeshViewer ->OpenWindow();
	this ->MeshViewer ->Clear();
#endif

	return false;
}

void hmgCoarsenMeshEdges::ConvertAndPrepareFineMesh()
{
	//STEP 1: Convert the potentially quadratic mesh to a linear one
	//NOTE: This modifies the point ids numbering even in the linear case
	hmgConvertQuadraticMesh convertQuadraticMesh;

	if (this ->InputMeshPrepared != NULL)
	{
		this ->InputMeshPrepared ->Delete();
		this ->InputMeshPrepared = NULL;
	}

	this ->InputMeshPrepared = hmgUnstructuredGrid::New();

	if(convertQuadraticMesh.FromQuadraticToLinear(this ->InputMesh, this ->InputMeshPrepared,
	                                              this ->InputMeshWasQuadratic,
	                                              this ->QuadraticToLinearPointIdMapping) == false)
	{
		hmgErrorMacro(<<"Could not convert input mesh from quadratic to linear");
	}

	//STEP 2: Prepare the topology of the fine mesh to make it suitable for the mesh coarsening algorithm
	//NOTE: This does not modify the point numbering
	hmgPrepareFineMesh prepareFineMesh;
	prepareFineMesh.SetInputMesh(this ->InputMeshPrepared);

	if(prepareFineMesh.Execute())
	{
		hmgErrorMacro(<<"Could not prepare the mesh");
	}

	this ->MeshMaximumTopologicalDimension = prepareFineMesh.GetMeshMaximumTopologicalDimension();
}

int hmgCoarsenMeshEdges::Execute()
{
	//For statistics ... perhaps add more later ...
	NumInitialPoints          = this ->InputMesh ->GetNumberOfUsedPoints();
	HMG_ASSERT(this ->InputMesh ->GetNumberOfPoints() == NumInitialPoints);

	NumFinalPoints            = 0;
	NumRemovePointsSuccessful = 0;
	NumRemovePointsTotal      = 0;

#ifdef HMG_DVISU
	this ->MeshViewer ->Initialize(this ->InputMesh);
	this ->MeshViewer ->DrawCellsMaxTopoDim(2);

	//No deleted points are expected ...
	this ->MeshViewer ->DrawTextAtPoint(0, "Fine Mesh Before Coarsening", HMG_YELLOW);

	this ->MeshViewer ->OpenWindow();
	this ->MeshViewer ->Clear();
#endif

	//STEP 1: Preparation
	if (this ->OutputMesh != NULL)
	{
		this ->OutputMesh ->Delete();
		this ->OutputMesh = NULL;
	}

	//Conversion for input mesh needs to be done only once (when option is turned on
	if (this ->PrepareAndConvertQuadraticMesh)
	{
		this ->ConvertAndPrepareFineMesh();

		hmgUnstructuredGrid * newOutputMesh = hmgUnstructuredGrid::New();

		newOutputMesh ->DeepCopy(this ->InputMeshPrepared);

		this ->SetOutputMesh(newOutputMesh);
		newOutputMesh ->Delete();

		//NOTE: This is initialize with the input mesh that may have been converted from a quadratic mesh
		//      It is necessary to initialize it to keep track of the mapping for point ids.
		//      This mapping will be added
		this ->ProlongationOperator.Initialize(this ->InputMesh, this ->OutputMesh,
		                                       this ->QuadraticToLinearPointIdMapping);
	}
	else
	{
		hmgUnstructuredGrid * newOutputMesh = hmgUnstructuredGrid::New();

		newOutputMesh ->DeepCopy(this ->InputMesh);

		this ->SetOutputMesh(newOutputMesh);
		newOutputMesh ->Delete();

		this ->ProlongationOperator.Initialize(this ->InputMesh, this ->OutputMesh);
	}

#ifndef NDEBUG
	//check the mesh once it has been prepared and converted
	this ->CheckMeshIntegrity ->Initialize(this ->OutputMesh);
	this ->CheckMeshIntegrity ->SetMeshHasBoundaryCells(true);
	//TODO: for 2-D must be false ... needs to be adjusted
	this ->CheckMeshIntegrity ->SetCheckTopology(true);
	this ->CheckMeshIntegrity ->SetCheckFaceOrientation(true);
	this ->CheckMeshIntegrity ->SetCheckVolumes(true);
	this ->CheckMeshIntegrity ->CheckMesh();
#endif

	int numMeshPoints = this ->OutputMesh ->GetNumberOfPoints();

	this ->PointsMarker ->SetNumberOfTuples(numMeshPoints);

	for (int pointId = 0; pointId < numMeshPoints; ++pointId)
	{
		this ->PointsMarker  ->SetValue(pointId, HMG_UNMARKED_ITER);
	}

	//STEP 2: Compute edge weights
	if(this ->CoarseningType == mis)
	{
		this ->ComputeWeights ->ComputeWeightsMIS();
	}
	else if(this ->CoarseningType == hmg)
	{
		this ->ComputeWeights ->ComputeWeightsHMG(this ->SystemMatrix, this ->UnknownsPerNode,
												  this ->ProlongationOperator.GetFirstInputPointIdMapping());
	}
	else
	{
		hmgErrorMacro(<<"Invalid coarsening type.");
		return 1;
	}

	if( this ->MeshMaximumTopologicalDimension != 1 ||
		this ->MeshMaximumTopologicalDimension != 2 ||
		this ->MeshMaximumTopologicalDimension != 3   )
	{
		hmgMessageMacro(<<"Maximum topologoical dimension was not set, so it is computed.");

		int numCells = this ->OutputMesh ->GetNumberOfCells();

		this ->MeshMaximumTopologicalDimension = 0;
		int cellTopoDim;
		for (int cellId = 0; cellId < numCells; ++cellId)
		{
			if(this ->OutputMesh ->IsCellDeleted(cellId) == true)
			{
				continue;
			}

			cellTopoDim = this ->OutputMesh ->GetCellTopologicalDimension(cellId);

			this ->MeshMaximumTopologicalDimension = HMG_MAX(this ->MeshMaximumTopologicalDimension, cellTopoDim);
		}
	}

	//STEP 3: Coarsen the mesh with mesh edge collapsing
	if(this ->UsePointWeights)
	{
		this ->CoarsenMeshWithEdgeCollapsingAndPointWeights();
	}
	else
	{
		this ->CoarsenMeshWithEdgeCollapsing();
	}

	this ->OutputMesh ->BuildLinks();

	//Print some stats for now ...
	float percentageSuccessfulRemovePoints = 0.0;

	if(this ->NumRemovePointsTotal)
	{
		percentageSuccessfulRemovePoints = float(this ->NumRemovePointsSuccessful) / this ->NumRemovePointsTotal * 100.0;
	}

	this ->NumFinalPoints = this ->OutputMesh ->GetNumberOfUsedPoints();

	hmgMessageMacro(<<"Number of initial points                 : " << this ->NumInitialPoints << "\n"
	                <<"Number of final points                   : " << this ->NumFinalPoints   << "\n"
	                <<"Percentage of points successfully removed: " << percentageSuccessfulRemovePoints << "\n"
	                <<"Number of points removed successfully    : " << this ->NumRemovePointsSuccessful << "\n"
	                <<"Number of points removed attempted       : " << this ->NumRemovePointsTotal << endl);

#ifdef HMG_DVISU
	this ->MeshViewer ->DrawCellsMaxTopoDim(2);

	//No deleted points are expected ...
	this ->MeshViewer ->DrawTextAtPoint(0, "Coarse Mesh After Coarsening with Pure Edge Collapsing", HMG_GREEN);

	this ->MeshViewer ->OpenWindow();
	this ->MeshViewer ->Clear();
#endif

#ifndef NDEBUG
	this ->CheckMeshIntegrity ->Initialize(this ->OutputMesh);
	this ->CheckMeshIntegrity ->SetMeshHasBoundaryCells(false);
	this ->CheckMeshIntegrity ->CheckMesh();
#endif

	return 0;
}
