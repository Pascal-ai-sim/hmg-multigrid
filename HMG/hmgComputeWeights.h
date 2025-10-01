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

#ifndef HMGCOMPUTEWEIGHTS_H_
#define HMGCOMPUTEWEIGHTS_H_

#include "hmgConfigure.h"
#include "hmgMacro.h"

#include "hmgUnstructuredGrid.h"
#include "hmgSortArray.h"
#include "hmgUnknownsPerNode.h"

#include "petscmat.h"

#include "vtkIdTypeArray.h"
#include "vtkFloatArray.h"
#include "vtkIdList.h"

//The norms are the same as MatNorm in Petsc
typedef enum {HMG_NORM_FROBENIUS, HMG_NORM_INFINITY} HMGNormType;

/*! \brief Base class for the selection of points or edges for mesh coarsening.
 *
 *  See hmgComputePointWeights (best so fare) and hmgComputeEdgeWeights (legacy).
 *
 */

class HMG_EXPORT hmgComputeWeights
{
public:
	hmgComputeWeights();
	virtual ~hmgComputeWeights();

	/*! Initialize
	 *
	 */
	virtual void Initialize(hmgUnstructuredGrid * iMesh);

	/*! ComputePointWeightsMIS
	 *
	 */
	virtual void ComputeWeightsMIS() = 0;

	/*! ComputePointWeightsHMG
	 *
	 */
	virtual void ComputeWeightsHMG(Mat iSystemMatrix, hmgUnknownsPerNode * iUnknownsPerNode,
										vtkIdTypeArray * iCoarseToFineMeshPointIdMapping) = 0;

protected:
	hmgComputeWeights(const hmgComputeWeights& ){};
	void operator=(const hmgComputeWeights&) {};

	//To compute norm
	PetscErrorCode GetSubMatrix(int iRowPointId, int iColPointId);

	float ComputeSubMatrixNorm(int iRowPointId, int iColPointId, HMGNormType iNormType);
	float ComputeSubMatrixNorm_Frobenius();
	float ComputeSubMatrixNorm_Infinity();

	PetscErrorCode CreateSubMatrix(int iNumRows, int iNumCols);
	PetscErrorCode ResizeSubMatrix(int iNumRows, int iNumCols);
	PetscErrorCode FreeSubMatrix();

	hmgUnstructuredGrid * Mesh;
	HMGNormType           NormType;
	PetscInt              SubMatrixSize;
	PetscInt              SubMatrixMaxSize;
	PetscScalar         * SubMatrixRows;
	PetscInt              SubMatrixNumRows;
	PetscInt              SubMatrixNumCols;
	PetscInt            * RowIndicies;
	PetscInt            * ColIndicies;
	Mat                   A;
	hmgSortArray          SortArray;
	hmgUnknownsPerNode  * UnknownsPerNode;
};

#endif /* HMGCOMPUTEWEIGHTS_H_ */
