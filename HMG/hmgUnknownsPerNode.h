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
#ifndef HMGUNKNOWNSPERNODE_H_
#define HMGUNKNOWNSPERNODE_H_

#include "hmgConfigure.h"
#include "hmgMacro.h"

#include "hmgExternalAPI.h"

/*! \brief Manages the unknowns associated with the mesh points
 *
 *   This was designed to manage the case where several unknowns are associated to mesh points.
 *
 *   The number of unknowns can vary throughout the mesh domain.
 *
 *   This is used by the AMG criteria and by the blocked Jacobi also.
 *
 */

class HMG_EXPORT hmgUnknownsPerNode
{
public:

	hmgUnknownsPerNode();
	virtual ~hmgUnknownsPerNode();

	/*! Allocate
	 *
	 */
	void Allocate(int iNumberOfMeshPoints, int iTotalNumberOfUnknowns);

	/*! InitializeWithOneUnkownsPerPoint
	 *
	 */
	void InitializeWithOneUnkownsPerPoint(int iNumberOfMeshPoints);

	/*! ShallowCopy
	 *
	 *  Only copy the pointers.
	 *  When destroying this class, the memory will not be freed because it was allocated outside of this class.
	 */
	void ShallowCopy(PetscInt iNumberOfMeshPoints, PetscInt * iNumberOfUnknownsPerMeshPoint,
	                 PetscInt * iFirstIndexGlobalIdsPerMeshPoint, PetscInt iNumberOfUnknowns,
	                 PetscInt * iUnknownGlobalIds);

	/*! Reset
	 *
	 *  Reset to empty state
	 */
	void Reset();

	/*! GetNumberOfMeshPoints
	 *
	 */
	hmgGetMacro(NumberOfMeshPoints, PetscInt);

	/*! InsertNextUnknownsPerMeshPoint
	 *
	 */
	void InsertNextUnkownsPerMeshPoint(int iPointId, int iNumberOfUnknownsPerMeshPoint);

	/*! GetNumberOfUnknownsPerMeshPoint
	 *
	 */
	PetscInt GetNumberOfUnknownsPerMeshPoint(int iPointId);

	/*! GetNumberOfUnknownsPerMeshPoint (the array)
	 *
	 */
	PetscInt* GetNumberOfUnknownsPerMeshPoint();

	/*! GetUnknownGlobalId (the array)
	 *
	 */
	PetscInt* GetUnknownGlobalId();

	/*! GetFirstIndexGlobalIdsPerMeshPoint (the array)
	 *
	 */

	PetscInt* GetFirstIndexGlobalIdsPerMeshPoint();

	/*! GetUnknownGlobalId (the array)
	 *
	 */

	PetscInt GetNumberOfUnknowns();

	/*! Set/GetUnknownGlobalId
	 *
	 */

	void SetUnknownGlobalId(int iPointId, int iUnknownIndexAtPoint, int iUnknownGlobalId);
	int  GetUnknownGlobalId(int iPointId, int iUnknownIndexAtPoint);

protected:
	hmgUnknownsPerNode(const hmgUnknownsPerNode& ){};
	void operator=(const hmgUnknownsPerNode&) {};

	PetscInt   NumberOfMeshPoints;
	PetscInt * NumberOfUnknownsPerMeshPoint;
	PetscInt * FirstIndexGlobalIdsPerMeshPoint;
	PetscInt   NumberOfUnknowns;
	PetscInt * UnknownGlobalIds;
	bool       ManageAllocatedMemory;
	int        CurrentFirstIndex;
};

inline void hmgUnknownsPerNode::InsertNextUnkownsPerMeshPoint(int iPointId, int iNumberOfUnknownsPerMeshPoint)
{
	HMG_ASSERT2(this ->CurrentFirstIndex >= 0, this ->CurrentFirstIndex < this ->NumberOfUnknowns);

    if (this ->NumberOfUnknownsPerMeshPoint[iPointId] != -1)
    {
        return;
    }

	this ->NumberOfUnknownsPerMeshPoint[iPointId]    = iNumberOfUnknownsPerMeshPoint;

    this ->FirstIndexGlobalIdsPerMeshPoint[iPointId] = this ->CurrentFirstIndex ;

	this ->CurrentFirstIndex += this ->NumberOfUnknownsPerMeshPoint[iPointId];

	return;
}

inline PetscInt hmgUnknownsPerNode::GetNumberOfUnknownsPerMeshPoint(int iPointId)
{
	HMG_ASSERT2(iPointId >= 0, iPointId < this ->NumberOfMeshPoints);

	return this ->NumberOfUnknownsPerMeshPoint[iPointId];
}

inline PetscInt* hmgUnknownsPerNode::GetNumberOfUnknownsPerMeshPoint()
{
	return this ->NumberOfUnknownsPerMeshPoint;
}

inline PetscInt hmgUnknownsPerNode::GetNumberOfUnknowns()
{
	return this ->NumberOfUnknowns;
}

inline PetscInt* hmgUnknownsPerNode::GetFirstIndexGlobalIdsPerMeshPoint()
{
	return this ->FirstIndexGlobalIdsPerMeshPoint;
}

inline void hmgUnknownsPerNode::SetUnknownGlobalId(int iPointId, int iUnknownIndexAtPoint, int iUnknownGlobalId)
{
	HMG_ASSERT2(iPointId >= 0, iPointId < this ->NumberOfMeshPoints);
	HMG_ASSERT2(iUnknownIndexAtPoint >= 0, iUnknownIndexAtPoint < this ->NumberOfUnknownsPerMeshPoint[iPointId]);

	this ->UnknownGlobalIds[this ->FirstIndexGlobalIdsPerMeshPoint[iPointId] + iUnknownIndexAtPoint] = iUnknownGlobalId;
}

inline int hmgUnknownsPerNode::GetUnknownGlobalId(int iPointId, int iUnknownIndexAtPoint)
{
	HMG_ASSERT2(iPointId >= 0, iPointId < this ->NumberOfMeshPoints);
	HMG_ASSERT2(iUnknownIndexAtPoint >= 0, iUnknownIndexAtPoint < this ->NumberOfUnknownsPerMeshPoint[iPointId]);

	return this ->UnknownGlobalIds[this ->FirstIndexGlobalIdsPerMeshPoint[iPointId] + iUnknownIndexAtPoint];
}

inline PetscInt* hmgUnknownsPerNode::GetUnknownGlobalId()
{
	return this ->UnknownGlobalIds;
}

#endif /* HMGUNKNOWNSPERNODE_H_ */
