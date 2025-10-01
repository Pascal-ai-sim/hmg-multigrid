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
// C++ Interface: testProlongationOperator
//

#include "testProlongationOperator.h"

#include "hmgProlongationOperator.h"
#include "hmgMeshIO.h"
#include "hmgUnstructuredGrid.h"
#include "hmgUnknownsPerNode.h"

testProlongationOperator::testProlongationOperator():hmgUnitTest()
{
	this ->SetTestName("testProlongationOperator");

	this ->CoarseMesh         = hmgUnstructuredGrid::New();
	this ->FineMesh           = hmgUnstructuredGrid::New();
	this ->CoarseSystemMatrix = NULL;
	this ->FineSystemMatrix   = NULL;
	this ->FileViewer         = NULL;
	this ->ProlongationMatrix = NULL;
	this ->CoarseSystemMatrixGalerkin = NULL;
}

testProlongationOperator::~testProlongationOperator()
{
	if(this ->CoarseMesh)
	{
		this ->CoarseMesh ->Delete();
		this ->CoarseMesh = NULL;
	}

	if(this ->FineMesh)
	{
		this ->FineMesh ->Delete();
		this ->FineMesh  = NULL;
	}

	if(this ->CoarseSystemMatrix)
	{
		MatDestroy(this ->CoarseSystemMatrix);
		this ->CoarseSystemMatrix = NULL;
	}

	if(this ->FineSystemMatrix)
	{
		MatDestroy(this ->FineSystemMatrix);
		this ->FineSystemMatrix = NULL;
	}

	if(this ->FileViewer)
	{
		PetscViewerDestroy(this ->FileViewer);
		this ->FileViewer = NULL;
	}

	if(this ->ProlongationMatrix)
	{
		MatDestroy(this ->ProlongationMatrix);
		this ->ProlongationMatrix = NULL;
	}

	if(this ->CoarseSystemMatrixGalerkin)
	{
		MatDestroy(this ->CoarseSystemMatrixGalerkin);
		this ->CoarseSystemMatrixGalerkin = NULL;
	}
}

int testProlongationOperator::ReadMeshesAndMatricies(std::string & iCoarseMeshFileName, std::string & iCoarseMatrixFileName,
                                                     std::string & iFineMeshFileName, std::string & iFineMatrixFileName)
{
	hmgMeshIO meshIO;

#ifdef HMG_MED_IO
	if (meshIO.ReadMeshMED(iCoarseMeshFileName, 0, this ->CoarseMesh) == false)
	{
		hmgErrorMacro(<<"Could not read coarse mesh for prolongation test.");
		return 1;
	}

	//Read fine mesh
	if (meshIO.ReadMeshMED(iFineMeshFileName, 0, this ->FineMesh) == false)
	{
		hmgErrorMacro(<<"Could not read fine mesh for prolongation test.");
		return 1;
	}

	//Read coarse matrix
	PetscErrorCode error = PetscViewerBinaryOpen(PETSC_COMM_WORLD, iCoarseMatrixFileName.c_str(), FILE_MODE_READ, &this ->FileViewer);

	error = MatLoad(this ->FileViewer, MATSEQAIJ, &this ->CoarseSystemMatrix);
	if (error)
	{
		hmgErrorMacro(<<"Could not load coarse system matrix.");
		return 1;
	}

	PetscViewerDestroy(this ->FileViewer);
	this ->FileViewer = NULL;

	//Read fine matrix
	error = PetscViewerBinaryOpen(PETSC_COMM_WORLD, iFineMatrixFileName.c_str(), FILE_MODE_READ, &this ->FileViewer);

	error = MatLoad(this ->FileViewer, MATSEQAIJ, &this ->FineSystemMatrix);
	if (error)
	{
		hmgErrorMacro(<<"Could not load coarse system matrix.");
		return 1;
	}

	return 0;
#else
	hmgErrorMacro(<<"hmg must be compiled with MED support to read meshes");
	return 1;
#endif
}

