#include "petsc.h"
#include "petscfix.h"
#include "petscksp.h"
#include "hmgExternalAPI.h"/* hmgExternalAPI.c */
/* Fortran interface file */

/*
* This file was generated automatically by bfort from the C source
* file.  
 */

#ifdef PETSC_USE_POINTER_CONVERSION
#if defined(__cplusplus)
extern "C" { 
#endif 
extern void *PetscToPointer(void*);
extern int PetscFromPointer(void *);
extern void PetscRmPointer(void*);
#if defined(__cplusplus)
} 
#endif 

#else

#define PetscToPointer(a) (*(long *)(a))
#define PetscFromPointer(a) (long)(a)
#define PetscRmPointer(a)
#endif

#ifdef PETSC_HAVE_FORTRAN_CAPS
#define hmggetelementnumberofpoints_ HMGGETELEMENTNUMBEROFPOINTS
#elif !defined(PETSC_HAVE_FORTRAN_UNDERSCORE) && !defined(FORTRANDOUBLEUNDERSCORE)
#define hmggetelementnumberofpoints_ hmggetelementnumberofpoints
#endif
#ifdef PETSC_HAVE_FORTRAN_CAPS
#define hmgallocatemesh_ HMGALLOCATEMESH
#elif !defined(PETSC_HAVE_FORTRAN_UNDERSCORE) && !defined(FORTRANDOUBLEUNDERSCORE)
#define hmgallocatemesh_ hmgallocatemesh
#endif
#ifdef PETSC_HAVE_FORTRAN_CAPS
#define hmgfreemesh_ HMGFREEMESH
#elif !defined(PETSC_HAVE_FORTRAN_UNDERSCORE) && !defined(FORTRANDOUBLEUNDERSCORE)
#define hmgfreemesh_ hmgfreemesh
#endif
#ifdef PETSC_HAVE_FORTRAN_CAPS
#define hmgallocatepoints_ HMGALLOCATEPOINTS
#elif !defined(PETSC_HAVE_FORTRAN_UNDERSCORE) && !defined(FORTRANDOUBLEUNDERSCORE)
#define hmgallocatepoints_ hmgallocatepoints
#endif
#ifdef PETSC_HAVE_FORTRAN_CAPS
#define hmgfreepoints_ HMGFREEPOINTS
#elif !defined(PETSC_HAVE_FORTRAN_UNDERSCORE) && !defined(FORTRANDOUBLEUNDERSCORE)
#define hmgfreepoints_ hmgfreepoints
#endif
#ifdef PETSC_HAVE_FORTRAN_CAPS
#define hmgallocateelementsoftype_ HMGALLOCATEELEMENTSOFTYPE
#elif !defined(PETSC_HAVE_FORTRAN_UNDERSCORE) && !defined(FORTRANDOUBLEUNDERSCORE)
#define hmgallocateelementsoftype_ hmgallocateelementsoftype
#endif
#ifdef PETSC_HAVE_FORTRAN_CAPS
#define hmggetelementtypeindex_ HMGGETELEMENTTYPEINDEX
#elif !defined(PETSC_HAVE_FORTRAN_UNDERSCORE) && !defined(FORTRANDOUBLEUNDERSCORE)
#define hmggetelementtypeindex_ hmggetelementtypeindex
#endif
#ifdef PETSC_HAVE_FORTRAN_CAPS
#define hmgfreeelementsalltypes_ HMGFREEELEMENTSALLTYPES
#elif !defined(PETSC_HAVE_FORTRAN_UNDERSCORE) && !defined(FORTRANDOUBLEUNDERSCORE)
#define hmgfreeelementsalltypes_ hmgfreeelementsalltypes
#endif
#ifdef PETSC_HAVE_FORTRAN_CAPS
#define hmggetelementtypename_ HMGGETELEMENTTYPENAME
#elif !defined(PETSC_HAVE_FORTRAN_UNDERSCORE) && !defined(FORTRANDOUBLEUNDERSCORE)
#define hmggetelementtypename_ hmggetelementtypename
#endif
#ifdef PETSC_HAVE_FORTRAN_CAPS
#define hmgcreate_ HMGCREATE
#elif !defined(PETSC_HAVE_FORTRAN_UNDERSCORE) && !defined(FORTRANDOUBLEUNDERSCORE)
#define hmgcreate_ hmgcreate
#endif
#ifdef PETSC_HAVE_FORTRAN_CAPS
#define hmgsetup_ HMGSETUP
#elif !defined(PETSC_HAVE_FORTRAN_UNDERSCORE) && !defined(FORTRANDOUBLEUNDERSCORE)
#define hmgsetup_ hmgsetup
#endif
#ifdef PETSC_HAVE_FORTRAN_CAPS
#define hmgdestroy_ HMGDESTROY
#elif !defined(PETSC_HAVE_FORTRAN_UNDERSCORE) && !defined(FORTRANDOUBLEUNDERSCORE)
#define hmgdestroy_ hmgdestroy
#endif
#ifdef PETSC_HAVE_FORTRAN_CAPS
#define hmgsetmeshpoints_ HMGSETMESHPOINTS
#elif !defined(PETSC_HAVE_FORTRAN_UNDERSCORE) && !defined(FORTRANDOUBLEUNDERSCORE)
#define hmgsetmeshpoints_ hmgsetmeshpoints
#endif
#ifdef PETSC_HAVE_FORTRAN_CAPS
#define hmgsetmeshelements_ HMGSETMESHELEMENTS
#elif !defined(PETSC_HAVE_FORTRAN_UNDERSCORE) && !defined(FORTRANDOUBLEUNDERSCORE)
#define hmgsetmeshelements_ hmgsetmeshelements
#endif
#ifdef PETSC_HAVE_FORTRAN_CAPS
#define hmgsetunknownspernodes_ HMGSETUNKNOWNSPERNODES
#elif !defined(PETSC_HAVE_FORTRAN_UNDERSCORE) && !defined(FORTRANDOUBLEUNDERSCORE)
#define hmgsetunknownspernodes_ hmgsetunknownspernodes
#endif
#ifdef PETSC_HAVE_FORTRAN_CAPS
#define hmgsetlagrangedegreesoffreedom_ HMGSETLAGRANGEDEGREESOFFREEDOM
#elif !defined(PETSC_HAVE_FORTRAN_UNDERSCORE) && !defined(FORTRANDOUBLEUNDERSCORE)
#define hmgsetlagrangedegreesoffreedom_ hmgsetlagrangedegreesoffreedom
#endif
#ifdef PETSC_HAVE_FORTRAN_CAPS
#define hmgsetmonitor_ HMGSETMONITOR
#elif !defined(PETSC_HAVE_FORTRAN_UNDERSCORE) && !defined(FORTRANDOUBLEUNDERSCORE)
#define hmgsetmonitor_ hmgsetmonitor
#endif
#ifdef PETSC_HAVE_FORTRAN_CAPS
#define hmgprintinputdata_ HMGPRINTINPUTDATA
#elif !defined(PETSC_HAVE_FORTRAN_UNDERSCORE) && !defined(FORTRANDOUBLEUNDERSCORE)
#define hmgprintinputdata_ hmgprintinputdata
#endif


