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
// C++ Interface: hmgConvertQuadraticMesh
//


#include "hmgConvertQuadraticMesh.h"

#include "hmgUnstructuredGrid.h"
#include "vtkIdTypeArray.h"
#include "vtkPoints.h"
#include "vtkUnsignedCharArray.h"
#include "vtkIdTypeArray.h"
#include "vtkCellArray.h"
#include "vtkIdTypeArray.h"
#include "vtkHexahedron.h"
#include "vtkWedge.h"
#include "vtkIdList.h"
#include "vtkPointData.h"
#include "vtkDataArray.h"
#include "hmgMeshViewer.h"
#include "hmgCheckMeshIntegrity.h"
#include "vtkTetra.h"
#include "vtkTriangle.h"

//#define HMG_DVISU

hmgConvertQuadraticMesh::hmgConvertQuadraticMesh()
{
	this ->QuadFacePointIds  = vtkIdList::New();
	this ->QuadFacePointIds ->Allocate(4);
	this ->QuadFacePointIds ->SetNumberOfIds(4);
	this ->TrianglesPointIds = vtkIdList::New();
	this ->TrianglesPointIds ->Allocate(6);
	this ->TrianglesPointIds ->SetNumberOfIds(6);
	this ->QuadraticCellPointIds = vtkIdList::New();
	this ->QuadraticCellPointIds ->Allocate(20);
	this ->LinearCellPointIds    = vtkIdList::New();
	this ->LinearCellPointIds ->Allocate(8);
	this ->SimplexCellsPointIds = vtkIdList::New();
	this ->SimplexCellsPointIds ->Allocate(24);
}

hmgConvertQuadraticMesh::~hmgConvertQuadraticMesh()
{
	if(this ->QuadFacePointIds)
	{
		this ->QuadFacePointIds ->Delete();
		this ->QuadFacePointIds = NULL;
	}

	if(this ->TrianglesPointIds)
	{
		this ->TrianglesPointIds ->Delete();
		this ->TrianglesPointIds = NULL;
	}

	if (this ->QuadraticCellPointIds)
	{
		this ->QuadraticCellPointIds ->Delete();
		this ->QuadraticCellPointIds = NULL;
	}

	if(this ->LinearCellPointIds)
	{
		this ->LinearCellPointIds ->Delete();
		this ->LinearCellPointIds = NULL;
	}

	if (this ->SimplexCellsPointIds)
	{
		this ->SimplexCellsPointIds ->Delete();
		this ->SimplexCellsPointIds = NULL;
	}
}

static hmgArray<int, VTK_HIGHER_ORDER_HEXAHEDRON+1> VtkCellNumLinearPoints;

void hmgConvertQuadraticMesh::PrepareVtkCellNumLinearPoints()
{
	HMG_VSET(VtkCellNumLinearPoints, -1, VTK_HIGHER_ORDER_HEXAHEDRON+1);

	//Add supported type only
	VtkCellNumLinearPoints[VTK_VERTEX]               = 1;
	VtkCellNumLinearPoints[VTK_LINE]                 = 2;
	VtkCellNumLinearPoints[VTK_TRIANGLE]             = 3;
	VtkCellNumLinearPoints[VTK_QUAD]                 = 4;
	VtkCellNumLinearPoints[VTK_TETRA]                = 4;
	VtkCellNumLinearPoints[VTK_HEXAHEDRON]           = 8;
	VtkCellNumLinearPoints[VTK_WEDGE]                = 6;
	VtkCellNumLinearPoints[VTK_PYRAMID]              = 5;
	VtkCellNumLinearPoints[VTK_QUADRATIC_EDGE]       = 2;
	VtkCellNumLinearPoints[VTK_QUADRATIC_TRIANGLE]   = 3;
	VtkCellNumLinearPoints[VTK_QUADRATIC_QUAD]       = 4;
	VtkCellNumLinearPoints[VTK_QUADRATIC_TETRA]      = 4;
	VtkCellNumLinearPoints[VTK_QUADRATIC_HEXAHEDRON] = 8;
	VtkCellNumLinearPoints[VTK_QUADRATIC_WEDGE]      = 6;
	VtkCellNumLinearPoints[VTK_QUADRATIC_PYRAMID]    = 5;
}

int hmgConvertQuadraticMesh::GetNumberOfLinearPoints(int iCellType)
{
	static bool firstTime = true;
	if(firstTime)
	{
		hmgConvertQuadraticMesh::PrepareVtkCellNumLinearPoints();
		firstTime = false;
	}

	HMG_ASSERT(VtkCellNumLinearPoints[iCellType] != -1);

	return VtkCellNumLinearPoints[iCellType];
}

static hmgArray<int, VTK_HIGHER_ORDER_HEXAHEDRON+1> VtkCellNumLinearSimplices;

void hmgConvertQuadraticMesh::PrepareVtkCellNumLinearSimplices()
{
	HMG_VSET(VtkCellNumLinearSimplices, -1, VTK_HIGHER_ORDER_HEXAHEDRON+1);

	//Add supported type only
	VtkCellNumLinearSimplices[VTK_VERTEX]               = 1;
	VtkCellNumLinearSimplices[VTK_LINE]                 = 1;
	VtkCellNumLinearSimplices[VTK_TRIANGLE]             = 1;
	VtkCellNumLinearSimplices[VTK_QUAD]                 = 2;
	VtkCellNumLinearSimplices[VTK_TETRA]                = 1;
	VtkCellNumLinearSimplices[VTK_HEXAHEDRON]           = 6;//The strategy used to split hexa here uses 6 tetras or 5
	VtkCellNumLinearSimplices[VTK_WEDGE]                = 3;
	VtkCellNumLinearSimplices[VTK_PYRAMID]              = 2;
	VtkCellNumLinearSimplices[VTK_QUADRATIC_EDGE]       = 1;
	VtkCellNumLinearSimplices[VTK_QUADRATIC_TRIANGLE]   = 1;
	VtkCellNumLinearSimplices[VTK_QUADRATIC_QUAD]       = 2;
	VtkCellNumLinearSimplices[VTK_QUADRATIC_TETRA]      = 1;
	VtkCellNumLinearSimplices[VTK_QUADRATIC_HEXAHEDRON] = 6;
	VtkCellNumLinearSimplices[VTK_QUADRATIC_WEDGE]      = 3;
	VtkCellNumLinearSimplices[VTK_QUADRATIC_PYRAMID]    = 2;
}

