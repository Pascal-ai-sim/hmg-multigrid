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

#include "hmgUnitTest.h"
#include <iostream>
#include "petsc.h"

//-------------------------------------------------------------------------
hmgUnitTest::hmgUnitTest ()
{
	InputMeshHMG          = NULL;
	InputMesh             = NULL;
	OutputMesh            = NULL;
	FileNameInputMesh     = "";
	FileNameOutputMesh    = "";
	FileInputDirectory    = "";
	FileOutputDirectory   = "";
	TestResult            = 0;
	ErrorMessage          = "Test Not Executed";
	FileTestDataDirectory = "";
	TestName              = "TestNameDefault";
	MatPetsc              = NULL;
	MatPetscFileName      = "";
	VecPetsc              = NULL;
	VecPetscFileName      = "";
}

//-------------------------------------------------------------------------
hmgUnitTest::~hmgUnitTest ()
{
	//NOTE: this ->InputMeshHMG is not owned by this class ... it is deleted from hmgParseCommand

	if(this ->InputMesh)
	{
		this ->InputMesh ->Delete();
		this ->InputMesh = NULL;
	}

	if(this ->OutputMesh)
	{
		this ->OutputMesh ->Delete();
		this ->OutputMesh = NULL;
	}

	if(this ->MatPetsc)
	{
		PetscObjectDereference((PetscObject)this ->MatPetsc);
		this ->MatPetsc = NULL;
	}

	if(this ->VecPetsc)
	{
		PetscObjectDereference((PetscObject)this ->VecPetsc);
		this ->VecPetsc = NULL;
	}
}

//-------------------------------------------------------------------------
void hmgUnitTest::SetInputMeshHMG(hmgMeshPointer iMeshHMG)
{
	//Mesh pointer is not owned by this class, so it should never be deleted from here
	this ->InputMeshHMG = iMeshHMG;
}

//-------------------------------------------------------------------------
hmgMeshPointer hmgUnitTest::GetInputMeshHMG()
{
	return this ->InputMeshHMG;
}

//-------------------------------------------------------------------------
void hmgUnitTest::SetInputMesh(hmgUnstructuredGrid * iMesh)
{
	if (this ->InputMesh)
	{
		this ->InputMesh ->Delete();
		this ->InputMesh = NULL;
	}

	this ->InputMesh = iMesh;
	this ->InputMesh ->Register(NULL);
}

//-------------------------------------------------------------------------
hmgUnstructuredGrid * hmgUnitTest::GetInputMesh()
{
	return this ->InputMesh;
}

//-------------------------------------------------------------------------
void hmgUnitTest::SetOutputMesh(hmgUnstructuredGrid * iMesh)
{
	if (this ->OutputMesh)
	{
		this ->OutputMesh ->Delete();
		this ->OutputMesh = NULL;
	}

	this ->OutputMesh = iMesh;
	this ->OutputMesh ->Register(NULL);
}

//-------------------------------------------------------------------------
hmgUnstructuredGrid * hmgUnitTest::GetOutputMesh()
{
	return this ->OutputMesh;
}

//-------------------------------------------------------------------------
void hmgUnitTest::SetMatPetsc(Mat iMatPetsc)
{
	if (this ->MatPetsc)
	{
		PetscObjectDereference((PetscObject)this ->MatPetsc);
		this ->MatPetsc = NULL;
	}

	this ->MatPetsc = iMatPetsc;

	//Increase the reference count by one because this matrix will also be
	//destroyed by hmgParseCommand.
	if(this ->MatPetsc)
	{
		PetscObjectReference((PetscObject)this ->MatPetsc);
	}
}

//-------------------------------------------------------------------------
Mat hmgUnitTest::GetMatPetsc()
{
	return this ->MatPetsc;
}

//-------------------------------------------------------------------------
void hmgUnitTest::SetVecPetsc(Vec iVecPetsc)
{
	if (this ->VecPetsc)
	{
		PetscObjectDereference((PetscObject)this ->VecPetsc);
		this ->VecPetsc = NULL;
	}

	this ->VecPetsc = iVecPetsc;

	//Increase the reference count by one because this vector will also be
	//destroyed by hmgParseCommand.
	if(this ->VecPetsc)
	{
		PetscObjectReference((PetscObject)this ->VecPetsc);
	}
}

//-------------------------------------------------------------------------
Vec hmgUnitTest::GetVecPetsc()
{
	return this ->VecPetsc;
}

//-------------------------------------------------------------------------
void hmgUnitTest::BeginMessage()
{
	cout << endl;
	cout << "Begin: " << this ->GetTestName() << endl;

	TestResult   = 1;
	ErrorMessage = "Begin Test";
}

//-------------------------------------------------------------------------
void hmgUnitTest::EndMessage()
{
	cout << "End: " << this ->GetTestName() << endl;
	cout << endl;
}

//-------------------------------------------------------------------------
void hmgUnitTest::ResultMessage()
{
	if(this ->TestResult == 0)
	{
		cout << "Test result: PASSED." << endl;
	}
	else
	{
		cout << "Test result: FAILED." << endl;
	}
}

//-------------------------------------------------------------------------
int hmgUnitTest::RunTest()
{
	return 0;
}

//-------------------------------------------------------------------------
int hmgUnitTest::Execute()
{
	this ->BeginMessage();

	int status = this -> RunTest();

	this ->SetTestResult(status);

	this ->ResultMessage();

	this ->EndMessage();

	return status;
}



