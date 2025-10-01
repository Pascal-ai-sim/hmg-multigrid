#include "petscpc.h"
#if (PETSC_VERSION_MAJOR == 3)
#include "private/fortranimpl.h"
#else
#include "zpetsc.h"
#endif

#include "hmgConfigure.h"
#include "hmgExternalAPI.h"

#if defined(PETSC_HAVE_FORTRAN_CAPS)
#define hmgsetmultigridoptions_                 HMGSETMULTIGRIDOPTIONS
#define hmgsetmultigridoptions_                 HMGSETMULTIGRIDOPTIONS
#elif !defined(PETSC_HAVE_FORTRAN_UNDERSCORE)
#define hmgsetmultigridoptions_                 hmgsetmultigridoptions
#define hmgsetmultigridoptions_                 hmgsetmultigridoptions
#endif

/* This is the hand-generated Fortran interface to hmgSetMultigridOptions : this is due to the presence of the string argument pctype
*/

EXTERN_C_BEGIN
void PETSC_STDCALL   hmgsetmultigridoptions_(hmgInputDataPointer *iHmgInputData,HMGCoarseningType *iCoarseningType,PCMGType *iPCMGType, PCMGCycleType *iPCMGCycleType,CHAR pctype PETSC_MIXED_LEN(len),PetscInt *iNumberOfPreSmoothing, PetscInt *iNumberOfPostSmoothing,PetscInt *iNumberOfLevels,PetscInt *iMinNumberOfPointsForCoarsestMesh, PetscErrorCode *ierr PETSC_END_LEN(len) )
{
  char *t;

  FIXCHAR(pctype,len,t);
  *ierr = HMGSetMultigridOptions(*iHmgInputData,*iCoarseningType,*iPCMGType,*iPCMGCycleType,t,*iNumberOfPreSmoothing,*iNumberOfPostSmoothing,*iNumberOfLevels,*iMinNumberOfPointsForCoarsestMesh);
  FREECHAR(pctype,t);
}
EXTERN_C_END



