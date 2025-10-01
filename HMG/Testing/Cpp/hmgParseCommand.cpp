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
// C++ Interface: hmgParseCommand

#include "hmgParseCommand.h"

#include <cstdio>
#include <string>

#include "hmgExternalAPI.h"
#include "testPrepareFineMesh.h"
#include "testReadWriteMeshMed.h"
#include "testCollapseEdge.h"
#include "testCoarsenMesh.h"
#include "testProlongationOperator.h"
#include "testPreconditioner.h"
#include "hmgMeshIO.h"
#include "hmgMeshViewer.h"
#include "vtkUnstructuredGrid.h"
#include "hmgCheckMeshIntegrity.h"
#include "petscmat.h"

hmgParseCommand::hmgParseCommand()
{
	CurrentMeshFileName = "";

	this ->MatPetsc                   = NULL;
	this ->VecPetsc                   = NULL;
	this ->MeshPointer                = NULL;
	this ->MeshVtk                    = NULL;
	this ->InitializedPetscFromParser = false;
}

hmgParseCommand::~hmgParseCommand()
{
	//Memory is freed before call to PetscFinalize
}

void hmgParseCommand::FreeMemory()
{
	if(this ->MeshPointer)
	{
		HMGFreeMesh(this ->MeshPointer);
		this ->MeshPointer = NULL;
	}

	if (this ->MatPetsc)
	{
		MatDestroy(this ->MatPetsc);
		this ->MatPetsc = NULL;
	}

	if (this ->VecPetsc)
	{
		VecDestroy(this ->VecPetsc);
		this ->VecPetsc = NULL;
	}

	if(this ->MeshVtk)
	{
		this ->MeshVtk ->Delete();
		this ->MeshVtk = NULL;
	}

	if (this ->InitializedPetscFromParser)
	{
		PetscFinalize();
	}
}

int hmgParseCommand::RunCommandPrintHelp()
{
	hmgMessageMacro(<<" === Available options for hmgRun ===   ");
	hmgMessageMacro(<<" --help                                 ");
	hmgMessageMacro(<<" --SetInputDirectory                    ")
	hmgMessageMacro(<<" --this ->MeshVtk  (filename.med)       ");
	hmgMessageMacro(<<" --WriteMesh                            ");
	hmgMessageMacro(<<" --RunTest   (TestName)                 ");
	hmgMessageMacro(<<" --ViewMesh                             ");
	hmgMessageMacro(<<" --CheckMeshIntegrity                   ");
	hmgMessageMacro(<<" --ReadPetscMatBinary (filename.matbin) ");
	hmgMessageMacro(<<" --ReadPetscVecBinary (filename.vecbin) ");
	hmgMessageMacro(<<" =======================================");

	return 0;
}

int hmgParseCommand::RunCommandSetInputDirectory(std::string & iFileInputDirectory)
{
	this ->FileInputDirectory = iFileInputDirectory;

	return 0;
}

#ifdef HMG_MED_IO
int hmgParseCommand::RunCommandReadMeshHMG(std::string & iReadFileName, hmgMeshPointer * oMeshPointer)
{
	HMG_ASSERT(oMeshPointer != NULL);

	hmgMeshIO meshIO;

	if (HMGAllocateMesh(oMeshPointer))
	{
		hmgErrorMacro(<<"Could not allocate mesh.");
		return 1;
	}

	bool readSuccessful = meshIO.ReadMeshMED(iReadFileName, 0, *oMeshPointer);

	if (readSuccessful == false)
	{
		return 1;
	}

	this ->CurrentMeshFileName = iReadFileName;

	return 0;
}
#endif

#ifdef HMG_MED_IO
int hmgParseCommand::RunCommandReadMesh(std::string & iReadFileName, hmgUnstructuredGrid * oMeshVtk)
{
	HMG_ASSERT(oMeshVtk != NULL);

	hmgMeshIO      meshIO;
	hmgMeshPointer meshPointer = NULL;

	if(HMGAllocateMesh(&meshPointer))
	{
		hmgErrorMacro(<<"Could not allocate mesh.");
		return 1;
	}

	bool readSuccessful = meshIO.ReadMeshMED(iReadFileName, 0, meshPointer);

	if(readSuccessful == false)
	{
		return 1;
	}

	if(meshIO.CopyMeshHmgToVtk(meshPointer, oMeshVtk) == false)
	{
		HMGFreeMesh(meshPointer);
		hmgErrorMacro(<<"Could not convert mesh to vtk format.");
		return 1;
	}

	this ->CurrentMeshFileName = iReadFileName;

	HMGFreeMesh(meshPointer);
	return 0;
}
#endif

