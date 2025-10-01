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


#ifndef HMGPREPAREFINEMESH_H_
#define HMGPREPAREFINEMESH_H_

#include "hmgConfigure.h"
#include "hmgMacro.h"

#include "vtkIdList.h"
#include "hmgCellAngle.h"

class hmgUnstructuredGrid;

class vtkCell;
class vtkGenericCell;
class vtkPolyData;
class vtkUnsignedCharArray;
class hmgMeshViewer;
class hmgCheckMeshIntegrity;

/*! \brief Prepare an input mesh to make it topologically correct so it can be used by hmg.
 *
 *   Missing faces are added, duplicate faces are removed and face normals are properly oriented.
 *
 */

class HMG_EXPORT hmgPrepareFineMesh
{
public:
	hmgPrepareFineMesh();
	virtual ~hmgPrepareFineMesh();

	/*! SetInputMesh
	 *
	 *  The input mesh containing all the mesh passed to hmgMesh, but converted to a vtkUnstructuredGrid
	 *  This mesh may contain quadratic elements and eventually non-simplicial elements when they are added
	 *  to hmg.
	 */
	int SetInputMesh(hmgUnstructuredGrid * iInputMesh);

	/*! Set/GetFeatureAngle
	 *
	 * Specify in degrees, the angle below which consecutive edges are going to be considered as part of a
	 * different topological patch (a vertex cell will be added to prevent the coarsening of that point).
	 * Default: 170 degrees (if angle < 170, a vertex cell is added betwen those edges)
	 *
	 */
	void SetFeatureAngle(double iFeatureAngle);
	double GetFeatureAngle();

	/*! Execute -
	 *
	 *  Prepare the input mesh into a format suitable for coarse level generation.
	 *  The following operations are performed:
	 *  1) Seperate the mesh into its 1D, 2D, 3DSurface and 3DVolume parts
	 *  2) Identify missing boundary faces necesary for the mesh generator to operate
	 *  3) Identify duplicate elements that need to be removed
	 *  4) Identify internal faces and mark them as such (tetgen will need to be modified to support that)
	 *  5) Identify parts of the domain that connects the 1D, 2D and 3D meshes to make sure the connection between
	 *     these subdomains is preserved when coarsening the mesh (to avoid disconnecting mesh parts that were connected
	 *     since the 1D, 2D and 3DSurface are process independently.
	 *
	 *  IMPORTANT NOTE: All the output mesh parts share the same vtkPoints. The points are global and so is there numbering.
	 *
	 */
	 int Execute();

	 /*! GetMeshTopologicalDimensionName
	  *
	  */
	 hmgGetStringMacro(MeshTopologicalDimensionName);

	 /*! Get/SetMeshMaximumTopologicalDimension
	  *
	  * This is only initialized after the Execute method has been called.
	  */
	 hmgGetMacro(MeshMaximumTopologicalDimension, int);
	 hmgSetMacro(MeshMaximumTopologicalDimension, int);

private:
	hmgPrepareFineMesh(const hmgPrepareFineMesh&);  // Not implemented.
	void operator=(const hmgPrepareFineMesh&);  // Not implemented.

	void CorrectBoundaryTopology();
	void IdentifyMeshTopologicalDimension();
	void AddBoundaryConnectingCells();
	void OrientFace(int iFaceCellIdToOrient, vtkCell * iOrientedFace);

	hmgSetStringMacro(MeshTopologicalDimensionName);

	//Helper method
	//This disconnects the cell from the inversed connectivity and
	//will also mark it as empty cell (point ids are still stored inside the vtkCellArray so memory is not recycled)
	void DeleteCell(hmgUnstructuredGrid * iMesh, vtkIdType iCellId);
	//This version makes the array stored on mesh grow as well ...
	int InsertNextLinkedCell(int type, int npts, vtkIdType *pts);

	void CreateMeshDefectForTesting();

	hmgUnstructuredGrid          * InputMesh;
	hmgCellAngle                   CellAngle;
	double                         FeatureAngle;
	double                         CosineFeatureAngle;
	vtkIdList                    * NeighborCellIds;
	vtkIdList                    * CellPointIds;
	vtkIdList                    * CellIdsToDelete;
	vtkGenericCell               * GenericCell;
	vtkUnsignedCharArray         * CellsTopoMeshMarker;
	vtkUnsignedCharArray         * CellsJunctionMarker;
	hmgMeshViewer                * MeshViewer;
	hmgCheckMeshIntegrity        * CheckMeshIntegrity;
	std::string                    MeshTopologicalDimensionName;
	int                            MeshMaximumTopologicalDimension;
};


#endif /*HMGPREPAREFINEMESH_H_*/
