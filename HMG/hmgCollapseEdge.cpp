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
// C++ Interface: hmgCollapseEdge
//

#include "hmgCollapseEdge.h"

#include "hmgUnstructuredGrid.h"
#include "vtkPoints.h"
#include "vtkIdList.h"
#include "vtkCell.h"
#include "vtkTriangle.h"
#include "vtkTetra.h"
#include "vtkUnsignedCharArray.h"
#include "vtkPoints.h"
#include "vtkMath.h"
#include "hmgCheckMeshIntegrity.h"
#include "hmgMeshViewer.h"



#ifdef HMD_DEBUG_WITH_VIEWER
//#define HMG_DVISU
//#define HMG_VISU_VOLUME_CHANGE
#endif

#ifndef NDEBUG
//1: Low
//2: Medium
//3: High
#define DEBUG_LEVEL 1
#endif

hmgCollapseEdge::hmgCollapseEdge()
{
	Mesh                         = NULL;
//	UseMidPointOption            = true; //niko
	UseMidPointOption            = false;
	ProjectMidPointToBezierCurve = true;
	PreventExcessiveCoarseningOnCurvedSurfaces = true;
	MinQualityAfterCollapse      = 1.0e-6;
	this ->SetFeatureAngle(45.0);
	PreservePointTopoDim         = false;

	CellIdsEdgePoints[0]  = vtkIdList::New();
	CellIdsEdgePoints[0]  ->Allocate(30);
	CellIdsEdgePoints[1] = vtkIdList::New();
	CellIdsEdgePoints[1] ->Allocate(30);
	CellIdsToBeDeleted = vtkIdList::New();
	CellIdsToBeDeleted ->Allocate(30);
	EdgeNeighborTopoDim = vtkIdList::New();
	EdgeNeighborTopoDim ->Allocate(4);
	TempCellIds        = vtkIdList::New();
	TempCellIds        ->Allocate(30);
	CellPointIds       = vtkIdList::New();
	CellPointIds ->Allocate(20);

	MeshViewer            = new hmgMeshViewer;

	CheckMeshIntegrity    = new hmgCheckMeshIntegrity;
}

