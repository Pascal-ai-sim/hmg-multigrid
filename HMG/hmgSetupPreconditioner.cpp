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
// C++ Interface: hmgSetupPreconditioner
//

#include "hmgSetupPreconditioner.h"

#include "petscerror.h"
#include "hmgMacro.h"
#include "hmgMeshIO.h"
#include "hmgPrepareFineMesh.h"
#include "hmgMeshViewer.h"
#include "hmgUnstructuredGrid.h"
#include "hmgCoarsenMeshEdges.h"
#include "hmgComputeEdgeWeights.h"
#include "vtkIdList.h"
#include "vtkDoubleArray.h"
#include "vtkCharArray.h"
#include "hmgMeshViewer.h"
#include "hmgMeshIO.h"
#include "hmgCellQuality.h"
#include "hmgConvertQuadraticMesh.h"
#include <sstream>
#include <string>
#include <fstream>
#include "hmgTimer.h"



hmgSetupPreconditioner::hmgSetupPreconditioner(hmgInputDataPointer iHmgInputData)
{
	this ->mHmgInputData                   = iHmgInputData;
	this ->InitialFineMesh                 = NULL;
	this ->InitialFineMeshQuadratic        = false;

	this ->CoarsenMeshEdges                = NULL;
	this ->ComputeEdgeWeights              = NULL;

	this ->StartIndexCoarsenMesh           = 0;
	this ->EndIndexCoarsenMesh             = 0;
	this ->TotalTimeCoarsenMesh            = 0.0;

	this ->StartIndexProlongationOperator  = 0;
	this ->StopIndexProlongationOperator   = 0;
	this ->TotalTimeProlongationOperator   = 0.0;
}

hmgSetupPreconditioner::~hmgSetupPreconditioner()
{
	//Do not delete here ... this is done by the c external interface
	this ->mHmgInputData = NULL;

	if(this ->CoarsenMeshEdges)
	{
		delete this ->CoarsenMeshEdges;
		this ->CoarsenMeshEdges = NULL;
	}

	if(this ->ComputeEdgeWeights)
	{
		delete this ->ComputeEdgeWeights;
		this ->ComputeEdgeWeights = NULL;
	}
}

int hmgSetupPreconditioner::ConvertAndPrepareFineMesh()
{
	//NOTE: Set all through private variables to facilitate memory management

	//STEP 1: Copy the mesh from the input hmg data to an hmgUnstructuredGrid
	hmgMeshIO             meshIO;

	if(this ->InitialFineMesh)
	{
		this ->InitialFineMesh ->Delete();
		this ->InitialFineMesh = NULL;
	}

	this ->InitialFineMesh = hmgUnstructuredGrid::New();

	this ->InitialFineMesh ->Initialize();

	if(meshIO.CopyMeshHmgToVtk(this ->mHmgInputData ->Mesh, this ->InitialFineMesh) == false)
	{
		hmgErrorMacro(<<"Could convert mesh from input format to vtk format for internal use");
		this ->InitialFineMesh ->Delete();
		this ->InitialFineMesh = NULL;
		return 1;
	}

	return 0;
}

