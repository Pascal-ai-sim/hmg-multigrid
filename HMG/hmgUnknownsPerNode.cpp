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
// C++ Interface: hmgUnknownsPerNode
//

#include "hmgUnknownsPerNode.h"

hmgUnknownsPerNode::hmgUnknownsPerNode()
{
	NumberOfMeshPoints              = -1;
	NumberOfUnknownsPerMeshPoint    = NULL;
	FirstIndexGlobalIdsPerMeshPoint = NULL;
	NumberOfUnknowns                = -1;
	UnknownGlobalIds                = NULL;
	ManageAllocatedMemory           = true;
	CurrentFirstIndex               = 0;
}

hmgUnknownsPerNode::~hmgUnknownsPerNode()
{
	if(this ->ManageAllocatedMemory)
	{
		this ->NumberOfMeshPoints = -1;
		if(this ->NumberOfUnknownsPerMeshPoint)
		{
			delete[] this ->NumberOfUnknownsPerMeshPoint;
			this ->NumberOfUnknownsPerMeshPoint = NULL;
		}

		if(this ->FirstIndexGlobalIdsPerMeshPoint)
		{
			delete[] this ->FirstIndexGlobalIdsPerMeshPoint;
			this ->FirstIndexGlobalIdsPerMeshPoint = NULL;
		}

		this ->NumberOfUnknowns = -1;

		if(this ->UnknownGlobalIds)
		{
			delete[] this ->UnknownGlobalIds;
			this ->UnknownGlobalIds = NULL;
		}
	}
	else
	{
		NumberOfMeshPoints              = -1;
		NumberOfUnknownsPerMeshPoint    = NULL;
		FirstIndexGlobalIdsPerMeshPoint = NULL;
		NumberOfUnknowns                = -1;
		UnknownGlobalIds                = NULL;
	}

	ManageAllocatedMemory               = true;
}

void hmgUnknownsPerNode::Allocate(int iNumberOfMeshPoints, int iTotalNumberOfUnknowns)
{
	HMG_ASSERT(this ->NumberOfUnknownsPerMeshPoint == NULL);

	this ->NumberOfMeshPoints              = iNumberOfMeshPoints;
	this ->NumberOfUnknownsPerMeshPoint    = new PetscInt[this ->NumberOfMeshPoints];
	this ->FirstIndexGlobalIdsPerMeshPoint = new PetscInt[this ->NumberOfMeshPoints];
	this ->NumberOfUnknowns                = iTotalNumberOfUnknowns;
	this ->UnknownGlobalIds                = new PetscInt[this ->NumberOfUnknowns];
	this ->CurrentFirstIndex               = 0;

	this ->ManageAllocatedMemory = true;

    for (int pointId=0; pointId<iNumberOfMeshPoints; ++pointId)
    {
        this ->NumberOfUnknownsPerMeshPoint[pointId]    = -1;
        this ->FirstIndexGlobalIdsPerMeshPoint[pointId] = -1;
    }
    for (int globalId=0; globalId<iTotalNumberOfUnknowns; ++globalId)
    {
        this ->UnknownGlobalIds[globalId] = -1;
    }
}

void hmgUnknownsPerNode::InitializeWithOneUnkownsPerPoint(int iNumberOfMeshPoints)
{
	this ->Allocate(iNumberOfMeshPoints, iNumberOfMeshPoints);

	for (int pointId = 0; pointId < iNumberOfMeshPoints; ++pointId)
	{
		this ->InsertNextUnkownsPerMeshPoint(pointId, 1);
	}

	//This is only for the case where the number of unknowns per point is one
	for (int pointId = 0; pointId < iNumberOfMeshPoints; ++pointId)
	{
		this ->SetUnknownGlobalId(pointId, 0, pointId);
	}
}

void hmgUnknownsPerNode::ShallowCopy(PetscInt iNumberOfMeshPoints, PetscInt * iNumberOfUnknownsPerMeshPoint,
                                     PetscInt * iFirstIndexGlobalIdsPerMeshPoint, PetscInt iNumberOfUnknowns,
                                     PetscInt * iUnknownGlobalIds)
{
	this ->NumberOfMeshPoints              = iNumberOfMeshPoints;
	this ->NumberOfUnknownsPerMeshPoint    = iNumberOfUnknownsPerMeshPoint;
	this ->FirstIndexGlobalIdsPerMeshPoint = iFirstIndexGlobalIdsPerMeshPoint;
	this ->NumberOfUnknowns                = iNumberOfUnknowns;
	this ->UnknownGlobalIds                = iUnknownGlobalIds;
	this ->CurrentFirstIndex               = this ->NumberOfUnknowns;

	this ->ManageAllocatedMemory           = false;
}

void hmgUnknownsPerNode::Reset()
{
	this ->CurrentFirstIndex               = 0;
}



