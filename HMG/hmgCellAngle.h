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

#ifndef HMGCELLANGLE_H_
#define HMGCELLANGLE_H_

#include "hmgConfigure.h"
#include "hmgMacro.h"

class hmgUnstructuredGrid;

/*! \brief Compute angles between vectors or face cells.
 *
 */

class HMG_EXPORT hmgCellAngle
{
public:
	hmgCellAngle();
	virtual ~hmgCellAngle();

	/*! Initialize
	 */
	void Initialize(hmgUnstructuredGrid * iMesh);

	/*! ComputeCosAngleBetweenCells
	 *
	 *  Automatically calls the proper method based on cell type
	 */
	double ComputeCosAngleBetweenCells(int iFirstCellId, int iSecondCellId);

	/*! ComputeCosAngleBetweenTriangles
	 *
	 */
	double ComputeCosAngleBetweenTriangles(int iFirstTriangleId, int iSecondTriangleId);

	/*! ComputeCosAngleBetweenEdges
	 *
	 */
	double ComputeCosAngleBetweenEdges(int iFirstEdgeId, int iSecondEdgeId);

	/*! ComputeCosAngleBetweenVectors
	 *
	 */
	double ComputeCosAngleBetweenVectors(hmgCoords & iFirstVector, hmgCoords & iSecondVector);

protected:

	hmgCellAngle(const hmgCellAngle& ){};
	void operator=(const hmgCellAngle&) {};

	hmgUnstructuredGrid * Mesh;

};

#endif /* HMGCELLANGLE_H_ */