EXTERN_C_BEGIN
EXTERN PetscErrorCode PETSCKSP_DLLEXPORT PCCreate_HMGPBJACOBI(PC);
EXTERN PetscErrorCode PETSCKSP_DLLEXPORT PCHMGPBJACOBISetNumberOfMeshPoints(PC, int);
EXTERN PetscErrorCode PETSCKSP_DLLEXPORT PCHMGPBJACOBISetNumberOfUnknownsPerMeshPoint(PC, int*);
EXTERN PetscErrorCode PETSCKSP_DLLEXPORT PCHMGPBJACOBISetFirstIndexGlobalIdsPerMeshPoint(PC, int*);
EXTERN PetscErrorCode PETSCKSP_DLLEXPORT PCHMGPBJACOBISetNumberOfUnknowns(PC, int);
EXTERN PetscErrorCode PETSCKSP_DLLEXPORT PCHMGPBJACOBISetUnknownGlobalIds(PC, int*);
EXTERN_C_END
int hmgSetupPreconditioner::PreparePreconditionnerToReceiveCoarseLevels(int iNumLevels, bool iUseDirectSolverOnCoarsestLevel)
{
	//STEP 0: Register the Variable Point Block Jacobi Smoother PCHMGPBJACOBI
    PetscErrorCode error = PCRegisterDynamic(HMGPBJACOBI, PETSC_NULL, "PCCreate_HMGPBJACOBI",PCCreate_HMGPBJACOBI);
	if(error)
	{
		hmgErrorMacro("Could not load dynamic library PCHMGPBJACOBI. Cannot recover from this error.");
		return 1;
	}

	//STEP 1: Retrieve the preconditionner from the KSP context
	PC inputPreconditioner;

	error = KSPGetPC(this ->mHmgInputData ->Ksp, &inputPreconditioner);
	if(error)
	{
		//Create a preconditionner and set it
		//Set communicator as Code_Aster must be used (here for the sequential use of PETSc ...)
		//Set file : HMGAster/bibf90/apets3.F
		error = PCCreate(PETSC_COMM_WORLD, &inputPreconditioner);
		if(error)
		{
			hmgErrorMacro("Could not create preconditioner. Cannot recover from this error.");
			return 1;
		}

		error = KSPSetPC(this ->mHmgInputData ->Ksp, inputPreconditioner);
		if(error)
		{
			hmgErrorMacro("Could not setup preconditioner. Cannot recover from this error.");
			return 1;
		}
	}

	//STEP 2: Set the Petsc preconditioner type to PCMG
	error = PCSetType(inputPreconditioner, PCMG);
	if(error)
	{
		hmgErrorMacro(<<"Could not set pc type.");
		return 1;
	}

	//STEP 3: Set the number of levels (must be done before setting other options)
	//See petsc-2.3.3-p8/src/ksp/pc/examples/tests/ex5.c for order of operations
	//
	error = PCMGSetLevels(inputPreconditioner, iNumLevels, PETSC_NULL);
	if (error)
	{
		hmgErrorMacro(<<"Could not set the number of coarse levels in hmg.");

		this ->RecoverFromErrorWithSimplePreconditioner("Could not set the number of coarse levels in hmg so a default preconditioner is used.");
		return 1;
	}

	//STEP 4: Set all options for PCMG from information passed to HMG through the external API
	//        function HMGSetMultigridOptions.
	//        For Code_Aster it is assumed that no PETSc database file is used.
	//
	//Important, "galerkin" product must not be performed by PCMG, but by hmg
	//Set multigrid type
	error = PCMGSetType(inputPreconditioner, this ->mHmgInputData ->PcMgType);
	if(error)
	{
		hmgMessageMacro(<<"Invalid PCMGType so it is reset to the default PC_MG_MULTIPLICATIVE (traditional V or W cycle)");
		PCMGSetType(inputPreconditioner, PC_MG_MULTIPLICATIVE);
	}

	//Number of levels is not set here because it may change depending on the maximum number of coarse levels that
	//could be generated.

	//Set the cycle type
	error = PCMGSetCycleType(inputPreconditioner, this ->mHmgInputData ->PcmgCycleType);
	if(error)
	{
		hmgMessageMacro(<<"Invalid PCMGCycleType so it is reset to the default PC_MG_CYCLE_V");
		PCMGSetCycleType(inputPreconditioner, PC_MG_CYCLE_V);
	}

    // Set the coarse grid solver
	KSP smootherKsp = NULL;
    PC  smootherPc  = NULL;
    PetscInt level      = iNumLevels-1;
    PetscInt petscLevel = iNumLevels-1-level;

    error = PCMGGetSmoother(inputPreconditioner,petscLevel,&smootherKsp);
    if (error)
    {
	    hmgErrorMacro(<<"Could not get coarse ksp.");
	    return 1;
    }

    if(iUseDirectSolverOnCoarsestLevel)
    {
    	hmgMessageMacro(<<"Coarsest level uses direct solver (KSPPREONLY + PCLU)");

    	//KSPPREONLY + PCLU
    	error = KSPSetType(smootherKsp, KSPPREONLY);
    	if (error)
		{
			hmgErrorMacro(<<"Could not set ksp on coarsest level.");
			return 1;
		}

    	error = KSPGetPC(smootherKsp, &smootherPc);
		if (error)
		{
			hmgErrorMacro(<<"Could not get coarsest pc.");
			return 1;
		}

		error = PCSetType(smootherPc, PCLU);
		if (error)
		{
			hmgErrorMacro(<<"Could not set coarsest ps.");
			return 1;
		}

	    error = PCFactorSetMatOrderingType(smootherPc, (char *) MATORDERING_RCM);
	    if (error)
	    {
		    hmgErrorMacro(<<"Could not set renumbering for coarsest level.");
		    return 1;
	    }

    }
    else
	{
    	hmgMessageMacro(<<"Coarsest level uses iterative solver (KSPCR + PCSOR)");

		// KSPCR + PCSOR
		error = KSPSetType(smootherKsp, KSPCR);
		if (error)
		{
			hmgErrorMacro(<<"Could not set ksp on coarsest level.");
			return 1;
		}

		error = KSPSetTolerances(smootherKsp, 1.e-6, PETSC_DEFAULT,PETSC_DEFAULT, 30);
		if(error)
		{
			hmgErrorMacro(<<"Could not set ksp tolerances on coarsest level");
			return 1;
		}

		error = KSPGetPC(smootherKsp, &smootherPc);
		if (error)
		{
			hmgErrorMacro(<<"Could not get coarsest pc.");
			return 1;
		}

		error = PCSetType(smootherPc, PCSOR);
		if (error)
		{
			hmgErrorMacro(<<"Could not set coarse ps.");
			return 1;
		}
	}

    //Set the other levels smoothers
    for (PetscInt level=0;level<iNumLevels-1;level++)
    {
        petscLevel = iNumLevels-1-level;
        error = PCMGGetSmootherUp(inputPreconditioner,petscLevel,&smootherKsp);
        if (error)
        {
		    hmgErrorMacro(<<"Could not get smoother.");
		    return 1;
        }
        error = KSPSetType(smootherKsp, KSPCHEBYCHEV);
        error = KSPGetPC(smootherKsp,&smootherPc);
        if (error)
        {
		    hmgErrorMacro(<<"Could not get pc smoother.");
		    return 1;
        }
        error = PCSetType(smootherPc,this ->mHmgInputData ->PcmgSmootherType);
        if (error)
	    {
	    	hmgMessageMacro(<<"Invalid PCMGSmootherType so it is reset to the default PCILU");
	    	PCSetType(smootherPc,PCILU);
	    }
        // If the variable point block Jacobi is used, further informations are to be given
        if (!strcmp(this ->mHmgInputData ->PcmgSmootherType, HMGPBJACOBI))
        {
            hmgUnknownsPerNode* unknownsPerNode = this->CoarseLevelData.GetUnknownsInformation(level);
            error=PCHMGPBJACOBISetNumberOfMeshPoints              (smootherPc, unknownsPerNode->GetNumberOfMeshPoints());
            if (error)
	        {
	        	hmgMessageMacro(<<"error in PCHMGPBJACOBISetNumberOfMeshPoints");
		        return 1;
	        }
            error=PCHMGPBJACOBISetNumberOfUnknownsPerMeshPoint    (smootherPc, unknownsPerNode->GetNumberOfUnknownsPerMeshPoint());
            if (error)
	        {
	        	hmgMessageMacro(<<"error in PCHMGPBJACOBISetNumberOfUnknownsPerMeshPoint");
		        return 1;
	        }
            error=PCHMGPBJACOBISetFirstIndexGlobalIdsPerMeshPoint (smootherPc, unknownsPerNode->GetFirstIndexGlobalIdsPerMeshPoint());
            if (error)
	        {
	        	hmgMessageMacro(<<"error in PCHMGPBJACOBISetFirstIndexGlobalIdsPerMeshPoint");
		        return 1;
	        }
            error=PCHMGPBJACOBISetNumberOfUnknowns                (smootherPc, unknownsPerNode->GetNumberOfUnknowns());
            if (error)
	        {
	        	hmgMessageMacro(<<"error in PCHMGPBJACOBISetNumberOfUnknowns");
		        return 1;
	        }
            error=PCHMGPBJACOBISetUnknownGlobalIds                (smootherPc, unknownsPerNode->GetUnknownGlobalId());
            if (error)
	        {
	        	hmgMessageMacro(<<"error in PCHMGPBJACOBISetUnknownGlobalIds");
		        return 1;
	        }
        }
        error = PCMGGetSmootherDown(inputPreconditioner,petscLevel,&smootherKsp);
        if (error)
        {
		    hmgErrorMacro(<<"Could not get smoother.");
		    return 1;
        }
        error = KSPSetType(smootherKsp, KSPCHEBYCHEV);
        error = KSPGetPC(smootherKsp,&smootherPc);
        if (error)
        {
		    hmgErrorMacro(<<"Could not get pc smoother.");
		    return 1;
        }
        error = PCSetType(smootherPc,this ->mHmgInputData ->PcmgSmootherType);
        if (error)
	    {
	    	hmgMessageMacro(<<"Invalid PCMGSmootherType so it is reset to the default PCILU");
	    	PCSetType(smootherPc,PCILU);
	    }

        // If the variable point block Jacobi is used, further informations are to be given
        if (!strcmp(this ->mHmgInputData ->PcmgSmootherType, HMGPBJACOBI))
        {
            hmgUnknownsPerNode* unknownsPerNode = this->CoarseLevelData.GetUnknownsInformation(level);
            error=PCHMGPBJACOBISetNumberOfMeshPoints              (smootherPc, unknownsPerNode->GetNumberOfMeshPoints());
            if (error)
	        {
	        	hmgMessageMacro(<<"error in PCHMGPBJACOBISetNumberOfMeshPoints");
		        return 1;
	        }
            error=PCHMGPBJACOBISetNumberOfUnknownsPerMeshPoint    (smootherPc, unknownsPerNode->GetNumberOfUnknownsPerMeshPoint());
            if (error)
	        {
	        	hmgMessageMacro(<<"error in PCHMGPBJACOBISetNumberOfUnknownsPerMeshPoint");
		        return 1;
	        }
            error=PCHMGPBJACOBISetFirstIndexGlobalIdsPerMeshPoint (smootherPc, unknownsPerNode->GetFirstIndexGlobalIdsPerMeshPoint());
            if (error)
	        {
	        	hmgMessageMacro(<<"error in PCHMGPBJACOBISetFirstIndexGlobalIdsPerMeshPoint");
		        return 1;
	        }
            error=PCHMGPBJACOBISetNumberOfUnknowns                (smootherPc, unknownsPerNode->GetNumberOfUnknowns());
            if (error)
	        {
	        	hmgMessageMacro(<<"error in PCHMGPBJACOBISetNumberOfUnknowns");
		        return 1;
	        }
            error=PCHMGPBJACOBISetUnknownGlobalIds                (smootherPc, unknownsPerNode->GetUnknownGlobalId());
            if (error)
	        {
	        	hmgMessageMacro(<<"error in PCHMGPBJACOBISetUnknownGlobalIds");
		        return 1;
	        }
        }
    }

	//Set the number of presmoothing
	PetscInt numberOfPreSmoothing = this ->mHmgInputData ->NumberOfPreSmoothing;

	if(numberOfPreSmoothing <= 0 || numberOfPreSmoothing > 5)
	{
		numberOfPreSmoothing = 3;

		hmgMessageMacro(<<"Number of pre smoothing is invalid so it was reset to : " << numberOfPreSmoothing);
	}

	error = PCMGSetNumberSmoothDown(inputPreconditioner, numberOfPreSmoothing);
	if(error)
	{
		hmgMessageMacro(<<"Could not set the number of pre smoothing.");
	}

	//Set the number of postsmoothing
	PetscInt numberOfPostSmoothing = this ->mHmgInputData ->NumberOfPostSmoothing;

	if (numberOfPostSmoothing <= 0 || numberOfPostSmoothing > 5)
	{
		numberOfPostSmoothing = 3;

		hmgMessageMacro(<<"Number of post smoothing is invalid so it was reset to : " << numberOfPostSmoothing);
	}

	error = PCMGSetNumberSmoothUp(inputPreconditioner, numberOfPostSmoothing);
	if(error)
	{
		hmgMessageMacro(<<"Could not set the number of post smoothing.");
	}

	//NOTE: The rhs vector, the residual and the solution vector do not need to be set.
	//      PCMG will generate them automatically.

	return 0;
}

