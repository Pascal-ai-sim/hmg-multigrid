/*
 * hmgComputeWeights.cpp
 *
 *  Created on: Nov 25, 2008
 *      Author: pltrem
 */

#include "hmgComputeWeights.h"

hmgComputeWeights::hmgComputeWeights()
{
	Mesh                  = NULL;
	NormType              = HMG_NORM_FROBENIUS;
	SubMatrixSize         = -1;
	SubMatrixMaxSize      = 20;
	SubMatrixRows         = NULL;
	SubMatrixNumRows      = -1;
	SubMatrixNumCols      = -1;
	RowIndicies           = NULL;
	ColIndicies           = NULL;
	A                     = NULL;
	UnknownsPerNode       = NULL;
}

hmgComputeWeights::~hmgComputeWeights()
{
	if(this ->Mesh)
	{
		this ->Mesh ->Delete();
		this ->Mesh = NULL;
	}

	A                     = NULL;
	UnknownsPerNode       = NULL;

	this ->FreeSubMatrix();
}

void hmgComputeWeights::Initialize(hmgUnstructuredGrid * iMesh)
{
	HMG_ASSERT(iMesh != NULL);

	if(this ->Mesh && this ->Mesh ->GetReferenceCount() <= 0)
	{
		hmgErrorMacro(<<"Invalid ref count.");
	}

	if(this ->Mesh)
	{
		this ->Mesh ->Delete();
		this ->Mesh = NULL;
	}

	if(iMesh == NULL)
	{
		hmgErrorMacro(<<"Mesh should never be null.");
	}

	this ->Mesh = iMesh;
	this ->Mesh ->Register(NULL);

	this ->CreateSubMatrix(1,1);
}

PetscErrorCode hmgComputeWeights::CreateSubMatrix(int iNumRows, int iNumCols)
{
	if(this ->SubMatrixRows)
	{
		this ->FreeSubMatrix();
	}

	this ->SubMatrixMaxSize = iNumRows * iNumCols;
	this ->SubMatrixSize    = this ->SubMatrixMaxSize;
	this ->SubMatrixNumRows = iNumRows;
	this ->SubMatrixNumCols = iNumCols;

	this ->SubMatrixRows = (PetscScalar *) malloc(sizeof(PetscScalar) * this ->SubMatrixSize);
	if(this ->SubMatrixRows == NULL)
	{
		hmgErrorMacro(<<"Could not allocate memory.");
		return 1;
	}

	this ->RowIndicies = (PetscInt *) malloc(sizeof(PetscInt) * this ->SubMatrixNumRows);
	if (this ->RowIndicies == NULL)
	{
		hmgErrorMacro(<<"Could not allocate memory.");
		return 1;
	}

	this ->ColIndicies = (PetscInt *) malloc(sizeof(PetscInt) * this ->SubMatrixNumCols);
	if (this ->ColIndicies == NULL)
	{
		hmgErrorMacro(<<"Could not allocate memory.");
		return 1;
	}

	return 0;
}

PetscErrorCode hmgComputeWeights::ResizeSubMatrix(int iNumRows, int iNumCols)
{
	int size = iNumRows * iNumCols;

	if(size > this ->SubMatrixMaxSize || iNumRows > this ->SubMatrixNumRows || iNumCols > this ->SubMatrixNumCols)
	{
		//Free old matrix
		this ->FreeSubMatrix();

		//Overallocate
		this ->CreateSubMatrix(2*iNumRows, 2*iNumCols);
	}

	//Resize matrix
	this ->SubMatrixSize    = size;
	this ->SubMatrixNumRows = iNumRows;
	this ->SubMatrixNumCols = iNumCols;

	return 0;
}

PetscErrorCode hmgComputeWeights::FreeSubMatrix()
{
	if(this ->SubMatrixRows)
	{
		free(this ->SubMatrixRows);
		this ->SubMatrixRows = NULL;
	}

	if (this ->RowIndicies)
	{
		free(this ->RowIndicies);
		this ->RowIndicies = NULL;
	}

	if (this ->ColIndicies)
	{
		free(this ->ColIndicies);
		this ->ColIndicies = NULL;
	}

	this ->SubMatrixMaxSize = -1;

	return 0;
}

PetscErrorCode hmgComputeWeights::GetSubMatrix(int iRowPointId, int iColPointId)
{
	HMG_ASSERT(this ->UnknownsPerNode != NULL);

	//STEP 1: Retrieve the number of unknowns for this mesh point and
	//        resize the array used for the index set and the submatrix.
	int numUnknownsForRows = this ->UnknownsPerNode ->GetNumberOfUnknownsPerMeshPoint(iRowPointId);
	int numUnknownsForCols = this ->UnknownsPerNode ->GetNumberOfUnknownsPerMeshPoint(iColPointId);

	this ->ResizeSubMatrix(numUnknownsForRows, numUnknownsForCols);

	//STEP 1.2: Retrieve the global ids associated with the mesh points
	//          and copy them to the index set for the rows and the columns.
	for (int index = 0; index < numUnknownsForRows; ++index)
	{
		this ->RowIndicies[index] = this ->UnknownsPerNode ->GetUnknownGlobalId(iRowPointId, index);
	}

	for (int index = 0; index < numUnknownsForCols; ++index)
	{
		this ->ColIndicies[index] = this ->UnknownsPerNode ->GetUnknownGlobalId(iColPointId, index);
	}

	//STEP 2: Retrieve the sub matrix corresponding to these unknowns
	//        using MatGetValues.

	//Matrix is already of proper size so MAT_REUSSE_MATRIX can always be used
	PetscErrorCode error = MatGetValues(this ->A,
	                                    numUnknownsForRows, this ->RowIndicies,
	                                    numUnknownsForCols, this ->ColIndicies,
	                                    this ->SubMatrixRows);

	if(error)
	{
		SETERRQ(1, "Could not retrieve submatrix");
		return 0.0;
	}

	return 0;
}

float hmgComputeWeights::ComputeSubMatrixNorm(int iRowPointId, int iColPointId, HMGNormType iNormType)
{
	float normValue = 0.0;

	this ->GetSubMatrix(iRowPointId, iColPointId);

	if(iNormType == HMG_NORM_FROBENIUS)
	{
		normValue = this ->ComputeSubMatrixNorm_Frobenius();
	}
	else if(iNormType == HMG_NORM_INFINITY)
	{
		normValue = this ->ComputeSubMatrixNorm_Infinity();
	}
	else
	{
		hmgErrorMacro(<<"Invalid norm type.");
	}

	return normValue;
}

float hmgComputeWeights::ComputeSubMatrixNorm_Frobenius()
{
	float sum = 0.0;

	int numEntries = this ->SubMatrixNumRows * this ->SubMatrixNumCols;

	for (int index = 0; index < numEntries; ++index)
	{
		sum += this ->SubMatrixRows[index] * this ->SubMatrixRows[index];
	}

	sum = sqrt(sum);

	return sum;
}

float hmgComputeWeights::ComputeSubMatrixNorm_Infinity()
{
	//Sum the rows and find the maximum sum
	float maxRowSum    = 0.0;
	float currentRowSum;

	for (int rowIndex = 0; rowIndex < this ->SubMatrixNumRows; ++rowIndex)
	{
		currentRowSum = 0.0;
		for (int colIndex = 0; colIndex < this ->SubMatrixNumCols; ++colIndex)
		{
			currentRowSum += HMG_ABS(this ->SubMatrixRows[rowIndex * this ->SubMatrixNumCols + colIndex]);
		}

		maxRowSum = HMG_MAX(currentRowSum, maxRowSum);
	}

	return maxRowSum;
}

