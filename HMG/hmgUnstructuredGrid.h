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
#ifndef hmgUnstructuredGrid_H_
#define hmgUnstructuredGrid_H_

#include "hmgConfigure.h"
#include "hmgMacro.h"
#include "hmgExternalAPI.h"

#include "vtkUnstructuredGrid.h"
#include "vtkUnsignedCharArray.h"
#include "vtkIdTypeArray.h"
#include "vtkCell.h"
#include <string>

class vtkIdList;
class vtkUnsignedShortArray;

class hmgCheckMeshIntegrity;

/*! \brief Mesh class that adds functionality to a vtkUnstructuredGrid
 *
 *  Manages the deletion of points and cells so they can be recycled and
 *  also provides methods that are used to query the mesh topology.
 *
 */

class HMG_EXPORT hmgUnstructuredGrid: public vtkUnstructuredGrid
{
public:
	static hmgUnstructuredGrid * New();

	void PrintSelf(ostream& os, vtkIndent indent);

	/*! Initialize
	 *
	 */
	virtual void Initialize();

	/*! Initialize
	 *
	 */
	virtual void Initialize(vtkUnstructuredGrid * iMesh);

	/*! Initialize
	 *
	 */
	virtual void Initialize(hmgUnstructuredGrid * iMesh);

	/*! BuildLinks
	 *
	 *  Build the inverse connectivity and the support for deleted points and deleted cells.
	 *  Warning: Since vtkUnstructuredGrid::BuildLinks is not virtual, this method must be called
	 *           from a pointer to hmgUnstructuredGrid and not vtkUnstructuredGrid.
	 */
	void BuildLinks();

	/*! DeepCopy
	 *
	 *  Copy the mesh and information about deleted points and cells by reallocating memory
	 */
	virtual void DeepCopy(hmgUnstructuredGrid * iCopyFromMesh);

	/*! CopyToCompactMesh
	 *
	 *  The current mesh is copied to a compact mesh where no deleted points and deleted cells exists.
	 *  If iStorePointIdMapping is set to true, then the previous point id will be stored in a data
	 *  array on the compact mesh and can be retrieved with the name oPointIdMappingName.
	 *  The array is of type vtkIdTypeArray
	 */
	void CopyToCompactMesh(hmgUnstructuredGrid * oCompactMesh, vtkIdTypeArray * oPointIdMapping);

	/*! DeletePoint
	 *
	 *  Mark a point as deleted, store its point id for recycling and empty the inverse connectivity list at that
	 *  point without free its memory.
	 */
	void DeletePoint(int iPointId);

	/*! IsPointDeleted
	 *
	 */
	bool IsPointDeleted(int iPointId);

	/*! GetNumberOfDeletedPoints
	 *
	 */
	int GetNumberOfDeletedPoints();

	/*! GetNumberOfPoints
	 *
	 */
	virtual int GetNumberOfUsedPoints();

	/*! InsertNextLinkedPoint
	 *
	 *  Inserts a new point, allocates memory to store the inverse connectivity and initialize the
	 *  inverse connectivity with iCellIdsLinks.
	 *
	 *  If point ids are available for recycling, this will be done and inverse connectivity with be
	 *  recycled as well.
	 *
	 *  NOTE: It is fine to pass a iCellIdsLinks with zero cell ids in it. The inverse connectivity will
	 *  still be allocated, but initialize with no cell ids in it. Its allocated size will be iNumAllocateLinks.
	 *
	 *  Return new point id.
	 */
	int InsertNextLinkedPoint(hmgCoords & iPointCoords, int iNumAllocateLinks, vtkIdList * iCellIdsLinks);

	/*! DeleteCell
	 *
	 *  Mark a cell as deleted and store its id for recycling
	 */
	void DeleteCell(int iCellId);

	/*! IsCellDelete
	 *
	 */
	bool IsCellDeleted(int iCellId);

	/*! GetNumberOfDeletedCells
	 *
	 */
	int GetNumberOfUsedCells();

	/*! InsertNextLinkedCell
	 *
	 *  Insert a new cell in the mesh (or recycle an old one if possible) and connect it to the mesh
	 */
	int InsertNextLinkedCell(int iCellType, vtkIdType iNumberOfCellPoints, vtkIdType * iCellPointIds);
	int InsertNextLinkedCell(int iCellType, vtkIdList * iCellPointIds);