int hmgSetupPreconditioner::ComputeCoarseMesh(hmgCoarseLevelData & iCoarseLevelData, int iCoarseLevelIndex)
{
	if (this ->mHmgInputData ->WritePerformanceMeasure == WRITE_PERFORMANCE_DETAILED)
	{
		this ->StartIndexCoarsenMesh = this ->Timer.StoreSplitTime();
	}

	//STEP 1: Initialize CoarsenMeshEdges
	if (iCoarseLevelIndex == 0)
	{
		//What is stored in the CoarseLevelData is the initial fine mesh, which is not modified.
		//For the initial fine mesh, the point id matches with the globals ids for the system matrix.
		//For the prepared fine mesh this might no longer be the case is the mesh is quadratic,
		//so a prolongation matrix will need to be generated to go from the initial fine mesh
		//to the prepared fine mesh.
		//
		//The coarsening algorithm needs a mesh with linear elements only.
		this ->CoarsenMeshEdges ->SetInputMesh(this ->InitialFineMesh);

		this ->CoarsenMeshEdges ->SetPrepareAndConvertQuadraticMesh(true);
	}
	else
	{
		this ->CoarsenMeshEdges ->SetInputMesh(this ->CoarseLevelData.GetMesh(iCoarseLevelIndex));

		this ->CoarsenMeshEdges ->SetPrepareAndConvertQuadraticMesh(false);
	}

	//STEP 2: For the hmg case, create the appropriate hmgSelectCoarsePoints and set it to the mesh coarsening class.
	//        for the mis case, the default is used so there is nothing to do.
	this ->CoarsenMeshEdges ->SetCoarseningType(this ->mHmgInputData ->CoarseningType);

	if (this ->mHmgInputData ->CoarseningType == hmg)
	{
		this ->CoarsenMeshEdges ->SetSytemMatrix(this ->CoarseLevelData.GetSystemMatrix(iCoarseLevelIndex));

		this ->CoarsenMeshEdges ->SetUnknownsPerNode(this ->CoarseLevelData.GetUnknownsInformation(iCoarseLevelIndex));
	}

	//STEP 3: Coarsen the mesh
	PetscErrorCode error = this ->CoarsenMeshEdges ->Execute();
	if (error)
	{
		//If at least one coarse level has been generated, then use to build the multigrid preconditioner
		//However, if no level were generated, then recover by specifying a simple PETSc preconditioner
		//such that the solver can continue to operate.
		hmgMessageMacro(<<"Error code : " << error << " occurred while generating the coarse levels");

		if (iCoarseLevelIndex > 0)
		{
			int numberOfLevels = iCoarseLevelIndex + 1;

			hmgMessageMacro(<<"Number of levels that will be used for the multigrid : " << numberOfLevels);

			this ->CoarseLevelData.Resize(numberOfLevels);
		}
		else
		{
			hmgErrorMacro(<<"Adjust the code so it can continue if an error happens.");

			this ->RecoverFromErrorWithSimplePreconditioner("No coarse levels could be generated for the multigrid so a default preconditioner is used.");
			return 1;
		}
	}

	this ->CoarsenMeshEdges ->SetPrepareAndConvertQuadraticMesh(false);

	//STEP 4: Set the coarse mesh to the next level
	this ->CoarseLevelData.SetMesh(iCoarseLevelIndex + 1, this ->CoarsenMeshEdges ->GetOutputMesh());
	HMG_ASSERT(this ->CoarsenMeshEdges ->GetOutputMesh() ->GetReferenceCount() >= 2);

	if (this ->mHmgInputData ->WritePerformanceMeasure == WRITE_PERFORMANCE_DETAILED)
	{
		this ->EndIndexCoarsenMesh = this ->Timer.StoreSplitTime();

		//Increment the time spent coarsening the mesh
		this ->TotalTimeCoarsenMesh += this ->Timer.ComputeSplitTimeDifference(this ->StartIndexCoarsenMesh, this ->EndIndexCoarsenMesh);
	}

	return 0;
}

