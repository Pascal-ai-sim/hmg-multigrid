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
// C++ Interface: hmgProlongationOperator
//

#include "hmgProlongationOperator.h"

#include "vtkIdTypeArray.h"
#include "vtkDoubleArray.h"
#include "hmgUnknownsPerNode.h"
#include "hmgConvertQuadraticMesh.h"


static int firstSearchLost = 0;

hmgProlongationOperator::hmgProlongationOperator()
{
	InputMesh              = NULL;
	OutputMesh             = NULL;

	PointIdsMappingInitial           = vtkIdTypeArray::New();
	PointIdsMappingInitial ->Allocate(1000);
	PointIdsMappingInputToOutputMesh = vtkIdTypeArray::New();
	PointIdsMappingInputToOutputMesh ->Allocate(1000);
	PointIdsMappingNextInputPointId  = vtkIdTypeArray::New();
	PointIdsMappingNextInputPointId ->Allocate(1000);
	PointIdsMappingFirstInputPointId = vtkIdTypeArray::New();
	PointIdsMappingFirstInputPointId ->Allocate(1000);
	TemporaryPointIdMapping          = vtkIdTypeArray::New();
	TemporaryPointIdMapping ->Allocate(1000);

	BarycentricCoordinatesValues = vtkDoubleArray::New();
	BarycentricCoordinatesValues ->Allocate(5);

	CoarseMeshPointIds  = vtkIdList::New();
	CoarseMeshPointIds ->Allocate(4);
	CoarseMeshUnknownsGlobalIds  = vtkIdList::New();
	CoarseMeshUnknownsGlobalIds ->Allocate(80);
	FineMeshPointIds    = vtkIdList::New();
	FineMeshPointIds   ->Allocate(30);

	CellIdsAround       = vtkIdList::New();
	CellIdsAround ->Allocate(50);

	SumBaryCoordsAtCoarseUnkowns = vtkDoubleArray::New();
	SumBaryCoordsAtCoarseUnkowns ->Allocate(1000);
}

hmgProlongationOperator::~hmgProlongationOperator()
{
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

	if(this ->PointIdsMappingInitial)
	{
		this ->PointIdsMappingInitial ->Delete();
		this ->PointIdsMappingInitial = NULL;
	}

	if(this ->PointIdsMappingInputToOutputMesh)
	{
		this ->PointIdsMappingInputToOutputMesh ->Delete();
		this ->PointIdsMappingInputToOutputMesh = NULL;
	}

	if(this ->PointIdsMappingFirstInputPointId)
	{
		this ->PointIdsMappingFirstInputPointId ->Delete();
		this ->PointIdsMappingFirstInputPointId = NULL;
	}

	if(this ->PointIdsMappingNextInputPointId)
	{
		this ->PointIdsMappingNextInputPointId ->Delete();
		this ->PointIdsMappingNextInputPointId = NULL;
	}

	if(this ->TemporaryPointIdMapping)
	{
		this ->TemporaryPointIdMapping ->Delete();
		this ->TemporaryPointIdMapping = NULL;
	}

	if(this ->CoarseMeshPointIds)
	{
		this ->CoarseMeshPointIds ->Delete();
		this ->CoarseMeshPointIds = NULL;
	}

	if(this ->CoarseMeshUnknownsGlobalIds)
	{
		this ->CoarseMeshUnknownsGlobalIds ->Delete();
		this ->CoarseMeshUnknownsGlobalIds = NULL;
	}

	if(this ->FineMeshPointIds)
	{
		this ->FineMeshPointIds ->Delete();
		this ->FineMeshPointIds = NULL;
	}

	if(this ->CellIdsAround)
	{
		this ->CellIdsAround ->Delete();
		this ->CellIdsAround = NULL;
	}

	if(this ->SumBaryCoordsAtCoarseUnkowns)
	{
		this ->SumBaryCoordsAtCoarseUnkowns ->Delete();
		this ->SumBaryCoordsAtCoarseUnkowns = NULL;
	}

	if(firstSearchLost > 0)
	{
		hmgMessageMacro(<<"HMG WARNING: Search got lost : " << firstSearchLost << " times .");
		hmgMessageMacro(<<"             This should never happen and is cause by very poor elements. Contact the developers of the code!!!");
	}
}

