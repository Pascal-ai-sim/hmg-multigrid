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

#ifndef HMGCOARSENMESHEDGES_H_
#define HMGCOARSENMESHEDGES_H_

#include "hmgConfigure.h"
#include "hmgMacro.h"

#include "hmgUnstructuredGrid.h"
#include "hmgSortArray.h"
#include "hmgCollapseEdge.h"
#include "hmgSwapEdge.h"
#include "hmgPrepareFineMesh.h"
#include "vtkUnsignedCharArray.h"
#include "hmgComputeEdgeWeights.h"
#include "hmgComputePointWeights.h"
#include "petscmat.h"
#include "hmgUnknownsPerNode.h"
#include "hmgProlongationOperator.h"
#include "vtkIdTypeArray.h"

class vtkIdList;
class vtkDoubleArray;
class vtkFloatArray;
class hmgMeshViewer;
class hmgCheckMeshIntegrity;

#define HMG_MARKED_ITER   '2'
#define HMG_UNMARKED_ITER '1'
#define HMG_DELETED_POINT '0'

/*! \brief Compute the a coarser mesh given a fine mesh.
 *
 *  For the first fine mesh, the initial mesh is converted from a quadratic to
 *  a linear simplicial mesh and the mesh is prepared to make it a topologically
 *  correct finite element mesh that can be used by the edge collapsing algorithm.
 *
 *  This is the class that drives the mesh coarsening process.
 *
 */

class HMG_EXPORT hmgCoarsenMeshEdges
{
public:
	hmgCoarsenMeshEdges();
	virtual ~hmgCoarsenMeshEdges();

	/*! Initialize
	 *
	 */
	void Initialize();

	/*! SetInputMesh
	 *
	 *  Set the input mesh from which a coarse mesh will be generated.
	 *  The input mesh is never modified by this process.
	 */
	void SetInputMesh(hmgUnstructuredGrid * iInputMesh);
	hmgUnstructuredGrid * GetInputMesh();

	/*! GetOutputMesh
	 *
	 *  Returns the output mesh, which is the coarsened mesh.
	 */
	hmgUnstructuredGrid * GetOutputMesh();

	/*! PrepareAndConvertQuadraticMesh
	 *
	 *  Default is false.
	 *  If set to true, the mesh will be converted from quadratic to linear and will be prepared to
	 *  add missing faces, removed duplicate faces and orient faces.
	 *  The mapping between the input and output mesh will be preserved so that the prolongation operator
	 *  can properly be computed.
	 */
	hmgSetMacro(PrepareAndConvertQuadraticMesh, bool);
	hmgGetMacro(PrepareAndConvertQuadraticMesh, bool);

	/*! InputMeshWasQuadratic
	 *
	 */
	hmgGetMacro(InputMeshWasQuadratic, bool);

	/*! Set/GetCoarseningType
	 *
	 */
	hmgSetMacro(CoarseningType, HMGCoarseningType);
	hmgGetMacro(CoarseningType, HMGCoarseningType);

	/*! SetSytemMatrix
	 *
	 *  This only necessary for hmg criteria for weights
	 */
	void SetSytemMatrix(Mat iSystemMatrix);

	/*! SetUnknownsPerNode
	 *
	 */
	void SetUnknownsPerNode(hmgUnknownsPerNode * iUnknownsPerNode);

	/*! Set/GetCoarseningPointRatios
	 *
	 *  Specify the ratio of the number of point in the coarse mesh to the number of points in the fine mesh
	 *
	 *  Default: 2^d where d is the mesh topological dimension
	 */
	void SetCoarseningPointRatios(hmgArray<double, 4> & iCoarseningPointRatios);
	void GetCoarseningPointRatios(hmgArray<double, 4> & oCoarseningPointRatios);

	/*! Set/GetMinNumberOfPoints
	 *
	 */
	void SetMinNumberOfPoints(hmgArray<int,4> & iMinNumberOfPoints);
	void GetMinNumberOfPoints(hmgArray<int,4> & oMinNumberOfPoints);

	/*! Execute
	 *
	 *  Perform the mesh coarsening.
	 *  NOTE: Can be called several time consecutively, but the OutputMesh is recycle each to avoid reallocating
	 *  memory. If it is necessary to preserve the output mesh, it should be copied.
	 */
	virtual int Execute();

	/*! SetMeshTopologicalDimensionName
	 *
	 */
	hmgSetStringMacro(MeshTopologicalDimensionName);

	/*! IsInputPointInOutputMesh
	 *
	 *  Returns true if the input point still exist in the output mesh (eventhough its location might have been changed)
	 *  For Fine mesh points that were not promotted to the coarse mesh false will be returned
	 */
	bool IsInputPointInOutputMesh(int iInputPointId);

	/*! GetProlongationOperator
	 *
	 */
	hmgProlongationOperator * GetProlongationOperator();

	/*! GetQuadraticToLinearPointIdMapping
	 *
	 */
	vtkIdTypeArray * GetQuadraticToLinearPointIdMapping();

