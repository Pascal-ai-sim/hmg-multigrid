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

#ifndef HMGCONVERTQUADRATICMESH_H_
#define HMGCONVERTQUADRATICMESH_H_

#include "hmgConfigure.h"
#include "hmgMacro.h"

class hmgUnstructuredGrid;
class vtkIdList;
class vtkIdTypeArray;

/*! \brief Converts a potentially quadratic mesh to a linear one

    Note that only the linear points of the quadratic cells are used, so the linear mesh is going
    to have fewer mesh points. This is designed to be used in a mesh coarsening algorithm for a multigrid ...

    If non-simplicial elements are present in the mesh they will be subdivided into simplicial elements
    in such a way that the resulting mesh will still be topological correct (diagonals will match).

*/

class HMG_EXPORT hmgConvertQuadraticMesh
{
public:
	hmgConvertQuadraticMesh();
	virtual ~hmgConvertQuadraticMesh();

	/*! FromQuadraticToLinear
	 *
	 *  Converts a quadratic mesh to a linear one by using only the linear points and subdividing the non-simplicial cells
	 *
	 */
	bool FromQuadraticToLinear(hmgUnstructuredGrid * iQuadraticMesh, hmgUnstructuredGrid * oLinearMesh,
	                           bool & oQuadraticCellsFound, vtkIdTypeArray * oQuadraticToLinearPointIdMapping);

	/*! ConvertCellToLinear
	 *
	 */
	bool ConvertCellToLinearSimplices(int iCellType, vtkIdList * iLinearCellPointIds,
			                          int & oNumSimplexCells, int & oSimplexCellType, int & oSimplexNumPointsPerCell,
			                          vtkIdList * oSimplexCellsPointIds, bool & oCellWasQuadratic);

	/*! SplitQuadFace
	 *
	 *  Split a quad face into two triangle by using the diagonal incident to the point with the largest point id
	 */
	void SplitQuadFace(vtkIdList * iLinearCellPointIds, vtkIdList * oSimplexCellsPointIds);

	/*! SplitHexa
	 *
	 */
	void SplitHexa(vtkIdList * iLinearCellPointIds, int & oNumSimplexCells, vtkIdList * oSimplexCellsPointIds);

	/*! SplitWedge
	 *
	 */
	void SplitWedge(vtkIdList * iLinearCellPointIds, int & oNumSimplexCells, vtkIdList * oSimplexCellsPointIds);

	/*! SplitPyramid
	 *
	 */
	void SplitPyramid(vtkIdList * iLinearCellPointIds, int & oNumSimplexCells, vtkIdList * oSimplexCellsPointIds);

	/*! GetNumberOfLinearPoints
	 *
	 */
	static int GetNumberOfLinearPoints(int iCellType);

	/*! GetNumberOfLinearCells
	 *
	 *  Returns the number of linear cells used when calling vtkCell::Triangulate for linear cells
	 *  For quadratic cells, the number of linear cells needed to subdivide the corresponding linear cell is returned.
	 *  In order words, only the linear points of the quadratic cells are considered.
	 */
	static int GetNumberOfLinearSimplices(int iCellType);

	/*! GetLinearSimplicialCellType
	 *
	 */
	static int GetLinearSimplicialCellType(int iCellType);

	/*! GetLinearCellType
	 *
	 */
	static int GetLinearCellType(int iCellType);

	/*! ComputeLinearVolume
	 *
	 *  Subdivide quadratic and or non-simplicial cells to compute an approximate volume.
	 *  For quadratic cells, only the linear points are used so this is only a very approximate measure of the actual volume.
	 */
	double ComputeLinearVolume(int iCellId, hmgUnstructuredGrid * iQuadraticMesh);

protected:

	hmgConvertQuadraticMesh(const hmgConvertQuadraticMesh& ){};
	void operator=(const hmgConvertQuadraticMesh&) {};

	static void PrepareVtkCellNumLinearPoints();
	static void PrepareVtkCellNumLinearSimplices();
	static void PrepareVtkCellLinearSimplicialCellType();
	static void PrepareVtkCellLinearCellType();

	vtkIdList * QuadFacePointIds;
	vtkIdList * TrianglesPointIds;
	vtkIdList * QuadraticCellPointIds;
	vtkIdList * LinearCellPointIds;
	vtkIdList * SimplexCellsPointIds;
};

#endif /* HMGCONVERTQUADRATICMESH_H_ */
