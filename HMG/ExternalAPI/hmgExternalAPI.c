//=======================================================================
//
// Author: Pascal Tremblay <pascal.tremblay@giref.ulaval.ca>, (C) 2008
//
// Copyright (C) EDF R&D 2008-2009
//
// This file is part of HMG.
//
// HMG is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.
//
// HMG is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with HMG.  If not, see <http://www.gnu.org/licenses/>.*/
//=======================================================================
//
// C++ Interface: hmgExternalAPI
//
// Description: You only need to look at hmgExternalAPI.h for information
//              on how to use this API. The hmgExternalAPI.c is only to
//              automatically generate fortran wrappers using bfort
//              and call extern functions that contains the C++ code that
//              does the work.
//
// (add usage documentation here)

#include "hmgExternalAPI.h"

#include <string.h>
#include <stdlib.h>
#include <assert.h>

//NOTE: The documentation is necessary for bfort to properly generate the fortran wrappers
//NOTE: The documentation for how to use this API can be found in hmgExternalAPI.h

//----------------------------------------------------------------------------
/*MC
    hmgExternalAPI -
M*/

//----------------------------------------------------------------------------
//Section containing convenient methods to initialize, allocate, copy and free a mesh
//This is not necessary for an external code, but it is used inside hmgMeshIO::ReadMED
//

/*@ HMGGetElementNumberOfPoints

 @*/
PetscErrorCode HMGGetElementNumberOfPoints( hmgElementType iHmgElementType, PetscInt * oElementNumPoints)
{
	assert(iHmgElementType >= 0);
	assert(iHmgElementType < HMG_NUM_ELEMENT_TYPES);

	*oElementNumPoints = hmgElementTypeNumberOfPoints[iHmgElementType];

	return 0;
}

//----------------------------------------------------------------------------
/*@ HMGAllocateMesh

@*/

PetscErrorCode HMGAllocateMesh ( hmgMeshPointer * iHmgMesh)
{
	assert(*iHmgMesh == NULL);

	*iHmgMesh = (hmgMeshPointer) malloc(sizeof(struct hmgMesh));
	if(*iHmgMesh == NULL)
	{
		SETERRQ(1, "Could not allocate memory for hmgMesh");
	}

	//Defaults for HMGSetMeshPoints
	(*iHmgMesh)->Dim                   = 3;
	(*iHmgMesh)->NumberOfPoints        = 0;
	(*iHmgMesh)->PointCoords           = NULL;
	(*iHmgMesh)->PointGlobalIds        = NULL;

	int index = 0;
	for (index = 0; index < HMG_SIZE_NAME_LONG+1; ++index)
	{
		(*iHmgMesh)->CoordinateNames[index] = '\0';
	}
	strcpy((*iHmgMesh)->CoordinateNames, "CoordNames");

	for (index = 0; index < HMG_SIZE_NAME_LONG + 1; ++index)
	{
		(*iHmgMesh)->CoordinateNames[index] = '\0';
	}
	strcpy((*iHmgMesh)->CoordinateUnit, "CoordUnits");

	(*iHmgMesh)->CoordinateType        = 0;//Stores "med_repere"
	(*iHmgMesh)->_PointsAllocatedByHmg = 0;//false

	//Defaults for HMGSetMeshElements
	(*iHmgMesh)->NumberOfTypes  = 0;

	int elemIndex = 0;
	for (elemIndex = 0; elemIndex < HMG_NUM_ELEMENT_TYPES; ++elemIndex)
	{
		(*iHmgMesh)->ElementTypes[elemIndex]         = (hmgElementType)elemIndex;
		(*iHmgMesh)->NumberOfElements[elemIndex]     = 0;
		(*iHmgMesh)->ElementsConnectivity[elemIndex] = NULL;
		(*iHmgMesh)->ElementsGlobalIds[elemIndex]    = NULL;
	}

	(*iHmgMesh)->_ElementsAllocatedByHmg = 0;

	for (index = 0; index < HMG_SIZE_NAME + 1; ++index)
	{
		(*iHmgMesh)->CoordinateNames[index] = '\0';
	}
	strcpy((*iHmgMesh) ->MeshName, "MeshName");

	for (index = 0; index < HMG_SIZE_DESCRIPTION + 1; ++index)
	{
		(*iHmgMesh)->CoordinateNames[index] = '\0';
	}
	strcpy((*iHmgMesh) ->MeshDescription, "MeshDescription");

	return 0;
}