int hmgConvertQuadraticMesh::GetNumberOfLinearSimplices(int iCellType)
{
	static bool firstTime = true;
	if (firstTime)
	{
		hmgConvertQuadraticMesh::PrepareVtkCellNumLinearSimplices();
		firstTime = false;
	}

	HMG_ASSERT(VtkCellNumLinearSimplices[iCellType] != -1);

	return VtkCellNumLinearSimplices[iCellType];
}

static hmgArray<int, VTK_HIGHER_ORDER_HEXAHEDRON+1> VtkCellLinearSimplicialCellType;

void hmgConvertQuadraticMesh::PrepareVtkCellLinearSimplicialCellType()
{
	HMG_VSET(VtkCellLinearSimplicialCellType, -1, VTK_HIGHER_ORDER_HEXAHEDRON+1);

	//Add supported type only
	VtkCellLinearSimplicialCellType[VTK_VERTEX]               = VTK_VERTEX;
	VtkCellLinearSimplicialCellType[VTK_LINE]                 = VTK_LINE;
	VtkCellLinearSimplicialCellType[VTK_TRIANGLE]             = VTK_TRIANGLE;
	VtkCellLinearSimplicialCellType[VTK_QUAD]                 = VTK_TRIANGLE;
	VtkCellLinearSimplicialCellType[VTK_TETRA]                = VTK_TETRA;
	VtkCellLinearSimplicialCellType[VTK_HEXAHEDRON]           = VTK_TETRA;
	VtkCellLinearSimplicialCellType[VTK_WEDGE]                = VTK_TETRA;
	VtkCellLinearSimplicialCellType[VTK_PYRAMID]              = VTK_TETRA;
	VtkCellLinearSimplicialCellType[VTK_QUADRATIC_EDGE]       = VTK_LINE;
	VtkCellLinearSimplicialCellType[VTK_QUADRATIC_TRIANGLE]   = VTK_TRIANGLE;
	VtkCellLinearSimplicialCellType[VTK_QUADRATIC_QUAD]       = VTK_TRIANGLE;
	VtkCellLinearSimplicialCellType[VTK_QUADRATIC_TETRA]      = VTK_TETRA;
	VtkCellLinearSimplicialCellType[VTK_QUADRATIC_HEXAHEDRON] = VTK_TETRA;
	VtkCellLinearSimplicialCellType[VTK_QUADRATIC_WEDGE]      = VTK_TETRA;
	VtkCellLinearSimplicialCellType[VTK_QUADRATIC_PYRAMID]    = VTK_TETRA;
}

int hmgConvertQuadraticMesh::GetLinearSimplicialCellType(int iCellType)
{
	static bool firstTime = true;
	if (firstTime)
	{
		hmgConvertQuadraticMesh::PrepareVtkCellLinearSimplicialCellType();
		firstTime = false;
	}

	HMG_ASSERT(VtkCellLinearSimplicialCellType[iCellType] != -1);

	return VtkCellLinearSimplicialCellType[iCellType];
}

static hmgArray<int, VTK_HIGHER_ORDER_HEXAHEDRON+1> VtkCellLinearCellType;

void hmgConvertQuadraticMesh::PrepareVtkCellLinearCellType()
{
	HMG_VSET(VtkCellLinearCellType, -1, VTK_HIGHER_ORDER_HEXAHEDRON+1);

	//Add supported type only
	VtkCellLinearCellType[VTK_VERTEX]               = VTK_VERTEX;
	VtkCellLinearCellType[VTK_LINE]                 = VTK_LINE;
	VtkCellLinearCellType[VTK_TRIANGLE]             = VTK_TRIANGLE;
	VtkCellLinearCellType[VTK_QUAD]                 = VTK_QUAD;
	VtkCellLinearCellType[VTK_TETRA]                = VTK_TETRA;
	VtkCellLinearCellType[VTK_HEXAHEDRON]           = VTK_HEXAHEDRON;
	VtkCellLinearCellType[VTK_WEDGE]                = VTK_WEDGE;
	VtkCellLinearCellType[VTK_PYRAMID]              = VTK_PYRAMID;
	VtkCellLinearCellType[VTK_QUADRATIC_EDGE]       = VTK_LINE;
	VtkCellLinearCellType[VTK_QUADRATIC_TRIANGLE]   = VTK_TRIANGLE;
	VtkCellLinearCellType[VTK_QUADRATIC_QUAD]       = VTK_QUAD;
	VtkCellLinearCellType[VTK_QUADRATIC_TETRA]      = VTK_TETRA;
	VtkCellLinearCellType[VTK_QUADRATIC_HEXAHEDRON] = VTK_HEXAHEDRON;
	VtkCellLinearCellType[VTK_QUADRATIC_WEDGE]      = VTK_WEDGE;
	VtkCellLinearCellType[VTK_QUADRATIC_PYRAMID]    = VTK_PYRAMID;
}

int hmgConvertQuadraticMesh::GetLinearCellType(int iCellType)
{
	static bool firstTime = true;
	if (firstTime)
	{
		hmgConvertQuadraticMesh::PrepareVtkCellLinearCellType();
		firstTime = false;
	}

	HMG_ASSERT(VtkCellLinearCellType[iCellType] != -1);

	return VtkCellLinearCellType[iCellType];
}

