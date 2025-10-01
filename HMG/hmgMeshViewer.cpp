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
// C++ Interface: hmgMeshViewer
//
// Description:
//

#include "hmgMeshViewer.h"

#include "hmgMacro.h"
#include "hmgArray.h"
#include <sstream>
#include <iomanip>

#include "vtkPoints.h"
#include "vtkActor.h"
#include "vtkRenderer.h"
#include "vtkRenderWindow.h"
#include "vtkRenderWindowInteractor.h"
#include "vtkVectorText.h"
#include "vtkPolyDataMapper.h"
#include "vtkFollower.h"
#include "vtkProperty.h"
#include "vtkGenericCell.h"
#include "vtkShrinkFilter.h"
#include "vtkDataSetMapper.h"
#include "vtkMath.h"

hmgMeshViewer::hmgMeshViewer()
{
	this ->TextScalingFactor = 1.0;
	this ->CellShrinkFactor  = 0.9;
	this ->CellOpacity       = 1.0;

	this ->InputMesh          = NULL;
	this ->MeshDiagonalLength = 1.0;
	this ->Wireframe          = false;
	this ->GenericCell        = vtkGenericCell::New();
	this ->CellPointIds       = vtkIdList::New();
	this ->CellPointIds ->Allocate(20);
}

hmgMeshViewer::~hmgMeshViewer()
{
	if(this ->InputMesh)
	{
		this ->InputMesh ->Delete();
		this ->InputMesh = NULL;
	}

	if(this ->GenericCell)
	{
		this ->GenericCell ->Delete();
		this ->GenericCell = NULL;
	}

	if(this ->CellPointIds)
	{
		this ->CellPointIds ->Delete();
		this ->CellPointIds = NULL;
	}
}

void hmgMeshViewer::Initialize(vtkUnstructuredGrid * iMesh)
{
	if(this ->InputMesh)
	{
		this ->InputMesh ->Delete();
		this ->InputMesh = NULL;
	}

	if(iMesh == NULL)
	{
		hmgErrorMacro(<<"Cannot initialize with no mesh.");
		return;
	}

	this ->InputMesh = iMesh;
	this ->InputMesh ->Register(NULL);

	this ->MeshDiagonalLength = this ->InputMesh ->GetLength();
}

bool hmgMeshViewer::OpenWindow()
{
	hmgDisplayWindow * displayWindow = hmgDisplayWindow::GetGlobalInstance();

	if(displayWindow)
	{
		displayWindow ->OpenWindow();
		return true;
	}

	return false;
}

void hmgMeshViewer::Clear()
{
	hmgDisplayWindow * displayWindow = hmgDisplayWindow::GetGlobalInstance();

	displayWindow ->Clear();
}

void hmgMeshViewer::SetTextScalingFactor(double iTextScaling)
{
	this ->TextScalingFactor = iTextScaling;
}

void hmgMeshViewer::GetTextScalingFactor(double & oTextScaling)
{
	oTextScaling = this ->TextScalingFactor;
}

void hmgMeshViewer::SetCellShrinkFactor(double iCellShrinkFactor)
{
	this ->CellShrinkFactor = iCellShrinkFactor;
}

void hmgMeshViewer::GetCellShrinkFactor(double & oCellShrinkFactor)
{
	this ->CellShrinkFactor = oCellShrinkFactor;
}

void hmgMeshViewer::AddActorToRenderer(vtkActor * iActor)
{
	hmgDisplayWindow * displayWindow = hmgDisplayWindow::GetGlobalInstance();

	displayWindow ->GetRenderer() ->AddActor(iActor);
}

void hmgMeshViewer::ConvertFloatToString(double iDouble, std::string & iString)
{
	std::stringstream ss;

	ss << std::setprecision(2) << iDouble;
	ss >> iString;
}

void hmgMeshViewer::ConvertIntToString(int iInt, std::string & iString)
{
	std::stringstream ss;

	ss << iInt;
	ss >> iString;
}

