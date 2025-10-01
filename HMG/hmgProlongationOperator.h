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
#ifndef HMGPROLONGATIONOPERATOR_H_
#define HMGPROLONGATIONOPERATOR_H_

#include "hmgConfigure.h"
#include "hmgMacro.h"

#include "hmgUnstructuredGrid.h"
#include "hmgBarycentricCoordinates.h"
#include "petscmat.h"

class vtkIdTypeArray;
class vtkDoubleArray;
class vtkIdList;
class hmgUnknownsPerNode;

/*! \brief Computes the prolongation operator needed in the multigrid preconditioner.
 *
 */

class HMG_EXPORT hmgProlongationOperator
{
public:
	hmgProlongationOperator();
	virtual ~hmgProlongationOperator();

	/*! Initialize
	 *
	 *  If the mapping between the input and the output mesh is not one to one, a vtkIdTypeArray must
	 *  be passed to keep track of that mapping.
	 *
	 *  If the mesh was converted from a quadratic to a linear one, the quadratic points that are not in the
	 *  output mesh must be marked as -1 in the iInitializeInputToOutputPointIdMapping.
	 *
	 *  Otherwise, all points should have a valid point id mapping.
	 */
	void Initialize(hmgUnstructuredGrid * iInputMesh, hmgUnstructuredGrid * iOutputMesh,
	                vtkIdTypeArray * iInitializeInputToOutputPointIdMapping = NULL);

	/*! GetInputMesh
	 *
	 */
	hmgUnstructuredGrid * GetInputMesh();

	/*! GetOutputMesh
	 *
	 */
	hmgUnstructuredGrid * GetOutputMesh();


	/*! UpdateInputToOutputPointMapping
	 *
	 */
	void UpdateInputToOutputPointMapping(int iDeletedOutputPointId, int iCloseOutputPointId);

	/*! CompactOutputMeshAndUpdateMapping
	 *
	 *  NOTE: Once the mesh is compacted, UpdateInputToOutputPointMapping can not longer be called
	 */
	void CompactOutputMeshAndUpdateMapping();

	/*! ModifyInputToOutputPointIdMapping
	 *
	 *
	 */
	void ModifyInputToOutputPointIdMapping(vtkIdTypeArray * iInputToOutputPointIdMapping);

	/*! ComputeProlongationAtPoint
	 *
	 */
	bool ComputeProlongationAtPoint(int iFineMeshPointId, vtkIdList * oCoarseMeshPointIds, vtkDoubleArray * oBarycentricCoordinates);

	/*! ComputeProlongationOperatorMatrix
	 *
	 *  NOTE: For now only MATSEQAIJ is supported
	 */
	int ComputeProlongationOperatorMatrix(MatType iPestcMatrixType, hmgUnknownsPerNode * iUnknownsPerNodeInputMesh,
	                                      hmgUnknownsPerNode * iUnknownsPerNodeOutputMesh,
                                          int iNumberOfUnknownsInputMesh,
	                                      int iNumberOfUnknownsOutputMesh, Mat * oProlongationMatrix);

	/*! GetInputPointToCloseOutputMeshPointMapping
	 *
	 */
	int GetInputPointToCloseOutputMeshPointMapping(int iInputPointId);

	/*! GetFirstInputPointId
	 *
	 */
	int GetFirstInputPointId(int iCoarseMeshPointId);

	/*! GetFirstInputPointIdMapping
	 *
	 */
	vtkIdTypeArray * GetFirstInputPointIdMapping();

protected:
	hmgProlongationOperator(const hmgProlongationOperator& ){};
	void operator=(const hmgProlongationOperator&) {};

	void         InitializeInputToOutputPointMapping();
	void         CheckInputToOutputPointMappingIntegrity(int iCheckOutputPointId);
	void         CheckAllInputToOutputPointMappingIntegrity(bool iSkipPreviouslyDeletedPoints = false);

	void         UpdatePreviouslyDeletedInputToOutputPointMapping(int iDeletedInputPointId, int iCloseOutputPointId);

	hmgUnstructuredGrid       * InputMesh;
	hmgUnstructuredGrid       * OutputMesh;
	vtkIdTypeArray            * PointIdsMappingInitial;
	vtkIdTypeArray            * PointIdsMappingInputToOutputMesh;
	vtkIdTypeArray            * PointIdsMappingNextInputPointId;
	vtkIdTypeArray            * PointIdsMappingFirstInputPointId;
	vtkIdTypeArray            * TemporaryPointIdMapping;
	hmgBarycentricCoordinates   BarycentricCoordinates;
	vtkDoubleArray            * BarycentricCoordinatesValues;
	vtkIdList                 * FineMeshPointIds;
	vtkIdList                 * CoarseMeshPointIds;
    vtkIdList                 * CoarseMeshUnknownsGlobalIds;
	vtkIdList                 * CellIdsAround;
	vtkDoubleArray            * SumBaryCoordsAtCoarseUnkowns;
};

inline int hmgProlongationOperator::GetInputPointToCloseOutputMeshPointMapping(int iInputPointId)
{
	HMG_ASSERT2(iInputPointId >= 0, iInputPointId < this ->InputMesh ->GetNumberOfPoints());

	return this ->PointIdsMappingInputToOutputMesh ->GetValue(iInputPointId);
}

inline int hmgProlongationOperator::GetFirstInputPointId(int iCoarseMeshPointId)
{
	HMG_ASSERT2(iCoarseMeshPointId >= 0, iCoarseMeshPointId < this ->OutputMesh ->GetNumberOfPoints());
	HMG_ASSERT(this ->OutputMesh ->IsPointDeleted(iCoarseMeshPointId) == false);

	return this ->PointIdsMappingFirstInputPointId ->GetValue(iCoarseMeshPointId);
}

inline vtkIdTypeArray * hmgProlongationOperator::GetFirstInputPointIdMapping()
{
	return this ->PointIdsMappingFirstInputPointId;
}

#endif /* HMGPROLONGATIONOPERATOR_H_ */