hmgCollapseEdge::~hmgCollapseEdge()
{
	if(Mesh)
	{
		Mesh ->Delete();
		Mesh = NULL;
	}

	if(CellIdsEdgePoints[0])
	{
		CellIdsEdgePoints[0] ->Delete();
		CellIdsEdgePoints[0] = NULL;
	}

	if(CellIdsEdgePoints[1])
	{
		CellIdsEdgePoints[1] ->Delete();
		CellIdsEdgePoints[1] = NULL;
	}

	if(CellIdsToBeDeleted)
	{
		CellIdsToBeDeleted ->Delete();
		CellIdsToBeDeleted = NULL;
	}

	if(EdgeNeighborTopoDim)
	{
		EdgeNeighborTopoDim ->Delete();
		EdgeNeighborTopoDim = NULL;
	}

	if(TempCellIds)
	{
		TempCellIds ->Delete();
		TempCellIds = NULL;
	}

	if(CellPointIds)
	{
		CellPointIds ->Delete();
		CellPointIds = NULL;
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

void hmgCollapseEdge::Initialize(hmgUnstructuredGrid * iMesh)
{
	if(this ->Mesh)
	{
		this ->Mesh ->Delete();
		this ->Mesh = NULL;
	}

	if(iMesh == NULL)
	{
		return;
	}

	this ->Mesh = iMesh;
	this ->Mesh ->Register(NULL);

	if(this ->Mesh ->GetCellLinks() == NULL)
	{
		this ->Mesh ->BuildLinks();
	}

	this ->CellQuality.Initialize(this ->Mesh);
	this ->CellAngle.Initialize(this ->Mesh);

	this ->MeshViewer ->Initialize(iMesh);

#ifndef NDEBUG
	this ->CheckMeshIntegrity ->Initialize(iMesh);
	this ->CheckMeshIntegrity ->SetMeshHasBoundaryCells(false);
#endif
}

void hmgCollapseEdge::SetFeatureAngle(double iFeatureAngle)
{
	this ->FeatureAngle = iFeatureAngle;

	this ->CosineFeatureAngle = cos(this ->FeatureAngle * vtkMath::DegreesToRadians());
}

double hmgCollapseEdge::GetFeatureAngle()
{
	return this ->FeatureAngle;
}

bool hmgCollapseEdge::IsCollapseGeometricallyAcceptable(bool iBoundaryEdge, int iMeshSubDomainTopoDim,
                                                        hmgArray<int, 2> & iEdgePointsMinTopoDim, hmgCoords & oFinalPointCoords)
{
	//NOTE: The first edge point is always the one considered for removal

	//STEP 1: If the edge is on the boundary of the domain, decide if the collapse needs to be rejected
	//        because the mesh coarsening would be excessive

	int       cellId;
	int       cellType;
	double    quality;
	hmgCoords previousPointCoords;

	//For point normals
	hmgArray<hmgCoords, 2> pointsNormals;
	HMG_VZERO(pointsNormals[0], 3);
	HMG_VZERO(pointsNormals[1], 3);

	//For face normals
	vtkIdType numCellPoints;
	vtkIdType * cellPointIds;

	hmgCoords faceNormal;
	hmgArray<hmgCoords, 3> trianglePointCoords;
	hmgCoords averageNormal;

	//Edges can exist in the mesh without being topological edges ....
	bool triangleFound = false;

	//This is necessary to compute the reference normal for the triangles ...
	if(iMeshSubDomainTopoDim > 1)
	{
		//STEP 2.1: Compute the normals at both end points
		for (int endPointIndex = 0; endPointIndex < 2; ++endPointIndex)
		{
			for (int index = 0; index < this ->CellIdsEdgePoints[endPointIndex] ->GetNumberOfIds(); ++index)
			{
				cellId   = this ->CellIdsEdgePoints[endPointIndex] ->GetId(index);
				cellType = this ->Mesh ->GetCellType(cellId);

				//If the cell is a triangle, compute the triangle normal and sum them at the first point
				//This is also the reference normal used to detect sign change in a triangular face
				if(cellType == VTK_TRIANGLE)
				{
					triangleFound = true;

					this ->Mesh ->GetCellPoints(cellId, numCellPoints, cellPointIds);

					for (int pointIndex = 0; pointIndex < numCellPoints; ++pointIndex)
					{
						this ->Mesh ->GetPoint(cellPointIds[pointIndex], trianglePointCoords[pointIndex].GetPointer());
					}

					//Compute normal with length (not unit normal) because it works better when averaging
					//normals around a point.
					vtkTriangle::ComputeNormalDirection(trianglePointCoords[0].GetPointer(),
							                            trianglePointCoords[1].GetPointer(),
							                            trianglePointCoords[2].GetPointer(),
							                            faceNormal.GetPointer());

					//Store the normal of the current triangle in order to use it for quality checks in the sequel
					this ->CellQuality.SetReferenceNormalForTriangle(faceNormal);

					//Add contribution to current point normals
					HMG_VADD(pointsNormals[endPointIndex], pointsNormals[endPointIndex], faceNormal, 3);
				}
			}
		}

		//STEP 2.2: Compute the average normal as the reference normal for the quality for triangle elements
		//          and check angles between point normals
		if (triangleFound == true)
		{
			hmgArray<double, 2> normalLength;
			double cosAngle = 0.0;
			double scale;

			//Points are normalized in case the Bezier curve is used
			for (int endPointIndex = 0; endPointIndex < 2; ++endPointIndex)
			{
				HMG_VDOT(normalLength[endPointIndex], pointsNormals[endPointIndex], pointsNormals[endPointIndex], 3);

				if (normalLength[endPointIndex] > 1.0e-100)
				{
					scale = 1.0 / sqrt(normalLength[endPointIndex]);

					HMG_VSCALE(pointsNormals[endPointIndex], scale, pointsNormals[endPointIndex], 3);
				} else 
                {
                    std::cout<<"Encouter really small edge"<<std::endl;
					scale = 2.0e50;
					HMG_VSCALE(pointsNormals[endPointIndex], scale, pointsNormals[endPointIndex], 3);
                }
			}

			HMG_VDOT(cosAngle, pointsNormals[0], pointsNormals[1], 3);

			//STEP 2.2: Check the angle between the normals
			if (iMeshSubDomainTopoDim == 3 &&
				this ->PreventExcessiveCoarseningOnCurvedSurfaces == true &&
				cosAngle < this ->CosineFeatureAngle)
			{
				return false;
			}

			//Length of normal is not important ...
			HMG_VADD(averageNormal, pointsNormals[0], pointsNormals[1], 3);

			this ->CellQuality.SetReferenceNormalForTriangle(averageNormal);
		}
	}

	if( iBoundaryEdge == true                                     &&
		this ->PreventExcessiveCoarseningOnCurvedSurfaces == true &&
		iMeshSubDomainTopoDim < 3 )
	{
		hmgArray<int, 2> edgeIdsTopoDomain;
		HMG_VSET(edgeIdsTopoDomain, -1, 2);

		//Loop over the point to remove because it is a point that is incide the 1-D domain and it
		//always have two neighboring edges (the other end point mid have more than two edges incident to it

		//cannot use this ->CellIdsEdgePoints[0] because the edge that will be deleted is missing
		this ->Mesh ->GetPointCells(this ->EdgePointIds[0], this ->TempCellIds);

		for (int index = 0; index < this ->TempCellIds ->GetNumberOfIds(); ++index)
		{
			cellId   = this ->TempCellIds ->GetId(index);
			cellType = this ->Mesh ->GetCellType(cellId);

			if(cellType == VTK_LINE)
			{
				if(edgeIdsTopoDomain[0] == -1)
				{
					edgeIdsTopoDomain[0] = cellId;
				}
				else if(edgeIdsTopoDomain[1] == -1)
				{
					edgeIdsTopoDomain[1] = cellId;
					break;
				}
			}
		}

		if (edgeIdsTopoDomain[0] != -1 && edgeIdsTopoDomain[1] != -1)
		{
			//The edges that are neighbors of the point to remove are used because in the 1-D topological
			//domain it is guaranteed that they are only two such normals.
			//Using the point that is not to be removed would not be reliable because it might be a junction
			//point with the 2-D or 3-D domain so they may be more than one edges incident to that point so
			//computing the angle between only two edges would not be well defined.
			double cosAngle = this ->CellAngle.ComputeCosAngleBetweenEdges(edgeIdsTopoDomain[0], edgeIdsTopoDomain[1]);

			//If the deviation from a straight line is greater than the treshold feature angle,
			//avoid coarsening to prevent loosing too much of the representation for the 1-D domain.
			if (cosAngle > (this ->CosineFeatureAngle - 1))
			{
				return false;
			}
		}
	}

	//STEP 2: Compute the location of the final point after the collapse, which
	//        may vary depending on the topological dimension of the mesh points and
	//        whether the mid-point option is used or not
	hmgArray<hmgCoords, 2> edgePointsCoords;
	bool                   verifyQualityAtBothEndPoints = false;

	if( this ->UseMidPointOption == true && iEdgePointsMinTopoDim[0] == iEdgePointsMinTopoDim[1] )
	{
		verifyQualityAtBothEndPoints = true;

		this ->Mesh ->GetPoint(this ->EdgePointIds[0], edgePointsCoords[0].GetPointer());
		this ->Mesh ->GetPoint(this ->EdgePointIds[1], edgePointsCoords[1].GetPointer());

		if(iBoundaryEdge == true && this ->ProjectMidPointToBezierCurve == true)
		{
			this ->InterpolationCurve.ComputePointOnCubicBezierCurve(edgePointsCoords[0], edgePointsCoords[1],
			                                                         pointsNormals[0], pointsNormals[1],
			                                                         0.5, oFinalPointCoords);
		}
		else
		{
			HMG_VADD(oFinalPointCoords, edgePointsCoords[0], edgePointsCoords[1], 3);

			HMG_VSCALE(oFinalPointCoords, 0.5, oFinalPointCoords, 3);
		}

		//Set the point to remove and the point to preserve to the mid-point of the edge
		this ->Mesh ->GetPoints() ->SetPoint(this ->EdgePointIds[0], oFinalPointCoords.GetPointer());
		this ->Mesh ->GetPoints() ->SetPoint(this ->EdgePointIds[1], oFinalPointCoords.GetPointer());
	}
	else
	{
		this ->Mesh ->GetPoint(this ->EdgePointIds[0], edgePointsCoords[0].GetPointer());
		this ->Mesh ->GetPoint(this ->EdgePointIds[1], edgePointsCoords[1].GetPointer());

		HMG_VCOPY(oFinalPointCoords, edgePointsCoords[1], 3);

		this ->Mesh ->GetPoints() ->SetPoint(this ->EdgePointIds[0], oFinalPointCoords.GetPointer());
	}

	//STEP 3: Check if collapsing the edge will lead to a mesh of sufficient quality or if it needs to be rejected
	//        If it is rejected, point(s) are repositionned to their original locations.

	for (int endPointIndex = 0; endPointIndex < 2; ++endPointIndex)
	{
		for (int index = 0; index < this ->CellIdsEdgePoints[endPointIndex] ->GetNumberOfIds(); ++index)
		{
			cellId = this ->CellIdsEdgePoints[endPointIndex] ->GetId(index);
			cellType = this ->Mesh ->GetCellType(cellId);

			//Skip cells that are to be deleted for the verification of the quality of element
			//after the collapsing (simulated here by moving the point to remove to the target location)
			if (this ->CellIdsToBeDeleted ->IsId(cellId) != -1)
			{
				continue;
			}

			//Compute the cell quality
			quality = this ->CellQuality.ComputeSimplexQuality(cellId);

			//If quality is negative or below the threshold, reject the collapse
			//The quality is signed both for tetras and triangles because the normals for triangles has been set
			if (quality < this ->MinQualityAfterCollapse)
			{
				//Restore point location(s)
				if( this ->UseMidPointOption == true)
				{
					this ->Mesh ->GetPoints() ->SetPoint(this ->EdgePointIds[0], edgePointsCoords[0].GetPointer());
					this ->Mesh ->GetPoints() ->SetPoint(this ->EdgePointIds[1], edgePointsCoords[1].GetPointer());
				}
				else
				{
					this ->Mesh ->GetPoints() ->SetPoint(this ->EdgePointIds[0], edgePointsCoords[0].GetPointer());
				}

				return false;
			}
		}

		if(verifyQualityAtBothEndPoints == false)
		{
			break;
		}
	}

	return true;
}

bool hmgCollapseEdge::Collapse(int iEdgeFirstPointId, int iEdgeSecondPointId)
{
	HMG_ASSERT(iEdgeFirstPointId != iEdgeSecondPointId);

#if DEBUG_LEVEL > 2
	cout<<"Trying to collapse points "<<iEdgeFirstPointId<< " and "<<iEdgeSecondPointId<<endl;
#endif

#ifdef HMG_DVISU
	this ->MeshViewer ->Initialize(this ->Mesh);

	this ->MeshViewer ->DrawCellsMaxTopoDim(1);

	this ->MeshViewer ->DrawPoint(iEdgeFirstPointId, HMG_YELLOW);
	this ->MeshViewer ->DrawPoint(iEdgeSecondPointId, HMG_YELLOW);
	this ->MeshViewer ->DrawTextAtPoint(iEdgeFirstPointId, "Edge Points for Collapsing", HMG_YELLOW);

	this ->MeshViewer ->OpenWindow();
	this ->MeshViewer ->Clear();
#endif

	int       cellId = -1;

	//STEP 1: Build list of cells for edge points and the topological dimension of each point
	//        One list for cells of first point
	//        One list for cells of second point
	//        One list of elements to deleted
	hmgArray<int, 2> edgePointsMinTopoDim;
	int              meshSubDomainTopoDim = 0;

	HMG_VSET(edgePointsMinTopoDim, 3, 2);

	//The first point is always the one for removal (in the current strategy used here)
	this ->EdgePointIds[0] = iEdgeFirstPointId;
	this ->EdgePointIds[1] = iEdgeSecondPointId;

	int    cellTopoDim;

	this ->CellIdsEdgePoints[0] ->Reset();
	this ->CellIdsEdgePoints[1] ->Reset();
	this ->CellIdsToBeDeleted   ->Reset();
	this ->EdgeNeighborTopoDim  ->Reset();

	for (int edgePointIndex = 0; edgePointIndex < 2; ++edgePointIndex)
	{
		this ->Mesh ->GetPointCells(EdgePointIds[edgePointIndex], this ->TempCellIds);

		for (int index = 0; index < this ->TempCellIds ->GetNumberOfIds(); ++index)
		{
			cellId = this ->TempCellIds ->GetId(index);
			cellTopoDim = this ->Mesh ->GetCellTopologicalDimension(cellId);

#ifndef NDEBUG
	int cellType = this ->Mesh ->GetCellType(cellId);
	if(cellType != VTK_VERTEX && cellType != VTK_LINE && cellType != VTK_TRIANGLE && cellType != VTK_TETRA)
	{
		hmgErrorMacro(<<"Invalid cell type. Cells must be simplicial for the edge collapsing.");
		return 0;
	}
#endif

			if (cellTopoDim < edgePointsMinTopoDim[edgePointIndex])
			{
				edgePointsMinTopoDim[edgePointIndex] = cellTopoDim;
			}

			this ->Mesh ->GetCellPoints(cellId, this ->CellPointIds);

			if (this ->CellPointIds ->IsId(EdgePointIds[(edgePointIndex+1)%2]) != -1)
			{

#if DEBUG_LEVEL > 2
	cout << "  cellId "<< cellId << " has points " ;
	for (int index = 0; index < this ->CellPointIds ->GetNumberOfIds(); ++index)
	{
		cout << this ->CellPointIds ->GetId(index) << " ";
	}
	cout<<endl;
#endif

				//This cell uses both points so it is to be deleted
				//Avoid duplicates ...
				this ->CellIdsToBeDeleted ->InsertUniqueId(cellId);

				this ->EdgeNeighborTopoDim ->InsertUniqueId(cellTopoDim);

				if(cellTopoDim > meshSubDomainTopoDim)
				{
					meshSubDomainTopoDim = cellTopoDim;
				}
			}
			else
			{
				this ->CellIdsEdgePoints[edgePointIndex] ->InsertNextId(cellId);
			}
		}
	}

#ifdef HMG_DVISU
	this ->MeshViewer ->DrawCellsMaxTopoDim(1);

	this ->MeshViewer ->DrawCells(this ->CellIdsEdgePoints[0], HMG_YELLOW);
	this ->MeshViewer ->DrawPoint(iEdgeFirstPointId, HMG_YELLOW);
	this ->MeshViewer ->DrawCells(this ->CellIdsEdgePoints[1], HMG_ORANGE);
	this ->MeshViewer ->DrawPoint(iEdgeSecondPointId, HMG_ORANGE);
	this ->MeshViewer ->DrawCells(this ->CellIdsToBeDeleted, HMG_RED);

	this ->MeshViewer ->DrawTextAtPoint(iEdgeFirstPointId, "Before Edge Collapsing", HMG_YELLOW);

	this ->MeshViewer ->OpenWindow();
	this ->MeshViewer ->Clear();
#endif

	//STEP 2: Verify if the edge is topologically collapsable and select the topologically collapsable point to remove
	//        if not both are valid
	bool isBoundaryEdge = false;

	//If the edge has a cell to topological dimension equal to meshSubDomainTopoDim -1, then it is a boundary edge
	if(this ->EdgeNeighborTopoDim ->IsId(meshSubDomainTopoDim-1) != -1)
	{
		isBoundaryEdge = true;
	}

	if( ( edgePointsMinTopoDim[0] == 0                                                                    ) ||
		( edgePointsMinTopoDim[0] < edgePointsMinTopoDim[1]                                               ) ||
		( edgePointsMinTopoDim[0] < meshSubDomainTopoDim && isBoundaryEdge == false                       ) ||
		( this ->PreservePointTopoDim == true &&  edgePointsMinTopoDim[0] != edgePointsMinTopoDim[1]      )    )
	{

#ifdef HMG_DVISU
		this ->MeshViewer ->DrawCellsMaxTopoDim(1);

		this ->MeshViewer ->DrawCells(this ->CellIdsEdgePoints[0], HMG_YELLOW);
		this ->MeshViewer ->DrawPoint(iEdgeFirstPointId, HMG_YELLOW);
		this ->MeshViewer ->DrawCells(this ->CellIdsEdgePoints[1], HMG_ORANGE);
		this ->MeshViewer ->DrawPoint(iEdgeSecondPointId, HMG_ORANGE);
		this ->MeshViewer ->DrawCells(this ->CellIdsToBeDeleted, HMG_RED);

		this ->MeshViewer ->DrawTextAtPoint(iEdgeFirstPointId, "Edge not topologically collapsible because it is an inner edge", HMG_RED);

		this ->MeshViewer ->OpenWindow();
		this ->MeshViewer ->Clear();
#endif

#if DEBUG_LEVEL > 2
		cout<<"   Collapse rejected For Bad Topology"<<endl;
#endif

		return false;
	}

	//STEP 3: Check if the collapsing geometrically acceptable
	//        This takes into account the option of projecting the point to a Bezier curve or not.
	//        Since the collapse is made to be used in a multigrid preconditioner, the point to remove is always the first one
	//        Although it would be more flexible to pick the point with the lowest topological dimension
	int       removePointId    = EdgePointIds[0];
	int       preservedPointId = EdgePointIds[1];
	hmgCoords finalPointCoords;

	if (this ->IsCollapseGeometricallyAcceptable(isBoundaryEdge, meshSubDomainTopoDim, edgePointsMinTopoDim, finalPointCoords) == false)
	{
#ifdef HMG_DVISU
		this ->MeshViewer ->DrawCellsMaxTopoDim(1);

		this ->MeshViewer ->DrawCells(this ->CellIdsEdgePoints[0], HMG_YELLOW);
		this ->MeshViewer ->DrawPoint(iEdgeFirstPointId, HMG_YELLOW);
		this ->MeshViewer ->DrawCells(this ->CellIdsEdgePoints[1], HMG_ORANGE);
		this ->MeshViewer ->DrawPoint(iEdgeSecondPointId, HMG_ORANGE);
		this ->MeshViewer ->DrawCells(this ->CellIdsToBeDeleted, HMG_RED);

		this ->MeshViewer ->DrawTextAtPoint(iEdgeFirstPointId, "Edge collapse rejected", HMG_RED);

		this ->MeshViewer ->OpenWindow();
		this ->MeshViewer ->Clear();
#endif

#if DEBUG_LEVEL > 2
		cout<<"   Collapse rejected For Bad Quality"<<endl;
#endif

		return false;
	}

#if DEBUG_LEVEL > 2
	cout<<"   Collapse accepted"<<endl;
#endif


#if DEBUG_LEVEL > 2
	cout<<"   Preserving point "<< preservedPointId<<endl;
	cout<<"   Deleting point "<< removePointId<<endl;
	cout<<"   Connectivity around preserved point before deletion ";
	vtkIdList *iPointIdsAround;
	iPointIdsAround = vtkIdList::New();
	iPointIdsAround ->Allocate(30);
	this ->Mesh ->FindPointIdsAround(preservedPointId, iPointIdsAround);
	for (int index = 0; index < iPointIdsAround ->GetNumberOfIds(); ++index)
	{
		cout << iPointIdsAround ->GetId(index) << " ";
	}
	cout<<endl;
	cout<<"   CellIdsToBeDeleted ";
	for (int index = 0; index < this ->CellIdsToBeDeleted ->GetNumberOfIds(); ++index)
	{
		cout << this ->CellIdsToBeDeleted ->GetId(index) << " ";
	}
	cout<<endl;
#endif


	//STEP 4: Perform collapsing by deleting cells, reconnecting cells and marking point as deleted
	//Need to add a marker for points that are deleted so you can skip them when you recopy the mesh)

	//STEP 4.1: Delete cells
	for (int index = 0; index < this ->CellIdsToBeDeleted ->GetNumberOfIds(); ++index)
	{
		cellId = this ->CellIdsToBeDeleted ->GetId(index);

		this ->Mesh ->DeleteCell(cellId);
	}

	//STEP 4.2: Disconnect and reconnect the modified cell

	//Disconnect the cells from the point to delete
	this ->Mesh ->DisconnectCellsFromPoint(removePointId, this ->CellIdsEdgePoints[0]);

	//Modify them to replace the point to delete with the point to preserve
	for (int index = 0; index < this ->CellIdsEdgePoints[0] ->GetNumberOfIds(); ++index)
	{
		cellId = this ->CellIdsEdgePoints[0] ->GetId(index);

		//Replace point in cell
		this ->Mesh ->GetCellPoints(cellId, this ->CellPointIds);

		int replacePointIndex = this ->CellPointIds ->IsId(removePointId);
		HMG_ASSERT(replacePointIndex != -1);

		this ->CellPointIds ->SetId(replacePointIndex, preservedPointId);

		this ->Mesh ->ReplaceCell(cellId, this ->CellPointIds ->GetNumberOfIds(), this ->CellPointIds ->GetPointer(0));
	}

#if DEBUG_LEVEL > 2
	cout<<"   Connectivity around preserved point after deletion  ";
	this ->Mesh ->FindPointIdsAround(preservedPointId, iPointIdsAround);
	for (int index = 0; index < iPointIdsAround ->GetNumberOfIds(); ++index)
	{
		cout << iPointIdsAround ->GetId(index) << " ";
	}
	cout<<endl;
#endif


	//Reconnect all of them to the point to preserve
	this ->Mesh ->ConnectCellsToPoint(preservedPointId, this ->CellIdsEdgePoints[0]);

	//STEP 4.3: Delete the point
	this ->Mesh ->DeletePoint(removePointId);

#ifdef HMG_DVISU
	this ->MeshViewer ->DrawCellsMaxTopoDim(1);

	this ->MeshViewer ->DrawCells(this ->CellIdsEdgePoints[0], HMG_GREEN);
	this ->MeshViewer ->DrawCells(this ->CellIdsEdgePoints[1], HMG_GREEN);
	this ->MeshViewer ->DrawPoint(preservedPointId, HMG_GREEN);

	this ->MeshViewer ->DrawTextAtPoint(preservedPointId, "Edge collapse successful", HMG_GREEN);

	this ->MeshViewer ->OpenWindow();
	this ->MeshViewer ->Clear();
#endif

#if DEBUG_LEVEL > 1
	for (int edgeIndex = 0; edgeIndex < 2; ++edgeIndex)
	{
		for (int index = 0; index < this ->CellIdsEdgePoints[edgeIndex] ->GetNumberOfIds(); ++index)
		{
			cellId = this ->CellIdsEdgePoints[edgeIndex] ->GetId(index);

			this ->CheckMeshIntegrity ->CheckCellIntegrity(cellId);
		}
	}
#endif

#if DEBUG_LEVEL > 2
	this ->CheckMeshIntegrity ->CheckMesh();
#endif

	return true;
}