void hmgMeshViewer::DrawText(hmgCoords & iCoords, const char * iTextMessage, hmgColor_t iColor)
{
	vtkVectorText     * vectorText     = vtkVectorText::New();
	vtkPolyDataMapper * polyDataMapper = vtkPolyDataMapper::New();

	vectorText ->SetText(iTextMessage);

	polyDataMapper ->SetInput(vectorText ->GetOutput());

	vtkFollower * actor = vtkFollower::New();
	actor ->GetProperty() ->SetColor(hmgColorRGB_t[iColor]);
	actor ->SetMapper(polyDataMapper);

	//TO DO: Look up how to automatically scaled 3D (not 2D) text in vtk
	actor ->SetScale(this ->TextScalingFactor * this ->MeshDiagonalLength * 0.005);
	actor ->AddPosition(iCoords.GetPointer());

	hmgDisplayWindow::GetGlobalInstance() ->GetRenderer() ->AddActor(actor);

	vectorText     ->Delete();
	polyDataMapper ->Delete();
	actor          ->Delete();
}

void hmgMeshViewer::DrawTextAtPoint(vtkIdType iPointId, const char * iTextMessage, hmgColor_t iColor)
{
	HMG_ASSERT(this ->InputMesh != NULL);

	hmgCoords pointCoords;
	this ->InputMesh ->GetPoints() ->GetPoint(iPointId, pointCoords.GetPointer());

	this ->DrawText(pointCoords, iTextMessage, iColor);
}

void hmgMeshViewer::DrawTextAtEdge(vtkIdType iFirstPointId, vtkIdType iSecondPointId, const char * iTextMessage, hmgColor_t iColor)
{
	hmgCoords firstPointCoords;
	this ->InputMesh ->GetPoints() ->GetPoint(iFirstPointId, firstPointCoords.GetPointer());

	hmgCoords secondPointCoords;
	this ->InputMesh ->GetPoints() ->GetPoint(iSecondPointId, secondPointCoords.GetPointer());

	hmgCoords drawPointCoords;
	HMG_VADD(drawPointCoords, firstPointCoords, secondPointCoords, 3);
	HMG_VSCALE(drawPointCoords, 0.5, drawPointCoords, 3);

	this ->DrawText(drawPointCoords, iTextMessage, iColor);
}

void hmgMeshViewer::DrawTextAtCell(vtkIdType iCellId, const char * iTextMessage, hmgColor_t iColor)
{
	HMG_ASSERT(this ->InputMesh != NULL);

	hmgCoords pointCoords;
	hmgCoords center;

	HMG_VZERO(center, 3);

	this ->InputMesh ->GetCell(iCellId, this ->GenericCell);

	if(this ->GenericCell ->GetCellType() == VTK_EMPTY_CELL)
	{
		hmgErrorMacro(<<"Cannot draw empty cell.");
		return;
	}

	int numCellPoints = this ->GenericCell ->GetNumberOfPoints();
	vtkPoints * cellPoints = this ->GenericCell ->GetPoints();

	for (int pointIndex = 0; pointIndex < numCellPoints; ++pointIndex)
	{
		cellPoints ->GetPoint(pointIndex, pointCoords.GetPointer());

		HMG_VADD(center, center, pointCoords, 3);
	}

	double scale = 1.0 / numCellPoints;

	HMG_VSCALE(center, scale, center, 3);

	this ->DrawText(center, iTextMessage, iColor);
}

void hmgMeshViewer::DrawPoint(hmgCoords & iPointCoords, hmgColor_t iColor)
{
	double sphereRadius = this ->MeshDiagonalLength * 0.01;

	vtkSphereSource * sphereSource = vtkSphereSource::New();
	sphereSource ->SetRadius(sphereRadius);
	sphereSource ->SetCenter(iPointCoords.GetPointer());

	vtkPolyData * spherePolyData = sphereSource ->GetOutput();

	spherePolyData ->Update();

	vtkPolyDataMapper * sphereMapper = vtkPolyDataMapper::New();
	sphereMapper ->SetInput(spherePolyData);

	vtkActor * actor = vtkActor::New();
	actor ->GetProperty() ->SetColor(hmgColorRGB_t[iColor]);
	actor ->SetMapper(sphereMapper);

	hmgDisplayWindow::GetGlobalInstance() ->GetRenderer() ->AddActor(actor);

	actor        ->Delete();
	sphereMapper ->Delete();
	sphereSource ->Delete();
}