int hmgSetupPreconditioner::ComputeProlongationOperator(hmgCoarseLevelData & iCoarseLevelData, int iCoarseLevelIndex)
{
	if (this ->mHmgInputData ->WritePerformanceMeasure == WRITE_PERFORMANCE_DETAILED)
	{
		this ->StartIndexProlongationOperator = this ->Timer.StoreSplitTime();
	}

	//STEP 1: Compute the prolongation operator
	hmgProlongationOperator * prolongationOperator = this ->CoarsenMeshEdges ->GetProlongationOperator();

	hmgUnknownsPerNode * unknownsPerNodeFineMesh   = iCoarseLevelData.GetUnknownsInformation(iCoarseLevelIndex);
	hmgUnknownsPerNode * unknownsPerNodeCoarseMesh = iCoarseLevelData.GetUnknownsInformation(iCoarseLevelIndex + 1);

	Mat     prolongationOperatorMatrix = NULL;
	Mat     systemMatrix_A             = iCoarseLevelData.GetSystemMatrix(iCoarseLevelIndex);
#if (PETSC_VERSION_MAJOR == 3)
	const MatType typeA;
#else
	MatType typeA;
#endif

	MatGetType(systemMatrix_A, &typeA);

	int numUnknownsFineMesh  = unknownsPerNodeFineMesh ->GetNumberOfUnknowns();

	int numUnknownsCoarseMesh = unknownsPerNodeCoarseMesh ->GetNumberOfUnknowns();

	prolongationOperator ->ComputeProlongationOperatorMatrix(const_cast<MatType&>(typeA),
			                                                 unknownsPerNodeFineMesh,
			                                                 unknownsPerNodeCoarseMesh,
			                                                 numUnknownsFineMesh,
			                                                 numUnknownsCoarseMesh,
			                                                &prolongationOperatorMatrix);

	//Store it at that level
	iCoarseLevelData.SetProlongationMatrix(iCoarseLevelIndex, prolongationOperatorMatrix);

	if (this ->mHmgInputData ->WritePerformanceMeasure == WRITE_PERFORMANCE_DETAILED)
	{
		this ->StopIndexProlongationOperator = this ->Timer.StoreSplitTime();

		//Increment the time spent coarsening the mesh
		this ->TotalTimeProlongationOperator += this ->Timer.ComputeSplitTimeDifference(this ->StartIndexProlongationOperator, this ->StopIndexProlongationOperator);
	}

	return 0;
}

void hmgSetupPreconditioner::ComputeGalerkingProductForSystemMatrix(hmgCoarseLevelData & iCoarseLevelData, int iCoarseLevelIndex)
{
	Mat       systemMatrix_A            = iCoarseLevelData.GetSystemMatrix(iCoarseLevelIndex);
	Mat       prolongationMatrix_P      = iCoarseLevelData.GetProlongationMatrix(iCoarseLevelIndex);
	Mat       galerkingSystemMatrix_A   = NULL;

	PetscErrorCode error = MatPtAP(systemMatrix_A, prolongationMatrix_P, MAT_INITIAL_MATRIX, 2.4, &galerkingSystemMatrix_A);
	if(error)
	{
		hmgErrorMacro(<<"Computation of the Galerking triple product failed.");
	}

	//Set the system matrix for the next level
	iCoarseLevelData.SetSytemMatrix(iCoarseLevelIndex+1, galerkingSystemMatrix_A);
}

void hmgSetupPreconditioner::InitializeUnknownInformationForCoarseLevel(hmgCoarseLevelData & iCoarseLevelData)
{
	//This is the fine level mesh, so the information concerning the Unknown is just copied ...;
	hmgUnknownsPerNode * newCoarseUnknownsPerNode = new hmgUnknownsPerNode();

	if (this ->mHmgInputData ->NumberOfUnknownsPerMeshPoint != NULL)
	{
		newCoarseUnknownsPerNode ->ShallowCopy(this ->mHmgInputData ->Mesh ->NumberOfPoints,
												this ->mHmgInputData ->NumberOfUnknownsPerMeshPoint,
												this ->mHmgInputData ->FirstIndexGlobalIdsPerMeshPoint,
												this ->mHmgInputData ->NumberOfUnknowns,
												this ->mHmgInputData ->UnknownGlobalIds);
	}
	else
	{
		int numMeshPoints = this ->mHmgInputData ->Mesh ->NumberOfPoints;

		newCoarseUnknownsPerNode ->InitializeWithOneUnkownsPerPoint(numMeshPoints);
	}

	iCoarseLevelData.SetUnknownsInformation(0, newCoarseUnknownsPerNode);

	return;
}