	/*! DisconnectCell
	 *
	 *  Disconnect a cell for the inverse connectivity in the mesh.
	 *
	 *  Returns the number of points in cell.
	 */
	int DisconnectCell(int iCellId);

	/*! ConnectCell
	 *
	 *  Connect a cell to the inverse connectivity.
	 */
	void ConnectCell(int iCellId);

	/*! DisconnectCellsFromPoint
	 *
	 *  Disconnect all the iCellIds from the iPointId in one pass.
	 *  This does not resize the link list stored at iPointId so extra space can be recycle in the future.
	 */
	void DisconnectCellsFromPoint(int iPointId, vtkIdList * iCellIds);

	/*! ConnectCellsToPoint
	 *
	 *  This will connect all the iCellIds to the iPointId link list and resize that list as necessary.
	 *  NOTE: The advantage of using this method over the vtk method is that only one resize and hence
	 *  memory allocation needs to be be done to add all the cells in contrast to vtk which would require
	 *  a resize for each cell added to the list. If enough space was available, no resizing is done.
	 */
	void ConnectCellsToPoint(int iPointId, vtkIdList * iCellIds);

	/*! GetCellTopologicalDimension
	 *
	 *  Returns the topological dimension of a cell id without doing a vtkUnstructuredGrid::GetCell
	 */
	int GetCellTopologicalDimension(int iCellId);

	/*! GetCellTypeTopologicalDimension
	 *
	 *   Returns the topological dimension of a vtk cell type
	 */
	static int GetCellTypeTopologicalDimension(int iCellType);

	/*! FindPointTopologicalDimension
	 *
	 *  Finds the topological dimension of a point, which is defined as the lowest topological dimension
	 *  of the cells that are incident to that point.
	 */
	int FindPointTopologicalDimension(int iPointId);

	/*! FindPointIdsAround
	 *
	 *  Finds the list of point ids of the cells that are incident to this points.
	 *  No duplicate point ids are in this list and the iPointId is not in the list either.
	 *
	 *  Return the points topological dimension at the same time.
	 */
	int FindPointIdsAround(int iPointId, vtkIdList * iPointIdsAround);

	/*! FindPointIdsAroundSortedByDistance
	 *
	 *   Finds the list of points ids around, but sorted in ascending order of distance.
	 */
	int FindPointIdsAroundSortedByDistance(int iPointId, vtkIdList * iPointIdsAroundSorted, vtkDoubleArray * iPointDistance2);

	/*! FindCellNeighbors
	 *
	 *  Similar to vtkUnstructuredGrid::GetCellNeighbors, but operates with a list of point ids that do not need
	 *  to be part of an existing cell.
	 */
	void FindCellNeighbors(vtkIdList * iPointIds, vtkIdList * oNeighborCellIds);

	/*! FindMeshTopologicalDimension
	 *
	 *  Finds the local topological dimension of the mesh.
	 *  (i.e. 2-D if a triangle has no tetra neighbors, 1-D if an edge has no triangle or tetra neighbors and 3-D otherwise)
	 */
	int FindMeshTopologicalDimension(vtkIdList * iCellPointIds);

	/*! FindMeshTopologicalDimensionAtPoint
	 *
	 *  Return the mesh topological dimension at the given point and one cell id of that dimension
	 */
	int FindMeshTopologicalDimensionAtPoint(int iPointId, int & oCellId);

	/*! IsBoundaryEdge
	 *
	 *  Returns true if the edge is on the boundary of the mesh
	 */
	bool IsBoundaryEdge(int iFirstEdgePointId, int iSecondEdgePointId);

	/*! IsCellInMesh
	 *
	 */
	bool IsCellInMesh(vtkIdList * iCellPointIds, int & oCellId);

	/*! FindFaceOpposingPoint
	 *
	 *  Returns the face index opposing the iOpposingPointId
	 */
	int FindOpposingFaceIndex(vtkCell * iCell, int iOpposingPointId, vtkIdList * oFacePointIds);

	/*! FindCellAcrossFace
	 *
	 *  Finds the cell id across the face and returns the topological dimension of the cell found
	 */
	int FindCellAcrossFace(int iCellId, vtkIdList * iFacePointIds, int & oCellIdAcrossFace, bool iCellOfSameTopoDimOnly = false);

	/*! ComputeCellCenter
	 *
	 */
	static void ComputeCellCenter(vtkUnstructuredGrid * iMesh, int iCellId, hmgCoords & iCellCenter);