void hmgMeshViewer::DrawPoint(vtkIdType iPointId,     hmgColor_t iColor)
{
	HMG_ASSERT(this ->InputMesh != NULL);

	hmgCoords pointCoords;

	this ->InputMesh ->GetPoints() ->GetPoint(iPointId, pointCoords.GetPointer());

	this ->DrawPoint(pointCoords, iColor);
}

void hmgMeshViewer::DrawPoints(vtkIdList * iPointIds, hmgColor_t iColor)
{
	for (int index = 0; index < iPointIds ->GetNumberOfIds(); ++index)
	{
		int pointId = iPointIds ->GetId(index);

		this ->DrawPoint(pointId, iColor);
	}
}

void hmgMeshViewer::DrawPointIds(hmgColor_t iColor)
{
	HMG_ASSERT(this ->InputMesh != NULL);

	for (int pointId = 0; pointId < this->InputMesh->GetNumberOfPoints(); ++pointId)
	{
		this ->DrawPointId(pointId, iColor);
	}
}

void hmgMeshViewer::DrawPointId(int iPointId, hmgColor_t iColor)
{
	this->ConvertIntToString(iPointId, this ->PointIdString);
	this->DrawTextAtPoint(iPointId, this ->PointIdString.c_str(), iColor);
}

void hmgMeshViewer::DrawCell(vtkIdType iCellId, hmgColor_t iColor)
{
	HMG_ASSERT(this ->InputMesh != NULL);

	//Do not do a get cell to avoid conflict with an algorithm that might already has done one
	//Use a local copy
	this ->InputMesh ->GetCell(iCellId, this ->GenericCell);

	this ->DrawCell(this ->GenericCell, iColor);

}

void hmgMeshViewer::DrawCell(int iCellType, int iNumberOfPoints, vtkIdType * iPointArrayIds, hmgColor_t iColor)
{
	this ->GenericCell ->SetCellType(iCellType);

	this ->GenericCell ->PointIds ->SetNumberOfIds(iNumberOfPoints);
	this ->GenericCell ->Points   ->SetNumberOfPoints(iNumberOfPoints);

	vtkPoints * inputPoints = this ->InputMesh ->GetPoints();

	double pointCoords[3];
	for (int pointIndex = 0; pointIndex < iNumberOfPoints; ++pointIndex)
	{
		this ->GenericCell ->PointIds ->SetId(pointIndex, iPointArrayIds[pointIndex]);

		inputPoints ->GetPoint(iPointArrayIds[pointIndex], pointCoords);

		this ->GenericCell ->Points ->SetPoint(pointIndex, pointCoords);
	}

	if(this ->GenericCell ->RequiresInitialization())
	{
		this ->GenericCell ->Initialize();
	}

	this ->DrawCell(this ->GenericCell, iColor);
}