	/*! IsCollapseProcessStalled
	 *
	 * Returns true is a too small number of edges has been removed
	 */
	bool IsCollapseProcessStalled();

protected:
	hmgCoarsenMeshEdges(const hmgCoarsenMeshEdges& ){};
	void operator=(const hmgCoarsenMeshEdges&) {};

	//This copies the input mesh to the output mesh and prepare what is necessary for the other methods ...
	void         SetOutputMesh(hmgUnstructuredGrid * iOutputMesh);
	void         ConvertAndPrepareFineMesh();

	int  PickPointIdMappingFromNeighboringPoint(int iFinePointId);

	virtual int  CoarsenMeshWithEdgeCollapsing();
	virtual int  CoarsenMeshWithEdgeCollapsingAndPointWeights();
	virtual bool CollapseEdgeAndMarkPointsAround(int iEdgeFirstPointId, int iEdgeSecondPointId);
	virtual void SwapMarkedBoundaryEdge();


	hmgArray<double, 4>            CoarseningPointRatios;
	hmgArray<int,    4>            MinNumberOfPoints;
	hmgUnstructuredGrid          * InputMesh;
	hmgUnstructuredGrid          * OutputMesh;
	hmgUnstructuredGrid          * InputMeshPrepared;
	int                            MeshMaximumTopologicalDimension;
	bool                           PrepareAndConvertQuadraticMesh;
	bool                           InputMeshWasQuadratic;
	vtkIdTypeArray               * QuadraticToLinearPointIdMapping;
	HMGCoarseningType              CoarseningType;
	Mat                            SystemMatrix;
	hmgUnknownsPerNode           * UnknownsPerNode;
	bool                           UsePointWeights;
	hmgComputeWeights            * ComputeWeights;
	vtkUnsignedCharArray         * PointsMarker;
	vtkIdTypeArray               * TetgenPointIdsMapping;
	vtkIdTypeArray               * TetgenCellIdsMapping;
	hmgSortArray                   SortArray;
	std::string                    MeshTopologicalDimensionName;
	vtkUnsignedCharArray         * MeshTopologicalDimensionMarker;
	hmgCollapseEdge                CollapseEdge;
	hmgSwapEdge                    SwapEdge;
	vtkIdTypeArray               * EdgePointIdsSwapList;
	vtkFloatArray                * EdgeLengthSwapList;
	vtkIdList                    * EdgeSwapListSortedIndicies;
	vtkIdList                    * PointIdsList;
	vtkIdList                    * PointIdsAround;
	vtkDoubleArray               * EdgeLengths;
	vtkIdList                    * EdgeIndiciesSorted;
	hmgPrepareFineMesh             PrepareFineMesh;
	vtkIdList                    * CellPointIds;
	vtkIdList                    * CellIdsList;
	std::string                    PointIdMappingName;
	hmgMeshViewer                * MeshViewer;
	hmgCheckMeshIntegrity        * CheckMeshIntegrity;
	int                            NumInitialPoints;
	int                            NumFinalPoints;
	int                            NumRemovePointsSuccessful;
	int                            NumRemovePointsTotal;
	hmgProlongationOperator        ProlongationOperator;
	bool                           StalledCollapseProcess;
};

inline void hmgCoarsenMeshEdges::SetCoarseningPointRatios(hmgArray<double, 4> & iCoarseningPointRatios)
{
	HMG_VCOPY(this ->CoarseningPointRatios, iCoarseningPointRatios, 4);
}

inline void hmgCoarsenMeshEdges::GetCoarseningPointRatios(hmgArray<double, 4> & oCoarseningPointRatios)
{
	HMG_VCOPY(oCoarseningPointRatios, this ->CoarseningPointRatios, 4);
}

inline void hmgCoarsenMeshEdges::SetMinNumberOfPoints(hmgArray<int,4> & iMinNumberOfPoints)
{
	HMG_VCOPY(this ->MinNumberOfPoints, iMinNumberOfPoints, 4);
}

inline void hmgCoarsenMeshEdges::GetMinNumberOfPoints(hmgArray<int,4> & oMinNumberOfPoints)
{
	HMG_VCOPY(oMinNumberOfPoints, this ->MinNumberOfPoints, 4);
}

inline hmgProlongationOperator * hmgCoarsenMeshEdges::GetProlongationOperator()
{
	return &this ->ProlongationOperator;
}

inline bool hmgCoarsenMeshEdges::IsInputPointInOutputMesh(int iInputPointId)
{
	HMG_ASSERT2(iInputPointId >= 0, iInputPointId < this ->InputMesh ->GetNumberOfPoints());

	if (this ->PointsMarker ->GetValue(iInputPointId) == HMG_DELETED_POINT)
	{
		return false;
	}

	return true;
}

inline vtkIdTypeArray * hmgCoarsenMeshEdges::GetQuadraticToLinearPointIdMapping()
{
	return this ->QuadraticToLinearPointIdMapping;
}
#endif /* HMGCOARSENMESHEDGES_H_ */