#ifdef HMG_MED_IO
int hmgParseCommand::RunCommandWriteMesh(std::string & iWriteFileName, hmgUnstructuredGrid * iMeshVtk)
{
	HMG_ASSERT(iMeshVtk != NULL);

	hmgMeshIO      meshIO;
	hmgMeshPointer meshPointer = NULL;

	if(HMGAllocateMesh(&meshPointer))
	{
		hmgErrorMacro(<<"Could not allocate mesh.");
		return 1;
	}

	if(meshIO.CopyMeshVtkToHmg(iMeshVtk, meshPointer) == false)
	{
		HMGFreeMesh(meshPointer);
		hmgErrorMacro(<<"Could not convert mesh to hmg format.");
		return 1;
	}

	bool readSuccessful = meshIO.WriteMeshMED(iWriteFileName, meshPointer);

	if(readSuccessful == false)
	{
		HMGFreeMesh(meshPointer);
		return 1;
	}

	HMGFreeMesh(meshPointer);
	return 0;
}
#endif

int hmgParseCommand::RunCommandRunTest(std::string & iTestName, hmgUnstructuredGrid * iMeshVtk)
{
	int errorCode = 0;

	if(iTestName == "testPrepareFineMesh")
	{
		testPrepareFineMesh prepareFineMesh;

		//This test requires an input mesh
		prepareFineMesh.SetInputMesh(iMeshVtk);
		prepareFineMesh.SetFileNameInputMesh(this ->CurrentMeshFileName);

		errorCode = prepareFineMesh.Execute();
	}
	else if(iTestName == "testReadWriteMeshMed")
	{
		testReadWriteMeshMed readWriteMeshMed;

		readWriteMeshMed.SetInputMesh(iMeshVtk);
		readWriteMeshMed.SetFileNameInputMesh(this ->CurrentMeshFileName);

		errorCode = readWriteMeshMed.Execute();
	}
	else if(iTestName == "testCollapseEdge")
	{
		testCollapseEdge collapseEdge;

		collapseEdge.SetInputMesh(iMeshVtk);
		collapseEdge.SetFileNameInputMesh(this ->CurrentMeshFileName);

		errorCode = collapseEdge.Execute();
	}
	else if(iTestName == "testCoarsenMesh")
	{
		testCoarsenMesh coarsenMesh;

		coarsenMesh.SetInputMesh(iMeshVtk);
		coarsenMesh.SetFileNameInputMesh(this ->CurrentMeshFileName);

		errorCode = coarsenMesh.Execute();
	}
	else if (iTestName == "testProlongationOperator")
	{
		testProlongationOperator prolongationOperator;

		prolongationOperator.SetFileInputDirectory(this ->FileInputDirectory);

		errorCode = prolongationOperator.Execute();
	}
	else if (iTestName == "testPreconditioner")
	{
		testPreconditioner preconditioner;

		preconditioner.SetFileInputDirectory(this ->FileInputDirectory);

		preconditioner.SetInputMeshHMG(this ->MeshPointer);
		preconditioner.SetFileNameInputMesh(this ->CurrentMeshFileName);

		if(this ->MatPetsc == NULL)
		{
			errorCode = 1;

			hmgMessageMacro(<<"No matrix to run testPreconditioner. Make sure the command --ReadPetscMatBinary has been specified before the ---RunTest command.");
		}

		preconditioner.SetMatPetsc(this ->MatPetsc);

		if (this ->VecPetsc == NULL)
		{
			errorCode = 1;

			hmgMessageMacro(<<"No matrix to run testPreconditioner. Make sure the command --ReadPetscVecBinary has been specified before the ---RunTest command.");
		}

		preconditioner.SetVecPetsc(this ->VecPetsc);

		errorCode = preconditioner.Execute();
	}
	else
	{
		hmgMessageMacro(<<"Invalid unit test named : " << iTestName);

		errorCode = 1;
	}

	return errorCode;
}

int hmgParseCommand::RunCommandViewMesh(hmgUnstructuredGrid * iMeshVtk)
{
	HMG_ASSERT(iMeshVtk != NULL);

	hmgMeshViewer meshViewer;

	meshViewer.Initialize(iMeshVtk);
	meshViewer.DrawMesh();
	meshViewer.OpenWindow();
	meshViewer.Clear();

	return 0;
}