void hmgProlongationOperator::Initialize(hmgUnstructuredGrid * iInputMesh, hmgUnstructuredGrid * iOutputMesh,
                     	                vtkIdTypeArray * iInitializeInputToOutputPointIdMapping)
{
	HMG_ASSERT(iInputMesh ->GetNumberOfDeletedPoints()  == 0);
	HMG_ASSERT(iOutputMesh ->GetNumberOfDeletedPoints() == 0);

	if(this ->InputMesh)
	{
		this ->InputMesh ->Delete();
		this ->InputMesh = NULL;
	}

	this ->InputMesh = iInputMesh;
	this ->InputMesh ->Register(NULL);

	if(this ->OutputMesh)
	{
		this ->OutputMesh ->Delete();
		this ->OutputMesh = NULL;
	}

	this ->OutputMesh = iOutputMesh;
	this ->OutputMesh ->Register(NULL);

	this ->BarycentricCoordinates.Initialize(this ->OutputMesh);

	this ->PointIdsMappingInputToOutputMesh ->Reset();
	this ->PointIdsMappingNextInputPointId  ->Reset();
	this ->PointIdsMappingFirstInputPointId ->Reset();

	if(iInitializeInputToOutputPointIdMapping)
	{
		this ->PointIdsMappingInitial ->DeepCopy(iInitializeInputToOutputPointIdMapping);
	}
	else
	{
		int numInputPoints = iInputMesh ->GetNumberOfPoints();

		this ->PointIdsMappingInitial ->Resize(numInputPoints);

		for (int inputPointId = 0; inputPointId < numInputPoints; ++inputPointId)
		{
			this ->PointIdsMappingInitial ->SetValue(inputPointId, inputPointId);
		}
	}

	this ->InitializeInputToOutputPointMapping();
}

hmgUnstructuredGrid * hmgProlongationOperator::GetInputMesh()
{
	return this ->InputMesh;
}

hmgUnstructuredGrid * hmgProlongationOperator::GetOutputMesh()
{
	return this ->OutputMesh;
}

void hmgProlongationOperator::CompactOutputMeshAndUpdateMapping()
{
	//NOTE: Only PointIdsMappingInputToOutputMesh is updated, not the rest ...

	//STEP 1: Compact the mesh
	hmgUnstructuredGrid * compactMesh = hmgUnstructuredGrid::New();

	vtkIdTypeArray * compactPointIdMapping = vtkIdTypeArray::New();

	this ->OutputMesh ->CopyToCompactMesh(compactMesh, compactPointIdMapping);

	//STEP 2: Replace the output mesh
	this ->OutputMesh ->Delete();
	this ->OutputMesh = NULL;

	this ->OutputMesh = compactMesh;

	this ->BarycentricCoordinates.Initialize(this ->OutputMesh);

	//STEP 3: Update the point id mapping
	this ->ModifyInputToOutputPointIdMapping(compactPointIdMapping);

	compactPointIdMapping ->Delete();
	compactPointIdMapping = NULL;
}

void hmgProlongationOperator::ModifyInputToOutputPointIdMapping(vtkIdTypeArray * iInputToOutputPointIdMapping)
{
	int oldCoarseMeshPointId;
	int newCoarseMeshPointId;
	int firstInputPointId;

	this ->TemporaryPointIdMapping ->DeepCopy(this ->PointIdsMappingFirstInputPointId);

	int numInputPoints = this ->InputMesh ->GetNumberOfPoints();
	for (int inputPointId = 0; inputPointId < numInputPoints; ++inputPointId)
	{
		//Retrieve the non-compact output mesh point id
		oldCoarseMeshPointId = this ->PointIdsMappingInputToOutputMesh ->GetValue(inputPointId);
		HMG_ASSERT(oldCoarseMeshPointId != -1);

		//Convert to the new compact output mesh point id
		newCoarseMeshPointId = iInputToOutputPointIdMapping ->GetValue(oldCoarseMeshPointId);
		HMG_ASSERT(newCoarseMeshPointId != -1);

		//Set it ...
		HMG_ASSERT2(newCoarseMeshPointId >= 0, newCoarseMeshPointId < this ->OutputMesh ->GetNumberOfPoints());
		this ->PointIdsMappingInputToOutputMesh ->SetValue(inputPointId, newCoarseMeshPointId);

		//Modify the first input point
		firstInputPointId = this ->TemporaryPointIdMapping ->GetValue(oldCoarseMeshPointId);

		this ->PointIdsMappingFirstInputPointId ->SetValue(newCoarseMeshPointId, firstInputPointId);

		//The list of next input point id to not need to be modified since only the output numbering has changed
	}
}