void hmgMeshViewer::DrawCell(vtkCell * iCell, hmgColor_t iColor)
{
	HMG_ASSERT(iCell != NULL);
	HMG_ASSERT(iCell ->GetCellType() != VTK_EMPTY_CELL);

	if(iCell ->GetCellType() == VTK_VERTEX)
	{
		HMG_ASSERT(iCell ->GetNumberOfPoints() == 1);

		int vertexPointId = iCell ->GetPointId(0);

		this ->DrawPoint(vertexPointId, iColor);

		return;
	}

	vtkPoints * points = vtkPoints::New();
	int numCellPoints = iCell ->GetNumberOfPoints();

#ifndef NDEBUG
	if(numCellPoints <= 0)
	{
		hmgErrorMacro(<<"Cell of type : " << iCell ->GetCellType() << " has invalid number of points");
		return ;
	}
#endif

	points ->SetNumberOfPoints(numCellPoints);

	hmgCoords pointCoords;
	int pointId = -1;
	vtkPoints * inputPoints = this ->InputMesh ->GetPoints();

	this ->CellPointIds ->SetNumberOfIds(numCellPoints);
	for (int pointIndex = 0; pointIndex < numCellPoints; ++pointIndex)
	{
		pointId = iCell ->GetPointId(pointIndex);

		inputPoints ->GetPoint(pointId, pointCoords.GetPointer());

		points ->SetPoint(pointIndex, pointCoords.GetPointer());
		this ->CellPointIds ->SetId(pointIndex, pointIndex);

#ifndef NDEBUG
		for (int coordIndex = 0; coordIndex < 3; ++coordIndex)
		{
			if(HMG_OUT(pointCoords[coordIndex], -1E5, 1E5))
			{
				hmgErrorMacro(<<"Point coords are out of range.");
				return;
			}
		}
#endif
	}

	vtkUnstructuredGrid * uGrid = vtkUnstructuredGrid::New();
	uGrid ->Allocate(1, 1);
	uGrid ->SetPoints(points);
	uGrid ->InsertNextCell(iCell ->GetCellType(), this ->CellPointIds);

	//Shrink it to see better (with a gap between adjacent cells)
	vtkShrinkFilter * shrinkFilter = vtkShrinkFilter::New();
	shrinkFilter ->SetShrinkFactor(this ->CellShrinkFactor);
	shrinkFilter ->SetInput(uGrid);

	shrinkFilter ->Update();

	vtkDataSetMapper * dataSetMapper = vtkDataSetMapper::New();
	dataSetMapper ->SetInput(shrinkFilter ->GetOutput());

	vtkActor * actor = vtkActor::New();
	actor ->SetMapper(dataSetMapper);
	actor ->GetProperty() ->SetColor(hmgColorRGB_t[iColor]);
	actor ->GetProperty() ->SetSpecular(0.4);
	actor ->GetProperty() ->SetSpecularPower(10);
	actor ->GetProperty() ->SetOpacity(this ->CellOpacity);

	if(this ->Wireframe)
	{
		actor ->GetProperty() ->SetRepresentationToWireframe();
	}

	hmgDisplayWindow::GetGlobalInstance() ->GetRenderer() ->AddActor(actor);

	shrinkFilter  ->Delete();
	actor         ->Delete();
	dataSetMapper ->Delete();
	uGrid         ->Delete();
	points        ->Delete();
}

void hmgMeshViewer::DrawCells(vtkIdList * iCellIds, hmgColor_t iColor)
{
	for (int index = 0; index < iCellIds ->GetNumberOfIds(); ++index)
	{
		int cellId = iCellIds ->GetId(index);

		if(this ->InputMesh ->GetCellType(cellId) != VTK_EMPTY_CELL)
		{
			this ->DrawCell(cellId, iColor);
		}
	}
}

void hmgMeshViewer::DrawCellIds(hmgColor_t iColor)
{
	HMG_ASSERT(this ->InputMesh != NULL);

	hmgCoords pointCoords;
	hmgCoords center;

	HMG_VZERO(center, 3);

	for (int cellId = 0; cellId < this ->InputMesh ->GetNumberOfCells(); ++cellId)
	{
		this ->ConvertIntToString(cellId, this ->PointIdString);

		this ->DrawTextAtCell(cellId, this ->PointIdString.c_str(), iColor);
	}

}


void hmgMeshViewer::DrawCellsMaxTopoDim(int iMaxTopoDim, bool iDrawFaceOrientation)
{
	hmgArray<hmgColor_t, 4> topoColors;
	topoColors[0] = HMG_ORANGE;
	topoColors[1] = HMG_YELLOW;
	topoColors[2] = HMG_GREEN;
	topoColors[3] = HMG_BLUE;

	int topoDim;
	for (int cellId = 0; cellId < this ->InputMesh ->GetNumberOfCells(); ++cellId)
	{
		this ->InputMesh ->GetCell(cellId, this ->GenericCell);

		if(this ->GenericCell == NULL || this ->GenericCell ->GetCellType() == VTK_EMPTY_CELL)
		{
			continue;
		}

		topoDim = this ->GenericCell ->GetCellDimension();

		if(topoDim <= iMaxTopoDim)
		{
			this ->DrawCell(this ->GenericCell, topoColors[topoDim]);
		}

		if(topoDim == 2 && iDrawFaceOrientation)
		{
			this ->DrawFaceOrientation(this ->GenericCell ->GetPointIds(), HMG_RED);
		}
	}
}

