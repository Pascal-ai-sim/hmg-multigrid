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
// C++ Interface: testPreconditioner
//

#include "testPreconditioner.h"

#include "petsc.h"
#include "petscvec.h"
#include "petscmat.h"
#include "petscksp.h"
#include "petscpc.h"
#include "petscmg.h"

testPreconditioner::testPreconditioner():hmgUnitTest()
{
	this ->SetTestName("testPreconditioner");
}

testPreconditioner::~testPreconditioner()
{

}

int testPreconditioner::CopieMeshToHMG(hmgInputDataPointer iHmgInputData, hmgMeshPointer iHMGMesh)
{
	PetscErrorCode error = HMGSetMeshPoints ( iHmgInputData, iHMGMesh ->Dim, iHMGMesh ->NumberOfPoints,
	                                          iHMGMesh ->PointCoords, iHMGMesh ->PointGlobalIds );
	if(error)
	{
		hmgErrorMacro(<<"Could not copy points to hmg.");
		return error;
	}

	for (int elementTypeIndex = 0; elementTypeIndex < HMG_NUM_ELEMENT_TYPES; ++elementTypeIndex)
	{
		if(iHMGMesh ->NumberOfElements[elementTypeIndex] <= 0)
		{
			continue;
		}

		error = HMGSetMeshElements ( iHmgInputData,
		                             iHMGMesh ->ElementTypes[elementTypeIndex],
		                             iHMGMesh ->NumberOfElements[elementTypeIndex],
		                             iHMGMesh ->ElementsConnectivity[elementTypeIndex],
		                             iHMGMesh ->ElementsGlobalIds[elementTypeIndex] );
		if(error)
		{
			hmgErrorMacro(<<"Could not copy elements to hmg.");
			return error;
		}
	}

	return 0;
}

