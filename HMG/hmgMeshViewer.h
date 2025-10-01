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
#ifndef HMGMESHVIEWER_H_
#define HMGMESHVIEWER_H_

#include "hmgConfigure.h"

#include "hmgDisplayWindow.h"

#include "vtkUnstructuredGrid.h"
#include "vtkCell.h"
#include "vtkIdList.h"

class vtkGenericCell;

/*! \brief A simple viewer for debugging purposes
*
*/

class HMG_EXPORT hmgMeshViewer
{
public:

	/*! hmgMeshViewer
	 *
	 */
	hmgMeshViewer();

	/*! ~hmgMeshViewer
	 *
	 */
	virtual ~hmgMeshViewer();

	/*! Initialize
	 *
	 *  Initialize with the vtk unstructured grid that is used to visualize.
	 */
	void Initialize(vtkUnstructuredGrid * iMesh);

	/*! OpenWindow
	 *
	 *  Display everything that has been added to the mesh viewer by methods DrawText, DrawPoint, DrawCell
	 */
	bool OpenWindow();

	/*! Clear
	 *
	 *  Clear the window
	 */
	void Clear();

	/*! SetTextScalingFactor
	 *
	 *  (see what is the best way of doing this with vtk ... use bounding box size?)
	 */
	void SetTextScalingFactor(double iTextScaling);
	void GetTextScalingFactor(double & oTextScaling);

	/*! SetCellShrinkFactor
	 *
	 */
	void SetCellShrinkFactor(double iCellShrinkFactor);
	void GetCellShrinkFactor(double & oCellShrinkFactor);

	/*! Set/GetCellOpacity
	 *
	 */
	hmgSetMacro(CellOpacity, double);
	hmgGetMacro(CellOpacity, double);

	/*! SetWireframe
	 */
	hmgSetMacro(Wireframe, bool);

	/*! GetWireframe
	 */
	hmgGetMacro(Wireframe, bool);

	/*! AddActorToRenderer
	 *
	 *  Add a vtkActor to the current renderer.
	 *  Usually not necessary. Simple methods below can be used ...
	 */
	void AddActorToRenderer(vtkActor * iActor);

	/*! ConvertFloatToString
	 *
	 */
	void ConvertFloatToString(double iDouble, std::string & iString);

	/*! ConvertIntToString
	 *
	 */
	void ConvertIntToString(int iInt, std::string & iString);

	/*! DrawText - methods to draw text on screen
	 *
	 *  (Add something for scaling?)
	 */
	void DrawText(hmgCoords & iCoords,  const char * iTextMessage, hmgColor_t iColor);
	void DrawTextAtPoint(vtkIdType iPointId, const char * iTextMessage, hmgColor_t iColor);
	void DrawTextAtCell(vtkIdType iCellId,  const char * iTextMessage, hmgColor_t iColor);
	void DrawTextAtEdge(vtkIdType iFirstPointId, vtkIdType iSecondPointId, const char * iTextMessage, hmgColor_t iColor);

	/*! DrawPoint(s)
	 *
	 *  Methods to draw a point
	 */
	void DrawPoint(hmgCoords & iPointCoords, hmgColor_t iColor);
	void DrawPoint(vtkIdType iPointId,     hmgColor_t iColor);
	void DrawPoints(vtkIdList * iPointIds, hmgColor_t iColor);

	/*! DrawPointIds
	 *
	 *  Methods to draw the points Ids
	 */
	void DrawPointIds(hmgColor_t iColor);
	void DrawPointId(int iPointId, hmgColor_t iColor);

	/*! DrawCell(s)
	 *
	 *  Methods to draw cells
	 */
	void DrawCell(vtkIdType iCellId, hmgColor_t iColor);
	void DrawCell(vtkCell * iCell,   hmgColor_t iColor);
	void DrawCell(int iCellType, int iNumberOfPoints, vtkIdType * iPointArrayIds, hmgColor_t iColor);
	void DrawCells(vtkIdList * iCellIds, hmgColor_t iColor);
	void DrawCellIds(hmgColor_t iColor);
	void DrawCellsMaxTopoDim(int iMaxTopoDim, bool iDrawFaceOrientation = false);

	/*! DrawEdge
	 */
	void DrawEdge(hmgCoords & iBaseCoords, hmgCoords & iTipCoords, hmgColor_t iColor);
	void DrawEdge(int iBasePointId, int iTipPointId, hmgColor_t iColor);

	/*! DrawFaceOrientation
	 */
	void DrawFaceOrientation(vtkIdList * iFacePointIds, hmgColor_t iColor);

	/*! DrawMesh
	 *
	 *  Draw all of the mesh cells
	 */
	void DrawMesh();

protected:

	hmgMeshViewer(const hmgMeshViewer& ){};
	void operator=(const hmgMeshViewer&) {};

private:

	double                TextScalingFactor;
	double                CellShrinkFactor;
	double                CellOpacity;
	vtkUnstructuredGrid * InputMesh;
	double                MeshDiagonalLength;
	bool                  Wireframe;
	vtkGenericCell      * GenericCell;
	vtkIdList           * CellPointIds;
	std::string           PointIdString;
};

#endif /*HMGMESHVIEWER_H_*/