void hmgMeshViewer::DrawEdge(hmgCoords & iBaseCoords, hmgCoords & iTipCoords, hmgColor_t iColor)
{
	this ->GenericCell ->SetCellType(VTK_LINE);

	vtkIdList * genericCellPointIds = this ->GenericCell ->GetPointIds();
	vtkPoints * genericCellPoints   = this ->GenericCell ->GetPoints();

	genericCellPointIds ->SetId(0, 0);
	genericCellPointIds ->SetId(1,1);

	genericCellPoints ->SetPoint(0, iBaseCoords.GetPointer());
	genericCellPoints ->SetPoint(1, iTipCoords.GetPointer());

	//Draw cell is for a cell that exist in the mesh
	vtkPoints * points = vtkPoints::New();
	int numCellPoints = this ->GenericCell ->GetNumberOfPoints();

#ifndef NDEBUG
	if(numCellPoints <= 0)
	{
		hmgErrorMacro(<<"Cell of type : " << this ->GenericCell ->GetCellType() << " has invalid number of points");
		return ;
	}
#endif

	points ->SetNumberOfPoints(numCellPoints);

	hmgCoords pointCoords;
	int pointId = -1;

	this ->CellPointIds ->SetNumberOfIds(numCellPoints);
	for (int pointIndex = 0; pointIndex < numCellPoints; ++pointIndex)
	{
		pointId = this ->GenericCell ->GetPointId(pointIndex);

		genericCellPoints ->GetPoint(pointId, pointCoords.GetPointer());

		points ->SetPoint(pointId, pointCoords.GetPointer());
		this ->CellPointIds ->SetId(pointId, pointIndex);

#ifndef NDEBUG
		for (int coordIndex = 0; coordIndex < 3; ++coordIndex)
		{
			if(HMG_OUT(pointCoords[coordIndex], -1E5, 1E5))
			{
				hmgErrorMacro(<<"Point coords are out of range.");
				return;
			}
		}
#endif
	}

	vtkUnstructuredGrid * uGrid = vtkUnstructuredGrid::New();
	uGrid ->Allocate(1, 1);
	uGrid ->SetPoints(points);
	uGrid ->InsertNextCell(this ->GenericCell ->GetCellType(), this ->CellPointIds);

	//Shrink it to see better (with a gap between adjacent cells)
	vtkShrinkFilter * shrinkFilter = vtkShrinkFilter::New();
	shrinkFilter ->SetShrinkFactor(this ->CellShrinkFactor);
	shrinkFilter ->SetInput(uGrid);

	shrinkFilter ->Update();

	vtkDataSetMapper * dataSetMapper = vtkDataSetMapper::New();
	dataSetMapper ->SetInput(shrinkFilter ->GetOutput());

	vtkActor * actor = vtkActor::New();
	actor ->SetMapper(dataSetMapper);
	actor ->GetProperty() ->SetColor(hmgColorRGB_t[iColor]);
	actor ->GetProperty() ->SetSpecular(0.4);
	actor ->GetProperty() ->SetSpecularPower(10);
	actor ->GetProperty() ->SetOpacity(this ->CellOpacity);

	if(this ->Wireframe)
	{
		actor ->GetProperty() ->SetRepresentationToWireframe();
	}

	hmgDisplayWindow::GetGlobalInstance() ->GetRenderer() ->AddActor(actor);

	shrinkFilter  ->Delete();
	actor         ->Delete();
	dataSetMapper ->Delete();
	uGrid         ->Delete();
	points        ->Delete();
}

void hmgMeshViewer::DrawEdge(int iBasePointId, int iTipPointId, hmgColor_t iColor)
{
	hmgCoords basePointCoords;
	hmgCoords tipPointCoords;

	this ->InputMesh ->GetPoint(iBasePointId, basePointCoords.GetPointer());
	this ->InputMesh ->GetPoint(iTipPointId,  tipPointCoords.GetPointer());

	this ->DrawEdge(basePointCoords, tipPointCoords, iColor);
}