int hmgParseCommand::RunCommandCheckMeshIntegrity(hmgUnstructuredGrid * iMeshVtk)
{
	HMG_ASSERT(iMeshVtk != NULL);

	hmgCheckMeshIntegrity checkMeshIntegrity;

	checkMeshIntegrity.Initialize(iMeshVtk);

	int errorCode = checkMeshIntegrity.CheckMesh();

	if(errorCode > 0)
	{
		hmgErrorMacro(<<"Check mesh integrity failed.");
		return errorCode;
	}

	return errorCode;
}

int hmgParseCommand::RunCommandReadPetscMatBinary(std::string & iReadFileName, Mat * oPetscMat)
{
	*oPetscMat = NULL;

	PetscViewer    fileViewer = NULL;

	PetscErrorCode error      = PetscViewerBinaryOpen(PETSC_COMM_WORLD, iReadFileName.c_str(), FILE_MODE_READ, &fileViewer);

	error = MatLoad(fileViewer, MATSEQAIJ, oPetscMat);
//	error = MatLoad(fileViewer, MATMPIAIJ, oPetscMat);
	if (error)
	{
		hmgErrorMacro(<<"Could not read petsc binary matrix.");
		return 1;
	}

	PetscViewerDestroy(fileViewer);
	fileViewer = NULL;

	return 0;
}

int hmgParseCommand::RunCommandReadPetscVecBinary(std::string & iReadFileName, Vec * oPetscVec)
{
	*oPetscVec = NULL;

	PetscViewer fileViewer = NULL;

	PetscErrorCode error = PetscViewerBinaryOpen(PETSC_COMM_WORLD, iReadFileName.c_str(), FILE_MODE_READ, &fileViewer);

	error = VecLoad(fileViewer, VECSEQ, oPetscVec);
//	error = VecLoad(fileViewer, VECMPI, oPetscVec);
	if (error)
	{
		hmgErrorMacro(<<"Could not read petsc binary vector.");
		return 1;
	}

	PetscViewerDestroy(fileViewer);
	fileViewer = NULL;

	return 0;
}

void hmgParseCommand::InitializeArguments(int iNumArguments, char * iArguments[])
{
	this ->ArgumentsNames.reserve(iNumArguments);

	for (int argumentIndex = 0; argumentIndex < iNumArguments; ++argumentIndex)
	{
		this ->ArgumentsNames.push_back(iArguments[argumentIndex]);
	}
}

