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
// C++ Interface: hmgPrepareFineMesh
//

#include "hmgPrepareFineMesh.h"

#include "hmgMacro.h"
#include "hmgCheckMeshIntegrity.h"
#include "hmgMeshViewer.h"

#include "vtkGenericCell.h"
#include "vtkPolyData.h"
#include "vtkUnstructuredGrid.h"
#include "vtkCell.h"
#include "vtkUnsignedCharArray.h"
#include "vtkIdTypeArray.h"
#include "vtkCellArray.h"
#include "vtkPointData.h"
#include "vtkCellData.h"
#include "vtkMath.h"
#include "hmgUnstructuredGrid.h"

#define JUNCTION_TRUE  1
#define JUNCTION_FALSE 0

#ifdef HMD_DEBUG_WITH_VIEWER
//#define HMG_DVISU
//#define HMG_DVISU_DELETE_CELL
//#define HMG_DVISU_INSERT_CELL
#endif

#ifndef NDEBUG
//1: Low
//2: Medium
//3: High
#define DEBUG_LEVEL 1
#endif

hmgPrepareFineMesh::hmgPrepareFineMesh()
{
	InputMesh             = NULL;
	this ->SetFeatureAngle(135.0);
	NeighborCellIds       = vtkIdList::New();
	NeighborCellIds   ->Allocate(20);
	CellPointIds          = vtkIdList::New();
	CellPointIds ->Allocate(20);
	CellIdsToDelete       = vtkIdList::New();
	CellIdsToDelete ->Allocate(20);
	GenericCell           = vtkGenericCell::New();
	CellsTopoMeshMarker   = vtkUnsignedCharArray::New();
	CellsJunctionMarker   = vtkUnsignedCharArray::New();
	MeshViewer            = new hmgMeshViewer;

	CheckMeshIntegrity    = new hmgCheckMeshIntegrity;

	MeshTopologicalDimensionName = "MeshTopologicalDimensionName";
	MeshMaximumTopologicalDimension = 0;
}

