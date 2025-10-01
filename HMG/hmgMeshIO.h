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
#ifndef HMGMESHIO_H_
#define HMGMESHIO_H_

#include "hmgConfigure.h"
#include "hmgMacro.h"
#include "hmgExternalAPI.h"
#include <string>
#include "hmgUnstructuredGrid.h"

#ifdef HMG_MED_IO
extern "C"
{
#include "med.h"
}
#endif

//#define HMG_TETGEN_IO

#ifdef HMG_TETGEN_IO
class tetgenio;
#endif

class vtkIntArray;
class vtkIdTypeArray;
class vtkUnsignedCharArray;

/*! \brief Read and write MED and vtk files for debugging purposes only

    NOTE: Reading and writing MED is only available if hmg has been compiled with MED support.

    Methods are provided to convert a mesh from hmgMesh to vtkUnstructuredGrid

*/

class HMG_EXPORT hmgMeshIO
{
public:
	hmgMeshIO();
	virtual ~hmgMeshIO();

#ifdef HMG_MED_IO
	/*! ReadMED - read in MED format
	 *
	 */
	bool ReadMeshMED(const std::string & iFileName, int iMeshIndex, hmgMeshPointer oMesh);
	bool ReadMeshMED(const std::string & iFileName, int iMeshIndex, hmgUnstructuredGrid * oMeshVtk);

	/*! WriteMED - write in MED format
	 *
	 */
	bool WriteMeshMED(const std::string & iFileName, hmgMeshPointer iMesh);
	bool WriteMeshMED(const std::string & iFileName, hmgUnstructuredGrid * iMeshVtk);

	/*! ConvertElementTypeMedToHmg
	 *
	 */
	static bool ConvertElementTypeMedToHmg(med_geometrie_element iMedElementType, hmgElementType & oElementType);

	/*! ConvertElementTypeHmgToMed
	 *
	 */
	static bool ConvertElementTypeHmgToMed(hmgElementType iElementType, med_geometrie_element & oMedElementType);

	/*! ConvertElementTypeHmgToMed
	 *
	 */
	void ConvertPetscIntToMedInt(PetscInt* iPetsIntVec, med_int* oMedIntVec, int iNbTerms);

#endif

	/*! CopyMeshHmgToVtk
	 *
	 */
	bool CopyMeshHmgToVtk(hmgMeshPointer iMesh, hmgUnstructuredGrid * oMeshVtk);

	/*! CopyMeshVtkToHmg
	 *
	 */
	bool CopyMeshVtkToHmg(hmgUnstructuredGrid * iMeshInfoVtk, hmgMeshPointer oMesh);

	/*! ConvertElementTypeVtkToHmg
	 *
	 */
	static bool ConvertElementTypeVtkToHmg(int iVtkCellType, hmgElementType & oElementType);

	/*! ConvertElementTypeHmgToVtk
	 *
	 */
	static bool ConvertElementTypeHmgToVtk(hmgElementType iElementType, int & oVtkCellType);

	/*! ConvertElementConnectivityBetweenMedAndHmg
	 *
	 *  iPointShift: -1 for hmg to med
	 *  iPointShift: 1  for med to hmg
	 */
	static void ConvertElementConnectivityBetweenMedAndHmg(hmgElementType iElementType, int iNumElementPoints,
			                                               int * iInputElementConnectivity, int * oOutputElementConnectivity,
			                                               int iPointShift);

	/*! GetPointGlobalIds
	 *
	 *  Return the pointer to the data array that contains the hmg point global ids
	 */
	vtkIntArray * GetPointGlobalIds(hmgUnstructuredGrid * iMeshVtk);

