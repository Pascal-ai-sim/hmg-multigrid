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
// C++ Interface: hmgCellQuality
//

#include "hmgCellAngle.h"

#include "hmgUnstructuredGrid.h"
#include "vtkTriangle.h"

hmgCellAngle::hmgCellAngle()
{
	Mesh = NULL;
}

hmgCellAngle::~hmgCellAngle()
{
	if (Mesh)
	{
		Mesh ->Delete();
		Mesh = NULL;
	}
}

void hmgCellAngle::Initialize(hmgUnstructuredGrid * iMesh)
{
	if (this ->Mesh)
	{
		this ->Mesh ->Delete();
		this ->Mesh = NULL;
	}

	if (iMesh == NULL)
	{
		return;
	}

	this ->Mesh = iMesh;
	this ->Mesh ->Register(NULL);
}

double hmgCellAngle::ComputeCosAngleBetweenCells(int iFirstCellId, int iSecondCellId)
{
	int cellType = this ->Mesh ->GetCellType(iFirstCellId);
	HMG_ASSERT(cellType == this ->Mesh ->GetCellType(iSecondCellId));

	double cosAngle = 0.0;
	if(cellType == VTK_TRIANGLE)
	{
		cosAngle = this ->ComputeCosAngleBetweenTriangles(iFirstCellId, iSecondCellId);
	}
	else if(cellType == VTK_LINE)
	{
		cosAngle = this ->ComputeCosAngleBetweenEdges(iFirstCellId, iSecondCellId);
	}

	return cosAngle;
}

double hmgCellAngle::ComputeCosAngleBetweenTriangles(int iFirstTriangleId, int iSecondTriangleId)
{
	HMG_ASSERT(this ->Mesh ->GetCellType(iFirstTriangleId) == VTK_TRIANGLE);
	HMG_ASSERT(this ->Mesh ->GetCellType(iSecondTriangleId) == VTK_TRIANGLE);

	hmgArray<int, 2> triangleCellIds;
	triangleCellIds[0] = iFirstTriangleId;
	triangleCellIds[1] = iSecondTriangleId;

	vtkIdType   numCellPoints;
	vtkIdType * cellPointIds;
	hmgArray<hmgCoords, 3> cellPointCoords;

	hmgArray<hmgCoords, 2> faceNormals;

	for (int index = 0; index < 2; ++index)
	{
		this ->Mesh ->GetCellPoints(triangleCellIds[index], numCellPoints, cellPointIds);

		for (int pointIndex = 0; pointIndex < 3; ++pointIndex)
		{
			this ->Mesh ->GetPoint(cellPointIds[pointIndex], cellPointCoords[index].GetPointer());
		}

		//Compute face unit normal
		vtkTriangle::ComputeNormal(cellPointCoords[0].GetPointer(),
		                           cellPointCoords[1].GetPointer(),
		                           cellPointCoords[2].GetPointer(),
		                           faceNormals[index].GetPointer());
	}

	double cosAngle;

	HMG_VDOT(cosAngle, faceNormals[0], faceNormals[1], 3);

	return cosAngle;
}

double hmgCellAngle::ComputeCosAngleBetweenEdges(int iFirstEdgeId, int iSecondEdgeId)
{
	HMG_ASSERT(this ->Mesh ->GetCellType(iFirstEdgeId) == VTK_LINE);
	HMG_ASSERT(this ->Mesh ->GetCellType(iSecondEdgeId) == VTK_LINE);

#ifndef NDEBUG
	if (this ->Mesh ->GetCellType(iSecondEdgeId) != VTK_LINE)
	{
		hmgErrorMacro(<<"Second Edge Id Cell Type : " << this ->Mesh ->GetCellType(iSecondEdgeId) << endl);
	}
#endif

	//STEP 1: Retrieve the first edge
	vtkIdType firstEdgeNumPoints;
	vtkIdType * firstEdgePointIds;

	this ->Mesh ->GetCellPoints(iFirstEdgeId, firstEdgeNumPoints, firstEdgePointIds);

	//STEP 2: Retrieve the second edge
	vtkIdType secondEdgeNumPoints;
	vtkIdType * secondEdgePointIds;

	this ->Mesh ->GetCellPoints(iSecondEdgeId, secondEdgeNumPoints, secondEdgePointIds);

	//STEP 3: Find the point id that is common to both
	int firstEdgeMiddlePointIndex = -1;
	int secondEdgeMiddlePointIndex = -1;
	int middlePointId = -1;
	bool middlePointFound = false;

	for (firstEdgeMiddlePointIndex = 0; firstEdgeMiddlePointIndex < 2; ++firstEdgeMiddlePointIndex)
	{
		middlePointId = firstEdgePointIds[firstEdgeMiddlePointIndex];

		for (secondEdgeMiddlePointIndex = 0; secondEdgeMiddlePointIndex < 2; ++secondEdgeMiddlePointIndex)
		{
			if (middlePointId == secondEdgePointIds[secondEdgeMiddlePointIndex])
			{
				middlePointFound = true;
				break;
			}
		}

		if (middlePointFound)
		{
			break;
		}
	}

	hmgCoords middlePoint;
	hmgCoords firstEdgePoint;
	hmgCoords secondEdgePoint;
	hmgCoords firstEdgeTangent;
	hmgCoords secondEdgeTangent;

	this ->Mesh ->GetPoint(middlePointId, middlePoint.GetPointer());
	this ->Mesh ->GetPoint(firstEdgePointIds[(firstEdgeMiddlePointIndex + 1) % 2], firstEdgePoint.GetPointer());
	this ->Mesh ->GetPoint(secondEdgePointIds[(secondEdgeMiddlePointIndex + 1) % 2], secondEdgePoint.GetPointer());

	HMG_VSUB(firstEdgeTangent, firstEdgePoint, middlePoint, 3);
	HMG_VSUB(secondEdgeTangent, secondEdgePoint, middlePoint, 3);

	return this ->ComputeCosAngleBetweenVectors(firstEdgeTangent, secondEdgeTangent);
}

double hmgCellAngle::ComputeCosAngleBetweenVectors(hmgCoords & iFirstVector, hmgCoords & iSecondVector)
{
	//Measure the length of the vectors
	//NOTE: This is done without the square roots, but while preserving the sign of the angle
	double firstVectorLength2;
	double secondVectorLength2;

	HMG_VNORMSQRD(firstVectorLength2, iFirstVector, 3);

	HMG_VNORMSQRD(secondVectorLength2, iSecondVector, 3);

	double dotProduct;

	HMG_VDOT(dotProduct, iFirstVector, iSecondVector, 3);

	double denominator = sqrt(firstVectorLength2 * secondVectorLength2);

	double cosFeatureAngle = 0.0;
	if(denominator > 1.0E-200)
	{
		cosFeatureAngle = dotProduct / denominator;
	}

	HMG_ASSERT(HMG_ABS(cosFeatureAngle) <= 1.00001);

	return cosFeatureAngle;
}
