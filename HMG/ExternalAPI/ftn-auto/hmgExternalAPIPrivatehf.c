#include "petsc.h"
#include "petscfix.h"
#include "petscksp.h"
#include "hmgExternalAPI.h"/* hmgExternalAPIPrivate.h */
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
#define hmg_num_element_types_ HMG_NUM_ELEMENT_TYPES
#elif defined(FORTRANDOUBLEUNDERSCORE)
#define hmg_num_element_types_ hmg_num_element_types__
#elif !defined(PETSC_HAVE_FORTRAN_UNDERSCORE)
#define hmg_num_element_types_ hmg_num_element_types
#endif
#ifdef PETSC_HAVE_FORTRAN_CAPS
#define hmgelementtopodim_ HMGELEMENTTOPODIM
#elif !defined(PETSC_HAVE_FORTRAN_UNDERSCORE) && !defined(FORTRANDOUBLEUNDERSCORE)
#define hmgelementtopodim_ hmgelementtopodim
#endif
#ifdef PETSC_HAVE_FORTRAN_CAPS
#define hmg_max_element_num_points_ HMG_MAX_ELEMENT_NUM_POINTS
#elif defined(FORTRANDOUBLEUNDERSCORE)
#define hmg_max_element_num_points_ hmg_max_element_num_points__
#elif !defined(PETSC_HAVE_FORTRAN_UNDERSCORE)
#define hmg_max_element_num_points_ hmg_max_element_num_points
#endif
#ifdef PETSC_HAVE_FORTRAN_CAPS
#define hmg_size_name_ HMG_SIZE_NAME
#elif defined(FORTRANDOUBLEUNDERSCORE)
#define hmg_size_name_ hmg_size_name__
#elif !defined(PETSC_HAVE_FORTRAN_UNDERSCORE)
#define hmg_size_name_ hmg_size_name
#endif
#ifdef PETSC_HAVE_FORTRAN_CAPS
#define hmg_size_name_long_ HMG_SIZE_NAME_LONG
#elif defined(FORTRANDOUBLEUNDERSCORE)
#define hmg_size_name_long_ hmg_size_name_long__
#elif !defined(PETSC_HAVE_FORTRAN_UNDERSCORE)
#define hmg_size_name_long_ hmg_size_name_long
#endif
#ifdef PETSC_HAVE_FORTRAN_CAPS
#define hmg_size_description_ HMG_SIZE_DESCRIPTION
#elif defined(FORTRANDOUBLEUNDERSCORE)
#define hmg_size_description_ hmg_size_description__
#elif !defined(PETSC_HAVE_FORTRAN_UNDERSCORE)
#define hmg_size_description_ hmg_size_description
#endif
#ifdef PETSC_HAVE_FORTRAN_CAPS
#define hmgpbjacobi_ HMGPBJACOBI
#elif !defined(PETSC_HAVE_FORTRAN_UNDERSCORE) && !defined(FORTRANDOUBLEUNDERSCORE)
#define hmgpbjacobi_ hmgpbjacobi
#endif
#ifdef PETSC_HAVE_FORTRAN_CAPS
#define pchmgpbjacobi_ PCHMGPBJACOBI
#elif !defined(PETSC_HAVE_FORTRAN_UNDERSCORE) && !defined(FORTRANDOUBLEUNDERSCORE)
#define pchmgpbjacobi_ pchmgpbjacobi
#endif
#ifdef PETSC_HAVE_FORTRAN_CAPS
#define ximum_ XIMUM
#elif !defined(PETSC_HAVE_FORTRAN_UNDERSCORE) && !defined(FORTRANDOUBLEUNDERSCORE)
#define ximum_ ximum
#endif


/* Definitions of Fortran Wrapper routines */
#if defined(__cplusplus)
extern "C" {
#endif
()){
*__ierr = HMG_NUM_ELEMENT_TYPES(*iInputDataPointer);
}
()){
*__ierr = hmgElementTopoDim(*iInputDataPointer);
}
()){
*__ierr = HMG_MAX_ELEMENT_NUM_POINTS(*iInputDataPointer);
}
#if defined(__cplusplus)
}
#endif
