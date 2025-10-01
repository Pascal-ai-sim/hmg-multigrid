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
// C++ Interface: hmgDisplayWindow
//
// Description:
//

#include "hmgDisplayWindow.h"

#include "vtkRenderer.h"
#include "vtkRenderWindow.h"
#include "vtkRenderWindowInteractor.h"
#include "vtkInteractorStyleSwitch.h"


//-------------------------------------------------------------------------
hmgDisplayWindow::hmgDisplayWindow ()
{
#if 0
	BlackAndWhite = false;
    this ->SetForegroundColor(HMG_WHITE);
	this ->SetBackgroundColor(HMG_BLACK);
#else
	BlackAndWhite = true;
    this ->SetForegroundColor(HMG_BLACK);
	this ->SetBackgroundColor(HMG_WHITE);
#endif

	RenWindow = vtkRenderWindow::New();
	Renderer  = vtkRenderer::New();

	RenWindow ->AddRenderer(Renderer);

	RenWinInterator = vtkRenderWindowInteractor::New();
	RenWinInterator ->SetRenderWindow(RenWindow);

	//Set my favorite interactor style as default
	vtkInteractorStyleSwitch * interactTrackball = vtkInteractorStyleSwitch::New();
	interactTrackball ->SetCurrentStyleToTrackballCamera();
	RenWinInterator ->SetInteractorStyle(interactTrackball);
	interactTrackball ->Delete();

}

//-------------------------------------------------------------------------
hmgDisplayWindow::~hmgDisplayWindow ()
{
	if(RenWindow)
	{
		RenWindow ->Delete();
		RenWindow = NULL;
	}

	if(Renderer)
	{
		Renderer ->Delete();
		Renderer = NULL;
	}

	if(RenWinInterator)
	{
		RenWinInterator ->Delete();
		RenWinInterator = NULL;
	}
}

//-------------------------------------------------------------------------
bool hmgDisplayWindow::OpenWindow()
{
	Renderer ->SetBackground(this ->BackgroundColorRGB[0], this ->BackgroundColorRGB[1], this ->BackgroundColorRGB[2]);

	RenWindow ->SetSize(1000,700);

	RenWinInterator ->Initialize();

	RenWindow ->Render();

	RenWinInterator ->Start();

	return true;
}

//-------------------------------------------------------------------------
void hmgDisplayWindow::Clear()
{
	HMG_ASSERT(Renderer != NULL);

	Renderer ->RemoveAllViewProps();

	Renderer ->Clear();

	RenWindow ->Render();

}

//-------------------------------------------------------------------------
static hmgDisplayWindow * GlobalDisplayWindowInstance = NULL;

hmgDisplayWindow * hmgDisplayWindow::CreateGlobalInstance()
{
	if(GlobalDisplayWindowInstance)
	{
		return GlobalDisplayWindowInstance;
	}

	GlobalDisplayWindowInstance = new hmgDisplayWindow();

	return GlobalDisplayWindowInstance;
}

//-------------------------------------------------------------------------
hmgDisplayWindow * hmgDisplayWindow::GetGlobalInstance()
{
	if(!GlobalDisplayWindowInstance)
	{
		return hmgDisplayWindow::CreateGlobalInstance();
	}

	return GlobalDisplayWindowInstance;
}

//-------------------------------------------------------------------------
void hmgDisplayWindow::DeleteGlobalInstance()
{
	if(GlobalDisplayWindowInstance)
	{
		delete GlobalDisplayWindowInstance;
		GlobalDisplayWindowInstance = NULL;
	}
}


