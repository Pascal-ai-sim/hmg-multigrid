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
// C++ Interface: hmgUnitTest
//

#ifndef HMGUNITTEST_H_
#define HMGUNITTEST_H_

//Include files
#include "hmgConfigure.h"
#include "hmgMacro.h"

//#include "vtkSetGet.h"
#include "hmgUnstructuredGrid.h"
#include "petscmat.h"
#include "petscvec.h"

//Forward declarations
struct hmgMesh;

/*! \brief Parent class for all unit tests.
 *
 */

class HMG_EXPORT hmgUnitTest
{
public:

	/*! Set/GetInputMeshHMG
	 *
	 *  Set a mesh in hmg format (not converted yet to vtk)
	 */
	void SetInputMeshHMG(hmgMeshPointer iMeshHMG);
	hmgMeshPointer GetInputMeshHMG();

	/*! Set/GetInputMesh
	 *
	 *  Set a vtkUnstructuredGrid to be used by unit tests
	 */
	void SetInputMesh(hmgUnstructuredGrid * iMesh);
	hmgUnstructuredGrid * GetInputMesh();

	/*! Set/GetOutputMesh
	 *
	 */
	void SetOutputMesh(hmgUnstructuredGrid * iMesh);
	hmgUnstructuredGrid * GetOutputMesh();

	/*! Set/GetFileNameInputMesh
	 *
	 */
	hmgSetStringMacro(FileNameInputMesh);
	hmgGetStringMacro(FileNameInputMesh);

	/*! Set/GetFileNameOutputMesh
	 *
	 */
	hmgSetStringMacro(FileNameOutputMesh);
	hmgGetStringMacro(FileNameOutputMesh);

	/*! Set/GetFileInputDirectory
	 *
	 *  The input directory from which a file may be read to retrieve data for the test.
	 */
	hmgSetStringMacro(FileInputDirectory);
	hmgGetStringMacro(FileInputDirectory);

	/*! Set/GetFileOutputDirectory
	 *
	 *  The output directory form which a file may be written
	 */
	hmgSetStringMacro(FileOutputDirectory);
	hmgGetStringMacro(FileOutputDirectory);

	/*! Set/GetTestResult
	 * O: Passed the test
	 * 1: Failed the test
	 */
	hmgSetMacro(TestResult, int);
	hmgGetMacro(TestResult, int);

	/*! Set/GetErrorMessage
	 *
	 */
	hmgSetStringMacro(ErrorMessage);
	hmgGetStringMacro(ErrorMessage);

	/*! Set/GetMatPetsc
	 *
	 */
	void SetMatPetsc(Mat iMatPetsc);
	Mat GetMatPetsc();

	/*! SetGetMatPetscFileName
	 *
	 */
	hmgSetStringMacro(MatPetscFileName);
	hmgGetStringMacro(MatPetscFileName);

	/*! Set/GetVecPetsc
	 *
	 */
	void SetVecPetsc(Vec iVecPetsc);
	Vec GetVecPetsc();

	/*! SetGetVecPetscFileName
	 *
	 */
	hmgSetStringMacro(VecPetscFileName);
	hmgGetStringMacro(VecPetscFileName);

	/*! BeginMessage
	 *
	 */
	void BeginMessage();

	/*! EndMessage
	 *
	 */
	void EndMessage();

	/*! ResultMessage
	 *
	 */
	void ResultMessage();

	/*! Set/GetTestName
	 *
	 */
	hmgSetStringMacro(TestName);
	hmgGetStringMacro(TestName);

	/*! Execute
	 *
	 *  Execute the test. This calls the method RunTest which needs to be reimplemented in the child class
	 */
	virtual int Execute();

protected:

	hmgUnitTest();

	~hmgUnitTest();

	hmgUnitTest(const hmgUnitTest& ){};

	void operator=(const hmgUnitTest&) {};

	virtual int RunTest() = 0;

	hmgMeshPointer        InputMeshHMG;
	hmgUnstructuredGrid * InputMesh;
	hmgUnstructuredGrid * OutputMesh;
	std::string           FileNameInputMesh;
	std::string           FileNameOutputMesh;
	std::string           FileInputDirectory;
	std::string           FileOutputDirectory;
	int                   TestResult;
	std::string           ErrorMessage;
	std::string           FileTestDataDirectory;
	std::string           TestName;
	Mat                   MatPetsc;
	std::string           MatPetscFileName;
	Vec                   VecPetsc;
	std::string           VecPetscFileName;

private:

};

#endif