void hmgConvertQuadraticMesh::SplitQuadFace(vtkIdList * iLinearCellPointIds, vtkIdList * oSimplexCellsPointIds)
{
	HMG_ASSERT(iLinearCellPointIds ->GetNumberOfIds() == 4);

	int cellPointId;
	int largestPointId    = -1;
	int largestPointIndex = -1;

	//Find the point with the largest id
	for (int pointIndex = 0; pointIndex < 4; ++pointIndex)
	{
		cellPointId = iLinearCellPointIds ->GetId(pointIndex);
		if (cellPointId > largestPointId)
		{
			largestPointId = cellPointId;
			largestPointIndex = pointIndex;
		}
	}

	oSimplexCellsPointIds ->SetNumberOfIds(6);
	if ((largestPointIndex % 2) == 0)
	{
		//First diagonal is chosen
		oSimplexCellsPointIds ->SetId(0, iLinearCellPointIds ->GetId(0));
		oSimplexCellsPointIds ->SetId(1, iLinearCellPointIds ->GetId(1));
		oSimplexCellsPointIds ->SetId(2, iLinearCellPointIds ->GetId(2));

		oSimplexCellsPointIds ->SetId(3, iLinearCellPointIds ->GetId(0));
		oSimplexCellsPointIds ->SetId(4, iLinearCellPointIds ->GetId(2));
		oSimplexCellsPointIds ->SetId(5, iLinearCellPointIds ->GetId(3));
	}
	else
	{
		//Second diagonal is chosen
		oSimplexCellsPointIds ->SetId(0, iLinearCellPointIds ->GetId(1));
		oSimplexCellsPointIds ->SetId(1, iLinearCellPointIds ->GetId(2));
		oSimplexCellsPointIds ->SetId(2, iLinearCellPointIds ->GetId(3));

		oSimplexCellsPointIds ->SetId(3, iLinearCellPointIds ->GetId(1));
		oSimplexCellsPointIds ->SetId(4, iLinearCellPointIds ->GetId(3));
		oSimplexCellsPointIds ->SetId(5, iLinearCellPointIds ->GetId(0));
	}
}

void hmgConvertQuadraticMesh::SplitHexa(vtkIdList * iLinearCellPointIds, int & oNumSimplexCells, vtkIdList * oSimplexCellsPointIds)
{
	HMG_ASSERT(iLinearCellPointIds ->GetNumberOfIds() == 8);

	//STEP 1: Using the rule that the quad face diagonal are to be split with the edge touching the point with the largest
	//        point in that face, count the number of diagonals incident to each point to identify the split pattern.
	hmgArray<int, 8> incidentDiagonals;

	HMG_VZERO(incidentDiagonals, 8);

	int largestFacePointId;
	int largestFacePointIndex = -1;
	int diagonalOtherPointIndex = -1;
	int cellPointId;

	//Loop over faces of the hexa
	int * faceArray = NULL;
	for (int faceIndex = 0; faceIndex < 6; ++faceIndex)
	{
		faceArray = vtkHexahedron::GetFaceArray(faceIndex);

		largestFacePointId    = -1;
		largestFacePointIndex = -1;
		for (int pointIndex = 0; pointIndex < 4; ++pointIndex)
		{
			cellPointId = iLinearCellPointIds ->GetId(faceArray[pointIndex]);
			if(cellPointId > largestFacePointId)
			{
				largestFacePointId      = cellPointId;
				largestFacePointIndex   = faceArray[pointIndex];
				diagonalOtherPointIndex = faceArray[(pointIndex+2)%4];
			}
		}

		//Increment the count of incident edges
		++incidentDiagonals[largestFacePointIndex];
		++incidentDiagonals[diagonalOtherPointIndex];
	}

	//STEP 2: Count the number of points that have three incident diagonals to them.
	//        If there is three, then split the hexahedron into 6 tetras.
	//        If there is two, then split the hexahedron into 5 tetras.
	int numPointWithThreeDiagonals = 0;
	int firstPointIndexWithThreeDiagonals = -1;

	for (int pointIndex = 0; pointIndex < 8; ++pointIndex)
	{
		if(incidentDiagonals[pointIndex] == 3)
		{
			++numPointWithThreeDiagonals;

			if(firstPointIndexWithThreeDiagonals == -1)
			{
				firstPointIndexWithThreeDiagonals = pointIndex;
			}
		}
	}

	HMG_ASSERT(numPointWithThreeDiagonals >= 1);
	HMG_ASSERT(firstPointIndexWithThreeDiagonals != -1);

	//STEP 3: Split ...
	oSimplexCellsPointIds ->Reset();
	if(numPointWithThreeDiagonals == 3)
	{
		oNumSimplexCells = 5;

		//Split with five tetras
		static int fiveTetraPointIndices[2][20] =
		{
			{0, 5, 7, 4,
			 2, 7, 5, 6,
			 0, 2, 5, 1,
			 0, 7, 2, 3,
			 0, 2, 7, 5},

			{1, 4, 3, 0,
			 1, 3, 6, 2,
			 1, 6, 4, 5,
			 3, 4, 6, 7,
			 1, 6, 3, 4}
		};

		HMG_ASSERT(firstPointIndexWithThreeDiagonals<4);
		int patternIndex = firstPointIndexWithThreeDiagonals%2;
		HMG_ASSERT(patternIndex == 0 || patternIndex == 1);

		for (int pointIndex = 0; pointIndex < 20; ++pointIndex)
		{
			oSimplexCellsPointIds ->InsertNextId(iLinearCellPointIds ->GetId(fiveTetraPointIndices[patternIndex][pointIndex]));
		}
	}
	else
	{
		oNumSimplexCells = 6;

		int pointIndexOpposingFaces = firstPointIndexWithThreeDiagonals;
		int pointIdOpposingFaces    = iLinearCellPointIds ->GetId(pointIndexOpposingFaces);

		//Create tetras by connecting the subdivided quad faces opposing the point the first point
		//with three incident edges
		bool skipFace;
		int * faceArray = NULL;
		int numFacePoints = 4;
		for (int faceIndex = 0; faceIndex < 8; ++faceIndex)
		{
			faceArray = vtkHexahedron::GetFaceArray(faceIndex);

			//If this face has the opposing point index, skip it
			skipFace = false;
			for (int facePointIndex = 0; facePointIndex < numFacePoints; ++facePointIndex)
			{
				if (faceArray[facePointIndex] == pointIndexOpposingFaces)
				{
					skipFace = true;
					break;
				}
			}

			if (skipFace)
			{
				continue;
			}

			for (int facePointIndex = 0; facePointIndex < 4; ++facePointIndex)
			{
				this ->QuadFacePointIds ->SetId(facePointIndex, iLinearCellPointIds ->GetId(faceArray[facePointIndex]));
			}

			this ->SplitQuadFace(this ->QuadFacePointIds, this ->TrianglesPointIds);

			//Create two new tetras knowing that the face normals in vtk point outside, but the volume cells are
			//created with the right hand rule which corresponds to the normal pointing inside!!!
			oSimplexCellsPointIds ->InsertNextId(pointIdOpposingFaces);
			oSimplexCellsPointIds ->InsertNextId(this ->TrianglesPointIds ->GetId(0));
			oSimplexCellsPointIds ->InsertNextId(this ->TrianglesPointIds ->GetId(1));
			oSimplexCellsPointIds ->InsertNextId(this ->TrianglesPointIds ->GetId(2));

			oSimplexCellsPointIds ->InsertNextId(pointIdOpposingFaces);
			oSimplexCellsPointIds ->InsertNextId(this ->TrianglesPointIds ->GetId(3));
			oSimplexCellsPointIds ->InsertNextId(this ->TrianglesPointIds ->GetId(4));
			oSimplexCellsPointIds ->InsertNextId(this ->TrianglesPointIds ->GetId(5));
		}
	}
}