//----------------------------------------------------------------------------
/*@ HMGFreeMesh

@*/

PetscErrorCode HMGFreeMesh ( hmgMeshPointer iHmgMesh)
{
	if(iHmgMesh ->_PointsAllocatedByHmg)
	{
		HMGFreePoints(iHmgMesh);
	}

	if(iHmgMesh ->_ElementsAllocatedByHmg)
	{
		HMGFreeElementsAllTypes(iHmgMesh);
	}

	free(iHmgMesh);

	return 0;
}

//----------------------------------------------------------------------------
/*@ HMGAllocatePoints

@*/

PetscErrorCode HMGAllocatePoints ( hmgMeshPointer iHmgMesh, PetscInt iDimension, PetscInt iNumberOfPoints  )
{
	if(iDimension < 2 || iDimension > 3 )
	{
		SETERRQ(1, "Invalid space dimension");
	}

	if(iNumberOfPoints <= 0)
	{
		SETERRQ(1, "Invalid number of points.");
	}

	assert(iHmgMesh ->PointCoords == NULL);
	iHmgMesh ->PointCoords = (PetscReal *) malloc(sizeof(PetscReal) * iDimension * iNumberOfPoints);
	if(iHmgMesh ->PointCoords == NULL)
	{
		SETERRQ(1, "Could not allocate memory for hmgMesh points");
	}

	if(iHmgMesh ->PointCoords == NULL)
	{
		SETERRQ(1, "Could not allocate memory for points.");
	}

	assert(iHmgMesh ->PointGlobalIds == NULL);
	iHmgMesh ->PointGlobalIds = (PetscInt *) malloc(sizeof(PetscInt) * iNumberOfPoints);
	if(iHmgMesh ->PointGlobalIds == NULL)
	{
		SETERRQ(1, "Could not allocate memory for hmgMesh points global ids");
	}

	iHmgMesh ->Dim                   = iDimension;
	iHmgMesh ->NumberOfPoints        = iNumberOfPoints;
	iHmgMesh ->_PointsAllocatedByHmg = 1; //True

	return 0;
}

//----------------------------------------------------------------------------
/*@ HMGFreePoints

@*/

PetscErrorCode HMGFreePoints ( hmgMeshPointer iHmgMesh )
{
	assert(iHmgMesh ->_PointsAllocatedByHmg == 1);

	if (iHmgMesh ->PointCoords != NULL)
	{
		free(iHmgMesh ->PointCoords);
		iHmgMesh ->PointCoords = NULL;
	}

	if (iHmgMesh ->PointGlobalIds != NULL)
	{
		free(iHmgMesh ->PointGlobalIds);
		iHmgMesh ->PointGlobalIds = NULL;
	}

	iHmgMesh->Dim                = -1;
	iHmgMesh->NumberOfPoints     = -1;
	iHmgMesh->CoordinateNames[0] = '\0';
	iHmgMesh->CoordinateUnit[0]  = '\0';
	iHmgMesh->CoordinateType     = -1;//Stores "med_repere"

	return 0;
}

//----------------------------------------------------------------------------
/*@ HMGAllocateElementsOfType

@*/