int testProlongationOperator::RunTestEdgeNodes()
{
	//TEST 1:
	//Coarse mesh:          Test_Prolongement_HMG_Coarse.med
	//Fine   mesh:          Test_Prolongement_HMG_Fine_Edge_Nodes.med
	//Coarse system matrix: Test_Prolongement_HMG_Matrix_Coarse.matbin
	//Fine   system matrix: Test_Prolongement_HMG_Matrix_Fine_Edge_Nodes.matbin

	//Read files
	std::string coarseMeshFileName    = this ->FileInputDirectory;
	coarseMeshFileName               += "Test_Prolongement_HMG_Coarse.med";

	std::string coarseMatrixFileName  = this ->FileInputDirectory;
	coarseMatrixFileName             += "Test_Prolongement_HMG_Matrix_Coarse.matbin";

	std::string fineMeshFileName      = this ->FileInputDirectory;
	fineMeshFileName                 += "Test_Prolongement_HMG_Fine_Edge_Nodes.med";

	std::string fineMatrixFileName    = this ->FileInputDirectory;
	fineMatrixFileName               += "Test_Prolongement_HMG_Matrix_Fine_Edge_Nodes.matbin";

	if(this ->ReadMeshesAndMatricies(coarseMeshFileName, coarseMatrixFileName, fineMeshFileName, fineMatrixFileName))
	{
		hmgErrorMacro(<<"Could not read meshes and matrices in test for prolongation operator.");
		return 1;
	}

	//NOTE: Since the mesh was read back rather than coarsened, the deletion of nodes must be simulated ...
	int numInputPoints  = this ->FineMesh   ->GetNumberOfPoints();
	int numOutputPoints = this ->CoarseMesh ->GetNumberOfPoints();

	hmgCoords coordsNull;
	HMG_VZERO(coordsNull, 3);
	vtkIdList * linksPointIds = vtkIdList::New();
	linksPointIds ->Allocate(1);
	linksPointIds ->SetNumberOfIds(0);

	for (int pointId = numOutputPoints; pointId < numInputPoints; ++pointId)
	{
		this ->CoarseMesh ->InsertNextLinkedPoint(coordsNull, 0, linksPointIds);
	}

	linksPointIds ->Delete();

	//Compute prolongation matrix
	hmgProlongationOperator prolongationOperator;

	prolongationOperator.Initialize(this ->FineMesh, this ->CoarseMesh);

	//Indicate to the prolongation operator which points have been deleted from the fine mesh to form the coarse mesh
	//Point ids from 5 to 12 inclusively
	hmgArray<int, 13> closePointIds;
	HMG_VZERO(closePointIds, 13);
	closePointIds[5]  = 0;
	closePointIds[6]  = 0;
	closePointIds[7]  = 1;
	closePointIds[8]  = 3;
	closePointIds[9]  = 1;
	closePointIds[10] = 4;
	closePointIds[11] = 4;
	closePointIds[12] = 4;

	//Simulate deleting points
	for (int finePointId = 5; finePointId < 13; ++finePointId)
	{
		this ->CoarseMesh ->DeletePoint(finePointId);
		prolongationOperator.UpdateInputToOutputPointMapping(finePointId, closePointIds[finePointId]);
	}

	//Create a default unknowns per node
	hmgUnknownsPerNode inputUnknownsPerNode, outputUnknownsPerNode;
	inputUnknownsPerNode. InitializeWithOneUnkownsPerPoint(numInputPoints);
	outputUnknownsPerNode.InitializeWithOneUnkownsPerPoint(numInputPoints);

	if(prolongationOperator.ComputeProlongationOperatorMatrix("seqaij", &inputUnknownsPerNode,&outputUnknownsPerNode,
	                                                          numInputPoints, numOutputPoints,
	                                                          &this ->ProlongationMatrix) != 0)
	{
		hmgErrorMacro(<<"Computation of prolongation matrix failed.");
		return 1;
	}

	//Compare with expected values
	const int numRows = 13;
	const int numCols = 5;
	double expectedProlongationMatrix[numRows][numCols] =
	{
	 {1.0, 0.0, 0.0, 0.0, 0.0},
	 {0.0, 1.0, 0.0, 0.0, 0.0},
	 {0.0, 0.0, 1.0, 0.0, 0.0},
	 {0.0, 0.0, 0.0, 1.0, 0.0},
	 {0.0, 0.0, 0.0, 0.0, 1.0},
	 {0.5, 0.0, 0.5, 0.0, 0.0},
	 {0.5, 0.5, 0.0, 0.0, 0.0},
	 {0.0, 0.5, 0.5, 0.0, 0.0},
	 {0.5, 0.0, 0.0, 0.5, 0.0},
	 {0.0, 0.5, 0.0, 0.5, 0.0},
	 {0.0, 0.0, 0.5, 0.0, 0.5},
	 {0.5, 0.0, 0.0, 0.0, 0.5},
	 {0.0, 0.5, 0.0, 0.0, 0.5}
	};

	PetscScalar prolongationValue;
	PetscScalar expectedValue;

	for (int row = 0; row < numRows; ++row)
	{
	    for (int col = 0; col <numCols; ++col)
		{
			MatGetValues(this ->ProlongationMatrix, 1, &row, 1, &col, &prolongationValue);

			expectedValue = expectedProlongationMatrix[row][col];

			if(!HMG_SAME_TOL(prolongationValue, expectedValue, 0.001))
			{
				hmgErrorMacro(<<"An entry in the prolongation matrix is wrong.");
				return 1;
			}
		}
	}

	//Compute the system matrix on the coarse level with the Galerkin triple product and compute to see
	//if the appropriate system matrix is recovered.
	if(this ->CoarseSystemMatrixGalerkin)
	{
		MatDestroy(this ->CoarseSystemMatrixGalerkin);
		this ->CoarseSystemMatrixGalerkin = NULL;
	}

	PetscErrorCode error = MatCreateSeqAIJ(PETSC_COMM_WORLD, numRows, numCols, 5, PETSC_NULL, &this ->CoarseSystemMatrixGalerkin);
	if(error)
	{
		hmgErrorMacro(<<"Could not allocate matrix for prolongation operator test.");
		return 1;
	}

	error = MatPtAP(this ->FineSystemMatrix, this ->ProlongationMatrix, MAT_INITIAL_MATRIX, 1.0, &this ->CoarseSystemMatrixGalerkin);
	if(error)
	{
		hmgErrorMacro(<<"Error computing galerking product.");
		return 1;
	}

#if 1
	cout << "CoarseSystemMatrix : " << endl;

	MatView(this ->CoarseSystemMatrix, 	PETSC_VIEWER_STDOUT_WORLD);

	cout << "CoarseSystemMatrixGalerkin : " << endl;
	MatView(this ->CoarseSystemMatrixGalerkin, 	PETSC_VIEWER_STDOUT_WORLD);

#endif

	PetscScalar A_valueGalerking;
	PetscScalar A_value;
	for (int row = 0; row < numCols; ++row)
	{
	 for (int col = 0; col <numCols; ++col)
		{
			MatGetValues(this ->CoarseSystemMatrix, 1, &row, 1, &col, &A_value);
			MatGetValues(this ->CoarseSystemMatrixGalerkin, 1, &row, 1, &col, &A_valueGalerking);

			if(!HMG_SAME_TOL(A_value, A_valueGalerking, 0.001))
			{
				hmgErrorMacro(<<"An entry in the system matrix for the coarse level computed with the Galerking triple product is wrong.");
				return 1;
			}
		}
	}

	return 0;
}

