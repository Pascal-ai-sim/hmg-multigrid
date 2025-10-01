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

#ifndef HMGDISPLAYWINDOW_H_
#define HMGDISPLAYWINDOW_H_

#include "hmgConfigure.h"
#include "hmgMacro.h"

//Useful short cuts
#define HMG_NUM_COLORS 10

typedef enum
{
	HMG_RED,    HMG_GREEN, HMG_BLUE,    HMG_WHITE,  HMG_BLACK, HMG_GRAY,
	HMG_YELLOW, HMG_AQUA,  HMG_MAGENTA, HMG_ORANGE
} hmgColor_t;

static double hmgColorRGB_t [HMG_NUM_COLORS][3] =
{
	{1.0, 0.0, 0.0}, //HMG_RED
	{0.0, 1.0, 0.0}, //HMG_GREEN
	{0.0, 0.0, 1.0}, //HMG_BLUE
	{1.0, 1.0, 1.0}, //HMG_WHITE
	{0.0, 0.0, 0.0}, //HMG_BLACK
	{0.5, 0.5, 0.5}, //HMG_GRAY
	{1.0, 1.0, 0.0}, //HMG_YELLOW
	{0.0, 1.0, 1.0}, //HMG_AQUA
	{1.0, 0.0, 1.0}, //HMG_MAGENTA
	{1.0, 0.5, 0.0}  //HMG_ORANGE
};

//Forward declarations

//vtk stuff
#include "vtkRenderer.h"
#include "vtkRenderWindow.h"
#include "vtkRenderWindowInteractor.h"
#include "vtkSphereSource.h"
#include "vtkPolyDataMapper.h"
#include "vtkActor.h"
#include "vtkConeSource.h"
#include "vtkGlyph3D.h"

/*! \brief A simple viewer for debugging purposes
 *
 * See hmgMeshViewer for more convenient methods.
*/

class HMG_EXPORT hmgDisplayWindow
{
public:

	/*! hmgDisplayWindow
	 */
	hmgDisplayWindow();

	/*! ~hmgDisplayWindow
	 */
	virtual ~hmgDisplayWindow();

	/*! CreateGlobalInstance
	 *
	 *  Create one global display window that can be access from everywhere so that
	 *  every par of hmg can conveniently draw to the same window ...
	 */
	static hmgDisplayWindow * CreateGlobalInstance();

	/*! GetGlobalInstance
	 *
	 */
	static hmgDisplayWindow * GetGlobalInstance();

	/*!
	 *
	 * Delete and close the window.
	 * This should only be done at the end of the program execution
	 */
	static void DeleteGlobalInstance();

	/*! SetBlackAndWhite
	 *
	 */
	hmgSetMacro(BlackAndWhite, bool);
	hmgGetMacro(BlackAndWhite, bool);

	/*! SetForegroundColor
	 *
	 * This is only used when the BlackAndWhite option is set to true
	 */
	void SetForegroundColor(hmgColor_t iColor);
	void SetForegroundColor(double iRGB[3]);

	void GetForegroundColor(double oRGB[3]);

	/*! SetBackgroundColor
	 *
	 */
	void SetBackgroundColor(hmgColor_t iColor);
	void SetBackgroundColor(double iRGB[3]);
	void GetBackgroundColor(double oRGB[3]);

	/*! AddActor
	 *
	 */
	void AddDrawObject(vtkActor * iActor);

	/*! OpenWindow
	 *
	 * Open the display window and draw what was added to it
	 */
	bool OpenWindow();

	/*! Clear
	 *
	 * Clear the display
	 */
	void Clear();

	/*! GetRedenrer
	 *
	 * Get the underlying ren derer to add some new actors to it and perhaps set other options
	 *
	 */
	vtkRenderer * GetRenderer() { return this ->Renderer;};

protected:

	hmgDisplayWindow(const hmgDisplayWindow& ){};

	void operator=(const hmgDisplayWindow&) {};


	bool                        BlackAndWhite;
	double                      ForegroundColorRGB[3];
	double                      BackgroundColorRGB[3];
	vtkRenderWindow           * RenWindow;
	vtkRenderer               * Renderer;
	vtkRenderWindowInteractor * RenWinInterator;

private:

};

//-------------------------------------------------------------------------
inline void hmgDisplayWindow::SetForegroundColor(hmgColor_t iColor)
{
	HMG_VCOPY(this ->ForegroundColorRGB, hmgColorRGB_t[iColor], 3);
}

//-------------------------------------------------------------------------
inline void hmgDisplayWindow::SetForegroundColor(double iRGB[3])
{
	HMG_VCOPY(this ->ForegroundColorRGB, iRGB, 3);
}

//-------------------------------------------------------------------------
inline void hmgDisplayWindow::GetForegroundColor(double oRGB[3])
{
	HMG_VCOPY(oRGB, this ->ForegroundColorRGB, 3);
}

//-------------------------------------------------------------------------
inline void hmgDisplayWindow::SetBackgroundColor(hmgColor_t iColor)
{
	HMG_VCOPY(this ->BackgroundColorRGB, hmgColorRGB_t[iColor], 3);
}

//-------------------------------------------------------------------------
inline void hmgDisplayWindow::SetBackgroundColor(double iRGB[3])
{
	HMG_VCOPY(this ->BackgroundColorRGB, iRGB, 3);
}

//-------------------------------------------------------------------------
inline void hmgDisplayWindow::GetBackgroundColor(double oRGB[3])
{
	HMG_VCOPY(oRGB, this ->BackgroundColorRGB, 3);
}

#endif