PetscErrorCode HMGAllocateElementsOfType( hmgMeshPointer iHmgMesh, hmgElementType iElementType, PetscInt iNumElements,
		                                  PetscInt * oNewElementTypeIndex)
{
	int numNodePerElement = -1;

	HMGGetElementNumberOfPoints(iElementType, &numNodePerElement);
	assert(numNodePerElement > 0);

	HMGGetElementTypeIndex(iElementType, oNewElementTypeIndex);

	assert(iHmgMesh->ElementsConnectivity[*oNewElementTypeIndex] == NULL);
	iHmgMesh->ElementsConnectivity[*oNewElementTypeIndex] = (PetscInt*) malloc(sizeof(PetscInt)* iNumElements * numNodePerElement);

	if (iHmgMesh->ElementsConnectivity[*oNewElementTypeIndex] == NULL)
	{
		SETERRQ(1, "Could not allocate memory for elements.");
	}

	assert(iHmgMesh->ElementsGlobalIds[*oNewElementTypeIndex] == NULL);
	iHmgMesh->ElementsGlobalIds[*oNewElementTypeIndex] = (PetscInt*) malloc(sizeof(PetscInt) * iNumElements);

	if (iHmgMesh->ElementsGlobalIds[*oNewElementTypeIndex] == NULL)
	{
		SETERRQ(1, "Could not allocate memory for elements.");
		return 1;
	}

	iHmgMesh->NumberOfTypes++;
	iHmgMesh->ElementTypes[*oNewElementTypeIndex]     = iElementType;
	iHmgMesh->NumberOfElements[*oNewElementTypeIndex] = iNumElements;
	iHmgMesh->_ElementsAllocatedByHmg                 = 1;

	return 0;
}

//----------------------------------------------------------------------------
/*@ HMGGetElementTypeIndex

@*/

PetscErrorCode HMGGetElementTypeIndex   ( hmgElementType iElementType, PetscInt * oNewElementTypeIndex)
{
	assert(iElementType != NONE);

	*oNewElementTypeIndex = (int)iElementType;

	return 0;
}

//----------------------------------------------------------------------------
/*@ HMGFreeElementsAllTypes

@*/

PetscErrorCode HMGFreeElementsAllTypes(hmgMeshPointer iHmgMesh)
{
	assert(iHmgMesh ->_ElementsAllocatedByHmg == 1);

	int elemIndex;

	for (elemIndex = 0; elemIndex < HMG_NUM_ELEMENT_TYPES; ++elemIndex)
	{
		if(iHmgMesh->ElementsConnectivity[elemIndex] != NULL)
		{
			free(iHmgMesh->ElementsConnectivity[elemIndex]);
			iHmgMesh->ElementsConnectivity[elemIndex] = NULL;
		}

		if(iHmgMesh->ElementsGlobalIds[elemIndex] != NULL)
		{
			free(iHmgMesh->ElementsGlobalIds[elemIndex]);
			iHmgMesh->ElementsGlobalIds[elemIndex] = NULL;
		}

		iHmgMesh ->NumberOfElements[elemIndex] = 0;
	}

	iHmgMesh ->NumberOfTypes = 0;

	return 0;
}

//----------------------------------------------------------------------------
/*@ HMGGetElementTypeName

@*/

PetscErrorCode HMGGetElementTypeName    (hmgElementType iElementType, char iElementName[HMG_SIZE_NAME])
{
	switch (iElementType)
	{
	case VERTEX_1:
		strcpy(iElementName, "VERTEX_1");
		break;
	case EDGE_2:
		strcpy(iElementName, "EDGE_2");
		break;
	case EDGE_3:
		strcpy(iElementName, "EDGE_3");
		break;
	case TRIANGLE_3:
		strcpy(iElementName, "TRIANGLE_3");
		break;
	case TRIANGLE_6:
		strcpy(iElementName, "TRIANGLE_6");
		break;
	case TETRA_4:
		strcpy(iElementName, "TETRA_4");
		break;
	case TETRA_10:
		strcpy(iElementName, "TETRA_10");
		break;
	case QUAD_4:
		strcpy(iElementName, "QUAD_4");
		break;
	case QUAD_8:
		strcpy(iElementName, "QUAD_8");
		break;
	case HEXA_8:
		strcpy(iElementName, "HEXA_8");
		break;
	case HEXA_20:
		strcpy(iElementName, "HEXA_20");
		break;
	case PYRA_5:
		strcpy(iElementName, "PYRA_5");
		break;
	case PYRA_13:
		strcpy(iElementName, "PYRA_13");
		break;
	case PENTA_15:
		strcpy(iElementName, "PENTA_15");
		break;
	default:
		strcpy(iElementName, "NONE");
		return 1;
		break;
	}

	return 0;
}