hmgPrepareFineMesh::~hmgPrepareFineMesh()
{
	if(this ->InputMesh != NULL)
	{
		this ->InputMesh ->Delete();
		this ->InputMesh = NULL;
	}

	if(this ->NeighborCellIds != NULL)
	{
		this ->NeighborCellIds ->Delete();
		this ->NeighborCellIds = NULL;
	}

	if(this ->CellPointIds != NULL)
	{
		this ->CellPointIds ->Delete();
		this ->CellPointIds = NULL;
	}

	if(this ->CellIdsToDelete != NULL)
	{
		this ->CellIdsToDelete ->Delete();
		this ->CellIdsToDelete = NULL;
	}

	if(this ->GenericCell)
	{
		this ->GenericCell ->Delete();
		this ->GenericCell = NULL;
	}

	if(this ->CellsTopoMeshMarker != NULL)
	{
		this ->CellsTopoMeshMarker ->Delete();
		this ->CellsTopoMeshMarker = NULL;
	}

	if(this ->CellsJunctionMarker != NULL)
	{
		this ->CellsJunctionMarker ->Delete();
		this ->CellsJunctionMarker = NULL;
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

int hmgPrepareFineMesh::SetInputMesh(hmgUnstructuredGrid * iInputMesh)
{
	HMG_ASSERT(iInputMesh != NULL);

	if(this ->InputMesh != NULL)
	{
		this ->InputMesh ->Delete();
		this ->InputMesh = NULL;
	}

	this ->InputMesh = iInputMesh;
	//Since this is not a vtk object,NULL is passed
	this ->InputMesh ->Register(NULL);

	this ->CellAngle.Initialize(this ->InputMesh);

	return 0;
}

void hmgPrepareFineMesh::SetFeatureAngle(double iFeatureAngle)
{
	this ->FeatureAngle = iFeatureAngle;
	this ->CosineFeatureAngle = cos(this ->FeatureAngle * vtkMath::DegreesToRadians());
}

double hmgPrepareFineMesh::GetFeatureAngle()
{
	return this ->FeatureAngle;
}

void hmgPrepareFineMesh::CorrectBoundaryTopology()
{
	//STEP 1: Build inverse connectivity
	if(this ->InputMesh ->GetCellLinks() == NULL)
	{
		this ->InputMesh ->BuildLinks();
	}

	//STEP 2: Adjust topology going from cells of higher to lower topological dimension
	vtkIdType   cellType;
	int         cellTopoDim;
	vtkCell   * faceCell = NULL;
	int         faceCellId;
	int         faceNeighborCellId;
	int         countFaceInMesh;
	int         countFaceHigherTopoNeighbor;
	int         faceTopoDim;
	int         faceNeighborTopoDim;
	int         faceNeighborCellType;

	for(int topoDim = 3; topoDim > 1; --topoDim)
	{
		for(int cellId = 0; cellId < this ->InputMesh ->GetNumberOfCells(); ++cellId)
		{
			cellType = this ->InputMesh ->GetCellType(cellId);

			if(cellType == VTK_EMPTY_CELL)
			{
				continue;
			}

			//Get cell topo dim without doing a get cell, which is rather slow only to
			//check the dimension of a cell ...
			cellTopoDim = this ->InputMesh ->GetCellTypeTopologicalDimension(cellType);

			if(cellTopoDim > this ->MeshMaximumTopologicalDimension)
			{
				this ->MeshMaximumTopologicalDimension = cellTopoDim;
			}

			if(cellTopoDim != topoDim)
			{
				continue;
			}

			this ->InputMesh ->GetCell(cellId, this ->GenericCell);

			//Get cell neighbors to all of the cell's point
			int numFaces = 0;

			//This is annoying, but vtk has different methods for the faces of cells of different topological dimension
			if(topoDim == 3)
			{
				numFaces = this ->GenericCell ->GetNumberOfFaces();
			}
			else if (topoDim == 2)
			{
				numFaces = this ->GenericCell ->GetNumberOfEdges();
			}

			for(int faceIndex = 0; faceIndex < numFaces; ++faceIndex)
			{
				if (topoDim == 3)
				{
					faceCell    = this ->GenericCell ->GetFace(faceIndex);
				}
				else if (topoDim == 2)
				{
					faceCell    = this ->GenericCell ->GetEdge(faceIndex);
				}

				faceTopoDim = faceCell ->GetCellDimension();
				faceCellId  = -1;//Migth not exist in mesh ...

				//Find the neighbors of this cell
				this ->InputMesh ->GetCellNeighbors(cellId, faceCell ->GetPointIds(), this ->NeighborCellIds);

				//The current cell is needed in the following algorithm
				this ->NeighborCellIds ->InsertNextId(cellId);

				//Loop over the cells that were found
				countFaceInMesh             = 0;
				countFaceHigherTopoNeighbor = 0;

				this ->CellIdsToDelete ->Reset();
				for(int index = 0; index < this ->NeighborCellIds ->GetNumberOfIds(); ++index)
				{
					faceNeighborCellId   = this ->NeighborCellIds ->GetId(index);
					faceNeighborCellType = this ->InputMesh ->GetCellType(faceNeighborCellId);
					faceNeighborTopoDim  = this ->InputMesh ->GetCellTypeTopologicalDimension(faceNeighborCellType);

					HMG_ASSERT(faceNeighborCellType != VTK_EMPTY_CELL);

					//If the cell type is the same as the cell, check if this is a duplicate cell
					if(faceNeighborTopoDim == faceTopoDim + 1)
					{
						++countFaceHigherTopoNeighbor;
					}

					if(faceCell ->GetCellType() == faceNeighborCellType )
					{
						if(countFaceInMesh == 0)
						{
							faceCellId = faceNeighborCellId;
						}
						else
						{
							this ->CellIdsToDelete ->InsertNextId(faceNeighborCellId);
						}

						++countFaceInMesh;
					}
				}

				//If duplicate faces are found, remove them and only preserve the one that is faceCellId
				if( countFaceInMesh > 1 )
				{
					HMG_ASSERT(faceCellId != -1);
					HMG_ASSERT(this ->CellIdsToDelete ->GetNumberOfIds() > 0);

					//Remove duplicate cells
					for (int index = 0; index < this ->CellIdsToDelete ->GetNumberOfIds(); ++index)
					{
						int faceToDeleteId = this ->CellIdsToDelete ->GetId(index);

						if(faceToDeleteId == faceCellId)
						{
							continue;
						}

						this ->DeleteCell(this ->InputMesh, faceToDeleteId);
					}
				}

				//If this is an internal face, remove it because tetgen does not handle that properly
				//(method tetgenmesh::carveholes() would remove volume elements on one side of the mesh)
				if( faceTopoDim == 2 && faceCellId != -1 && countFaceInMesh > 0 && countFaceHigherTopoNeighbor == 2 )
				{
					//This is an internal face, remove it because tetgen does not handle that properly
					//(method tetgenmesh::carveholes() would remove volume elements on one side of the mesh)
					this ->DeleteCell(this ->InputMesh, faceCellId);
				}
				//If the face was already in the mesh and it is of topo dim == 2, check its orientation
				else if (faceCellId != -1 && faceTopoDim == 2)
				{
					this ->OrientFace(faceCellId, faceCell);
				}
				//If the external face is missing, add it with proper orientation
				else if(countFaceInMesh == 0 && countFaceHigherTopoNeighbor == 1)
				{
					//Face is missing in mesh, add it
					//This use the face order of the cell, so it is properly oriented
					this ->InsertNextLinkedCell(faceCell ->GetCellType(), faceCell ->GetNumberOfPoints(),
                                                faceCell ->GetPointIds() ->GetPointer(0));
				}
			}
		}
	}
}

void hmgPrepareFineMesh::OrientFace(int iFaceCellIdToOrient, vtkCell * iOrientedFace)
{
	//STEP 1: Check if the face needs to be oriented or not
	//Check that the point order is the same for the face in the mesh and for the
	//face of the volume cell that is retrieved from get cell
	this ->InputMesh ->GetCellPoints(iFaceCellIdToOrient, this ->CellPointIds);

	//Pick a first point in the face
	int facePointId = iOrientedFace ->GetPointId(0);

	//Find the pointIndex for that first point in the face in the mesh
	int neighborFirstPointIndex = this ->CellPointIds ->IsId(facePointId);

	//Check that all points are in the same order
	int numFacePoints = iOrientedFace ->GetNumberOfPoints();
	HMG_ASSERT(this ->CellPointIds ->GetNumberOfIds() == numFacePoints);

	int neighborPointIndex = -1;

	bool faceNeedsFlipping = false;
	for (int facePointIndex = 1; facePointIndex < numFacePoints; ++facePointIndex)
	{
		facePointId = iOrientedFace ->GetPointId(facePointIndex);

		neighborPointIndex = (++neighborFirstPointIndex)%numFacePoints;
		HMG_ASSERT2(neighborPointIndex >= 0, neighborPointIndex <numFacePoints);

		if (this ->CellPointIds ->GetId(neighborPointIndex) != facePointId)
		{
			//Face orientation is not ok
			faceNeedsFlipping = true;
			break;
		}
	}

	//STEP 2: If it needs to be oriented, then orient it
	if(faceNeedsFlipping)
	{
		//disconnect the cell;
		int numCellPoints = this ->CellPointIds ->GetNumberOfIds();

		int pointId;
		for (int pointIndex = 0; pointIndex < numCellPoints; ++pointIndex)
		{
			pointId = this ->CellPointIds ->GetId(pointIndex);

			this ->InputMesh ->RemoveReferenceToCell(pointId, iFaceCellIdToOrient);
		}

		//reverse it by picking the points in the order of the cell that is
		//already properly oriented (it is taking from the face of the vtkCell with normal
		//pointing inside ... verify if this is the case)
		for (int pointIndex = 0; pointIndex < numCellPoints; ++pointIndex)
		{
			facePointId = iOrientedFace ->GetPointId(pointIndex);

			this ->CellPointIds ->SetId(pointIndex, facePointId);
		}

		this ->InputMesh ->ReplaceCell(iFaceCellIdToOrient, numCellPoints, this ->CellPointIds ->GetPointer(0));

		//reconnect it
		for (int pointIndex = 0; pointIndex < numCellPoints; ++pointIndex)
		{
			pointId = this ->CellPointIds ->GetId(pointIndex);

			this ->InputMesh ->AddReferenceToCell(pointId, iFaceCellIdToOrient);
		}
	}

	//In debug mode, verify that this face is correctly oriented.
#if DEBUG_LEVEL > 1
	this ->CheckMeshIntegrity ->SetCheckFaceOrientation(true);

	this ->CheckMeshIntegrity ->CheckCellIntegrity(iFaceCellIdToOrient);

	this ->CheckMeshIntegrity ->SetCheckFaceOrientation(false);
#endif
}


void hmgPrepareFineMesh::IdentifyMeshTopologicalDimension()
{
	//STEP 1: Loop over all cells and select their output mesh
	//        3D volume cells -> Mesh3DVolume
	//        2D cells: if it has 3D neighbors ->Mesh3DSurface
	//        2D cells: if it has no 3D neighbors ->Mesh2DSurface
	//        1D cells: if it has 3D neighbors ->Mesh3DSurface (but skip them because tetgen does not need them)
	//        1D cells: if it has 2D neighbors ->Mesh2D they are not needed by vtkQuadraticDecimate, but you might need them to
	//        preserve the boundary of the mesh (requires modification to vtkQuadraticDecimate ... verify this ...)
	//        1D cells: if it has 1D neighbors ->Mesh1D
	int       cellType;
	int       cellTopoDim;
	int       neighborCellTopoDim;
	int       neighborCellId;
	int       neighborCellType;
	int       maxTopoDim;

	int numCells = this ->InputMesh ->GetNumberOfCells();

	for (int cellId = 0; cellId < numCells; ++cellId)
	{
		cellType    = this ->InputMesh ->GetCellType(cellId);
		if(cellType == VTK_EMPTY_CELL)
		{
			continue;
		}
		cellTopoDim = this ->InputMesh ->GetCellTypeTopologicalDimension(cellType);

		if(cellTopoDim == 3)
		{
			this ->CellsTopoMeshMarker ->InsertValue(cellId, (unsigned char)cellTopoDim);
			continue;
		}

		this ->InputMesh ->GetCell(cellId, this ->GenericCell);

		this ->InputMesh ->GetCellNeighbors(cellId, this ->GenericCell ->GetPointIds(), this ->NeighborCellIds);

		this ->NeighborCellIds ->InsertNextId(cellId);

		maxTopoDim = 0;
		for (int index = 0; index < this ->NeighborCellIds ->GetNumberOfIds(); ++index)
		{
			neighborCellId      = this ->NeighborCellIds ->GetId(index);
			neighborCellType    = this ->InputMesh ->GetCellType(neighborCellId);
			neighborCellTopoDim = this ->InputMesh ->GetCellTypeTopologicalDimension(neighborCellType);

			if(neighborCellTopoDim > maxTopoDim)
			{
				maxTopoDim = neighborCellTopoDim;
			}
		}

		HMG_ASSERT2(maxTopoDim >= 0, maxTopoDim <= 3);

		this ->CellsTopoMeshMarker ->InsertValue(cellId, (unsigned char) maxTopoDim);
	}

#ifdef HMG_DVISU
	//Draw cells and color them with there topological dimension
	hmgArray<hmgColor_t, 4> dimColor;
	dimColor[0] = HMG_RED;
	dimColor[1] = HMG_YELLOW;
	dimColor[2] = HMG_GREEN;
	dimColor[3] = HMG_BLUE;

	int meshTopoDim;
	for (int cellId = 0; cellId < numCells; ++cellId)
	{
		cellType    = this ->InputMesh ->GetCellType(cellId);
		if(cellType == VTK_EMPTY_CELL)
		{
			continue;
		}

		meshTopoDim = this ->CellsTopoMeshMarker ->GetValue(cellId);

		this ->MeshViewer ->DrawCell(cellId, dimColor[meshTopoDim]);
	}

	this ->MeshViewer ->DrawTextAtPoint(0, "Cells colored by mesh topo dim parts", HMG_GREEN);
	this ->MeshViewer ->OpenWindow();
	this ->MeshViewer ->Clear();
#endif
}

void hmgPrepareFineMesh::AddBoundaryConnectingCells()
{
#ifdef HMG_DVISU
	this ->MeshViewer ->DrawCellsMaxTopoDim(2);
	this ->MeshViewer ->DrawTextAtPoint(0, "AddBoundaryConnectingCells", HMG_GREEN);
	this ->MeshViewer ->OpenWindow();
	this ->MeshViewer ->Clear();
#endif

	//NOTE: Topological cells are added to prevent the 1D topological mesh to be disconnected from
	//      a 2D or 3D domain and also to prevent a 2D topological mesh to be disconnected from
	//      a 3D volume mesh.
	//      VTK_VERTEX cells are added where points are not allowed to be removed and
	//      VTK_LINE are added for edges that are at the junction between the 2D and 3D domain.

	//STEP 1: Loop over boundary faces of topo dim 2
	//        Identify edges that must mark the junction between a 2D domain and 3D one
	//        If such edges are missing, add them.
	int       cellType;
	int       cellTopoDim;
	int       pointId;
	bool      junctionCell;
	int       numEdges;
	vtkCell * edge;
	int       neighborCellId;
	int       neighborCellType;
	int       neighborCellTopoDim;
	bool      edgeExistInMesh;
	int       junctionEdgeId;

	int       numCells = this ->InputMesh ->GetNumberOfCells();

	for (int cellId = 0; cellId < numCells; ++cellId)
	{
		cellType = this ->InputMesh ->GetCellType(cellId);

		if (cellType == VTK_EMPTY_CELL)
		{
			continue;
		}

		this ->CellsJunctionMarker ->InsertValue(cellId, JUNCTION_FALSE);

		//Get cell topo dim without doing a get cell, which is rather slow only to
		//check the dimension of a cell ...
		cellTopoDim = this ->InputMesh ->GetCellTypeTopologicalDimension(cellType);

		if (cellTopoDim != 2 || this ->CellsTopoMeshMarker ->GetValue(cellId) != 2)
		{
			continue;
		}

		//Loop over the edges of the triangle (linear or quad) and check if its points
		//are of higher topological dimension.
		//If this is the case and this edge is missing, add it.
		this ->InputMesh ->GetCell(cellId, this ->GenericCell);

		numEdges = this ->GenericCell ->GetNumberOfEdges();
		for (int edgeIndex = 0; edgeIndex < numEdges; ++edgeIndex)
		{
			edge = this ->GenericCell ->GetEdge(edgeIndex);

			junctionEdgeId         = -1;
			junctionCell           = false;
			edgeExistInMesh        = false;

			this ->InputMesh ->GetCellNeighbors(cellId, edge ->GetPointIds(), this ->NeighborCellIds);

			for (int index = 0; index < this ->NeighborCellIds ->GetNumberOfIds(); ++index)
			{
				neighborCellId      = this ->NeighborCellIds ->GetId(index);
				neighborCellType    = this ->InputMesh ->GetCellType(neighborCellId);
				neighborCellTopoDim = this ->InputMesh ->GetCellTypeTopologicalDimension(neighborCellType);

				HMG_ASSERT(neighborCellType != VTK_EMPTY_CELL);

				if (neighborCellTopoDim > 2)
				{
					junctionCell = true;
				}
				else if(neighborCellTopoDim == 1 && edgeExistInMesh == false)
				{
					edgeExistInMesh = true;
					junctionEdgeId  = neighborCellId;
				}
			}

			if(junctionCell == true)
			{
				if(edgeExistInMesh == false)
				{
					//Create the junction edge (this might be a quadratic edge with 3 points ...)
					junctionEdgeId = this ->InsertNextLinkedCell(edge ->GetCellType(), edge ->GetNumberOfPoints(),
						                                         edge ->GetPointIds() ->GetPointer(0));
				}

				//Mark output mesh dimension
				this ->CellsTopoMeshMarker ->InsertValue(junctionEdgeId, 3);
				this ->CellsJunctionMarker ->InsertValue(junctionEdgeId, JUNCTION_TRUE);
			}
		}
	}

#ifdef HMG_DVISU
	//Would be nicer to draw the ones you have added ...

	this ->MeshViewer ->DrawCellsMaxTopoDim(2);
	this ->MeshViewer ->DrawTextAtPoint(0, "Missing Edges Added", HMG_GREEN);
	this ->MeshViewer ->OpenWindow();
	this ->MeshViewer ->Clear();
#endif

	//STEP 2: Loop over junction edges belonging to one 2D topological patch and add
	//        a VTK_VERTEX cell to mark the end point of edges.
	//        Remove VTK_VERTEX cells will be forbitten to avoid removing the last edge
	//        that would result in disconnecting the 2D mesh from a 3D mesh.
	//
	//        At the same time, also do it for 1D domain that must not be disconnected from a 2D domain

	//Loop over junction edges and add end vertex cells that are missing a neighbor that is a junction edge
	//Note: 1D eges do not count
	int newVertexId;

	this ->CellPointIds ->SetNumberOfIds(1);

	unsigned char currentEdgeJunction;
	bool          neighborEdgeFound;
	bool          needAddVertex;
	int           numIncidentEdges;
	int           secondEdgeCellId = -1;

	for (int cellId = 0; cellId < numCells; ++cellId)
	{
		cellType = this ->InputMesh ->GetCellType(cellId);

		if (cellType == VTK_EMPTY_CELL)
		{
			continue;
		}

		//Get cell topo dim without doing a get cell, which is rather slow only to
		//check the dimension of a cell ...
		cellTopoDim = this ->InputMesh ->GetCellTypeTopologicalDimension(cellType);

		if ( cellTopoDim != 1 )
		{
			continue;
		}

		currentEdgeJunction = this ->CellsJunctionMarker ->GetValue(cellId);

		//Even if this it is a quadratic cell, only the first two points need to be used because
		//the third point is the inner point ...
		this ->InputMesh ->GetCell(cellId, this ->GenericCell);

		HMG_ASSERT(this ->GenericCell ->GetCellType() == VTK_LINE || this ->GenericCell ->GetCellType() == VTK_QUADRATIC_EDGE);

		for (int pointIndex = 0; pointIndex < 2; ++pointIndex)
		{
			pointId = this ->GenericCell ->GetPointId(pointIndex);

			//If vertex cell already exist so skip it
			if(this ->CellsTopoMeshMarker ->GetValue(pointId) == 0)
			{
				continue;
			}

			this ->InputMesh ->GetPointCells(pointId, this ->NeighborCellIds);

			//conditions for which a vertex must be added:
			//1) the edge has a neighboring edge at the end pointId, but it is not of the same junction type;
			//2) the edge has a neighboring edge at the end pointId, but it is not of the same topo mesh dim;
			//3) the edge has no neighboring edge neighbor;
			//4) three or more edges are incident to the point

			numIncidentEdges  = 0;
			neighborEdgeFound = false;
			needAddVertex     = false;

			for (int index = 0; index < this ->NeighborCellIds ->GetNumberOfIds(); ++index)
			{
				neighborCellId      = this ->NeighborCellIds ->GetId(index);
				neighborCellType    = this ->InputMesh ->GetCellType(neighborCellId);
				neighborCellTopoDim = this ->InputMesh ->GetCellTypeTopologicalDimension(neighborCellType);

				HMG_ASSERT(neighborCellType != VTK_EMPTY_CELL);

				//Count all edges incident to this point (including the current cell)
				if(neighborCellTopoDim == 1)
				{
					++numIncidentEdges;
				}

				if(neighborCellId == cellId || neighborCellTopoDim != 1)
				{
					continue;
				}

				neighborEdgeFound = true;
				secondEdgeCellId  = neighborCellId;

				//If an edge is found that is of the same type (junction or not)
				//Then this is not the end of a 1D topological patch
				if(this ->CellsJunctionMarker ->GetValue(neighborCellId) != currentEdgeJunction ||
				   this ->CellsTopoMeshMarker ->GetValue(cellId) != this ->CellsTopoMeshMarker ->GetValue(neighborCellId))
				{
					needAddVertex = true;
					break;
				}
			}

			if(numIncidentEdges == 2 && needAddVertex == false && neighborEdgeFound == true)
			{
				//Compute the angle between the two consecutive edges to determine if it would be
				//beneficial to add a vertex cell to preserve the topology of the mesh
				double cosAngleBetweenEdges = this ->CellAngle.ComputeCosAngleBetweenEdges(cellId, secondEdgeCellId);

				if(cosAngleBetweenEdges > this ->CosineFeatureAngle)
				{
					needAddVertex = true;
				}
			}

			if(needAddVertex == true || neighborEdgeFound == false || numIncidentEdges >= 3)
			{
				//Add a vertex cell to mark the end of this junction topo patch
				this ->CellPointIds ->SetNumberOfIds(1);
				this ->CellPointIds ->SetId(0, pointId);

				newVertexId = this ->InsertNextLinkedCell(VTK_VERTEX, 1, this ->CellPointIds ->GetPointer(0));

				//Mark it to avoid duplicate vertex cells
				this ->CellsTopoMeshMarker ->InsertValue(newVertexId, 0);
			}
		}
	}

#ifdef HMG_DVISU
	this ->MeshViewer ->DrawCellsMaxTopoDim(2);
	this ->MeshViewer ->DrawTextAtPoint(0, "Missing Vertex Added", HMG_GREEN);
	this ->MeshViewer ->OpenWindow();
	this ->MeshViewer ->Clear();
#endif
}

void hmgPrepareFineMesh::DeleteCell(hmgUnstructuredGrid * iMesh, vtkIdType iCellId)
{
#ifdef HMG_DVISU_DELETE_CELL
	this ->MeshViewer ->DrawCellsMaxTopoDim(1);
	this ->MeshViewer ->DrawCell(iCellId, HMG_YELLOW);
	this ->MeshViewer ->DrawTextAtCell(iCellId, "Cell to delete", HMG_YELLOW);
	this ->MeshViewer ->OpenWindow();
	this ->MeshViewer ->Clear();
#endif

	this ->InputMesh ->DeleteCell(iCellId);

	//Marker
	this ->CellsTopoMeshMarker   ->InsertValue(iCellId, -1);
	this ->CellsJunctionMarker   ->InsertValue(iCellId, JUNCTION_FALSE);

#if DEBUG_LEVEL > 1
	HMG_ASSERT(iMesh ->GetCellType(iCellId) == VTK_EMPTY_CELL);
#endif

#if DEBUG_LEVEL > 2
	HMG_ASSERT(iMesh ->GetCellType(iCellId) == VTK_EMPTY_CELL);

	this ->CheckMeshIntegrity ->CheckMesh();
#endif

#ifdef HMG_DVISU_DELETE_CELL
	this ->MeshViewer ->DrawCellsMaxTopoDim(2);
	this ->MeshViewer ->DrawTextAtPoint(0,"After cell deleted", HMG_YELLOW);
	this ->MeshViewer ->OpenWindow();
	this ->MeshViewer ->Clear();
#endif
}

int hmgPrepareFineMesh::InsertNextLinkedCell(int type, int npts, vtkIdType *pts)
{
#ifdef HMG_DVISU_INSERT_CELL
	this ->MeshViewer ->DrawCellsMaxTopoDim(1);
	this ->MeshViewer ->DrawTextAtPoint(pts[0], "New cell to insert in mesh", HMG_ORANGE);
	this ->MeshViewer ->DrawCell(type, npts, pts, HMG_ORANGE);
	this ->MeshViewer ->OpenWindow();
	this ->MeshViewer ->Clear();
#endif

	int newCellId = this ->InputMesh ->InsertNextLinkedCell(type, npts, pts);

#if DEBUG_LEVEL > 1

	vtkCellArray * cellConnectivity = this ->InputMesh ->GetCells();
	vtkIndent indent;
	cellConnectivity ->PrintSelf(cout, indent);

	//Bug hunting ... check if the point ids of the cells that were just added are ok
	this ->InputMesh ->GetCellPoints(newCellId, this ->CellPointIds);

	HMG_ASSERT(this ->CellPointIds ->GetNumberOfIds() == npts);

	for (int pointIndex = 0; pointIndex < npts; ++pointIndex)
	{
		int pointId = this ->CellPointIds ->GetId(pointIndex);

		if(pointId != pts[pointIndex])
		{
			hmgErrorMacro(<<"Points have been corrupted.");
			return 1;
		}
	}

	//This cell should be topologically correct since it is added to correct the topology of the mesh
	this ->CheckMeshIntegrity ->SetCheckFaceOrientation(true);

	this ->CheckMeshIntegrity ->CheckCellIntegrity(newCellId);

	this ->CheckMeshIntegrity ->SetCheckFaceOrientation(false);
#endif

	this ->CellsTopoMeshMarker   ->InsertValue(newCellId, -1);
	this ->CellsJunctionMarker   ->InsertValue(newCellId, JUNCTION_FALSE);

#if DEBUG_LEVEL > 2
	this ->CheckMeshIntegrity ->CheckMesh();
#endif

#ifdef HMG_DVISU_INSERT_CELL
	this ->MeshViewer ->DrawCellsMaxTopoDim(2);
	this ->MeshViewer ->DrawTextAtPoint(pts[0], "After inserting new cell", HMG_GREEN);
	this ->MeshViewer ->OpenWindow();
	this ->MeshViewer ->Clear();
#endif

	return newCellId;
}

void hmgPrepareFineMesh::CreateMeshDefectForTesting()
{
	int cellType;
	int cellTopoDim;
	int numCells = this ->InputMesh ->GetNumberOfCells();
	int neighborCellId;
	int neighborCellType;
	int neighborCellTopoDim;
	int numVolumeNeighbors;

	int numFacesToRemove  = 0;
	int numFacesInternal  = 0;
	for (int cellId = 0; cellId < numCells; ++cellId)
	{
		cellType = this ->InputMesh ->GetCellType(cellId);
		if (cellType == VTK_EMPTY_CELL)
		{
			continue;
		}

		cellTopoDim = this ->InputMesh ->GetCellTypeTopologicalDimension(cellType);

		if (cellTopoDim != 2)
		{
			continue;
		}

		this ->InputMesh ->GetCell(cellId, this ->GenericCell);

		//Make sure it is an external face

		this ->InputMesh ->GetCellNeighbors(cellId, this ->GenericCell ->GetPointIds(), this ->NeighborCellIds);

		numVolumeNeighbors = 0;
		for (int index = 0; index < this ->NeighborCellIds ->GetNumberOfIds(); ++index)
		{
			neighborCellId      = this ->NeighborCellIds ->GetId(index);
			neighborCellType    = this ->InputMesh ->GetCellType(neighborCellId);
			neighborCellTopoDim = this ->InputMesh ->GetCellTypeTopologicalDimension(neighborCellType);

			if(neighborCellTopoDim == 3)
			{
				++numVolumeNeighbors;
			}
		}

		if(numVolumeNeighbors == 1 && numFacesToRemove < 2)
		{
			this ->InsertNextLinkedCell(cellType, this ->GenericCell ->GetNumberOfPoints(), this ->GenericCell ->GetPointIds() ->GetPointer(0));

			//Add it twice to create duplicate faces
			this ->InsertNextLinkedCell(cellType, this ->GenericCell ->GetNumberOfPoints(), this ->GenericCell ->GetPointIds() ->GetPointer(0));

			++numFacesToRemove;
		}
		else if(numVolumeNeighbors == 2 && numFacesInternal < 2)
		{
			this ->InsertNextLinkedCell(cellType, this ->GenericCell ->GetNumberOfPoints(), this ->GenericCell ->GetPointIds() ->GetPointer(0));

			++numFacesInternal;
		}

		if(numFacesToRemove >= 2 && numFacesInternal >= 2)
		{
			//enough defect for testing
			break;
		}
	}
}

int hmgPrepareFineMesh::Execute()
{
	//TODO Retest this since you modified it by using hmgUnstructuredGridInterface
	int errorCode = 0;

	hmgMessageMacro(<<"Begin PrepareFineMesh");

	this ->InputMesh ->BuildLinks();

#ifndef NDEBUG
	this ->CheckMeshIntegrity ->Initialize(this ->InputMesh);

	this ->CheckMeshIntegrity ->SetMeshHasBoundaryCells(false);
	this ->CheckMeshIntegrity ->SetCheckTopology(false);
	this ->CheckMeshIntegrity ->SetCheckFaceOrientation(false);
	this ->CheckMeshIntegrity ->SetCheckVolumes(false);

	errorCode = this ->CheckMeshIntegrity ->CheckMesh();

	if(errorCode)
	{
		return errorCode;
	}
#endif

#ifdef HMG_DVISU
	this ->MeshViewer ->Initialize(this ->InputMesh);

	//this ->MeshViewer ->DrawMesh();
	this ->MeshViewer ->DrawCellsMaxTopoDim(2);
	this ->MeshViewer ->DrawTextAtPoint(0,"Input Mesh", HMG_YELLOW);
	this ->MeshViewer ->OpenWindow();
	this ->MeshViewer ->Clear();
#endif

#if DEBUG_LEVEL > 2
	hmgMessageMacro(<<"Remove check as soon as bug found.");

	this ->CheckMeshIntegrity ->CheckMesh();
#endif

	//NOTE: Quadratic elements are handled directly in the mesh.
	//Resize to avoid too many allocations ...
#if 0
	this ->CreateMeshDefectForTesting();
#endif

#if DEBUG_LEVEL > 2
	hmgMessageMacro(<<"Remove check as soon as bug found.");

	this ->CheckMeshIntegrity ->CheckMesh();
#endif

	//STEP 1: Allocate space to store the topological mesh to which a cell will belong
	int numCells = this ->InputMesh ->GetNumberOfCells();

	this ->CellsTopoMeshMarker   ->Allocate(numCells, 0.20 * numCells);
	this ->CellsJunctionMarker   ->Allocate(numCells, 0.20 * numCells);
	for (int cellId = 0; cellId < numCells; ++cellId)
	{
		this ->CellsTopoMeshMarker ->InsertValue(cellId, 10);
		this ->CellsJunctionMarker ->InsertValue(cellId, JUNCTION_FALSE);
	}

	//STEP 2: Correct the faces to:
	//        - remove duplicate boundary faces
	//        - add missing faces
	//        - identify internal faces (tetgen need modification to use those ... so remove them for now)
	//        - orient boundary faces to have normal pointing inside the mesh
	hmgMessageMacro(<<"  CorrectBoundaryTopology");
	this ->CorrectBoundaryTopology();

#ifdef HMG_DVISU
	this ->MeshViewer ->DrawCellsMaxTopoDim(2, false);
	this ->MeshViewer ->DrawTextAtPoint(0, "After Correct Boundary Topology", HMG_GREEN);
	this ->MeshViewer ->OpenWindow();
	this ->MeshViewer ->Clear();
#endif

#ifndef NDEBUG
	this ->CheckMeshIntegrity ->SetMeshHasBoundaryCells(false);
	this ->CheckMeshIntegrity ->SetCheckTopology(true);
	this ->CheckMeshIntegrity ->SetCheckFaceOrientation(true);
	this ->CheckMeshIntegrity ->SetCheckVolumes(false);

	errorCode = this ->CheckMeshIntegrity ->CheckMesh();

	if(errorCode)
	{
		return errorCode;
	}
#endif

	//STEP 3: Identify the mesh topological parts
	hmgMessageMacro(<<"  IdentifyMeshTopologicalDimension");
	this ->IdentifyMeshTopologicalDimension();

	//STEP 4: Identify the parts of the mesh that must be preserved to maintain the connection between
	//        meshes or different topological dimension.
	//        After this operation:
	//        - Edge marked as "JUNCTION_TRUE" will exist between 3D and 2D domains
	//        - End points of junction edges that do not have a two junction edges are marked by a VTK_VERTEX cell
	//          that cannot be removed
	//        - End points of 1D meshes are also marked with VTK_VERTEX cells
	hmgMessageMacro(<<"  AddBoundaryConnectingCells");
	this ->AddBoundaryConnectingCells();

	//STEP 5: Add the topo mesh marker to the mesh so it can be retrieved by the hmgCoarsenMesh
	this ->CellsTopoMeshMarker ->SetName(this ->MeshTopologicalDimensionName.c_str());

	this ->InputMesh ->GetCellData() ->AddArray(this ->CellsTopoMeshMarker);

	//STEP 6: In debug mode check the integrity of the mesh
#ifndef NDEBUG
	this ->CheckMeshIntegrity ->SetMeshHasBoundaryCells(false);
	this ->CheckMeshIntegrity ->SetCheckTopology(true);
	this ->CheckMeshIntegrity ->SetCheckFaceOrientation(true);
	this ->CheckMeshIntegrity ->SetCheckVolumes(true);

	errorCode = this ->CheckMeshIntegrity ->CheckMesh();

	if(errorCode)
	{
		return errorCode;
	}
#endif

	return errorCode;
}