void hmgSetupPreconditioner::PrepareUnknownInformationForCoarseLevel(hmgCoarseLevelData & iCoarseLevelData, int iCoarseLevelIndex)
{
	//STEP 1: Retrieve the information for the unknowns per node
	hmgUnknownsPerNode * unknownsPerNode = iCoarseLevelData.GetUnknownsInformation(iCoarseLevelIndex);
	HMG_ASSERT(unknownsPerNode != NULL);

	//STEP 2: Preallocate the arrays for the unknowns per node for the next level
	int nextCoarseLevel = iCoarseLevelIndex + 1;

	//NOTE: This mesh is always compact (no deleted points)
	hmgUnstructuredGrid * nextCoarseMesh = iCoarseLevelData.GetMesh(nextCoarseLevel);
	HMG_ASSERT(nextCoarseMesh != NULL);
	HMG_ASSERT(nextCoarseMesh ->GetNumberOfDeletedPoints() == 0);

	int numCoarsePoints = nextCoarseMesh ->GetNumberOfPoints();

	hmgProlongationOperator * prolongationOperator = this ->CoarsenMeshEdges ->GetProlongationOperator();

	//NumberOfUnknowns needs to be counted because it may vary for each mesh points
	int fineMeshPointId     = 0;
	int newNumberOfUnknowns = 0;

	for (int coarseMeshPointId = 0; coarseMeshPointId < numCoarsePoints; ++coarseMeshPointId)
	{
		fineMeshPointId      = prolongationOperator ->GetFirstInputPointId(coarseMeshPointId);

		newNumberOfUnknowns += unknownsPerNode ->GetNumberOfUnknownsPerMeshPoint(fineMeshPointId);
	}

	hmgUnknownsPerNode * newCoarseUnknownsPerNode = new hmgUnknownsPerNode();

	newCoarseUnknownsPerNode ->Allocate(numCoarsePoints, newNumberOfUnknowns);

	//STEP 3: Compute and set it
	int numUnknownsAtPoint = -1;

	//TODO: Possibly renumber the unknown global ids on the coarse mesh to have a more compact system
	//      after the prolongation is applied to system on the fine mesh using the triple galerkin product
	int newCoarseUnknownGlobalId = 0;

	for (int coarseMeshPointId = 0; coarseMeshPointId < numCoarsePoints; ++coarseMeshPointId)
	{
		fineMeshPointId      = prolongationOperator ->GetFirstInputPointId(coarseMeshPointId);

		numUnknownsAtPoint = unknownsPerNode ->GetNumberOfUnknownsPerMeshPoint(fineMeshPointId);

		//Set the number of unknowns per node for the coarse mesh
		newCoarseUnknownsPerNode ->InsertNextUnkownsPerMeshPoint(coarseMeshPointId, numUnknownsAtPoint);

		//Set the unknowns
		for (int unknownIndex = 0; unknownIndex < numUnknownsAtPoint; ++unknownIndex)
		{
			newCoarseUnknownsPerNode ->SetUnknownGlobalId(coarseMeshPointId, unknownIndex, newCoarseUnknownGlobalId);
            ++newCoarseUnknownGlobalId;
		}
	}

	iCoarseLevelData.SetUnknownsInformation(nextCoarseLevel, newCoarseUnknownsPerNode);
}

