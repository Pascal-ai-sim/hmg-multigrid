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
// C Interface: hmgExternalAPIPrivate
//
// Description: Stores a struct to pass information from the c external API
//              to the internal C++ code.
//
//
#ifndef __hmgExternalAPIPrivate_h
#define __hmgExternalAPIPrivate_h

//#include "petscis.h"
//#include "petscsys.h"

#ifdef __cplusplus
extern"C"
{
#endif

#include "petsc.h"
#include "petscksp.h"
#include "petscpc.h"
#include "petscmg.h"

/*E
    hmgElementType - type of element supported by hmg

Local numbering followings the same order as VTK

See: http://www.vtk.org/pdf/file-formats.pdf

Extra quadratic points are labelled on edges with the following order:

EDGE_3:     (0,1)
TRIANGLE_6: (0,1) (1,2) (2,0)
TETRA_10:   (0,1) (1,2) (2,0) (0,3)  (1,3) (2,3)
QUAD_8:     (0,1) (1,2) (2,3) (3,0)
HEXA_20:    (0,1) (1,2) (2,3) (3,0)  (4,5) (5,6) (6,7) (7,4)  (0,4) (1,5) (2,6) (3,7)
PYRA_13:    (0,1) (1,2) (2,3) (3,0)  (0,4) (1,4) (2,4) (3,4)
PENTA_15:   (0,1) (1,2) (2,0) (3,4)  (4,5) (5,3) (0,3) (1,4)

E*/
typedef enum {VERTEX_1=0, EDGE_2=1, EDGE_3=2, TRIANGLE_3=3, TRIANGLE_6=4, TETRA_4=5, TETRA_10=6,
	          QUAD_4=7, QUAD_8=8, HEXA_8=9, HEXA_20=10, PYRA_5=11, PYRA_13=12, PENTA_6=13, PENTA_15=14, NONE=15} hmgElementType;

/*M
    HMG_NUM_ELEMENT_TYPES
Synopsis:
    HMG_NUM_ELEMENT_TYPES

M*/
#define   HMG_NUM_ELEMENT_TYPES      16

static const int hmgElementTypeNumberOfPoints[HMG_NUM_ELEMENT_TYPES] = {1,2,3,3,6,4,10,4,8,8,20,5,13,6,15,0};

/*M
    hmgElementTopoDim
Synopsis:
    hmgElementTopoDim

M*/
static const int hmgElementTopoDim[HMG_NUM_ELEMENT_TYPES] = {0, 1, 1, 2, 2, 3, 3, 2, 2, 3, 3, 3, 3, 3, 3, 0};

/*M
    HMG_MAX_ELEMENT_NUM_POINTS
Synopsis:
    HMG_MAX_ELEMENT_NUM_POINTS
M*/
#define   HMG_MAX_ELEMENT_NUM_POINTS 20

/*E
    HMGCoarseningType
E*/
typedef enum {mis=1, hmg=2} HMGCoarseningType;

/*M
    HMG_SIZE_NAME
 M*/
#define HMG_SIZE_NAME 32

/*M
    HMG_SIZE_NAME_LONG
 M*/
#define HMG_SIZE_NAME_LONG 80

/*M
   HMG_SIZE_DESCRIPTION
 M*/
#define HMG_SIZE_DESCRIPTION 200

/*E
    hmgVisualizeCoarseMeshes
E*/
typedef enum {VISU_OFF=0, VISU_ON=1} hmgVisualizeCoarseMeshes;

/*E
    hmgWriteCoarseMeshesMED
E*/

typedef enum {WRITE_MESHES_MED_OFF=0, WRITE_MESHES_MED_ON=1} hmgWriteCoarseMeshesMED;

/*E
    hmgWriteCoarseMatricies
 E*/
typedef enum {WRITE_MATRICIES_OFF=0, WRITE_MATRICIES_ASCII_MATLAB=1, WRITE_MATRICIES_ASCII_DENSE=2} hmgWriteCoarseMatricies;

/*E
    hmgWriteCoarseMeshesQuality
 E*/
typedef enum {WRITE_MESHES_QUALITY_OFF=0, WRITE_MESHES_QUALITY_ON=1} hmgWriteCoarseMeshesQuality;

/*E
    hmgWritePerformanceMeasures
 E*/
typedef enum{WRITE_PERFORMANCE_OFF=0, WRITE_PERFORMANCE_BASIC=1, WRITE_PERFORMANCE_DETAILED=2} hmgWritePerformanceMeasures;

/*M
   HMGPBJACOBI
 M*/
#define HMGPBJACOBI "HMGPBJACOBI"

/*M
   PCHMGPBJACOBI
 M*/
#define PCHMGPBJACOBI "PCHMGPBJACOBI"

/*S
     hmgMesh
 S*/
struct hmgMesh
{
	/* From HMGSetMeshPoints*/
	PetscInt          Dim;
	PetscInt          NumberOfPoints;
	PetscReal *       PointCoords;
	PetscInt  *       PointGlobalIds;
	char              CoordinateNames[HMG_SIZE_NAME_LONG+1];
	char              CoordinateUnit[HMG_SIZE_NAME_LONG+1];
	PetscInt          CoordinateType;//Stores "med_repere"
	PetscInt          _PointsAllocatedByHmg;

	/* From HMGSetMeshElements */
	PetscInt          NumberOfTypes; /* Number of element types that were defined */
	hmgElementType    ElementTypes[HMG_NUM_ELEMENT_TYPES]; /*Maximum number of element types is from MED*/
	PetscInt          NumberOfElements[HMG_NUM_ELEMENT_TYPES];
	PetscInt *        ElementsConnectivity[HMG_NUM_ELEMENT_TYPES];
	PetscInt *        ElementsGlobalIds[HMG_NUM_ELEMENT_TYPES];
	PetscInt          _ElementsAllocatedByHmg;

	/* Optional information */
	char              MeshName[HMG_SIZE_NAME+1];
	char              MeshDescription[HMG_SIZE_DESCRIPTION+1];
};

/*S
    hmgMeshPointer
S*/
typedef struct hmgMesh* hmgMeshPointer;

/*S
    hmgInputDataStruct
S*/

struct hmgInputDataStruct
{
KSP               Ksp;

hmgMeshPointer    Mesh;

/* From HMGSetMultigridOptions */
HMGCoarseningType CoarseningType;
PCMGType          PcMgType;
PCMGCycleType     PcmgCycleType;
char              PcmgSmootherType[HMG_SIZE_NAME+1];
PetscInt          NumberOfPreSmoothing;
PetscInt          NumberOfPostSmoothing;
PetscInt          NumberOfLevels;
PetscInt          MinNumberOfPointsForCoarsestMesh;

/* From HMGSetUnknownsPerNodes */
PetscInt  *       NumberOfUnknownsPerMeshPoint;
PetscInt  *       FirstIndexGlobalIdsPerMeshPoint;
PetscInt          NumberOfUnknowns;
PetscInt  *       UnknownGlobalIds;

/* From HMGSetLagrangeDegreesOfFreedom */
PetscInt          NumberOfLagrangeMultipliers;
PetscInt  *       LagrangeMultipliersGlobalIds;

/* From HMGSetMonitor */
hmgVisualizeCoarseMeshes    VisualizeCoarseMeshes;
hmgWriteCoarseMeshesMED     WriteCoarseMeshesMED;
hmgWriteCoarseMatricies     WriteCoarseMatricies;
hmgWriteCoarseMeshesQuality WriteCoarseMeshesQuality;
hmgWritePerformanceMeasures WritePerformanceMeasure;

/* For internal storage of the hmg preconditioner ... do not touch this pointer! */
void      *       _PointerHMGSetupPreconditioner;
};

/*S
   hmgInputDataPointer
S*/
typedef struct hmgInputDataStruct* hmgInputDataPointer;

//Convenient methods to initialize and allocate a mesh. They are used inside hmgMeshIO:ReadMED.
//However, they usually would not need to be called by an external code
extern PetscErrorCode HMGGetElementNumberOfPoints( hmgElementType iHmgElementType, PetscInt * oElementNumPoints);
extern PetscErrorCode HMGAllocateMesh          ( hmgMeshPointer * iHmgMesh);
extern PetscErrorCode HMGFreeMesh              ( hmgMeshPointer iHmgMesh);
extern PetscErrorCode HMGAllocatePoints        ( hmgMeshPointer iHmgMesh, PetscInt iDimension, PetscInt iNumberOfPoints  );
extern PetscErrorCode HMGFreePoints            ( hmgMeshPointer iHmgMesh );
extern PetscErrorCode HMGAllocateElementsOfType( hmgMeshPointer iHmgMesh, hmgElementType iElementType, PetscInt iNumElements,
		                                         PetscInt * oNewElementTypeIndex);
extern PetscErrorCode HMGGetElementTypeIndex   ( hmgElementType iElementType, PetscInt * oNewElementTypeIndex);
extern PetscErrorCode HMGFreeElementsAllTypes  (hmgMeshPointer iHmgMesh);
extern PetscErrorCode HMGGetElementTypeName    (hmgElementType iElementType, char iElementName[HMG_SIZE_NAME]);

extern PetscErrorCode HMGPrintInputData( hmgInputDataPointer iInputDataPointer);

extern int            hmgCreatePreconditionerPrivate(hmgInputDataPointer iHmgInputData);
extern int            hmgSetupPreconditionerPrivate(hmgInputDataPointer iHmgInputData);
extern int            hmgDestroyPreconditionerPrivate(hmgInputDataPointer iHmgInputData);

#ifdef __cplusplus
}
#endif

#endif