int testProlongationOperator::RunTestInternalNodes()
{
	//TEST 2:
	//Coarse mesh:          Test_Prolongement_HMG_Coarse.med
	//Fine   mesh:          Test_Prolongement_HMG_Fine_Internal_Nodes.med
	//Coarse system matrix: Test_Prolongement_HMG_Matrix_Coarse.matbin
	//Fine   system matrix: Test_Prolongement_HMG_Matrix_Fine_Internal_Nodes.matbin

	//Read files
	std::string coarseMeshFileName = this ->FileInputDirectory;
	coarseMeshFileName += "Test_Prolongement_HMG_Coarse.med";

	std::string coarseMatrixFileName = this ->FileInputDirectory;
	coarseMatrixFileName += "Test_Prolongement_HMG_Matrix_Coarse.matbin";

	std::string fineMeshFileName = this ->FileInputDirectory;
	fineMeshFileName += "Test_Prolongement_HMG_Fine_Internal_Nodes.med";

	std::string fineMatrixFileName = this ->FileInputDirectory;
	fineMatrixFileName += "Test_Prolongement_HMG_Matrix_Fine_Internal_Nodes.matbin";

	if (this ->ReadMeshesAndMatricies(coarseMeshFileName, coarseMatrixFileName, fineMeshFileName, fineMatrixFileName))
	{
		hmgErrorMacro(<<"Could not read meshes and matrices in test for prolongation operator.");
		return 1;
	}

	//NOTE: Since the mesh was read back rather than coarsened, the deletion of nodes must be simulated ...
	int numInputPoints = this ->FineMesh ->GetNumberOfPoints();
	int numOutputPoints = this ->CoarseMesh ->GetNumberOfPoints();

	hmgCoords coordsNull;
	HMG_VZERO(coordsNull, 3);
	vtkIdList * linksPointIds = vtkIdList::New();
	linksPointIds ->Allocate(1);
	linksPointIds ->SetNumberOfIds(0);

	for (int pointId = numOutputPoints; pointId < numInputPoints; ++pointId)
	{
		this ->CoarseMesh ->InsertNextLinkedPoint(coordsNull, 0, linksPointIds);
	}

	linksPointIds ->Delete();

	//Compute prolongation matrix
	hmgProlongationOperator prolongationOperator;

	prolongationOperator.Initialize(this ->FineMesh, this ->CoarseMesh);

	//Indicate to the prolongation operator which points have been deleted from the fine mesh to form the coarse mesh
	//Point ids from 5 to 7 inclusively
	hmgArray<int, 14> closePointIds;
	HMG_VZERO(closePointIds, 14);
	closePointIds[5] = 0;
	closePointIds[6] = 0;

	//Simulate deleting points
	for (int finePointId = 5; finePointId < 13; ++finePointId)
	{
		this ->CoarseMesh ->DeletePoint(finePointId);
		prolongationOperator.UpdateInputToOutputPointMapping(finePointId, closePointIds[finePointId]);
	}

	hmgUnknownsPerNode inputUnknownsPerNode, outputUnknownsPerNode;
	inputUnknownsPerNode.InitializeWithOneUnkownsPerPoint(numInputPoints);
	outputUnknownsPerNode.InitializeWithOneUnkownsPerPoint(numInputPoints);

	if (prolongationOperator.ComputeProlongationOperatorMatrix(MATSEQMAIJ, &inputUnknownsPerNode, &outputUnknownsPerNode, numInputPoints,
																numOutputPoints, &this ->ProlongationMatrix) == false)
	{
		hmgErrorMacro(<<"Computation of prolongation matrix failed.");
		return 1;
	}

	//Compare with expected values
	const int numRows = 7;
	const int numCols = 5;
	double expectedProlongationMatrix[numRows][numCols] =
	{
		{	1.0,     0.0,     0.0,  0.0,     0.0},
		{	0.0,     1.0,     0.0,  0.0,     0.0},
		{	0.0,     0.0,     1.0,  0.0,     0.0},
		{	0.0,     0.0,     0.0,  1.0,     0.0},
		{	0.0,     0.0,     0.0,  0.0,     1.0},
		{	0.25,    0.25,    0.25, 0.0,     0.25},
		{	1.0/3.0, 1.0/3.0, 0.0,  1.0/3.0, 0.0}
	};

	PetscScalar prolongationValue;
	PetscScalar expectedValue;

	for (int row = 0; row < numRows; ++row)
	{
		for (int col = 0; col <numCols; ++col)
		{
			MatGetValues(this ->ProlongationMatrix, 1, &row, 1, &col, &prolongationValue);

			expectedValue = expectedProlongationMatrix[row][col];

			if(!HMG_SAME_TOL(prolongationValue, expectedValue, 0.001))
			{
				hmgErrorMacro(<<"An entry in the prolongation matrix is wrong.");
				return 1;
			}
		}
	}

	//Compute the system matrix on the coarse level with the Galerkin triple product and compute to see
	//if the appropriate system matrix is recovered.
	if(this ->CoarseSystemMatrixGalerkin)
	{
		MatDestroy(this ->CoarseSystemMatrixGalerkin);
		this ->CoarseSystemMatrixGalerkin = NULL;
	}

	PetscErrorCode error = MatCreateSeqAIJ(PETSC_COMM_WORLD, numRows, numCols, 5, PETSC_NULL, &this ->CoarseSystemMatrixGalerkin);
	if(error)
	{
		hmgErrorMacro(<<"Could not allocate matrix for prolongation operator test.");
		return 1;
	}

	error = MatPtAP(this ->FineSystemMatrix, this ->ProlongationMatrix, MAT_INITIAL_MATRIX, 1.0, &this ->CoarseSystemMatrixGalerkin);
	if(error)
	{
		hmgErrorMacro(<<"Error computing galerking product.");
		return 1;
	}

#if 1
	cout << "CoarseSystemMatrix : " << endl;

	MatView(this ->CoarseSystemMatrix, PETSC_VIEWER_STDOUT_WORLD);

	cout << "CoarseSystemMatrixGalerkin : " << endl;
	MatView(this ->CoarseSystemMatrixGalerkin, PETSC_VIEWER_STDOUT_WORLD);

#endif

	PetscScalar A_valueGalerking;
	PetscScalar A_value;
	for (int row = 0; row < numCols; ++row)
	{
		for (int col = 0; col <numCols; ++col)
		{
			MatGetValues(this ->CoarseSystemMatrix, 1, &row, 1, &col, &A_value);
			MatGetValues(this ->CoarseSystemMatrixGalerkin, 1, &row, 1, &col, &A_valueGalerking);

			if(!HMG_SAME_TOL(A_value, A_valueGalerking, 0.001))
			{
				hmgErrorMacro(<<"An entry in the system matrix for the coarse level computed with the Galerking triple product is wrong.");
				return 1;
			}
		}
	}

	return 0;
}

