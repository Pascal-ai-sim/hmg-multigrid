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

#include "hmgCellQuality.h"

#include "hmgUnstructuredGrid.h"
#include "vtkTetra.h"
#include "vtkTriangle.h"

hmgCellQuality::hmgCellQuality()
{
	Mesh                       = NULL;
	//See http://en.wikipedia.org/wiki/Simplex for the formula
	//VolumeUnitSimplex = sqrt(n+1) / (n! * sqrt(2^n)) where n is the topological dimension of the simplex
	//In 3-D this gives sqrt(3+1) / (3! * sqrt(2^3)) = 1.0/ (6.0 * sqrt(2))
	//In 2-D this gives sqrt(2+1) / (2! * sqrt(2^2)) = sqrt(3)/ (2.0 * sqrt(4))
	TetraUnitVolumeInverse     = 6.0 * sqrt(2);
	TriangleUnitAreaInverse    = 4.0 / sqrt(3);
	TetraVolume                = 0.0;
	UseReferenceNormalTriangle = true;
	IsReferenceNormalTriangle  = false;
	TriangleArea               = 0.0;
}

hmgCellQuality::~hmgCellQuality()
{
	if(Mesh)
	{
		Mesh ->Delete();
		Mesh = NULL;
	}
}

void hmgCellQuality::Initialize(hmgUnstructuredGrid * iMesh)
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

	this ->UseReferenceNormalTriangle = true;
	this ->IsReferenceNormalTriangle  = false;
}
void hmgCellQuality::Initialize()
{
	if (this ->Mesh)
	{
		this ->Mesh ->Delete();
		this ->Mesh = NULL;
	}

	this ->UseReferenceNormalTriangle = true;
	this ->IsReferenceNormalTriangle  = false;
}

double hmgCellQuality::ComputeSimplexQuality(int iSimplexCellId)
{
	double quality = 1.0;

	int cellType = this ->Mesh ->GetCellType(iSimplexCellId);

	if(cellType == VTK_TETRA)
	{
		quality = this ->ComputeTetraQuality(iSimplexCellId);
	}
	else if(cellType == VTK_TRIANGLE)
	{
		quality = this ->ComputeTriangleQuality(iSimplexCellId);
	}

	return quality;
}

double hmgCellQuality::ComputeTetraQuality(int iTetraCellId)
{
	vtkIdType   numCellPoints;
	vtkIdType * cellPointIds;
	hmgArray<hmgCoords, 4> cellPointCoords;

	//Copy points
	this ->Mesh ->GetCellPoints(iTetraCellId, numCellPoints, cellPointIds);
	HMG_ASSERT(numCellPoints == 4);

	for (int pointIndex = 0; pointIndex < 4; ++pointIndex)
	{
		this ->Mesh ->GetPoint(cellPointIds[pointIndex], cellPointCoords[pointIndex].GetPointer());
	}

	return this ->ComputeTetraQuality(cellPointCoords);
}

double hmgCellQuality::ComputeTetraQuality(hmgArray<hmgCoords, 4> & iTetraPointCoords)
{
	//STEP 1: Compute the volume and store it

	//Compute volume
	this ->TetraVolume = vtkTetra::ComputeVolume(iTetraPointCoords[0].GetPointer(),
	                                             iTetraPointCoords[1].GetPointer(),
	                                             iTetraPointCoords[2].GetPointer(),
	                                             iTetraPointCoords[3].GetPointer());

	//STEP 2: Compute the average of the squared edge length
	double length2;
	double totalLength2 = 0.0;

	HMG_VDISTSQRD(length2, iTetraPointCoords[0], iTetraPointCoords[1], 3);
	totalLength2 += length2;

	HMG_VDISTSQRD(length2, iTetraPointCoords[0], iTetraPointCoords[2], 3);
	totalLength2 += length2;

	HMG_VDISTSQRD(length2, iTetraPointCoords[0], iTetraPointCoords[3], 3);
	totalLength2 += length2;

	HMG_VDISTSQRD(length2, iTetraPointCoords[1], iTetraPointCoords[2], 3);
	totalLength2 += length2;

	HMG_VDISTSQRD(length2, iTetraPointCoords[2], iTetraPointCoords[3], 3);
	totalLength2 += length2;

	HMG_VDISTSQRD(length2, iTetraPointCoords[3], iTetraPointCoords[1], 3);
	totalLength2 += length2;

	//Average makes it easier to compute the constant for the quality ...
	totalLength2 /= 6.0;

	//STEP 3: Compute non-dimensional quality
	//This is divided by the constant that gives 1.0 for a simplex with unit edge length
	//See http://en.wikipedia.org/wiki/Simplex for the formula
	//VolumeUnitSimplex = sqrt(n+1) / (n! * sqrt(2^n)) where n is the topological dimension of the simplex
	//In 3-D this gives sqrt(3+1) / (3! * sqrt(2^3))
	double quality = this ->TetraVolume * pow(totalLength2, -1.5) * this ->TetraUnitVolumeInverse;

	return quality;
}