bool hmgProlongationOperator::ComputeProlongationAtPoint(int iFineMeshPointId, vtkIdList * oCoarseMeshPointIds, vtkDoubleArray * oBarycentricCoordinates)
{
	//STEP 1: Retrieve the output mesh point id that corresponds to the input mesh point
	int outputMeshPointId = this ->PointIdsMappingInputToOutputMesh ->GetValue(iFineMeshPointId);

	HMG_ASSERT2(outputMeshPointId >= 0, outputMeshPointId < this ->OutputMesh ->GetNumberOfPoints());

	//STEP 2: Call the walkthrough search routine starting from the close seed point id to find the actual
	//        containing cell.
	//        Retrieve the barycentric coordinate for that were evaluated when finding the containing cell
	//        and copy that for the output.
	//        Adjust the containing cell based on the number of points in the containing cell
	//        You must use tetra for the 3D mesh part, triangle for the 2D and edges for the 1D ...
	int coarseContainingCellId = -1;
	hmgCoords fineMeshPointCoords;


	this ->InputMesh ->GetPoint(iFineMeshPointId, fineMeshPointCoords.GetPointer());

	//Find out what is the topological dimension of the mesh for the input point
	int inputCellId = -1;
	int inputMeshTopoDimAtPoint = this ->InputMesh ->FindMeshTopologicalDimensionAtPoint(iFineMeshPointId, inputCellId);

	//Find a start cell key of the same topological dimension
	this ->OutputMesh ->GetPointCells(outputMeshPointId, this ->CellIdsAround);

	int cellTopoDim;
	int startCoarseCellId = -1;
	int cellId;
	for (int index = 0; index < this ->CellIdsAround ->GetNumberOfIds(); ++index)
	{
		cellId = this ->CellIdsAround ->GetId(index);

		cellTopoDim = this ->OutputMesh ->GetCellTopologicalDimension(cellId);

		if(cellTopoDim == inputMeshTopoDimAtPoint)
		{
			startCoarseCellId = cellId;
			break;
		}
	}

	HMG_ASSERT(startCoarseCellId != -1);

	//NOTE: The search is based on the evaluation of the barycentric coordinates, which can become unreliable
	//      if the quality of elements becomes very poor (elements with zero volumes).
	//      In this case, if the search gets lost or reach the maximum number of elements searched, default
	//      barycentric coordinates.
	//      However, if the edge collapsing is contrained to prevent the creation of elements that are too poor,
	//      problems with the search routine should not happen.
	//      Hence, a warning message is sent to the user, but the default computation allows for the preconditioner
	//      to operate.
	bool searchSuccessful = this ->BarycentricCoordinates.LocatePoint(fineMeshPointCoords, startCoarseCellId, coarseContainingCellId);

	if ( searchSuccessful == false)
	{
		//Search should never get lost, but to keep on going, just use a default value
		//The multigrid is used as a preconditioner, so this is not critical
		if(firstSearchLost == 0)
		{
			hmgMessageMacro(<<"Search got lost when trying to locate a fine point in the coarse mesh. This should never happen!!!");
		}

		++firstSearchLost;

		//User the barycentric coordinates computed with the first cell
		//The values will be clamp as necessary to be between 0 and 1
		this ->BarycentricCoordinates.EvaluateAtPoint(startCoarseCellId, fineMeshPointCoords);

		return false;
	}

	//Copy the barycentric coordinate and clamp them to make sure they are between 0 and 1 in case
	//the point was sligntly outside the coarse mesh
	int numBaryCoords = this ->BarycentricCoordinates.GetNumberOfCoordinates();

	oBarycentricCoordinates ->Resize(numBaryCoords);

	double baryValue;
	double clampedBaryValue;
	for (int baryIndex = 0; baryIndex < numBaryCoords; ++baryIndex)
	{
		baryValue = this ->BarycentricCoordinates.GetCoordinate(baryIndex);
		clampedBaryValue = HMG_CLAMP(baryValue, 0.0, 1.0);
#if 0
		oBarycentricCoordinates ->SetValue(baryIndex, clampedBaryValue);
#else
		oBarycentricCoordinates ->SetValue(baryIndex, baryValue);
#endif
	}

	//Retrieve the points for the containing cell
	//TODO: Remove this when bug hunting is completed (valgrind complains ...)
	HMG_ASSERT2(coarseContainingCellId >= 0, coarseContainingCellId < this ->OutputMesh ->GetNumberOfCells());
	HMG_ASSERT(this ->OutputMesh ->IsCellDeleted(coarseContainingCellId) == false);
	this ->OutputMesh ->GetCellPoints(coarseContainingCellId, oCoarseMeshPointIds);

	return true;
}