int hmgSetupPreconditioner::GenerateCoarseLevelsAndSetupPreconditioner()
{
	if (this ->CoarsenMeshEdges == NULL)
	{
		this ->CoarsenMeshEdges = new hmgCoarsenMeshEdges;
		this ->ComputeEdgeWeights = new hmgComputeEdgeWeights;
	}

	this ->CoarsenMeshEdges ->Initialize();

	//Set coarsening type
	//mis is the default option so nothing needs to be done in that case
	if (this ->mHmgInputData ->CoarseningType != hmg &&
	    this ->mHmgInputData ->CoarseningType != mis   )
	{
		hmgMessageMacro(<< "Invalid coarsening type so it is reset to mis");
		this ->mHmgInputData ->CoarseningType = mis;
	}

	//NOTE: Fine level is 0 in hmg whereas in PCMG coarse level is 0
	//      It is more practical to use 0 for the fine mesh to resize arrays when the number of levels is dynamically adjusted ...

	PetscErrorCode error = 0;

	//STEP 1: Set the prepared fine mesh in the mesh coarsener
	this ->CoarseLevelData.Initialize();

	//Allocate space for the maximum number of levels and resize after if necessary
	this ->CoarseLevelData.SetNumberOfCoarseLevels(this ->mHmgInputData ->NumberOfLevels);

	//Note: for the coarse level, the mesh is always the initial mesh because the number of points
	//      and the point id numbering matches the one that was used for the assembly of the system matrix
	//      (with the indirection of unknowns per node)
	int fineLevel = 0;
	this ->CoarseLevelData.SetMesh(fineLevel, this ->InitialFineMesh);

	//Prepare the information for the unknowns
	this ->InitializeUnknownInformationForCoarseLevel(this ->CoarseLevelData);

	//Retrieve the system matrix for the fine level
	Mat fineLevelSystemMatrix_A = NULL;

	error = KSPGetOperators(this ->mHmgInputData ->Ksp, &fineLevelSystemMatrix_A, PETSC_NULL, PETSC_NULL);
	if (error)
	{
		hmgErrorMacro(<<"Fatal error: the system matrix for the fine level could not be retrieved.");
		return 1;
	}

	//Set the fine mesh before it was prepared because this is the one that corresponds to the
	//assembled system (the prepared fine mesh can have fewer degrees of freedom if it was
	//converted from a quadratic to a linear mesh)
	//Set the system matrix from the KSP that comes from the solver int the coarse level data

	this ->CoarseLevelData.SetSytemMatrix(fineLevel, fineLevelSystemMatrix_A);

	//STEP 2: Generate coarse levels one by one and for each levels
	//NOTE: This will need to be modified for quadratic meshes because the preparation process
	//      removes points that are on edges.
	//TODO: The use of a direct solver is forced by setting this Boolean to true. Should it be changed?
	bool useDirectSolverOnCoarsestLevel = true;

	for (int level = 0; level < this ->mHmgInputData ->NumberOfLevels-1; ++level)
	{
		//STEP 2.1: Generate the next coarse level and update the input to ouptut point id mapping
		this ->ComputeCoarseMesh(this ->CoarseLevelData, level);

		//STEP 2.2: Transfer the unknowns per node from the current mesh to the next coarse mesh
		this ->PrepareUnknownInformationForCoarseLevel(this ->CoarseLevelData, level);

		//STEP 2.3: Compute the prolongation operator
		this ->ComputeProlongationOperator(this ->CoarseLevelData, level);

		//STEP 2.4: Compute the galerkin product triple product to bring the matrix system A from the current
		//          level to the new coarse level
		//
		// NOTE: The restriction operator is not applied to the rhs b vector because PCMG always handles it
		//       whereas the option of the galerkin product can be turned on or off.
		//       (See PCMGACycle_Private(PC_MG **mg) in smg.c)
		this ->ComputeGalerkingProductForSystemMatrix(this ->CoarseLevelData, level);

		//STEP 2.5: If the number of points in the coarse level that was generated is below the maximum,
		//          then stop generating new coarse levels.
		if(this ->CoarsenMeshEdges ->GetOutputMesh() ->GetNumberOfPoints() < this ->mHmgInputData ->MinNumberOfPointsForCoarsestMesh)
		{
			useDirectSolverOnCoarsestLevel = true;

			this ->CoarseLevelData.Resize(level+2);
			hmgMessageMacro(<<"Maximum number of points for the coarsest level has been reach before the generating the maximum number of levels.");
			break;
		}

		//STEP 2.6: If the number of collapsed edges is too small,
		//          then stop generating new coarse levels.
		if(this ->CoarsenMeshEdges ->IsCollapseProcessStalled() == true)
		{
			this ->CoarseLevelData.Resize(level+2);
			hmgMessageMacro(<<"Number of collapsed edges is too small ; stop the collapse process.");
			break;
		}
	}

	//No longer needed so free memory
    delete this ->CoarsenMeshEdges;
	this ->CoarsenMeshEdges = NULL;

	delete this ->ComputeEdgeWeights;
	this ->ComputeEdgeWeights = NULL;

	//STEP 3: Set the number of levels in PCMG now that the actual number of levels is known
	int numberOfCoarseLevels = this ->CoarseLevelData.GetNumberOfCoarseLevels();

	error = this ->PreparePreconditionnerToReceiveCoarseLevels(numberOfCoarseLevels, useDirectSolverOnCoarsestLevel);
	if(error)
	{
		hmgErrorMacro(<<"Could not initialize PCMG preconditioner.");

		this ->RecoverFromErrorWithSimplePreconditioner("Could not initialize PCMG preconditioner in hmg so a default preconditioner is used.");
		return 1;
	}

	//STEP 4: Set all the prolongation operators for each coarse levels except the coarsest level
	//        The right hand side vector (b), the solution vector x and the residual vectors are handle
	//        automatically by PCMG.
	Mat            prolongationMatrix_P = NULL;
	PC             inputPreconditioner = NULL;

	error = KSPGetPC(this ->mHmgInputData ->Ksp, &inputPreconditioner);
	if(error)
	{
		hmgErrorMacro(<<"Could not retrieve preconditioner ... fatal error.");
		return 1;
	}

	//NOTE: For petsc 0 is the coarsest level whereas it is the finest level for hmg
	int petscCoarseLevel;
	for (int level = 0; level < numberOfCoarseLevels-1; ++level)
	{
		prolongationMatrix_P = this ->CoarseLevelData.GetProlongationMatrix(level);
		HMG_ASSERT(prolongationMatrix_P != NULL);

		petscCoarseLevel = numberOfCoarseLevels -1 - level;

		error = PCMGSetInterpolation(inputPreconditioner, petscCoarseLevel, prolongationMatrix_P);
		if (error)
		{
			hmgErrorMacro(<<"Could not set prolongation matrix in hmg.");

			this ->RecoverFromErrorWithSimplePreconditioner("Could not set prolongation matrix in hmg so a default preconditioner is used.");
			return 1;
		}
	}

	//STEP 5: Set the system matrix A for each level including the coarsest
	KSP smootherKsp = NULL;
	Mat systemMatrix_A = NULL;

	// Check if level should start at 1 to avoid setting the system matrix on the fine level
    for (int level = 0; level < this ->CoarseLevelData.GetNumberOfCoarseLevels(); ++level)
	{
		//PCMGGetSmoother: Retrieve the KSP for that level and use KSPSetOperators to set the matrix A
		petscCoarseLevel = numberOfCoarseLevels -1 - level;

		error = PCMGGetSmoother(inputPreconditioner, petscCoarseLevel, &smootherKsp);
		HMG_ASSERT(error == 0);

		systemMatrix_A = this ->CoarseLevelData.GetSystemMatrix(level);
		HMG_ASSERT(systemMatrix_A != NULL);

		// On the coarse level, we want to use MUMPS as direct solver ; so the matrix is converted to the required format
		if (level == this ->CoarseLevelData.GetNumberOfCoarseLevels()-1)
		{
			error = MatConvert(systemMatrix_A, MATAIJMUMPS, MAT_REUSE_MATRIX, &systemMatrix_A);
//			error = MatConvert(systemMatrix_A, MATSUPERLU_DIST, MAT_REUSE_MATRIX, &systemMatrix_A);
//			error = MatConvert(systemMatrix_A, MATSUPERLU, MAT_REUSE_MATRIX, &systemMatrix_A);
			HMG_ASSERT(error == 0);
		}

		error = KSPSetOperators(smootherKsp, systemMatrix_A, systemMatrix_A, SAME_PRECONDITIONER);
		HMG_ASSERT(error == 0);
	}

	return 0;
}

void hmgSetupPreconditioner::RecoverFromErrorWithSimplePreconditioner(const char * iErrorMessage)
{
	//STEP 1: Prepare a simple preconditioner so that the solver can run even if prepare PCMG was not successful
	//
	PC inputPreconditioner;

	PetscErrorCode error = KSPGetPC(this ->mHmgInputData ->Ksp, &inputPreconditioner);
	if(error)
	{
		hmgErrorMacro(<<"Could not retrieve the preconditioner from the KSP in hmg ... fatal error.");
		return;
	}

	error = PCSetType(inputPreconditioner, PCILU);
	if(error)
	{
		hmgErrorMacro(<<"Could not setup fall back preconditioner from the KSP in hmg ... fatal error.");
		return;
	}

	//STEP 2: Print error message for future correction of the problem
	hmgMessageMacro(<<"Major problem in hmg ... a fall back PCILU preconditioner is used only to continue the computation (no longer multigrid)");
}

void hmgSetupPreconditioner::VisualizeCoarseLevelsMeshes()
{
	hmgUnstructuredGrid * mesh = NULL;
	hmgMeshViewer         meshViewer;

	meshViewer.SetCellOpacity(1.0);

	std::string messageString;
	std::string numberLevelString;
	for (int level = 0; level < this ->CoarseLevelData.GetNumberOfCoarseLevels(); ++level)
	{
		mesh = this ->CoarseLevelData.GetMesh(level);
		if(mesh)
		{
			meshViewer.Initialize(mesh);

			//Coarse meshes are always compact ... so first point is there ...
			messageString = "Coarse Mesh Level";
			meshViewer.ConvertIntToString(level, numberLevelString);
			messageString += numberLevelString;
			messageString += "_";
			meshViewer.ConvertIntToString(this ->CoarseLevelData.GetNumberOfCoarseLevels()-1, numberLevelString);
			messageString += numberLevelString;

			meshViewer.DrawTextAtPoint(0, messageString.c_str(), HMG_GREEN);
			meshViewer.DrawMesh();
			meshViewer.OpenWindow();
			meshViewer.Clear();
		}
	}
}