//----------------------------------------------------------------------------
// THIS SECTION CONTAINS THE EXTERNAL API ...
/*@
   HMGCreate

   Input Parameter:
.  iKSP

   Output Parameter:
.  oHmgInputData

@*/

PetscErrorCode HMGCreate(KSP iKSP, hmgInputDataPointer *oHmgInputData)
{
	// Create a new struct and initialize it
	*oHmgInputData = (hmgInputDataPointer) malloc(sizeof(struct hmgInputDataStruct));

	(*oHmgInputData)->Ksp = iKSP;

	//Defaults for HMGSetMultigridOptions
	(*oHmgInputData)->CoarseningType = mis;
	(*oHmgInputData)->PcMgType = PC_MG_MULTIPLICATIVE;

	//Set v cycle as default ... other option is PC_MG_CYCLE_W
	(*oHmgInputData)->PcmgCycleType = PC_MG_CYCLE_V;

	//Set the PCType
    strcpy((*oHmgInputData)->PcmgSmootherType, PCILU);

	(*oHmgInputData)->NumberOfPreSmoothing = 2;
	(*oHmgInputData)->NumberOfPostSmoothing   = 2;
	(*oHmgInputData)->NumberOfLevels = 3;
	(*oHmgInputData)->MinNumberOfPointsForCoarsestMesh = 1000;

	//Initialize the mesh
	(*oHmgInputData) ->Mesh = NULL;

	HMGAllocateMesh (&((*oHmgInputData) ->Mesh));

	//Defaults for HMGSetUnknownsPerNodes
	(*oHmgInputData)->NumberOfUnknownsPerMeshPoint    = NULL;
	(*oHmgInputData)->NumberOfUnknowns                = 0;
	(*oHmgInputData)->FirstIndexGlobalIdsPerMeshPoint = NULL;
	(*oHmgInputData)->UnknownGlobalIds                = NULL;

	//Defaults for HMGSetLagrangeDegreesOfFreedom
	(*oHmgInputData)->NumberOfLagrangeMultipliers  = 0;
	(*oHmgInputData)->LagrangeMultipliersGlobalIds = NULL;

	//Defaults for HMGSetMonitor
	(*oHmgInputData)->VisualizeCoarseMeshes    = VISU_OFF;
	(*oHmgInputData)->WriteCoarseMatricies     = WRITE_MATRICIES_OFF;
	(*oHmgInputData)->WriteCoarseMeshesQuality = WRITE_MESHES_QUALITY_OFF;
	(*oHmgInputData)->WritePerformanceMeasure  = WRITE_PERFORMANCE_OFF;

	//Init the pointer use to pass the main hmg object from on c fonction to the other ...
	(*oHmgInputData)->_PointerHMGSetupPreconditioner = NULL;

	//Create the hmg preconditioner object
	PetscErrorCode error = 0;
	error = hmgCreatePreconditionerPrivate(*oHmgInputData);
	if(error)
	{
		SETERRQ(error, "Could create the hmg preconditioner.");
	}

	return error;
}

//----------------------------------------------------------------------------
/*@ HMGSetup
@*/

PetscErrorCode HMGSetup(hmgInputDataPointer iHmgInputData)
{
	PetscErrorCode error = 0;

	//Setup the preconditioner
	//This will create the coarse levels, the restriction and prolongation matricies and
	//prepare PCMG to be ready for usage by PETSc KSP
	error = hmgSetupPreconditionerPrivate(iHmgInputData);
	if(error)
	{
		SETERRQ(error, "Error setup hmg preconditioner.")
	}

	return error;
}


//----------------------------------------------------------------------------
/*@ HMGDestroy
@*/