int hmgProlongationOperator::ComputeProlongationOperatorMatrix(MatType iPestcMatrixType, hmgUnknownsPerNode * iUnknownsPerNodeInputMesh,
                                                              hmgUnknownsPerNode * iUnknownsPerNodeOutputMesh,
                     	                                      int iNumberOfUnknownsInputMesh,
                     	                                      int iNumberOfUnknownsOutputMesh, Mat * oProlongationMatrix)
{
	HMG_ASSERT(this ->InputMesh ->GetNumberOfDeletedPoints() == 0);

	PetscErrorCode error;

	if(strcmp(iPestcMatrixType, "seqaij"))
	{
		hmgErrorMacro(<<"Only matseqaij is supported by hmg for now.");
		return 1;
	}

	//InputMesh: Finer mesh
	//OutputMesh: Coarser mesh
	PetscInt numberOfRows_P          = iNumberOfUnknownsInputMesh;
	PetscInt numberOfCols_P          = iNumberOfUnknownsOutputMesh;
	//Tetrahedral elements have four points (this over allocate for triangle in the 2-D topological domain and edge in the 1-D domain)
	PetscInt numberOfNonZerosPerRows = 4;
	int      numUnknownAtPoint = 1;
	int      unknownId;
    int      coarseMeshPointId;
    int      coarseUnknownId;
    int      finePointId;

	error = MatCreateSeqAIJ(PETSC_COMM_WORLD, numberOfRows_P, numberOfCols_P, numberOfNonZerosPerRows, PETSC_NULL, oProlongationMatrix);
	if(error)
	{
		hmgErrorMacro(<<"Could not create and allocate a matrix for the prolongation operator.");
		return 1;
	}

	//Allocate space to sum the contribution at each columns
	//This is a patch to prevent the prolongation operator (transpose) to have a column with zero sum if a point
	//from the coarse mesh does not receive a contribution when interpolating fine points in the coarse mesh.
	//In other word, this is a patch to make sure that the prolongation operator is of maximum rank.
	double tempSumBaryCoord;

	this ->SumBaryCoordsAtCoarseUnkowns ->Resize(numberOfCols_P);

	for (int colIndex = 0; colIndex < numberOfCols_P; ++colIndex)
	{
		this ->SumBaryCoordsAtCoarseUnkowns ->SetValue(colIndex, 0.0);
	}

	//TODO: Create a GetPointUnknown and SetPointUnknown for hmgUnkownPerNodeStruct
	int numFinePoints = this->InputMesh->GetNumberOfPoints();
	for (finePointId = 0; finePointId < numFinePoints; ++finePointId)
	{
		this ->ComputeProlongationAtPoint(finePointId, this ->CoarseMeshPointIds, this ->BarycentricCoordinatesValues);

		numUnknownAtPoint = iUnknownsPerNodeInputMesh ->GetNumberOfUnknownsPerMeshPoint(finePointId);

        this->CoarseMeshUnknownsGlobalIds->SetNumberOfIds(this ->CoarseMeshPointIds->GetNumberOfIds());
		for (int fineIndex = 0; fineIndex < numUnknownAtPoint; ++fineIndex)
		{
			unknownId = iUnknownsPerNodeInputMesh ->GetUnknownGlobalId(finePointId, fineIndex);

            // for each coarseMeshPointIds, add to a list the unknown for this point
            for (int coarseIndex = 0; coarseIndex < this ->CoarseMeshPointIds->GetNumberOfIds(); ++coarseIndex)
            {
                coarseMeshPointId = this ->CoarseMeshPointIds->GetId(coarseIndex);
                coarseUnknownId = iUnknownsPerNodeOutputMesh ->GetUnknownGlobalId(coarseMeshPointId, fineIndex);
                this->CoarseMeshUnknownsGlobalIds->SetId(coarseIndex, coarseUnknownId);

                //Sum the weights for these unknowns
                tempSumBaryCoord  = this ->SumBaryCoordsAtCoarseUnkowns ->GetValue(coarseUnknownId);
#if 0
                tempSumBaryCoord += this ->BarycentricCoordinatesValues ->GetValue(coarseIndex);
#else
                tempSumBaryCoord += abs(this ->BarycentricCoordinatesValues ->GetValue(coarseIndex));
#endif
                this ->SumBaryCoordsAtCoarseUnkowns ->SetValue(coarseUnknownId, tempSumBaryCoord);
            }

			error = MatSetValues(*oProlongationMatrix, 1, &unknownId, this ->CoarseMeshUnknownsGlobalIds ->GetNumberOfIds(),
									this ->CoarseMeshUnknownsGlobalIds ->GetPointer(0),
									this ->BarycentricCoordinatesValues ->GetPointer(0), INSERT_VALUES);
			if (error)
			{
				hmgErrorMacro(<<"Could not set values in matrix");
				return 1;
			}
		}
	}

	//Loop over all the coarse mesh points and verify that for all its unknown ids the sum of the bary coordinates
	//is not null.
	double sumBaryZeroTolerance   = 10e-10;
	int    numCorrectedBaryCoords = 0;
	double one = 1.0;

	int numCoarsePoints = this ->OutputMesh ->GetNumberOfPoints();

	for (int coarseMeshPointId = 0; coarseMeshPointId < numCoarsePoints; ++coarseMeshPointId)
	{
		if(this ->OutputMesh ->IsPointDeleted(coarseMeshPointId) == true)
		{
			continue;
		}

		numUnknownAtPoint = iUnknownsPerNodeOutputMesh ->GetNumberOfUnknownsPerMeshPoint(coarseMeshPointId);

		for (int coarseIndex = 0; coarseIndex < numUnknownAtPoint; ++coarseIndex)
		{
			coarseUnknownId = iUnknownsPerNodeOutputMesh ->GetUnknownGlobalId(coarseMeshPointId, coarseIndex);

			if(this ->SumBaryCoordsAtCoarseUnkowns ->GetValue(coarseUnknownId) < sumBaryZeroTolerance)
			{
				//Avoid repeating this one
				this ->SumBaryCoordsAtCoarseUnkowns ->SetValue(coarseUnknownId, 1.0);

				finePointId = this ->GetFirstInputPointId(coarseMeshPointId);

				HMG_ASSERT(finePointId != -1);
				HMG_ASSERT2(finePointId >= 0, finePointId < numFinePoints);

				unknownId = iUnknownsPerNodeInputMesh ->GetUnknownGlobalId(finePointId, coarseIndex);

				error = MatSetValues(*oProlongationMatrix, 1, &unknownId, 1, &coarseUnknownId, &one, INSERT_VALUES);
				if (error)
				{
					hmgErrorMacro(<<"Could not set values in matrix");
					return 1;
				}

				++numCorrectedBaryCoords;
			}
		}
	}

	if(numCorrectedBaryCoords > 0)
	{
		double percentageCorrectedColumns = double(numCorrectedBaryCoords) / numCoarsePoints * 100.0;

		hmgMessageMacro(<<"====================================================================");
		hmgMessageMacro(<<"WARNING: Corrected prolongation operator to make it of maximum rank ");
		hmgMessageMacro(<<"   Number of columns corrected     : " << numCorrectedBaryCoords);
		hmgMessageMacro(<<"   Percentage of columns corrected : " << percentageCorrectedColumns);
		hmgMessageMacro(<<"====================================================================");
	}

	error = MatAssemblyBegin(*oProlongationMatrix, MAT_FINAL_ASSEMBLY);
	if (error)
	{
		hmgErrorMacro(<<"Could not assemble matrix");
		return 1;
	}

	error = MatAssemblyEnd(*oProlongationMatrix, MAT_FINAL_ASSEMBLY);
	if (error)
	{
		hmgErrorMacro(<<"Could not assemble matrix");
		return 1;
	}

	return 0;
}