#ifdef HMG_MED_IO
void hmgSetupPreconditioner::WriteCoarseLevelsMeshes()
{
	cout << "Writing coarse meshes in MED format." << endl;

	hmgUnstructuredGrid * mesh = NULL;
	hmgMeshIO             meshIO;
	std::stringstream     fileNameStream;
	std::string           fileName;
	int                   numLevels = this ->CoarseLevelData.GetNumberOfCoarseLevels();

	for (int level = 0; level < numLevels; ++level)
	{
		mesh = this ->CoarseLevelData.GetMesh(level);
		if (mesh)
		{
			//Coarse meshes are always compact ... so first point is there ...
			fileNameStream.str("");
			fileNameStream << "Coarse_Mesh_Level_" << level << "_of_" << numLevels << ".med";
			fileName = fileNameStream.str();

			cout << "Writing mesh level : " << level << " named " << mesh ->GetMeshName() << " in file " << fileName << endl;

			if(meshIO.WriteMeshMED(fileName, mesh) == false)
			{
				hmgMessageMacro(<<"Could not write the coarse level meshes");
				break;
			}
		}
	}
}
#endif

void hmgSetupPreconditioner::WriteCoarseLevelsMeshesQuality()
{
	hmgUnstructuredGrid * mesh = NULL;
	double                minQuality;
	double                maxQuality;
	double                averageQuality;
	hmgCellQuality        cellQuality;

	std::string fileName = this ->mHmgInputData ->Mesh ->MeshName;
	fileName += "_QualityStats.txt";

	std::ofstream outputFile;

	outputFile << setiosflags(ios::left);
	outputFile << setiosflags(ios::fixed);
	outputFile << setiosflags(ios::showpoint);

	outputFile.open(fileName.c_str());
	outputFile << "HMG Mesh Quality Statistics" << endl;

	outputFile
	<< setw(10) << "ElemType"
	<< setw(10) << "NumPoints"
	<< setw(10) << "NumElems"
	<< setw(10) << "Level"
	<< setw(10) << "MinQ"
	<< setw(10) << "MaxQ"
	<< setw(10) << "AvgQ"   << endl;

	int numPoints;
	int numCellsOfTypeFound;
	for (int level = 0; level < this ->CoarseLevelData.GetNumberOfCoarseLevels(); ++level)
	{
		mesh = this ->CoarseLevelData.GetMesh(level);

		//Meshes are compacted so no deleted point exist ...
		numPoints = mesh ->GetNumberOfPoints();

		cellQuality.Initialize(mesh);

		minQuality     = 0.0;
		maxQuality     = 0.0;
		averageQuality = 0.0;

		numCellsOfTypeFound = cellQuality.ComputeMeshQualityStatistics(VTK_TRIANGLE, minQuality, maxQuality, averageQuality);
		outputFile
		<< setw(10) << "Triangle"
		<< setw(10) << numPoints
		<< setw(10) << numCellsOfTypeFound
		<< setw(10) << level
		<< setw(10) << minQuality
		<< setw(10) << maxQuality
		<< setw(10) << averageQuality << endl;

		numCellsOfTypeFound = cellQuality.ComputeMeshQualityStatistics(VTK_TETRA, minQuality, maxQuality, averageQuality);
		outputFile
		<< setw(10) << "Tetra"
		<< setw(10) << numPoints
		<< setw(10) << numCellsOfTypeFound
		<< setw(10) << level
		<< setw(10) << minQuality
		<< setw(10) << maxQuality
		<< setw(10) << averageQuality
		<< endl;
	}

	outputFile << endl;

	outputFile.close();
}

void hmgSetupPreconditioner::WriteCoarseLevelsMatricies()
{
	//typedef enum {WRITE_MATRICIES_OFF=0, WRITE_MATRICIES_ASCII_MATLAB=1, WRITE_MATRICIES_ASCII_DENSE=2} hmgWriteCoarseMatricies;
	Mat                   systemMatrix_A = NULL;
	std::string           extension;

	//STEP 1: Prepare the viewer
	PetscViewer matViewer = NULL;

	PetscErrorCode error = PetscViewerCreate(PETSC_COMM_WORLD, &matViewer);
	if(error)
	{
		hmgMessageMacro(<<"Could not create a petsc viewer to write the matrix.");
		return;
	}

	if (this ->mHmgInputData ->WriteCoarseMatricies == WRITE_MATRICIES_ASCII_MATLAB)
	{
		error = PetscViewerSetType(matViewer, PETSC_VIEWER_MATLAB);
		extension = ".matlab";
	}
	else if (this ->mHmgInputData ->WriteCoarseMatricies == WRITE_MATRICIES_ASCII_DENSE)
	{
		error = PetscViewerSetType(matViewer, PETSC_VIEWER_ASCII);
		extension = ".ascii";
	}

	HMG_ASSERT(error == 0);

	//STEP 2: Write the matricies
	std::stringstream     fileNameStream;
	std::string           fileName;
	int                   numLevels = this ->CoarseLevelData.GetNumberOfCoarseLevels();

	for (int level = 0; level < numLevels; ++level)
	{
		systemMatrix_A = this ->CoarseLevelData.GetSystemMatrix(level);
		if (systemMatrix_A)
		{
			//Coarse meshes are always compact ... so first point is there ...
			fileNameStream.str("");
			fileNameStream << "Coarse_Matrix_Level_" << level << "_of_" << numLevels << extension;
			fileName = fileNameStream.str();

			PetscViewerFileSetName(matViewer, fileName.c_str());

			error = MatView(systemMatrix_A, matViewer);
			if(error)
			{
				hmgMessageMacro(<<"Could not write matrix for debugging.");
			}
			else
			{
				hmgMessageMacro(<<"Wrote matrix in file name : " << fileName << endl);
			}
		}
	}

	PetscViewerDestroy(matViewer);
}