	/*! GetGlobalElementsIds
	 *
	 *  Return the pointer to the data array that contains the hmg element global ids
	 */
	vtkIntArray * GetGlobalElementsIds(hmgUnstructuredGrid * iMeshVtk);

#ifdef HMG_TETGEN_IO
	/*! CopyMeshVtkToTetgenio
	 *
	 *  Copy the vtk mesh into a tetgenio that can be used to generate a mesh with tetgen.
	 *  Only the points that are used by the marked cells (or all the cells in iMesh if no marker exist)
	 *  are selected to be copied to tetgenio.
	 *
	 *  The tetgenio oMeshTetgenio must be deleted by DeleteTetgenio because of the way it was initialized.
	 *
	 *  iMesh: the vtk mesh, which may have deleted cells and points
	 *
	 *  iSelectCellMarker: an optional name for a vtkUnsignedCharArray stored as cell data with a
	 *                     '0' for cells that are not to be copied to tetgenio and '1' for cells that must be copied.
	 *
	 *  iPointMarker: '0' a deleted point that is to be skipped
	 *                '1' point used in the surface mesh
	 *                '2' extra point to add to the mesh after the mesh has been generated from the surface mesh
	 *
	 *  oMeshTetgenio: the mesh in tetgenio format.
	 *
	 *  oExtraPointsTetgenio: extra points that were selected from the intput mesh (because they are used
	 *                        by cells so they need to be passed to tetgen). If none were found, this tetgenio
	 *                        will be initialized, but empty.
	 *
	 *  oVtkToTetgenPointIdMapping: an array of size vtkUnstructuredGrid::GetNumberOfPoints() that gives the
	 *                              corresponding mapping of a point from the vtk mesh to the tetgenio.
	 *
	 *  oVtkToTetgenPointIdMapping: an array of size vtkUnstructuredGrid::GetNumberOfCells() that gives the
	 *                              corresponding mapping from a cellId from the vtk mesh to the tetgenio.
	 *
	 *  NOTE: oMeshTetgenio ->pointmarkerlist contains the vtk point id and
	 *        oMeshTetgenio ->edgemarkerlist  contains the vtk edge cell id
	 *        oMeshTetgenio ->facetmarkerlist contains the vtk triangle cell id
	 *        The tetras do not have a tetramarkerlist ...
	 */
	bool CopyMeshVtkToTetgenio(hmgUnstructuredGrid * iMesh,
	                           vtkUnsignedCharArray * iSelectCellMarker, vtkUnsignedCharArray * iPointMarker,
	                           tetgenio * oMeshTetgenio, tetgenio * oExtraPointsTetgenio,
	                           vtkIdTypeArray * oVtkToTetgenPointIdMapping, vtkIdTypeArray * oVtkToTetgenCellIdMapping);

	/*! CopyMeshTetgenioToVtk
	 *
	 *  If oMesh was preallocated it will be resized to recycle memory if possible.
	 *
	 *  The oMesh will be compact. There is no deleted points before the last point in the array and not
	 *  VTK_EMPTY_CELL before the last cell in the array. Hence, the point ids for oMesh are the same
	 *  one as for iMeshTetgenio.
	 *
	 *  iMeshTetgenio: the input tetgenio that will be read
	 *
	 *  oMesh: the output vtk mesh, which is compact (no deleted points or cells beyond the last entry in the array)
	 *
	 *  oCopiedPointMarkerList: If the iMeshTetgenio ->pointmarkerlist is available it will be copied in this array.
	 *
	 *  oCopiedCellMarkerList: If the iMeshTetgeio ->edgemarkerlist and iMeshTetgio ->facetmarkerlist
     *                         are available, the marker will be copied. For the other cells, -1 is set.
	 *
	 *  oTetgentoVtkCellIdMapping: Contains the Tetgen cell id (offset in the array for a specific type)
	 *
	 *  NOTE: The point ids for iMeshTetgenio and oMesh are the same because both meshes are compact.
	 *
	 */
	bool CopyMeshTetgenioToVtk(tetgenio * iMeshTetgenio, hmgUnstructuredGrid * oMesh, vtkIdTypeArray * oCopiedPointMarkerList,
	                           vtkIdTypeArray * oCopiedCellMarkerList, vtkIdTypeArray * oTetgentoVtkCellIdMapping);

	/*! DeinitializeTetgenio
	 *
	 *  Method to free a tetgenio that
	 */
	static void DeinitializeTetgenio(tetgenio * iTetgenio);

#endif

protected:

	hmgMeshIO(const hmgMeshIO& ){};
	void operator=(const hmgMeshIO&) {};

private:

	/*! ConvertMeshElementsFromMed
	 *
	 *  Modify the element connectivity
	 *  iFromMed = true  : from med to hmg
	 *  iFromMed = false : from hmg to med
	 */
	bool ConvertMeshBetweenMedAndHmg(hmgMeshPointer ioMesh, bool iFromMed);
};

#endif /*HMGMESHIO_H_*/