int testPreconditioner::SolveWithPetscKSPAndHmgPreconditioner()
{
	//NOTE: This follows what is in the testFortranExternalAPI.F program, which
	//      comes from a PETSc example with the addition of the call to hmg.
	PetscErrorCode error     = 0;
	int            argc      = 0;
	char **        argv      = NULL;
	int            mpiSize   = 0;
	KSP            kspSolver = NULL;

	//STEP 1: Prepare PETSc
	PetscTruth isInitialized;
	bool initializedPetscFromTest = false;

	error = PetscInitialized(&isInitialized);
	if (error)
	{
		hmgErrorMacro(<<"Could not determined if petsc was initialized or not.");
		return 1;
	}

	if (isInitialized == PETSC_FALSE)
	{
		PetscInitialize(&argc, &argv, PETSC_NULL, PETSC_NULL);

		initializedPetscFromTest = true;
	}

	PetscInitialize(&argc,&argv, PETSC_NULL, PETSC_NULL);

	MPI_Comm_size(PETSC_COMM_WORLD,&mpiSize);
	if(mpiSize != 1)
	{
		hmgErrorMacro(<<"Only one cpu is supported for now by hmg.");
		return 1;
	}

	error = PETSCKSP_DLLEXPORT KSPCreate(PETSC_COMM_WORLD, &kspSolver);
	if(error)
	{
		hmgErrorMacro(<<"Could not create KSP in testPreconditioner");
		return error;
	}

	error = KSPSetOperators(kspSolver, this ->MatPetsc, this ->MatPetsc, DIFFERENT_NONZERO_PATTERN);
	if(error)
	{
		hmgErrorMacro(<<"Could not set system matrix for KSP");
		return error;
	}

	PetscReal relativeConvergenceTolerance = 1.0e-7;

	error = KSPSetTolerances(kspSolver, relativeConvergenceTolerance, PETSC_DEFAULT, PETSC_DEFAULT, PETSC_DEFAULT);
	if(error)
	{
		hmgErrorMacro(<<"Could not set tolerance for ksp.");
		return error;
	}

	//STEP 2: Prepare hmg

	// ------------------------------------------------------------
	//     -- Preparation for hmg (see hmgExternalAPI.h for documentation)
	//        The functions must be called in the following order
	//         - PETSc function KSPCreate and others to prepare
	//         - HMGCreate
	//         - HMGSetMeshPoints
	//         - HMGSetMeshElements
	//         - optional methods that can be called in any order
	//         -# HMGSetMultigridOptions
	//         -# HMGSetUnknownsPerNodes
	//         -# HMGSetLagrangeDegreesOfFreedom
	//         -# HMGSetMonitor
	//         - HMGSetup
	//         - HMGDestroy
	//         - PETSc KSPSolve and others to cleanup etc.
	// ------------------------------------------------------------
	hmgInputDataPointer inputData = NULL;

	error = HMGCreate(kspSolver, &inputData);
	if(error)
	{
		hmgErrorMacro(<<"Could not create HMG.");
		return error;
	}

	//Copy the mesh ... this requires that the mesh was read and not converted into vtk ...
	error = this ->CopieMeshToHMG(inputData, this ->InputMeshHMG);
	if(error)
	{
		hmgErrorMacro(<<"Could not copy the mesh to hmg.");
		return error;
	}

	PetscInt numberOfPreSmoothing             = 3;
	PetscInt numberOfPostSmoothing            = 3;
	PetscInt numberOfLevels                   = 99;
	PetscInt minNumberOfPointsForCoarsestMesh = 100;

	error = HMGSetMultigridOptions ( inputData, hmg, PC_MG_MULTIPLICATIVE,
//	error = HMGSetMultigridOptions ( inputData, mis, PC_MG_MULTIPLICATIVE,
	                                 PC_MG_CYCLE_V, PCSOR, numberOfPreSmoothing, numberOfPostSmoothing,
//	                                 PC_MG_CYCLE_W, HMGPBJACOBI, numberOfPreSmoothing, numberOfPostSmoothing,
	                                 numberOfLevels, minNumberOfPointsForCoarsestMesh);
	if(error)
	{
		hmgErrorMacro(<<"Could not set hmg multigrid options.");
		return error;
	}

	//Could add HMGSetUnknownsPerNodes

	//Could add HMGSetLagrangeDegreesOfFreedom

	//hmgVisualizeCoarseMeshes:    VISU_OFF, VISU_ON
	//hmgWriteCoarseMatricies :    WRITE_MATRICIES_OFF, WRITE_MATRICIES_ASCII_MATLAB, WRITE_MATRICIES_ASCII_DENSE
	//hmgWriteCoarseMeshesQuality: WRITE_MESHES_QUALITY_OFF, WRITE_MESHES_QUALITY_ON
	//hmgWritePerformanceMeasures: WRITE_PERFORMANCE_OFF, WRITE_PERFORMANCE_BASIC, WRITE_PERFORMANCE_DETAILED
	hmgVisualizeCoarseMeshes    visualizeCoarseMeshes    = VISU_ON;
	hmgWriteCoarseMeshesMED     writeCoarseMeshesMED     = WRITE_MESHES_MED_ON;
	hmgWriteCoarseMatricies     writeCoarseMatricies     = WRITE_MATRICIES_ASCII_DENSE;
	hmgWriteCoarseMeshesQuality writeCoarseMeshesQuality = WRITE_MESHES_QUALITY_ON;
	hmgWritePerformanceMeasures writePerformanceMeasure  = WRITE_PERFORMANCE_DETAILED;

	error = HMGSetMonitor ( inputData,
	                        visualizeCoarseMeshes,
	                        writeCoarseMeshesMED,
	                        writeCoarseMatricies,
	                        writeCoarseMeshesQuality,
	                        writePerformanceMeasure);
	if(error)
	{
		hmgErrorMacro(<<"Could not set monitor options for hmg.");
		return error;
	}

	//Prepare hmg, which creates the coarse levels and prepare PCMG to be ready for use by KSP
	error = HMGSetup(inputData);
	if(error)
	{
		hmgErrorMacro(<<"Could not setup hmg.");
		return error;
	}

	//STEP 3: Run ksp solver with hmg preconditioner
	error = KSPSetFromOptions(kspSolver);

	error = KSPMonitorSet(kspSolver, KSPMonitorTrueResidualNorm, PETSC_NULL,PETSC_NULL);

	Vec x = NULL;
	VecDuplicate(this ->VecPetsc, &x);

	error = KSPSolve(kspSolver, this ->VecPetsc, x) ;
	if(error)
	{
		hmgErrorMacro(<<"Could not solve system with ksp and hmg preconditioner.");
		return error;
	}

	KSPView(kspSolver, PETSC_VIEWER_STDOUT_WORLD);

	//STEP 4: Free what is no longer needed
	HMGDestroy(inputData);
	inputData = NULL;

	VecDestroy(x);
	x = NULL;

	//Matrix and vector are destroyed from command parser

	KSPDestroy(kspSolver);
	kspSolver = NULL;

	if (initializedPetscFromTest)
	{
		PetscFinalize();
	}

	return 0;
}

int testPreconditioner::RunTest()
{
	if(this ->InputMeshHMG == NULL)
	{
		hmgErrorMacro(<<"Cannot run testPreconditioner without a valid input mesh file specified by the command argument --ReadMeshHMG.");
		return 1;
	}

	if(this ->MatPetsc == NULL)
	{
		hmgErrorMacro(<<"Cannot run testPreconditioner without a valid input petsc binary matrix.");
		return 1;
	}

	if(this ->VecPetsc == NULL)
	{
		hmgErrorMacro(<<"Cannot run testPreconditioner without a valid input petsc binary vector.");
		return 1;
	}

	int errorCode = this ->SolveWithPetscKSPAndHmgPreconditioner();
	if(errorCode)
	{
		hmgErrorMacro(<<"Solving with petsc ksp and hmg preconditioner failed.");
		return errorCode;
	}

	return errorCode;
}