void hmgSetupPreconditioner::WritePerformanceMeasures()
{
	//Print basic timing
	double totalSetupTime = this ->Timer.GetTotalTime();

	std::string fileName = this ->mHmgInputData ->Mesh ->MeshName;
	fileName += "_Perfo.log";

	std::ofstream outputFile;

	outputFile << setiosflags(ios::left);
	outputFile << setiosflags(ios::fixed);
	outputFile << setiosflags(ios::showpoint);

	outputFile.open(fileName.c_str());
	outputFile << "HMG Performance Measures" << endl << endl;

	outputFile << "Total time (s) to setup hmg preconditioner : " << totalSetupTime << endl << endl;

	//Print detailed timing if option is on
	if(this ->mHmgInputData ->WritePerformanceMeasure == WRITE_PERFORMANCE_DETAILED && totalSetupTime > 0.0)
	{
		double percentageCoarsenMesh     = this ->TotalTimeCoarsenMesh          / totalSetupTime * 100.0;
		double percentageProlongation    = this ->TotalTimeProlongationOperator / totalSetupTime * 100.0;
		double percentageOthers          = 100.0 - percentageCoarsenMesh - percentageProlongation;
		percentageOthers = HMG_MIN(100.0, percentageOthers);

		double totalTimeOthers           = totalSetupTime - this ->TotalTimeCoarsenMesh - this ->TotalTimeProlongationOperator;
		totalTimeOthers = HMG_ABS(totalTimeOthers);

		outputFile << setw(20) << "Operation"           << setw(10) << "time (s)" << setw(10) << "percentage (%)" << endl;
		outputFile << setw(20) << "Coarsening meshes :" << setw(10) << this ->TotalTimeCoarsenMesh          << setw(10) << percentageCoarsenMesh     << endl;
		outputFile << setw(20) << "Prolongation op.  :" << setw(10) << this ->TotalTimeProlongationOperator << setw(10) << percentageProlongation    << endl;
		outputFile << setw(20) << "Others            :" << setw(10) << totalTimeOthers                      << setw(10) << percentageOthers          << endl;
	}

	outputFile << endl;

	outputFile.close();
}

int hmgSetupPreconditioner::Execute()
{
	int error = 0;

	if(this ->mHmgInputData == NULL)
	{
		hmgErrorMacro(<<"No input data was set for hmg");
		return 1;
	}

	if(this ->mHmgInputData ->Mesh == NULL)
	{
		hmgErrorMacro(<<"Input data has no mesh for hmg");
		return 1;
	}

	//STEP 1: Convert the input mesh into a linear mesh and prepare its topology to make it usuable by the
	//        coarsening algorithms used in hmg to generate the coarse levels.
	if(this ->mHmgInputData ->WritePerformanceMeasure != WRITE_PERFORMANCE_OFF)
	{
		this ->StartIndexCoarsenMesh          = 0;
		this ->EndIndexCoarsenMesh            = 0;
		this ->TotalTimeCoarsenMesh           = 0.0;

		this ->StartIndexProlongationOperator = 0;
		this ->StopIndexProlongationOperator  = 0;
		this ->TotalTimeProlongationOperator  = 0.0;

		this ->Timer.Start();
	}

	error = this ->ConvertAndPrepareFineMesh();
	if(error)
	{
		this ->RecoverFromErrorWithSimplePreconditioner("hmg setup failed to convert and prepare the initial mesh, so a simple preconditionner will be used instead.");
		return error;
	}

	//STEP 2: Generate the coarse levels and prepare the PCMG preconditioner:
	// 1) Generate the meshes for all coarse levels
	// 2) Compute the restriction operators
	// 3) Use the restriction operators to compute the system matrix A and the right
	//        hand side vector b for each levels.
	// 4) Set all that information into the PCMG to be ready for execution.
	error = this ->GenerateCoarseLevelsAndSetupPreconditioner();

	if(error)
	{
		this ->RecoverFromErrorWithSimplePreconditioner("hmg setup failed to generate the coarse levels, so a simple preconditionner will be used instead.");
		return error;
	}

	//STEP 4: Execute various debugging options
	if (this ->mHmgInputData ->VisualizeCoarseMeshes == VISU_ON)
	{
		this ->VisualizeCoarseLevelsMeshes();
	}

#ifdef HMG_MED_IO
	if(this ->mHmgInputData ->WriteCoarseMeshesMED != WRITE_MESHES_MED_OFF)
	{
		this ->WriteCoarseLevelsMeshes();
	}
#endif

	if(this ->mHmgInputData ->WriteCoarseMatricies != WRITE_MATRICIES_OFF)
	{
		this ->WriteCoarseLevelsMatricies();
	}

	if(this ->mHmgInputData ->WriteCoarseMeshesQuality == WRITE_MESHES_QUALITY_ON)
	{
		this ->WriteCoarseLevelsMeshesQuality();
	}

	if(this ->mHmgInputData ->WritePerformanceMeasure != WRITE_PERFORMANCE_OFF)
	{
		this ->Timer.Stop();
		this ->WritePerformanceMeasures();
	}

	return error;
}

//==============================================================================================
//These are private methods to be called by the hmgExternalAPI
//They are implemented within the C++ file to allow calling C++ from within the c functions
//whereas the functions in hmgExternalAPI is purely in c.

//Create the preconditioner object
#ifdef __cplusplus
extern "C"
#endif
int hmgCreatePreconditionerPrivate(hmgInputDataPointer iHmgInputData)
{
	HMG_ASSERT(iHmgInputData != NULL);
	HMG_ASSERT(iHmgInputData->_PointerHMGSetupPreconditioner == NULL);

	iHmgInputData->_PointerHMGSetupPreconditioner = new hmgSetupPreconditioner(iHmgInputData);

	return 0;
}

//Pass some options and then create the preconditioner
#ifdef __cplusplus
extern "C"
#endif
int hmgSetupPreconditionerPrivate(hmgInputDataPointer iHmgInputData)
{
	HMG_ASSERT(iHmgInputData != NULL);

	if(iHmgInputData->_PointerHMGSetupPreconditioner == NULL)
	{
		SETERRQ(1, "Must create preconditioner before setup.");
	}

	hmgSetupPreconditioner * setupPreconditioner = (hmgSetupPreconditioner *) iHmgInputData->_PointerHMGSetupPreconditioner;

	int error = setupPreconditioner->Execute();

	if(error)
	{
		SETERRQ(error, "Error executing the precondtioner.");
	}

	return error;
}

//Free the preconditioner object, but not iHmgInputData since this is done from the external interface
#ifdef __cplusplus
extern "C"
#endif
int hmgDestroyPreconditionerPrivate(hmgInputDataPointer iHmgInputData)
{
	HMG_ASSERT(iHmgInputData != NULL);

	if(iHmgInputData ->_PointerHMGSetupPreconditioner != NULL)
	{
		delete (hmgSetupPreconditioner*) iHmgInputData->_PointerHMGSetupPreconditioner;
		iHmgInputData ->_PointerHMGSetupPreconditioner = NULL;
	}

	return 0;
}