/* Definitions of Fortran Wrapper routines */
#if defined(__cplusplus)
extern "C" {
#endif
void PETSC_STDCALL  hmggetelementnumberofpoints_(hmgElementType *iHmgElementType,PetscInt * oElementNumPoints, int *__ierr ){
*__ierr = HMGGetElementNumberOfPoints(*iHmgElementType,oElementNumPoints);
}

void PETSC_STDCALL   hmgallocatemesh_(hmgMeshPointer * iHmgMesh, int *__ierr ){
*__ierr = HMGAllocateMesh(
	iHmgMesh);
}

void PETSC_STDCALL   hmgfreemesh_(hmgMeshPointer *iHmgMesh, int *__ierr ){
*__ierr = HMGFreeMesh(*iHmgMesh);
}

void PETSC_STDCALL   hmgallocatepoints_(hmgMeshPointer *iHmgMesh,PetscInt *iDimension,PetscInt *iNumberOfPoints, int *__ierr ){
*__ierr = HMGAllocatePoints(*iHmgMesh,*iDimension,*iNumberOfPoints);
}

void PETSC_STDCALL   hmgfreepoints_(hmgMeshPointer *iHmgMesh, int *__ierr ){
*__ierr = HMGFreePoints(*iHmgMesh);
}

void PETSC_STDCALL  hmgallocateelementsoftype_(hmgMeshPointer *iHmgMesh,hmgElementType *iElementType,PetscInt *iNumElements,
                                    PetscInt * oNewElementTypeIndex, int *__ierr ){
*__ierr = HMGAllocateElementsOfType(*iHmgMesh,*iElementType,*iNumElements,oNewElementTypeIndex);
}

void PETSC_STDCALL   hmggetelementtypeindex_(hmgElementType *iElementType,PetscInt * oNewElementTypeIndex, int *__ierr ){
*__ierr = HMGGetElementTypeIndex(*iElementType,oNewElementTypeIndex);
}

void PETSC_STDCALL  hmgfreeelementsalltypes_(hmgMeshPointer *iHmgMesh, int *__ierr ){
*__ierr = HMGFreeElementsAllTypes(*iHmgMesh);
}

void PETSC_STDCALL   hmggetelementtypename_(hmgElementType *iElementType,char iElementName[HMG_SIZE_NAME], int *__ierr ){
*__ierr = HMGGetElementTypeName(*iElementType,iElementName);
}

void PETSC_STDCALL  hmgcreate_(KSP iKSP,hmgInputDataPointer *oHmgInputData, int *__ierr ){
*__ierr = HMGCreate(
	(KSP)PetscToPointer((iKSP) ),
	oHmgInputData);
}

void PETSC_STDCALL  hmgsetup_(hmgInputDataPointer *iHmgInputData, int *__ierr ){
*__ierr = HMGSetup(*iHmgInputData);
}

void PETSC_STDCALL  hmgdestroy_(hmgInputDataPointer *iHmgInputData, int *__ierr ){
*__ierr = HMGDestroy(*iHmgInputData);
}

void PETSC_STDCALL   hmgsetmeshpoints_(hmgInputDataPointer *iHmgInputData,PetscInt *iDim,PetscInt *iNumberOfMeshPoints,
                                  PetscReal *iMeshPointCoords,PetscInt * iMeshPointGlobalIds, int *__ierr ){
*__ierr = HMGSetMeshPoints(*iHmgInputData,*iDim,*iNumberOfMeshPoints,iMeshPointCoords,iMeshPointGlobalIds);
}

void PETSC_STDCALL   hmgsetmeshelements_(hmgInputDataPointer *iHmgInputData,hmgElementType *iElementType,PetscInt *iNumberOfElements,
                                    PetscInt *iElementConnectivity,PetscInt * iElementIds, int *__ierr ){
*__ierr = HMGSetMeshElements(*iHmgInputData,*iElementType,*iNumberOfElements,iElementConnectivity,iElementIds);
}

void PETSC_STDCALL   hmgsetunknownspernodes_(hmgInputDataPointer *iHmgInputData,PetscInt *iNumberOfMeshPoints,
                                        PetscInt * iNumberOfUnknownsPerMeshPoint,PetscInt * iFirstIndexGlobalIdsPerMeshPoint,
                                        PetscInt *iNumberOfUnknowns,PetscInt * iUnknownGlobalIds, int *__ierr ){
*__ierr = HMGSetUnknownsPerNodes(*iHmgInputData,*iNumberOfMeshPoints,iNumberOfUnknownsPerMeshPoint,iFirstIndexGlobalIdsPerMeshPoint,*iNumberOfUnknowns,iUnknownGlobalIds);
}

void PETSC_STDCALL   hmgsetlagrangedegreesoffreedom_(hmgInputDataPointer *iHmgInputData,PetscInt *iNumberOfLagrangeMultipliers,
                                                PetscInt * iLagrangeMultipliersGlobalIds, int *__ierr ){
*__ierr = HMGSetLagrangeDegreesOfFreedom(*iHmgInputData,*iNumberOfLagrangeMultipliers,iLagrangeMultipliersGlobalIds);
}

void PETSC_STDCALL   hmgsetmonitor_(hmgInputDataPointer *iHmgInputData,
                               hmgVisualizeCoarseMeshes *iVisualizeCoarseMeshes,
                               hmgWriteCoarseMeshesMED *iWriteCoarseMeshesMED,
                               hmgWriteCoarseMatricies *iWriteCoarseMatricies,
                               hmgWriteCoarseMeshesQuality *iWriteCoarseMeshesQuality,
                               hmgWritePerformanceMeasures *iWritePerformanceMeasure, int *__ierr ){
*__ierr = HMGSetMonitor(*iHmgInputData,*iVisualizeCoarseMeshes,*iWriteCoarseMeshesMED,*iWriteCoarseMatricies,*iWriteCoarseMeshesQuality,*iWritePerformanceMeasure);
}

void PETSC_STDCALL  hmgprintinputdata_(hmgInputDataPointer *iInputDataPointer, int *__ierr ){
*__ierr = HMGPrintInputData(*iInputDataPointer);
}
#if defined(__cplusplus)
}
#endif
