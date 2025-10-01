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
// C++ Interface: testCollapseEdge
//


#ifndef TESTCOARSENMESH_H_
#define TESTCOARSENMESH_H_

#include "hmgUnitTest.h"

#include "hmgCoarsenMeshEdges.h"
#include "hmgBarycentricCoordinates.h"

class vtkIdList;

/*! \brief test mesh coarsening.
 *
 *  Also tests:
 *  - Radix sort
 *  - barycentric coordinates
 *  - simplex quality
 *
 */

class testCoarsenMesh: public hmgUnitTest
{
public:
	testCoarsenMesh();
	virtual ~testCoarsenMesh();

protected:

	testCoarsenMesh(const testCoarsenMesh& ){};
	void operator=(const testCoarsenMesh&) {};

	void PickNeighboringCell(int iStartCellId, int iNumberOfCellVisited, int & oNeighboringCellId);

	virtual int RunTestRadixSort();
	virtual int RunTestBarycentricCoordinates();
	virtual int RunTestSimplexQuality();
	virtual int RunTestCoarsenMeshEdges();
	virtual int RunTest();

	hmgCoarsenMeshEdges            CoarsenMeshEdges;
	hmgBarycentricCoordinates      BarycentricCoordinates;
	vtkIdList                    * CellIds;
	vtkIdList                    * VisitedCellIds;
	vtkIdList                    * PointIds;
};

#endif /* TESTCOARSENMESH_H_ */