#ifdef HMG_MED_IO
int hmgParseCommand::ExecuteCommands(int iNumArguments, char * iArguments[])
{
	//Petsc must be initialized before reading a matrix or a vector
	int errorCode = 0;

	PetscTruth isInitialized;

	errorCode = PetscInitialized(&isInitialized);
	if(errorCode)
	{
		hmgErrorMacro(<<"Could not determined if petsc was initialized or not.");
		return 1;
	}

	this ->InitializedPetscFromParser = false;
	if(isInitialized == PETSC_FALSE)
	{
		PetscInitialize(&iNumArguments,&iArguments, PETSC_NULL, PETSC_NULL);

		this ->InitializedPetscFromParser = true;
	}

	//STEP 1: Initialize the input arguments before parsing them
	this ->InitializeArguments(iNumArguments, iArguments);

	//STEP 2: Parse the command input switch to know which options are on and
	//        with what arguments
	HMG_ASSERT(this ->MeshVtk == NULL);

	this ->MeshVtk = hmgUnstructuredGrid::New();

	this ->MeshVtk ->Initialize();

	std::string meshFileName;
	std::string meshVtkFileName;
	std::string inputDirectory;
	std::string matFileName;
	std::string vecFileName;

	for (int argumentIndex = 1; argumentIndex < iNumArguments; ++argumentIndex)
	{
		std::string argumentName = this ->ArgumentsNames.at(argumentIndex);

		if(!argumentName.compare("--help"))
		{
			errorCode = this ->RunCommandPrintHelp();
			break;
		}
		else if (!argumentName.compare("--ReadMeshHMG"))
		{
			if (argumentIndex + 1 >= iNumArguments)
			{
				hmgMessageMacro(<<"Missing file name after --ReadMeshHMG");
				this ->FreeMemory();
				return 1;
			}

			meshFileName = this ->ArgumentsNames.at(++argumentIndex);

			errorCode = this ->RunCommandReadMeshHMG(meshFileName, &this ->MeshPointer);
			if (errorCode)
			{
				hmgMessageMacro(<<"Could not read the mesh");
				break;
			}
		}
		else if(!argumentName.compare("--ReadMesh"))
		{
			if(argumentIndex+1 >= iNumArguments)
			{
				hmgMessageMacro(<<"Missing file name after --ReadMesh");
				this ->FreeMemory();
				return 1;
			}

			meshVtkFileName = this ->ArgumentsNames.at(++argumentIndex);

			errorCode = this ->RunCommandReadMesh(meshVtkFileName, this ->MeshVtk);

			if(errorCode)
			{
				hmgMessageMacro(<<"Could not read the mesh");
				break;
			}
		}
		else if (!argumentName.compare("--SetInputDirectory"))
		{
			if (argumentIndex + 1 >= iNumArguments)
			{
				hmgMessageMacro(<<"Missing file name after --SetInputDirectory");
				this ->FreeMemory();
				return 1;
			}

			inputDirectory = this ->ArgumentsNames.at(++argumentIndex);

			errorCode = this ->RunCommandSetInputDirectory(inputDirectory);
			if (errorCode)
			{
				hmgMessageMacro(<<"Could not set the input directory");
				break;
			}
		}
		else if (!argumentName.compare("--WriteMesh"))
		{
			errorCode = this ->RunCommandWriteMesh(meshVtkFileName, this ->MeshVtk);

			if(errorCode)
			{
				hmgMessageMacro(<<"Could not write the mesh that was read");
				break;
			}
		}
		else if (!argumentName.compare("--ViewMesh"))
		{
			errorCode = this ->RunCommandViewMesh(this ->MeshVtk);

			if (errorCode)
			{
				hmgMessageMacro(<<"Could not view the mesh that was read the mesh");
				break;
			}
		}
		else if (!argumentName.compare("--RunTest"))
		{
			if (argumentIndex+1 >= iNumArguments)
			{
				hmgMessageMacro(<<"Missing test name after --RunTest");
				break;
			}

			std::string runTestName = this ->ArgumentsNames.at(++argumentIndex);

			errorCode = this ->RunCommandRunTest(runTestName, this ->MeshVtk);

			if (errorCode)
			{
				hmgMessageMacro(<<"Error running test named : " << runTestName);
				break;
			}
		}
		else if (!argumentName.compare("--CheckMeshIntegrity"))
		{
			errorCode = this ->RunCommandCheckMeshIntegrity(this ->MeshVtk);

			if(errorCode)
			{
				hmgMessageMacro(<<"Error in CheckMeshIntegrity");
				break;
			}
		}
		else if (!argumentName.compare("--ReadPetscMatBinary"))
		{
			if (argumentIndex + 1 >= iNumArguments)
			{
				hmgMessageMacro(<<"Missing file name after --ReadPetscMatBinary");
				this ->FreeMemory();
				return 1;
			}

			if(this ->MatPetsc != NULL)
			{
				hmgMessageMacro(<<"Can only pass one binary matrix to hmg at a time.");
				this ->FreeMemory();
				return 1;
			}

			matFileName = this ->ArgumentsNames.at(++argumentIndex);

			errorCode = this ->RunCommandReadPetscMatBinary(matFileName, &this ->MatPetsc);

			if (errorCode)
			{
				hmgMessageMacro(<<"Could not read the matrix");
				break;
			}
		}
		else if (!argumentName.compare("--ReadPetscVecBinary"))
		{
			if (argumentIndex + 1 >= iNumArguments)
			{
				hmgMessageMacro(<<"Missing file name after --ReadPetscVecBinary");
				this ->FreeMemory();
				return 1;
			}

			if (this ->VecPetsc != NULL)
			{
				hmgMessageMacro(<<"Can only pass one binary vector to hmg at a time.");
				this ->FreeMemory();
				return 1;
			}

			vecFileName = this ->ArgumentsNames.at(++argumentIndex);

			errorCode = this ->RunCommandReadPetscVecBinary(vecFileName, &this ->VecPetsc);

			if (errorCode)
			{
				hmgMessageMacro(<<"Could not read the vector");
				break;
			}
		}
		else
		{
			hmgMessageMacro(<<"*** Invalid option name : " <<  argumentName);
			errorCode = 1;
			break;
		}
	}

	this ->FreeMemory();

	return errorCode;
}
#endif