double hmgCellQuality::ComputeTriangleQuality(int iTriangleCellId)
{
	vtkIdType   numCellPoints;
	vtkIdType * cellPointIds;
	hmgArray<hmgCoords, 3> cellPointCoords;

	//Copy points
	this ->Mesh ->GetCellPoints(iTriangleCellId, numCellPoints, cellPointIds);
	HMG_ASSERT(numCellPoints == 3);

	for (int pointIndex = 0; pointIndex < 3; ++pointIndex)
	{
		this ->Mesh ->GetPoint(cellPointIds[pointIndex], cellPointCoords[pointIndex].GetPointer());
	}

	return this ->ComputeTriangleQuality(cellPointCoords);
}

double hmgCellQuality::ComputeTriangleQuality(hmgArray<hmgCoords, 3> & iTrianglePointCoords)
{
	//STEP 1: Compute the triangle normal and store it
	vtkTriangle::ComputeNormalDirection(iTrianglePointCoords[0].GetPointer(),
	                                    iTrianglePointCoords[1].GetPointer(),
	                                    iTrianglePointCoords[2].GetPointer(),
										this ->TriangleNormal.GetPointer());

	//STEP 2: Check that the triangle is not flipped with respect to its reference normal
	if (this ->IsReferenceNormalTriangle)
	{
		if (this ->IsTriangleNormalFlipped(this ->ReferenceNormalTriangle))
		{
			return -1.0;
		}
	}

	//STEP 3: Compute the area
	HMG_VDOT(this ->TriangleArea, this ->TriangleNormal, this ->TriangleNormal, 3);
	this ->TriangleArea = 0.5 * sqrt(this ->TriangleArea);

	//STEP 4: Compute the average of the squared edge length
	double length2;
	double totalLength2 = 0.0;

	HMG_VDISTSQRD(length2, iTrianglePointCoords[0], iTrianglePointCoords[1], 3);
	totalLength2 += length2;

	HMG_VDISTSQRD(length2, iTrianglePointCoords[1], iTrianglePointCoords[2], 3);
	totalLength2 += length2;

	HMG_VDISTSQRD(length2, iTrianglePointCoords[2], iTrianglePointCoords[0], 3);
	totalLength2 += length2;

	//STEP 5: Compute the non-dimensional quality
	double quality = this ->TriangleArea * 3.0 / totalLength2 * this ->TriangleUnitAreaInverse;

	if(this ->IsReferenceNormalTriangle)
	{
		//Compute the sign for the quality (magnitude of normal is not important)
		double dotProduct;

		HMG_VDOT(dotProduct, this ->TriangleNormal, this ->ReferenceNormalTriangle, 3);

		if(dotProduct > 0)
		{
			quality = HMG_ABS(quality);
		}
		else
		{
			quality = - HMG_ABS(quality);
		}
	}

	return quality;
}

void hmgCellQuality::ComputeTriangleNormal(int iTriangleCellId, hmgCoords & iTriangleNormal)
{
	vtkIdType   numCellPoints;
	vtkIdType * cellPointIds;
	hmgArray<hmgCoords, 3> cellPointCoords;

	//Copy points
	this ->Mesh ->GetCellPoints(iTriangleCellId, numCellPoints, cellPointIds);
	HMG_ASSERT(numCellPoints == 3);

	for (int pointIndex = 0; pointIndex < 3; ++pointIndex)
	{
		this ->Mesh ->GetPoint(cellPointIds[pointIndex], cellPointCoords[pointIndex].GetPointer());
	}

	vtkTriangle::ComputeNormalDirection(cellPointCoords[0].GetPointer(),
	                                    cellPointCoords[1].GetPointer(),
	                                    cellPointCoords[2].GetPointer(),
		                                iTriangleNormal.GetPointer());
}

int hmgCellQuality::ComputeMeshQualityStatistics(int iCellType, double & oMinQuality, double & oMaxQuality, double & oAverageQuality)
{
	HMG_ASSERT(this ->Mesh != NULL);
	HMG_ASSERT(iCellType == VTK_TETRA || iCellType == VTK_TRIANGLE);

	bool referenceNormalWasTrue = false;

	if(this ->UseReferenceNormalTriangle == true)
	{
		this ->UseReferenceNormalTriangle = false;
		referenceNormalWasTrue = true;
	}

	double quality;

	oMinQuality     = 1.0;
	oMaxQuality     = 0.0;
	oAverageQuality = 0.0;

	int numCells = this ->Mesh ->GetNumberOfCells();
	int numQualityCells = 0;

	for (int cellId = 0; cellId < numCells; ++cellId)
	{
		if(this ->Mesh ->GetCellType(cellId) != iCellType)
		{
			continue;
		}

		quality = this ->ComputeSimplexQuality(cellId);

		oMinQuality      = HMG_MIN(oMinQuality, quality);
		oMaxQuality      = HMG_MAX(oMaxQuality, quality);
		oAverageQuality += quality;

		++numQualityCells;
	}

	if(numQualityCells > 0)
	{
		oAverageQuality /= numQualityCells;
	}

	if(referenceNormalWasTrue)
	{
		this ->UseReferenceNormalTriangle = true;
	}

	return numQualityCells;
}