PetscErrorCode HMGDestroy(hmgInputDataPointer iHmgInputData)
{
	PetscErrorCode error = 0;

	error = hmgDestroyPreconditionerPrivate(iHmgInputData);
	if(error)
	{
		SETERRQ(error, "Could not destroy the hmg precondioner")
	}

	//Reference count for KSP was not increased so it is not reduced here


	if(iHmgInputData ->Mesh)
	{
		HMGFreeMesh(iHmgInputData ->Mesh);
		iHmgInputData ->Mesh = NULL;
	}

	//The memory was not allocated by hmg, so the memory that was allocated by the code that passed it to
	//hmg is responsible for freeing it.
	free(iHmgInputData);
	iHmgInputData = NULL;

	return 0;
}

//----------------------------------------------------------------------------
// The Fortran interface of this function is hand-generated due to the present
// of const char * in the arguments. The character C after the @ causes the interface
// not to be automatically generated.
/*@C HMGSetMultigridOptions
@*/

PetscErrorCode HMGSetMultigridOptions ( hmgInputDataPointer iHmgInputData, HMGCoarseningType iCoarseningType,  PCMGType iPCMGType,
                                        PCMGCycleType iPCMGCycleType, PCType iPCMGSmootherType, PetscInt iNumberOfPreSmoothing,
                                        PetscInt iNumberOfPostSmoothing, PetscInt iNumberOfLevels, PetscInt iMinNumberOfPointsForCoarsestMesh )
{
	iHmgInputData ->CoarseningType                    = iCoarseningType;
	iHmgInputData ->PcMgType                          = iPCMGType;
	iHmgInputData ->PcmgCycleType                     = iPCMGCycleType;
    strncpy(iHmgInputData->PcmgSmootherType, iPCMGSmootherType, HMG_SIZE_NAME);
	iHmgInputData ->NumberOfPreSmoothing              = iNumberOfPreSmoothing;
	iHmgInputData ->NumberOfPostSmoothing             = iNumberOfPostSmoothing;
	iHmgInputData ->NumberOfLevels                    = iNumberOfLevels;
	iHmgInputData ->MinNumberOfPointsForCoarsestMesh  = iMinNumberOfPointsForCoarsestMesh;

	return 0;
}

//----------------------------------------------------------------------------
/*@ HMGSetMeshPoints
@*/

PetscErrorCode HMGSetMeshPoints ( hmgInputDataPointer iHmgInputData, PetscInt iDim, PetscInt iNumberOfMeshPoints,
                                  PetscReal *iMeshPointCoords, PetscInt * iMeshPointGlobalIds )
{
	if(iDim < 2 || iDim > 3)
	{
		SETERRQ(1, "Invalid space dimension");
	}

	assert(iNumberOfMeshPoints > 0);
	assert(iHmgInputData ->Mesh->PointCoords    == NULL);
	assert(iHmgInputData ->Mesh->PointGlobalIds == NULL);

	iHmgInputData ->Mesh->Dim                   = iDim;
	iHmgInputData ->Mesh->NumberOfPoints        = iNumberOfMeshPoints;
	iHmgInputData ->Mesh->PointCoords           = iMeshPointCoords;
	iHmgInputData ->Mesh->PointGlobalIds        = iMeshPointGlobalIds;
	iHmgInputData ->Mesh->_PointsAllocatedByHmg = 0;

#if 0
	int pointIndex = 0;
	for (pointIndex = 0; pointIndex < iNumberOfMeshPoints; ++pointIndex)
	{
		printf("PointGlobalIds[%i] = %i\n",pointIndex, iMeshPointGlobalIds[pointIndex]);
	}
#endif

	return 0;
}


//----------------------------------------------------------------------------
/*@ HMGSetMeshElements
@*/