void hmgConvertQuadraticMesh::SplitWedge(vtkIdList * iLinearCellPointIds, int & oNumSimplexCells, vtkIdList * oSimplexCellsPointIds)
{
	HMG_ASSERT(iLinearCellPointIds ->GetNumberOfIds() == 6);

	oNumSimplexCells = 3;

	oSimplexCellsPointIds ->Reset();

	//Pick the point with the largest point id in the entire cell
	int cellPointId;
	int largestPointId = -1;
	int largestPointIndex = -1;
	for (int pointIndex = 0; pointIndex < 6; ++pointIndex)
	{
		cellPointId = iLinearCellPointIds ->GetId(pointIndex);
		if (cellPointId > largestPointId)
		{
			largestPointId = cellPointId;
			largestPointIndex = pointIndex;
		}
	}

	//Create the tetras by connecting the point with the largest point id to the
	//opposing faces. If these faces are quad faces, split them first using the largest
	//point id in that face
	bool skipFace;
	int * faceArray = NULL;
	int numFacePoints;
	for (int faceIndex = 0; faceIndex < 6; ++faceIndex)
	{
		//NOTE: The triangle faces have the last id = -1 ...
		faceArray = vtkWedge::GetFaceArray(faceIndex);

		numFacePoints = 4;
		if (faceArray[3] == -1)
		{
			numFacePoints = 3;
		}

		//If this face has the largestPointId int it, skip it
		skipFace = false;
		for (int facePointIndex = 0; facePointIndex < numFacePoints; ++facePointIndex)
		{
			if (faceArray[facePointIndex] == largestPointIndex)
			{
				skipFace = true;
				break;
			}
		}

		if (skipFace)
		{
			continue;
		}

		//If it does not have the largest face index, split it if it is a quad face and build tetras with it
		if (numFacePoints == 4)
		{
			for (int facePointIndex = 0; facePointIndex < 4; ++facePointIndex)
			{
				this ->QuadFacePointIds ->SetId(facePointIndex, iLinearCellPointIds ->GetId(faceArray[facePointIndex]));
			}

			this ->SplitQuadFace(this ->QuadFacePointIds, this ->TrianglesPointIds);

			//Create two new tetras knowing that the face normals in vtk point outside, but the volume cells are
			//created with the right hand rule which corresponds to the normal pointing inside!!!
			oSimplexCellsPointIds ->InsertNextId(this ->TrianglesPointIds ->GetId(0));
			oSimplexCellsPointIds ->InsertNextId(this ->TrianglesPointIds ->GetId(1));
			oSimplexCellsPointIds ->InsertNextId(this ->TrianglesPointIds ->GetId(2));
			oSimplexCellsPointIds ->InsertNextId(largestPointId);

			oSimplexCellsPointIds ->InsertNextId(this ->TrianglesPointIds ->GetId(3));
			oSimplexCellsPointIds ->InsertNextId(this ->TrianglesPointIds ->GetId(4));
			oSimplexCellsPointIds ->InsertNextId(this ->TrianglesPointIds ->GetId(5));
			oSimplexCellsPointIds ->InsertNextId(largestPointId);
		}
		else
		{
			//Only one tetra to create with a triangular face
			oSimplexCellsPointIds ->InsertNextId(iLinearCellPointIds ->GetId(faceArray[0]));
			oSimplexCellsPointIds ->InsertNextId(iLinearCellPointIds ->GetId(faceArray[1]));
			oSimplexCellsPointIds ->InsertNextId(iLinearCellPointIds ->GetId(faceArray[2]));
			oSimplexCellsPointIds ->InsertNextId(largestPointId);
		}
	}
}