	/*! Set/GetDim
	 */
	hmgSetMacro(Dim, PetscInt);
	hmgGetMacro(Dim, PetscInt);

	/*! Set/GetPointGlobalIdsDataName
	 */
	hmgSetStringMacro(PointGlobalIdsDataName);
	hmgGetStringMacro(PointGlobalIdsDataName);

	/*! Set/GetCoordinateNames
	 */
	hmgSetStringMacro(CoordinateNames);
	hmgGetStringMacro(CoordinateNames);

	/*! Set/GetCoordinateUnit
	 */
	hmgSetStringMacro(CoordinateUnit);
	hmgGetStringMacro(CoordinateUnit);

	/*! Set/GetCoordinateType
	 */
	hmgSetMacro(CoordinateType, PetscInt);
	hmgGetMacro(CoordinateType, PetscInt);

	/*! Set/GetElementGlobalIdsDataName
	 */
	hmgSetStringMacro(ElementsGlobalIdsDataName);
	hmgGetStringMacro(ElementsGlobalIdsDataName);

	/*! Set/GetMeshName
	 */
	hmgSetStringMacro(MeshName);
	hmgGetStringMacro(MeshName);

	/*! Set/GetMeshDescription
	 */
	hmgSetStringMacro(MeshDescription);
	hmgGetStringMacro(MeshDescription);

	/*! CopyMeshInfoFrom
	 *
	 *  Copies the information stored in this class, but not the rest.
	 *  See hmgMeshIO::CopyMeshHmgToVtk
	 */
	void CopyMeshInfoFrom(hmgMeshPointer iMesh);
	void CopyMeshInfoFrom(hmgUnstructuredGrid * iMesh);

	/*! CopyMeshInfoTo
	 */
	void CopyMeshInfoTo(hmgMeshPointer oMesh);
	void CopyMeshinfoTo(hmgUnstructuredGrid * oMesh);

	/*! GetPointsDeletedMarkerName
	 *
	 */
	hmgGetStringMacro(PointsDeletedMarkerName);

protected:

	hmgUnstructuredGrid();
	virtual ~hmgUnstructuredGrid();

	hmgUnstructuredGrid(const hmgUnstructuredGrid& ){};
	void operator=(const hmgUnstructuredGrid&) {};

	static void PrepareVtkCellTopoDimension();

	void BuildDeletedPoints();
	void FreeDeletedPoints();
	void BuildDeletedCells();
	void FreeDeletedCells();
	void ResizeLinkAtPoint(int iPointId, int iNewMaxLinksSize);

	//This is to correct a vtk bug ...
	void RemoveEmptyCellsFromCellLinks();

	int                                                        NumUsedPoints;
	int                                                        NumDeletedPoints;
	int                                                        NumUsedCells;
	vtkIdList                                                * TempCellIds;
	vtkIdList                                                * TempCellIdsTwo;
	vtkIdList                                                * CellPointIds;
	vtkUnsignedCharArray                                     * PointsDeletedMarker;
	std::string                                                PointsDeletedMarkerName;
	vtkIdTypeArray                                           * RecyclePointIds;
	std::string                                                RecyclePointIdsName;
	hmgArray<vtkIdTypeArray *, HMG_MAX_ELEMENT_NUM_POINTS+1>   RecycleCellIds;
	hmgArray<std::string, HMG_MAX_ELEMENT_NUM_POINTS+1>        RecycleCellIdsNames;
	vtkUnsignedShortArray                                    * PointsLinksMaxSize;
	std::string                                                PointsLinksMaxSizeName;
	int                                                        LinksOverallocatFactor;
	hmgCheckMeshIntegrity                                    * CheckMeshIntegrity;

	PetscInt                                                   Dim;
	std::string                                                PointGlobalIdsDataName;
	std::string                                                CoordinateNames;
	std::string                                                CoordinateUnit;
	PetscInt                                                   CoordinateType;
	std::string                                                ElementsGlobalIdsDataName;
	std::string                                                MeshName;
	std::string                                                MeshDescription;
};

inline int hmgUnstructuredGrid::GetNumberOfDeletedPoints()
{
	if(this ->RecyclePointIds == NULL)
	{
		return 0;
	}

	return this ->RecyclePointIds ->GetNumberOfTuples();
}

#endif /* hmgUnstructuredGrid_H_ */