int testProlongationOperator::RunTest()
{
	//NOTE: This test is hard coded to read the following files (not any other files)
	//
	//TEST 1:
	//Coarse mesh:          Test_Prolongement_HMG_Coarse.med
	//Fine   mesh:          Test_Prolongement_HMG_Fine_Edge_Nodes.med
	//Coarse system matrix: Test_Prolongement_HMG_Matrix_Coarse.matbin
	//Fine   system matrix: Test_Prolongement_HMG_Matrix_Fine_Edge_Nodes.matbin
	//
	//TEST 2:
	//Coarse mesh:          Test_Prolongement_HMG_Coarse.med
	//Fine   mesh:          Test_Prolongement_HMG_Fine_Internal_Nodes.med
	//Coarse system matrix: Test_Prolongement_HMG_Matrix_Coarse.matbin
	//Fine   system matrix: Test_Prolongement_HMG_Matrix_Fine_Internal_Nodes.matbin

	int errorCode = this ->RunTestEdgeNodes();
	if(errorCode)
	{
		hmgErrorMacro(<<"Execution of hmgProlongationOperator failed.");
		return errorCode;
	}

	return errorCode;

	errorCode = this ->RunTestInternalNodes();
	if (errorCode)
	{
		hmgErrorMacro(<<"Execution of hmgProlongationOperator failed.");
		return errorCode;
	}

	return errorCode;
}