void hmgConvertQuadraticMesh::SplitPyramid(vtkIdList * iLinearCellPointIds, int & oNumSimplexCells, vtkIdList * oSimplexCellsPointIds)
{
	HMG_ASSERT(iLinearCellPointIds ->GetNumberOfIds() == 5);

	oNumSimplexCells = 2;

	//Could use the same strategy as for the prism and the hexa
	//Here, you need to pick the point opposing the quad face
	//and split the quad face with the diagonal touching the point with the largest point id in that face
	//However, this one is simple, so it is just hard coded

	//Find the point with the largest id for the first quad face
	int cellPointId;
	int largestPointId = -1;
	int largestPointIndex = -1;
	for (int pointIndex = 0; pointIndex < 4; ++pointIndex)
	{
		cellPointId = iLinearCellPointIds ->GetId(pointIndex);
		if (cellPointId > largestPointId)
		{
			largestPointId = cellPointId;
			largestPointIndex = pointIndex;
		}
	}

	oSimplexCellsPointIds ->Reset();
	hmgArray<int, 4> tetraPointIds;
	if ((largestPointIndex % 2) == 0)
	{
		tetraPointIds[0] = 0;
		tetraPointIds[1] = 1;
		tetraPointIds[2] = 2;
		tetraPointIds[3] = 4;
		for (int pointIndex = 0; pointIndex < 4; ++pointIndex)
		{
			oSimplexCellsPointIds ->InsertNextId(iLinearCellPointIds ->GetId(tetraPointIds[pointIndex]));
		}

		tetraPointIds[0] = 0;
		tetraPointIds[1] = 2;
		tetraPointIds[2] = 3;
		tetraPointIds[3] = 4;
		for (int pointIndex = 0; pointIndex < 4; ++pointIndex)
		{
			oSimplexCellsPointIds ->InsertNextId(iLinearCellPointIds ->GetId(tetraPointIds[pointIndex]));
		}
	}
	else
	{
		tetraPointIds[0] = 1;
		tetraPointIds[1] = 2;
		tetraPointIds[2] = 3;
		tetraPointIds[3] = 4;
		for (int pointIndex = 0; pointIndex < 4; ++pointIndex)
		{
			oSimplexCellsPointIds ->InsertNextId(iLinearCellPointIds ->GetId(tetraPointIds[pointIndex]));
		}

		tetraPointIds[0] = 1;
		tetraPointIds[1] = 3;
		tetraPointIds[2] = 0;
		tetraPointIds[3] = 4;
		for (int pointIndex = 0; pointIndex < 4; ++pointIndex)
		{
			oSimplexCellsPointIds ->InsertNextId(iLinearCellPointIds ->GetId(tetraPointIds[pointIndex]));
		}
	}
}

bool hmgConvertQuadraticMesh::ConvertCellToLinearSimplices(int iCellType, vtkIdList * iLinearCellPointIds,
                                                           int & oNumSimplexCells, int & oSimplexCellType, int & oSimplexNumPointsPerCell,
                                                           vtkIdList * oSimplexCellsPointIds, bool & oCellWasQuadratic)
{
	oCellWasQuadratic = false;

	if(iCellType == VTK_QUADRATIC_EDGE       ||
	   iCellType == VTK_QUADRATIC_TRIANGLE   ||
	   iCellType == VTK_QUADRATIC_TETRA      ||
	   iCellType == VTK_QUADRATIC_QUAD       ||
	   iCellType == VTK_QUADRATIC_HEXAHEDRON ||
	   iCellType == VTK_QUADRATIC_WEDGE      ||
       iCellType == VTK_QUADRATIC_PYRAMID      )
	{
		oCellWasQuadratic = true;
	}

	//STEP 1: If this is a linear simplicial cell, just copy the points
	oNumSimplexCells         = hmgConvertQuadraticMesh::GetNumberOfLinearSimplices(iCellType);
	oSimplexCellType         = hmgConvertQuadraticMesh::GetLinearSimplicialCellType(iCellType);
	//The cell type for the simplicial cell needs to be used here ...
	oSimplexNumPointsPerCell = hmgConvertQuadraticMesh::GetNumberOfLinearPoints(oSimplexCellType);

	int simplexCellsConnectivitySize = oNumSimplexCells * oSimplexNumPointsPerCell;
	oSimplexCellsPointIds ->SetNumberOfIds(simplexCellsConnectivitySize);

	if(oNumSimplexCells == 1)
	{
		for (int pointIndex = 0; pointIndex < oSimplexNumPointsPerCell; ++pointIndex)
		{
			oSimplexCellsPointIds ->SetId(pointIndex, iLinearCellPointIds ->GetId(pointIndex));
		}

		return true;
	}

	//STEP 2: Split the cell into linear simplicial cells with the diagonal chosen to be incident to the point
	//        with the largest point id. Only the linear points are used

	hmgArray<int, 4> tetraPointIds;
	hmgArray<int, 4> quadPointIds;
	if(iCellType == VTK_QUAD || iCellType == VTK_QUADRATIC_QUAD)
	{
		HMG_ASSERT(oNumSimplexCells == 2);
		HMG_ASSERT(oSimplexCellType == VTK_TRIANGLE);
		HMG_ASSERT(oSimplexNumPointsPerCell == 3);

		this ->SplitQuadFace(iLinearCellPointIds, oSimplexCellsPointIds);
	}
	else if(iCellType == VTK_HEXAHEDRON || iCellType == VTK_QUADRATIC_HEXAHEDRON)
	{
		HMG_ASSERT(oSimplexCellType == VTK_TETRA);
		HMG_ASSERT(oSimplexNumPointsPerCell == 4);

		this ->SplitHexa(iLinearCellPointIds, oNumSimplexCells, oSimplexCellsPointIds);
	}
	else if(iCellType == VTK_WEDGE || iCellType == VTK_QUADRATIC_WEDGE)
	{
		HMG_ASSERT(oSimplexCellType == VTK_TETRA);
		HMG_ASSERT(oSimplexNumPointsPerCell == 4);

		this ->SplitWedge(iLinearCellPointIds, oNumSimplexCells, oSimplexCellsPointIds);
	}
	else if(iCellType == VTK_PYRAMID || iCellType == VTK_QUADRATIC_PYRAMID)
	{
		HMG_ASSERT(oSimplexCellType == VTK_TETRA);
		HMG_ASSERT(oSimplexNumPointsPerCell == 4);

		this ->SplitPyramid(iLinearCellPointIds, oNumSimplexCells, oSimplexCellsPointIds);
	}

	return true;
}