void hmgProlongationOperator::InitializeInputToOutputPointMapping()
{
	int numInputPoints = this ->InputMesh ->GetNumberOfPoints();

	//This stores the mapping from one input point id to a valid (none deleted) output point id
	this ->PointIdsMappingInputToOutputMesh ->Resize(numInputPoints);

	//This stores the next item in the list ...
	this ->PointIdsMappingNextInputPointId ->Resize(numInputPoints);

	int numOutputPoints = this ->OutputMesh ->GetNumberOfPoints();
	this ->PointIdsMappingFirstInputPointId ->Resize(numOutputPoints);

	//Default initialization
	for (int inputPointId = 0; inputPointId < numInputPoints; ++inputPointId)
	{
		this ->PointIdsMappingInputToOutputMesh ->SetValue(inputPointId, -1);
		this ->PointIdsMappingNextInputPointId  ->SetValue(inputPointId, -1);
	}

	for (int outputPointId = 0; outputPointId < numOutputPoints; ++outputPointId)
	{
		this ->PointIdsMappingFirstInputPointId ->SetValue(outputPointId, -1);
	}

	int mappedOutputPointId;
	for (int inputPointId = 0; inputPointId < numInputPoints; ++inputPointId)
	{
		mappedOutputPointId = this ->PointIdsMappingInitial ->GetValue(inputPointId);

		if(mappedOutputPointId != -1)
		{
			this ->PointIdsMappingInputToOutputMesh ->SetValue(inputPointId, mappedOutputPointId);
			this ->PointIdsMappingFirstInputPointId ->SetValue(mappedOutputPointId, inputPointId);
			this ->PointIdsMappingNextInputPointId  ->SetValue(inputPointId, -1);
		}
	}

#ifndef NDEBUG
	this ->CheckAllInputToOutputPointMappingIntegrity(true);
#endif

	//Loop on elements and properly initialize the points that have a -1 mapping
	//These are quadratic points that have been removed, so by looking for other points within
	//the same cell a proper initial point can be found.;

	int         cellType;
	vtkIdType   numCellPoints;
	vtkIdType * cellPointIds;
	int         firstQuadraticPointIndex;
	int         removedQuadraticInputPointId;
	int         closeOutputPointId;

	int numCells = this ->InputMesh ->GetNumberOfCells();
	for (int cellId = 0; cellId < numCells; ++cellId)
	{
		if(this ->InputMesh ->IsCellDeleted(cellId) == true)
		{
			continue;
		}

		this ->InputMesh ->GetCellPoints(cellId, numCellPoints, cellPointIds);

		cellType = this ->InputMesh ->GetCellType(cellId);
		firstQuadraticPointIndex = hmgConvertQuadraticMesh::GetNumberOfLinearPoints(cellType);

		for (int pointIndex = firstQuadraticPointIndex; pointIndex < numCellPoints; ++pointIndex)
		{
			mappedOutputPointId = this ->PointIdsMappingInitial ->GetValue(cellPointIds[pointIndex]);

			if(mappedOutputPointId == -1)
			{
				removedQuadraticInputPointId = cellPointIds[pointIndex];
				closeOutputPointId           = this ->PointIdsMappingInitial ->GetValue(cellPointIds[0]);

				this ->UpdatePreviouslyDeletedInputToOutputPointMapping(removedQuadraticInputPointId, closeOutputPointId);

				//Avoid repeating the same point
				this ->PointIdsMappingInitial ->SetValue(removedQuadraticInputPointId, closeOutputPointId);
			}
		}
	}

#ifndef NDEBUG
	this ->CheckAllInputToOutputPointMappingIntegrity();
#endif
}