void hmgMeshViewer::DrawFaceOrientation(vtkIdList * iFacePointIds, hmgColor_t iColor)
{
	//Draw the face normal
	hmgCoords v1;
	hmgCoords v2;
	hmgCoords normal;
	hmgCoords coords;
	hmgCoords center;
	HMG_VZERO(center, 3);

	vtkPoints * points = this ->InputMesh ->GetPoints();

	int pointId = -1;
	for (int pointIndex = 0; pointIndex < iFacePointIds ->GetNumberOfIds(); ++pointIndex)
	{
		pointId = iFacePointIds ->GetId(pointIndex);

		points ->GetPoint(pointId, coords.GetPointer());

		HMG_VADD(center, center, coords, 3);
	}

	double scale = 1.0/iFacePointIds ->GetNumberOfIds();

	HMG_VSCALE(center, scale, center, 3);

	//Compute v1 going from center to first point
	pointId = iFacePointIds ->GetId(0);
	points ->GetPoint(pointId, v1.GetPointer());
	HMG_VSUB(v1, v1, center, 3);

	//Compute v2 going from center to second point
	pointId = iFacePointIds ->GetId(1);
	points ->GetPoint(pointId, v2.GetPointer());
	HMG_VSUB(v2, v2, center, 3);

	//Compute normal vector (length is not important for visu as long as it is reasonnable)
	vtkMath::Cross(v1.GetPointer(), v2.GetPointer(), normal.GetPointer());

	//Scale normal
	double lengthV1;
	HMG_VDOT(lengthV1, v1, v1, 3);
	lengthV1 = sqrt(lengthV1);

	double lengthNormal;
	HMG_VDOT(lengthNormal, normal, normal, 3);
	lengthNormal = HMG_MAX(sqrt(lengthNormal), 0.001);

	hmgCoords tipCoords;

	scale = lengthV1 / lengthNormal * 0.5;
	HMG_VSCALE_ADD(tipCoords, center, scale, normal, 3);

	this ->DrawEdge(center, tipCoords, HMG_BLUE);

	//this ->DrawPoint(center, HMG_RED);
	this ->DrawPoint(tipCoords, HMG_RED);
}

void hmgMeshViewer::DrawMesh()
{
	HMG_ASSERT(this ->InputMesh != NULL);

#if 1
	//Draw the vertex cells
	for (int cellId = 0; cellId < this ->InputMesh ->GetNumberOfCells(); ++cellId)
	{
		if(this ->InputMesh ->GetCellType(cellId) == VTK_VERTEX)
		{
			this ->DrawCell(cellId, HMG_RED);
		}
	}
#endif

	//Could adjust this to set cell color by scalar?

	//Shrink it to see better (with a gap between adjacent cells)
	vtkShrinkFilter * shrinkFilter = vtkShrinkFilter::New();
	shrinkFilter ->SetShrinkFactor(this ->CellShrinkFactor);
	shrinkFilter ->SetInput(this ->InputMesh);

	vtkDataSetMapper * dataSetMapper = vtkDataSetMapper::New();
	dataSetMapper ->SetInput(shrinkFilter ->GetOutput());
	//try other options to see ...  dataSetMapper ->SetColorModeToMapScalars();
	dataSetMapper ->SetColorModeToDefault();

	vtkActor * actor = vtkActor::New();
	actor ->SetMapper(dataSetMapper);
	actor ->GetProperty() ->SetDiffuseColor(hmgColorRGB_t[HMG_BLACK]);
	actor ->GetProperty() ->SetSpecular(0.4);
	actor ->GetProperty() ->SetSpecularPower(10);
	actor ->GetProperty() ->SetOpacity(this ->CellOpacity);

	if (this ->Wireframe)
	{
		actor ->GetProperty() ->SetRepresentationToWireframe();
	}

	hmgDisplayWindow::GetGlobalInstance() ->GetRenderer() ->AddActor(actor);

	shrinkFilter ->Delete();
	actor ->Delete();
	dataSetMapper ->Delete();
}