bool hmgConvertQuadraticMesh::FromQuadraticToLinear(hmgUnstructuredGrid * iQuadraticMesh, hmgUnstructuredGrid * oLinearMesh,
                                                    bool & oQuadraticCellsFound,
                                                    vtkIdTypeArray * oQuadraticToLinearPointIdMapping)
{
#ifdef HMG_DVISU
	hmgMeshViewer meshViewer;

	meshViewer.Initialize(iQuadraticMesh);
#endif

	oQuadraticCellsFound = false;

	//STEP 1: Compute the number of linear points and create the ids for the points in the final mesh
	//        Only the ones that still have some cells using them are counted because points may have been deleted
	//        and in vtkUnstructuredGrid there is no marker for deleted points only for deleted cells (VTK_EMPTY_CELL)
	int numLinearPoints    = 0;

	int maxNumQuadraticPoints = iQuadraticMesh ->GetPoints() ->GetNumberOfPoints();

	//This will allocate if it was never allocated or resize it
	oQuadraticToLinearPointIdMapping ->Resize(maxNumQuadraticPoints);

	for (int pointId = 0; pointId < maxNumQuadraticPoints; ++pointId)
	{
		oQuadraticToLinearPointIdMapping ->SetValue(pointId, -1);
	}

	int         numCellLinearPoints;
	vtkIdType   numCellPoints;
	vtkIdType * cellPointIds = NULL;
	int         cellType;
	int         quadraticMeshPointId;
	int         linearMeshPointId;

	int numQuadraticCells = iQuadraticMesh ->GetNumberOfCells();
	for (int cellId = 0; cellId < numQuadraticCells; ++cellId)
	{
		cellType = iQuadraticMesh ->GetCellType(cellId);

		if(cellType == VTK_EMPTY_CELL)
		{
			continue;
		}

		numCellLinearPoints = hmgConvertQuadraticMesh::GetNumberOfLinearPoints(cellType);

		iQuadraticMesh ->GetCellPoints(cellId, numCellPoints, cellPointIds);

		HMG_ASSERT(numCellLinearPoints <= numCellPoints);

		for (int pointIndex = 0; pointIndex < numCellLinearPoints; ++pointIndex)
		{
			quadraticMeshPointId = cellPointIds[pointIndex];
			linearMeshPointId    = oQuadraticToLinearPointIdMapping ->GetValue(quadraticMeshPointId);
			if(linearMeshPointId == -1)
			{
				oQuadraticToLinearPointIdMapping ->SetValue(quadraticMeshPointId, numLinearPoints);
				++numLinearPoints;
			}
		}
	}

	//STEP 2: Allocate points in the linear mesh and copy the point coordinates
	hmgCoords pointCoords;

	vtkPoints * linearMeshPoints = vtkPoints::New();
	linearMeshPoints ->Allocate(numLinearPoints);
	linearMeshPoints ->SetNumberOfPoints(numLinearPoints);

	for (int pointId = 0; pointId < maxNumQuadraticPoints; ++pointId)
	{
		linearMeshPointId = oQuadraticToLinearPointIdMapping ->GetValue(pointId);

		if(linearMeshPointId == -1)
		{
			continue;
		}

		iQuadraticMesh ->GetPoint(pointId, pointCoords.GetPointer());

		linearMeshPoints ->SetPoint(linearMeshPointId, pointCoords.GetPointer());
	}

	oLinearMesh ->SetPoints(linearMeshPoints);

	//STEP 3: Compute the number of cells in the linear mesh and the total number of points needed for
	//        the cell connectivity
	//
	int totalNumberOfCells      = 0;
	int totalNumberOfCellPoints = 0; //Including npts, not only the element points ids
	int numLinearSimplicies     = 0;
	int simplexCellType;

	for (int cellId = 0; cellId < numQuadraticCells; ++cellId)
	{
		cellType = iQuadraticMesh ->GetCellType(cellId);

		if(cellType == VTK_EMPTY_CELL)
		{
			continue;
		}

		//This presupposes that hexa are going to be splitted into six tetras ... resize is done after
		numLinearSimplicies      = this ->GetNumberOfLinearSimplices(cellType);
		simplexCellType          = this ->GetLinearSimplicialCellType(cellType);
		totalNumberOfCells      += numLinearSimplicies;
		totalNumberOfCellPoints += numLinearSimplicies * (this ->GetNumberOfLinearPoints(simplexCellType) + 1);
	}

	vtkUnsignedCharArray * cellTypes         = vtkUnsignedCharArray::New();
	vtkIdTypeArray       * cellLocations     = vtkIdTypeArray::New();
	vtkCellArray         * cellsArray        = vtkCellArray::New();
	vtkIdTypeArray       * cellsPointIds     = vtkIdTypeArray::New();

	cellTypes     ->Allocate(totalNumberOfCells, 0.1 * totalNumberOfCells);
	cellTypes     ->SetNumberOfValues(totalNumberOfCells);

	cellLocations ->Allocate(totalNumberOfCells, 0.1 * totalNumberOfCells);
	cellLocations ->SetNumberOfValues(totalNumberOfCells);
	//cellsArray is not allocated because the cellsArray::SetCells method is used ...
	cellsPointIds ->Allocate(totalNumberOfCellPoints, 0.1 * totalNumberOfCellPoints);
	cellsPointIds ->SetNumberOfValues(totalNumberOfCellPoints);

	//Need to copy because npts must be added in vtkCellArray
	int       cellLoc   = 0;
	int       cellIndex = 0;
	int       numSimplexCells;
	int       simplexNumPointsPerCell;
	bool      cellWasQuadratic = false;
	int       numLinearCellPoints;
	int       linearPointId;
	int       quadraticPointId;
	int       linearNonSimplexCellType;

	for (int cellId = 0; cellId < numQuadraticCells; ++cellId)
	{
		cellType = iQuadraticMesh ->GetCellType(cellId);

		if(cellType == VTK_EMPTY_CELL)
		{
			continue;
		}

		//Convert the cell to linear cells
		iQuadraticMesh ->GetCellPoints(cellId, this ->QuadraticCellPointIds);

		//Copy the linear points and take into account the mapping from quadratic to linear points
		linearNonSimplexCellType     = hmgConvertQuadraticMesh::GetLinearCellType(cellType);
		numLinearCellPoints = hmgConvertQuadraticMesh::GetNumberOfLinearPoints(linearNonSimplexCellType);

		this ->LinearCellPointIds ->SetNumberOfIds(numLinearCellPoints);

		for (int index = 0; index < numLinearCellPoints; ++index)
		{
			quadraticPointId = this ->QuadraticCellPointIds ->GetId(index);
			HMG_ASSERT2(quadraticPointId >= 0, quadraticPointId < iQuadraticMesh ->GetNumberOfPoints());

			linearPointId = oQuadraticToLinearPointIdMapping ->GetValue(quadraticPointId);
			HMG_ASSERT(linearPointId != -1);
			this ->LinearCellPointIds ->SetId(index, linearPointId);
		}

		this ->ConvertCellToLinearSimplices(cellType, this ->LinearCellPointIds,
				                            numSimplexCells, simplexCellType, simplexNumPointsPerCell,
				                            this ->SimplexCellsPointIds, cellWasQuadratic);

		if(cellWasQuadratic)
		{
			oQuadraticCellsFound = true;
		}

#if 1
#ifdef HMG_DVISU
		if(cellType == VTK_WEDGE || cellType == VTK_HEXAHEDRON)
		//if(cellType == VTK_HEXAHEDRON || cellType == VTK_QUADRATIC_HEXAHEDRON)
		//if (simplexCellType != VTK_LINE && simplexCellType != VTK_QUADRATIC_EDGE)
		{
			//Draw quadratic cells
#if 0
			meshViewer.Initialize(iQuadraticMesh);

			meshViewer.DrawTextAtPoint(this ->QuadraticCellPointIds ->GetId(0), "Non-simplicial cell", HMG_BLUE);

			meshViewer.DrawCell(cellType, this ->QuadraticCellPointIds ->GetNumberOfIds(), this ->QuadraticCellPointIds ->GetPointer(0), HMG_BLUE);
#endif

			//Draw linear cells
			meshViewer.Initialize(oLinearMesh);

			for (int simplexIndex = 0;simplexIndex < numSimplexCells; ++simplexIndex)
			{
				meshViewer.DrawCell(simplexCellType, simplexNumPointsPerCell, this ->SimplexCellsPointIds ->GetPointer(simplexIndex * simplexNumPointsPerCell), HMG_YELLOW);
			}

			for (int index = 0; index < this ->SimplexCellsPointIds ->GetNumberOfIds(); ++index)
			{
				meshViewer.DrawPointId(this ->SimplexCellsPointIds ->GetId(index), HMG_YELLOW);
			}

			meshViewer.DrawCellsMaxTopoDim(1, false);
			meshViewer.OpenWindow();
			meshViewer.Clear();
		}
#endif
#endif

		//Copy all the new cells using the linear point ids (not the point ids from quadratic mesh) and set the point ids
		for (int simplexIndex = 0; simplexIndex < numSimplexCells; ++simplexIndex)
		{
			HMG_ASSERT(cellIndex < totalNumberOfCells);

			cellTypes ->SetValue(cellIndex, (unsigned char) simplexCellType);
			cellLocations ->SetValue(cellIndex, cellLoc);

			//Set the number of points for the cell
			HMG_ASSERT(cellLoc < totalNumberOfCellPoints);
			cellsPointIds ->SetValue(cellLoc, simplexNumPointsPerCell);

			for (int pointIndex = 0; pointIndex < simplexNumPointsPerCell; ++pointIndex)
			{
				linearMeshPointId = this ->SimplexCellsPointIds ->GetId(simplexIndex*simplexNumPointsPerCell+pointIndex);

				HMG_ASSERT(linearMeshPointId != -1);
				HMG_ASSERT2(linearMeshPointId >= 0, linearMeshPointId < numLinearPoints);
				cellsPointIds ->SetValue(cellLoc + 1 + pointIndex, linearMeshPointId);
			}

			HMG_ASSERT(cellsPointIds ->GetValue(cellLoc) == simplexNumPointsPerCell);

			cellLoc += simplexNumPointsPerCell + 1;
			++cellIndex;
		}
	}

	HMG_ASSERT(oLinearMesh ->GetCellLinks() == NULL);

	//Resize the array before passing them to adjust because hexa may have been split in 5 or 6
	totalNumberOfCells      = cellIndex;
	totalNumberOfCellPoints = cellLoc;

	cellsPointIds ->Resize(totalNumberOfCellPoints);
	cellTypes     ->Resize(totalNumberOfCells);
	cellLocations ->Resize(totalNumberOfCells);

	cellsArray  ->SetCells(totalNumberOfCells, cellsPointIds);
	oLinearMesh ->SetCells(cellTypes, cellLocations, cellsArray);

	HMG_ASSERT(oLinearMesh ->GetNumberOfCells() == totalNumberOfCells);
	HMG_ASSERT(oLinearMesh ->GetNumberOfPoints() == numLinearPoints);

	//STEP 4: Copy the point data
	//        Since the point ids change and the number of point ids is not the same, the usual
	//        vtk copy data mechanism cannot be used. Instead the data is copied manually.
	//        The cell data is not copied because it is not necessary and would need to be interpolated anyway.
	vtkPointData * quadraticMeshPointData = iQuadraticMesh ->GetPointData();
	vtkPointData * linearMeshPointData    = oLinearMesh    ->GetPointData();

	int numPointData = quadraticMeshPointData ->GetNumberOfArrays();
	for (int dataIndex = 0; dataIndex < numPointData; ++dataIndex)
	{
		vtkDataArray * quadraticPointDataArray = quadraticMeshPointData ->GetArray(dataIndex);
		if(quadraticPointDataArray == NULL || !strcmp(quadraticPointDataArray ->GetName(), oLinearMesh ->GetPointsDeletedMarkerName().c_str()))
		{
			continue;
		}

		vtkDataArray * linearPointDataArray = vtkDataArray::CreateDataArray(quadraticPointDataArray ->GetDataType());
		linearPointDataArray ->SetName(quadraticPointDataArray ->GetName());
		linearPointDataArray ->SetNumberOfComponents(quadraticPointDataArray ->GetNumberOfComponents());
		linearPointDataArray ->SetNumberOfTuples(numLinearPoints);

		for (int pointId = 0; pointId < maxNumQuadraticPoints; ++pointId)
		{
			linearMeshPointId = oQuadraticToLinearPointIdMapping ->GetValue(pointId);

			if (linearMeshPointId == -1)
			{
				continue;
			}

			//This uses copying and a temporary buffer ...
			linearPointDataArray ->SetTuple(linearMeshPointId, quadraticPointDataArray ->GetTuple(pointId));
		}

		linearMeshPointData ->AddArray(linearPointDataArray);
		linearPointDataArray ->Delete();
	}

#ifndef NDEBUG
	//Verify the quadratic to linear point mapping to make sure that is it correct
	hmgCoords quadraticPointCoords;
	hmgCoords linearPointCoords;
	for (int quadraticPointId = 0; quadraticPointId < iQuadraticMesh ->GetNumberOfPoints(); ++quadraticPointId)
	{
		if(iQuadraticMesh ->IsPointDeleted(quadraticPointId) == true)
		{
			continue;
		}

		iQuadraticMesh ->GetPoint(quadraticPointId, quadraticPointCoords.GetPointer());

		linearPointId = oQuadraticToLinearPointIdMapping ->GetValue(quadraticPointId);

		//Skip points that are not linear since they do not exist in the linear mesh
		if(linearPointId != -1)
		{
			oLinearMesh ->GetPoint(linearPointId, linearPointCoords.GetPointer());

			for (int coordIndex = 0; coordIndex < 3; ++coordIndex)
			{
				if(!HMG_SAME_TOL(quadraticPointCoords[coordIndex], linearPointCoords[coordIndex], 0.001))
				{
					hmgErrorMacro(<<"Mapping from quadratic to linear point ids is wrong.");
					return 1;
				}
			}
		}
	}
#endif

#if 1
#ifndef NDEBUG
#ifdef HMG_DVISU
	meshViewer.Initialize(oLinearMesh);
	meshViewer.DrawMesh();
	meshViewer.OpenWindow();
	meshViewer.Clear();
#endif

	//do not do a full check because the mesh has not be repared by hmgPrepareFineMesh yet ...
	hmgCheckMeshIntegrity checkMeshIntegrity;

	checkMeshIntegrity.Initialize(oLinearMesh);
	checkMeshIntegrity.SetMeshHasBoundaryCells(false);
	checkMeshIntegrity.SetCheckTopology(false);
	checkMeshIntegrity.SetCheckFaceOrientation(false);
	checkMeshIntegrity.SetCheckVolumes(true);

	checkMeshIntegrity.SetDrawMeshOnError(true);//Need to pass a global option for this ... batch more or interactive debugging?

	if (checkMeshIntegrity.CheckMesh())
	{
		hmgErrorMacro(<<"Check vtk mesh after conversion from quadratic to linear failed.");
		return false;
	}
#endif
#endif

	linearMeshPoints ->Delete();
	cellTypes        ->Delete();
	cellLocations    ->Delete();
	cellsArray       ->Delete();
	cellsPointIds    ->Delete();

	return true;
}