void hmgProlongationOperator::UpdateInputToOutputPointMapping(int iDeletedOutputPointId, int iCloseOutputPointId)
{
	//HMG_ASSERT(this ->OutputMesh ->IsPointDeleted(iDeletedOutputPointId) == true);
	HMG_ASSERT(this ->OutputMesh ->IsPointDeleted(iCloseOutputPointId)   == false);

	//For each input point that points to the iDeletedOutputPointId, replace iDeletedOutputPointId with iCloseOutputPointId

	//STEP 1: Retrieve the list of input points that points to the iDeletedOutputPointId
	//        and add these points to the list of input points that points to iCloseOutputPointId
	int currentInputPointId = -1;
	int nextInputPointId    = this ->PointIdsMappingFirstInputPointId ->GetValue(iDeletedOutputPointId);
	HMG_ASSERT(nextInputPointId != -1);

	do
	{
		currentInputPointId = nextInputPointId;

		//Make this input point point toward the new iCloseOutputPointId
		this ->PointIdsMappingInputToOutputMesh ->SetValue(currentInputPointId, iCloseOutputPointId);

		nextInputPointId = this ->PointIdsMappingNextInputPointId ->GetValue(currentInputPointId);

	}while(nextInputPointId != -1);

	//STEP 2: Append the two list
	HMG_ASSERT(currentInputPointId != -1);
	HMG_ASSERT(nextInputPointId == -1);

	this ->PointIdsMappingNextInputPointId  ->SetValue(currentInputPointId, this ->PointIdsMappingFirstInputPointId ->GetValue(iCloseOutputPointId));
	this ->PointIdsMappingFirstInputPointId ->SetValue(iCloseOutputPointId, this ->PointIdsMappingFirstInputPointId ->GetValue(iDeletedOutputPointId));

	//STEP 3: Mark first inverse link for iDeletedOutputPointId -1 (empty)
	this ->PointIdsMappingFirstInputPointId ->SetValue(iDeletedOutputPointId, -1);

#ifndef NDEBUG
	this ->CheckAllInputToOutputPointMappingIntegrity();
#endif
}