PetscErrorCode HMGSetMeshElements ( hmgInputDataPointer iHmgInputData, hmgElementType iElementType, PetscInt iNumberOfElements,
                                    PetscInt *iElementConnectivity, PetscInt * iElementIds )
{
	if(iHmgInputData ->Mesh->NumberOfTypes == HMG_NUM_ELEMENT_TYPES)
	{
		SETERRQ(1, "The number of elements types cannot be greater than what is supported by MED element types.");
	}

	//First element type is 0 ...
	int newElementTypeIndex;

	HMGGetElementTypeIndex(iElementType, &newElementTypeIndex);

	//Only store the pointers ... information is copied later
	iHmgInputData ->Mesh->ElementTypes[newElementTypeIndex]         = iElementType;
	iHmgInputData ->Mesh->NumberOfElements[newElementTypeIndex]     = iNumberOfElements;
	iHmgInputData ->Mesh->ElementsConnectivity[newElementTypeIndex] = iElementConnectivity;
	iHmgInputData ->Mesh->ElementsGlobalIds[newElementTypeIndex]    = iElementIds;
	iHmgInputData ->Mesh->_ElementsAllocatedByHmg                   = 0;

	//Increment the number of types
	iHmgInputData ->Mesh->NumberOfTypes++;

	return 0;
}

//----------------------------------------------------------------------------
/*@ HMGSetUnknownsPerNodes
@*/

PetscErrorCode HMGSetUnknownsPerNodes ( hmgInputDataPointer iHmgInputData, PetscInt iNumberOfMeshPoints,
                                        PetscInt * iNumberOfUnknownsPerMeshPoint, PetscInt * iFirstIndexGlobalIdsPerMeshPoint,
                                        PetscInt iNumberOfUnknowns, PetscInt * iUnknownGlobalIds )
{
	if (iHmgInputData ->Mesh->NumberOfPoints != iNumberOfMeshPoints)
	{
		SETERRQ(1, "Number of mesh points passed to HMGSetUnknownsPerMeshPoint does not match with number of points in Mesh.");
	}

	iHmgInputData ->NumberOfUnknownsPerMeshPoint    = iNumberOfUnknownsPerMeshPoint;
	iHmgInputData ->NumberOfUnknowns                = iNumberOfUnknowns;
	iHmgInputData ->FirstIndexGlobalIdsPerMeshPoint = iFirstIndexGlobalIdsPerMeshPoint;
	iHmgInputData ->UnknownGlobalIds                = iUnknownGlobalIds;

	return 0;
}

//----------------------------------------------------------------------------
/*@ HMGSetLagrangeDegreesOfFreedom
@*/

PetscErrorCode HMGSetLagrangeDegreesOfFreedom ( hmgInputDataPointer iHmgInputData, PetscInt iNumberOfLagrangeMultipliers,
                                                PetscInt * iLagrangeMultipliersGlobalIds )
{
	iHmgInputData-> NumberOfLagrangeMultipliers  = iNumberOfLagrangeMultipliers;
	iHmgInputData-> LagrangeMultipliersGlobalIds = iLagrangeMultipliersGlobalIds;

	return 0;
}

//----------------------------------------------------------------------------
/*@ HMGSetMonitor

@*/

PetscErrorCode HMGSetMonitor ( hmgInputDataPointer iHmgInputData,
                               hmgVisualizeCoarseMeshes iVisualizeCoarseMeshes,
                               hmgWriteCoarseMeshesMED iWriteCoarseMeshesMED,
                               hmgWriteCoarseMatricies iWriteCoarseMatricies,
                               hmgWriteCoarseMeshesQuality iWriteCoarseMeshesQuality,
                               hmgWritePerformanceMeasures iWritePerformanceMeasure)
{
	iHmgInputData ->VisualizeCoarseMeshes    = iVisualizeCoarseMeshes;
	iHmgInputData ->WriteCoarseMeshesMED     = iWriteCoarseMeshesMED;
	iHmgInputData ->WriteCoarseMatricies     = iWriteCoarseMatricies;
	iHmgInputData ->WriteCoarseMeshesQuality = iWriteCoarseMeshesQuality;
	iHmgInputData ->WritePerformanceMeasure  = iWritePerformanceMeasure;

	return 0;
}

//----------------------------------------------------------------------------
/*@ HMGPrintInputData

@*/

PetscErrorCode HMGPrintInputData( hmgInputDataPointer iInputDataPointer)
{
	if(iInputDataPointer ->Mesh)
	{
		printf("Dimension %i", iInputDataPointer ->Mesh ->Dim);
	}
	else
	{
		printf("No mesh inside input data");
	}

	return 0;
}




