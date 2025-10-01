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

#ifndef HMGCHECKMESHINTEGRITY_H_
#define HMGCHECKMESHINTEGRITY_H_

#include "hmgConfigure.h"
#include "hmgMacro.h"
#include "hmgUnstructuredGrid.h"

class vtkIdList;
class vtkGenericCell;
class vtkPoints;

/*! \brief Verifies the integrity of the mesh.
 *
 *   Verifications can be turn on or off and may include the detection of:
 *   - faces that are missing
 *   - faces that are not properly oriented
 *   - holes that are present in the mesh
 *   - volumes that are negative
 *   - duplicate faces
 *   - disconnected points (points that are not deleted and are not used by the mesh).
 *
 *   An option is provided to draw (visualize) the mesh defect in debug mode.
 */

class HMG_EXPORT hmgCheckMeshIntegrity
{
public:
	hmgCheckMeshIntegrity();
	virtual ~hmgCheckMeshIntegrity();

	/*! Initialize
	 */
	void Initialize(hmgUnstructuredGrid * iMesh);

	/*!
	 */
	hmgSetMacro(MeshHasBoundaryCells, bool);
	hmgGetMacro(MeshHasBoundaryCells, bool);

	/*!
	 *  Test the topology of the mesh
	 *  Default is true.
	 */
	hmgSetMacro(CheckTopology, bool);
	hmgGetMacro(CheckTopology, bool);

	/*!
	 * Check if the faces of the mesh points towards the inside
	 * Default is true
	 */
	hmgSetMacro(CheckFaceOrientation, bool);
	hmgGetMacro(CheckFaceOrientation, bool);

	/*!
	 * Check if the volume of 3D cells are positive
	 * Default is true
	 */
	hmgSetMacro(CheckVolumes, bool);
	hmgGetMacro(CheckVolumes, bool);

	/*! Set/GetCheckDisconnectedPoints
	 *
	 */
	hmgSetMacro(CheckDisconnectedPoints, bool);
	hmgGetMacro(CheckDisconnectedPoints, bool);

	/*! Set/GetDrawMeshOnError
	 *
	 * Draw the mesh if a defect is find.
	 * A display will only be open if an error occurs.
	 * Default: true
	 */
	hmgSetMacro(DrawMeshOnError, bool);
	hmgGetMacro(DrawMeshOnError, bool);

	/*!
	 */
	int CheckPointIntegrity(int iPointId);

	/*!
	 */
	int CheckCellIntegrity(int iCellId);

	/*!
	 */
	int CheckMesh();

	/*! CheckFaceOrientationIntegrity
	 *
	 *  If the local point ordering of the face matches with the face of its neighboring
	 *  volume element then it returns true.
	 *
	 *  Note: this is only for 2D cells that are neighbors of 3D volume cells
	 */
	bool CheckFaceOrientationIntegrity(int iCellId, vtkIdList * iFacePointIds, bool & oVolumeNeighborFound);

protected:

	hmgCheckMeshIntegrity(const hmgCheckMeshIntegrity& ){};
	void operator=(const hmgCheckMeshIntegrity&) {};

	void DisplayPointError(int iPointId, const char * iErrorMessage);
	void DisplayCellError(int iCellId,   const char * iErrorMessage, int iFaceIndex = -1);

private:

	hmgUnstructuredGrid          * InputMesh;
	bool                           MeshHasBoundaryCells;
	bool                           CheckTopology;
	bool                           CheckFaceOrientation;
	bool                           CheckVolumes;
	bool                           CheckDisconnectedPoints;
	bool                           DrawMeshOnError;
	bool                           DrawErrorFaceOrientation;
	vtkIdList                    * NeighborCellIds;
	vtkGenericCell               * GenericCell;
	vtkGenericCell               * GenericCellTwo;
	vtkIdList                    * TetrasPointIds;
	vtkPoints                    * TetrasPoints;
	int                            CountNumPoints;
	int                            CountNumUsedPoints;
	int                            CountNumDeletedPoints;
	int                            CountNumCells;
	int                            CountNumUsedCells;
	int                            CountNumDeletedCells;
};

#endif /*HMGCHECKMESHINTEGRITY_H_*/