void hmgProlongationOperator::UpdatePreviouslyDeletedInputToOutputPointMapping(int iDeletedInputPointId, int iCloseOutputPointId)
{
	//NOTE: This is for points that never existed in the output mesh and were deleted from the input mesh
	HMG_ASSERT(this ->PointIdsMappingInitial ->GetValue(iDeletedInputPointId) == -1);
	HMG_ASSERT(this ->OutputMesh ->IsPointDeleted(iCloseOutputPointId) == false);

	int firstInputPointId = this ->PointIdsMappingFirstInputPointId ->GetValue(iCloseOutputPointId);

	if(firstInputPointId == -1)
	{
		this ->PointIdsMappingFirstInputPointId ->SetValue(iCloseOutputPointId, iDeletedInputPointId);
		HMG_ASSERT(this ->PointIdsMappingNextInputPointId ->GetValue(iDeletedInputPointId) == -1);
	}
	else
	{
		this ->PointIdsMappingNextInputPointId  ->SetValue(iDeletedInputPointId, firstInputPointId);
		this ->PointIdsMappingFirstInputPointId ->SetValue(iCloseOutputPointId, iDeletedInputPointId);
	}

	this ->PointIdsMappingInputToOutputMesh ->SetValue(iDeletedInputPointId, iCloseOutputPointId);

#ifndef NDEBUG
	this ->CheckAllInputToOutputPointMappingIntegrity(true);
#endif
}

void hmgProlongationOperator::CheckAllInputToOutputPointMappingIntegrity(bool iSkipPreviouslyDeletedPoints)
{
	int currentOutputPointId = -1;
	int nextInputPointId     = -1;
	int currentInputPointId  = -1;
	bool foundReversePointId = false;

	int numInputPoints = this ->InputMesh ->GetNumberOfPoints();
	for (int inputPointId = 0; inputPointId < numInputPoints; ++inputPointId)
	{
		currentOutputPointId   = this ->PointIdsMappingInputToOutputMesh ->GetValue(inputPointId);

		if(iSkipPreviouslyDeletedPoints == true && currentOutputPointId == -1)
		{
			continue;
		}

		HMG_ASSERT(currentOutputPointId != -1);
		HMG_ASSERT(this ->OutputMesh ->IsPointDeleted(currentOutputPointId) == false);

		HMG_ASSERT2(currentOutputPointId >= 0, currentOutputPointId < this ->OutputMesh ->GetNumberOfPoints());

		//The currentOutputPointId should be among the points pointed by the reverse lookup table
		foundReversePointId = false;
		nextInputPointId = this ->PointIdsMappingFirstInputPointId ->GetValue(currentOutputPointId);

		HMG_ASSERT(nextInputPointId != -1);

		do
		{
			currentInputPointId = nextInputPointId;

			if(currentInputPointId == inputPointId)
			{
				foundReversePointId = true;
				break;
			}

			nextInputPointId = this ->PointIdsMappingNextInputPointId ->GetValue(currentInputPointId);

		} while (nextInputPointId != -1);

		if(foundReversePointId == false)
		{
			hmgErrorMacro(<<"Could not find the input point in the reverse list from the output mesh point.");
		}
	}
}