double hmgConvertQuadraticMesh::ComputeLinearVolume(int iCellId, hmgUnstructuredGrid * iQuadraticMesh)
{
	double totalLinearVolume = 0.0;

	iQuadraticMesh ->GetCellPoints(iCellId, this ->QuadraticCellPointIds);

	int cellType = iQuadraticMesh ->GetCellType(iCellId);

	int numSimplexCells;
	int simplexType;
	int simplexNumPointsPerCell;
	int pointId;
	hmgArray<hmgCoords, 4> cellPointCoords;
	bool quadraticCellFound = false;

	this ->ConvertCellToLinearSimplices(cellType, this ->QuadraticCellPointIds,
			                            numSimplexCells, simplexType, simplexNumPointsPerCell, this ->SimplexCellsPointIds,
			                            quadraticCellFound);

	if(simplexType == VTK_TETRA)
	{
		for (int simplexIndex = 0; simplexIndex < numSimplexCells; ++simplexIndex)
		{
			//Copy points
			for (int pointIndex = 0; pointIndex < simplexNumPointsPerCell; ++pointIndex)
			{
				pointId = this ->SimplexCellsPointIds ->GetId(simplexIndex*simplexNumPointsPerCell+pointIndex);

				iQuadraticMesh ->GetPoint(pointId, cellPointCoords[pointIndex].GetPointer());
			}

			//Compute volume and add to total
			totalLinearVolume += vtkTetra::ComputeVolume(cellPointCoords[0].GetPointer(),
					                                     cellPointCoords[1].GetPointer(),
					                                     cellPointCoords[2].GetPointer(),
					                                     cellPointCoords[3].GetPointer());
		}
	}
	else if(simplexType == VTK_TRIANGLE)
	{
		for (int simplexIndex = 0; simplexIndex < numSimplexCells; ++simplexIndex)
		{
			//Copy points
			for (int pointIndex = 0; pointIndex < simplexNumPointsPerCell; ++pointIndex)
			{
				pointId = this ->SimplexCellsPointIds ->GetId(simplexIndex*simplexNumPointsPerCell+pointIndex);

				iQuadraticMesh ->GetPoint(pointId, cellPointCoords[pointIndex].GetPointer());
			}

			//Compute volume and add to total
			totalLinearVolume += vtkTriangle::TriangleArea(cellPointCoords[0].GetPointer(),
					                                       cellPointCoords[1].GetPointer(),
					                                       cellPointCoords[2].GetPointer());
		}
	}
	else if(simplexType == VTK_LINE)
	{
		for (int simplexIndex = 0; simplexIndex < numSimplexCells; ++simplexIndex)
		{
			//Copy points
			for (int pointIndex = 0; pointIndex < simplexNumPointsPerCell; ++pointIndex)
			{
				pointId = this ->SimplexCellsPointIds ->GetId(simplexIndex* simplexNumPointsPerCell + pointIndex);

				iQuadraticMesh ->GetPoint(pointId,cellPointCoords[pointIndex].GetPointer());
			}

			//Compute volume and add to total
			totalLinearVolume += vtkMath::Distance2BetweenPoints(cellPointCoords[0].GetPointer(),cellPointCoords[1].GetPointer());
		}
	}
	else
	{
		hmgErrorMacro(<<"Invalid simplex type.");
		return 0.0;
	}

	return totalLinearVolume;
}


