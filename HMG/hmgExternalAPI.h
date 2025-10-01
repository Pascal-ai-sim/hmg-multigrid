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

#ifndef __hmgExternalAPI_h
#define __hmgExternalAPI_h

#ifdef __cplusplus
extern"C"
{
#endif

#include "hmgConfigure.h"
#include "ExternalAPI/hmgExternalAPIPrivate.h"

#include "petsc.h"
#include "petscksp.h"
#include "petscpc.h"
#include "petscmg.h"

/*! \file hmgExternalAPI.h
 *
 * \brief ExternalAPI which can be called from c, C++ or fortran77

 The Hybrid Multigrid (HMG) preconditioner is implemented using the PCMG multigrid
 squeleton of PETSc. The functions available are designed to pass extra information
 needed by the HMG from the solver to properly setup the PCMG preconditioner.

 Fortran 77 programs can call this API by linking with ExternalAPI/hmgExternalAPIf.c

 The functions must be called in the following order

 - PETSc function KSPCreate and others to prepare
 - HMGCreate
 - HMGSetMeshPoints
 - HMGSetMeshElements
 - optional methods that can be called in any order
  -# HMGSetMultigridOptions
  -# HMGSetUnknownsPerNodes
  -# HMGSetLagrangeDegreesOfFreedom
  -# HMGSetMonitor
 - HMGSetup
 - HMGDestroy
 - PETSc KSPSolve and others to cleanup etc.

Important note: The information passed to the functions, such as HMGSetMeshPoints and HMGSetMeshELements, is only
                copied during the call to HMGSetup. The array passed to these functions must not be freed
                before the call to HMGSetup.

  For an example of how to use this see the unit tests:
  In Fortran: HMG/Testing/F/testFortranExternalAPI.F
  In C++    : HMG/Testing/Cpp/testPreconditioner.cpp

*/

//----------------------------------------------------------------------------
/*! HMGCreate

Create the HMG context before seting up the multigrid preconditioner.

iKSP: the PETSc Krylov context that will be used to solve the problem
      using the hybrid multigrid preconditioner.
      Note: It will contain the PCMG properly initialized and ready for
      use after the HMGSetup has been called.

oHMG: the HMG context that holds temporary information during the preparation
      of the PCMG multigrid preconditioner by the HMG library.

*/
extern HMG_EXPORT PetscErrorCode HMGCreate(KSP iKSP, hmgInputDataPointer* oHmgInputData);

//----------------------------------------------------------------------------
/*! HMGSetup

Setup the multigrid hybrid preconditioner. The following steps are performed
STEP 1: Create the PCMG preconditioner and pass it to KSP
STEP 2: Set all options of PCMG using the optional method HMGSetMultigridOptions or
        using default options
STEP 3: Compute the coarse grids and restriction matrices and pass them to PCMG

Once this step is completed, the PCMG is ready for usage, but it is preferrable
to call HMGDestroy right away to free the memory used by HMG.

iHMG: the HMG context already created.

*/
extern HMG_EXPORT PetscErrorCode HMGSetup(hmgInputDataPointer iHmgInputData);


//----------------------------------------------------------------------------
/*! HMGDestroy

Free the memory used by HMG. It is safe to do this before calling KSPSolve.
Note: The PCMG is not destroyed since this will be done by the KSP context.
Furthermore, the arrays passed to HMG are not free since they were not allocated
by HMG.

iHMG: the HMG context to free.

*/
extern HMG_EXPORT PetscErrorCode HMGDestroy(hmgInputDataPointer iHmgInputData);


//----------------------------------------------------------------------------
/*! HMGSetMultigridOptions

Specifies the criteria used to select the mesh points that are promotted from a fine
mesh to the next coarse level mesh in the multigrid.

iHMG: the hmg context

iCoarseningType: the type of mesh coarsening used in the hybrid multigrid method.
 - "mis" is for Maximal Independent Set
 - "hmg" is for Algebraic MultiGrid.

iPCMGType: the PETSc multigrid type (from PCMGType doc):
 - PC_MG_MULTIPLICATIVE (default) 	- traditional V or W cycle as determined by PCMGSetCycles()
 - PC_MG_ADDITIVE	- the additive multigrid preconditioner where all levels are smoothed before
   updating the residual. This only uses the down smoother, in the preconditioner the upper smoother
   is ignored
 - PC_MG_FULL - same as multiplicative except one also performs grid sequencing, that is starts on
   the coarsest grid, performs a cycle, interpolates to the next, performs a cycle etc
 - PC_MG_KASKADE - like full multigrid except one never goes back to a coarser level from a finer

iNumberOfLevels: number of levels in the multigrid. The minimum value is 2 which corresponds to
  only one coarse mesh created (the number of levels includes the fine mesh).
  For letting hmg automatically determine the number of levels set it to -1

iPCMGCycleType: the type of multigrid cycle ( PC_MG_CYCLE_V or PC_MG_CYCLE_W )

iPCMGSmootherType: Specify the type of Petsc smoother to use.
                   Any Petsc PCType is valid and also HMGPBJACOBI to use a Jacobi block
                   preconditioner that is only available from hmg.

iNumberOfPreSmoothing: number of smoothing before multigrid correction

iNumberOfPostSmooth: number of smoothing after multigrid correction

iMinNumberOfPointsForCoarsestMesh: specify the tentative minimum number of points that must be present in the coarse mesh.
                                   During the construction of the multigrid, if a coarse mesh has fewer mesh points than
                                   the specified value, no other coarse level will be generated even if the iNumberOfLevels
                                   has not been reached yet.

*/

extern HMG_EXPORT PetscErrorCode HMGSetMultigridOptions ( hmgInputDataPointer iHmgInputData, HMGCoarseningType iCoarseningType,  PCMGType iPCMGType,
                                                          PCMGCycleType iPCMGCycleType, PCType iPCMGSmootherType, PetscInt iNumberOfPreSmoothing,
                                                          PetscInt iNumberOfPostSmoothing, PetscInt iNumberOfLevels, PetscInt iMinNumberOfPointsForCoarsestMesh);

//----------------------------------------------------------------------------
/*! HMGSetMeshPoints

Set the mesh points of the fine mesh used for the geometric part of the hybrid multigrid.

iHMG: the hmg context

iDim:                space dimension of mesh points

iNumberOfMeshPoints: the number of mesh points

iMeshPointCoords:    the coordinates for the mesh points
 - size of this array is iDim * iNumberOfMeshPoints

iMeshPointGlobalIds: the global ids for each mesh points (do not need to be consecutive)
 - size of this array is iNumberOfMeshPoints

*/

extern HMG_EXPORT PetscErrorCode HMGSetMeshPoints ( hmgInputDataPointer iHmgInputData, PetscInt iDim, PetscInt iNumberOfMeshPoints,
                                                      PetscReal *iMeshPointCoords, PetscInt * iMeshPointGlobalIds );


//----------------------------------------------------------------------------
/*! HMGSetMeshElements

NOTE: The first index for the element connectivity starts at 0, not 1 (even if you can the interface
      from a fortran program). Furthermore, the element connectivity references to the offset in the
      array for the iMeshPointCoords. The iMeshPointGlobalIds are for numbering the unknowns ...

Set the mesh elements for the fine mesh.
This function needs to be called once for each element type.

The types of elements supported are the same as vtk. Both linear and quadratic elements are supported
and the local numbering of points follow the same order as vtk.

See: http://www.vtk.org/pdf/file-formats.pdf

For quadratic elements, the extra points are located on the edges of the linear elements and are
labelled in the following order (where the pair of points indicate the labels of the linear points):

EDGE_3:     (0,1)
TRIANGLE_6: (0,1) (1,2) (2,0)
TETRA_10:   (0,1) (1,2) (2,0) (0,3)  (1,3) (2,3)
QUAD_8:     (0,1) (1,2) (2,3) (3,0)
HEXA_20:    (0,1) (1,2) (2,3) (3,0)  (4,5) (5,6) (6,7) (7,4)  (0,4) (1,5) (2,6) (3,7)
PYRA_13:    (0,1) (1,2) (2,3) (3,0)  (0,4) (1,4) (2,4) (3,4)
PENTA_15:   (0,1) (1,2) (2,0) (3,4)  (4,5) (5,3) (0,3) (1,4)

iHMG:                 the hmg context

iElementType:         the type of MED elements

iNumberOfElements:    the number of elements

iElementConnectivity: an array containing the element connectivity with the global
   point ids for the mesh points

 - this array is of size iNumberOfElements * number of point ids for this element type

iElementIds:          an array containing the global ids for the elements
 - this array is of size iNumberOfElements

*/

extern HMG_EXPORT PetscErrorCode HMGSetMeshElements ( hmgInputDataPointer iHmgInputData, hmgElementType iElementType, PetscInt iNumberOfElements,
                                                      PetscInt *iElementConnectivity, PetscInt * iElementIds );

//----------------------------------------------------------------------------
/*! HMGSetUnknownsPerNodes

Set the number of unknowns per nodes in case the number of degrees of freedom per mesh points
varies in the solution domain. If this is not specified, then one unknown per node is assumed.

This affects both the AMG criteria (if used) for select coarse points and
also the block Jacobi smoother.

iHMG: the HMG context

iNumberOfMeshPoints:      number of mesh points in the mesh
 (must match what was passed to the method HMGSetMeshPoints)

iNumberOfUnknownsPerMeshPoint: an array containing the number of unknowns for each mesh point
 - array of size iNumberOfMeshPoints

iFirstIndexGlobalIdsPerMeshPoint: an array containing the first index in the array iUnknownGlobalIds for each mesh point.

iNumberOfUnknowns: number of unknowns in the global problem excluding the number of
 rows in the matrix corresponding to the Lagrange multipliers

iUnknownGlobalIds: array containing the global ids for the unknowns associated to the mesh
 mesh points. The global ids correspond to the position in the solution vector
 - this array is of size iNumberOfUnknowns

*/

extern HMG_EXPORT PetscErrorCode HMGSetUnknownsPerNodes ( hmgInputDataPointer iHmgInputData, PetscInt iNumberOfMeshPoints,
                                                          PetscInt * iNumberOfUnknownsPerMeshPoints, PetscInt * iFirstIndexGlobalIdsPerMeshPoint,
                                                          PetscInt iNumberOfUnknowns, PetscInt * iUnknownGlobalIds );

//----------------------------------------------------------------------------
/*! HMGSetLagrangeDegreesOfFreedom

Set the rows of the global matrix that corresponds to Lagrange multipliers rather than
solution unknowns.

iHMG: the HMG context

iNumberOfLagrangeMultipliers:  number of Lagrange multipliers

iLagrangeMultipliersGlobalIds: corresponds to the locations of the solution vector where the
 matrix contains a Lagrange multiplier rather (the rows of the matrix
 that do not corresponds to an unknown of the global problem).
 - this array is of dimension iNumberOfLagrangeMultipliers

*/

extern HMG_EXPORT PetscErrorCode HMGSetLagrangeDegreesOfFreedom ( hmgInputDataPointer iHmgInputData, PetscInt iNumberOfLagrangeMultipliers,
                                                                   PetscInt * iLagrangeMultipliersGlobalIds );

//----------------------------------------------------------------------------
/*! HMGSetMonitor

Prints out information concerning the execution of HMG.
Available options:

hmgVisualizeCoarseMeshes:    VISU_OFF, VISU_ON
hmgWriteCoarseMeshesMED:     WRITE_MESHES_MED_OFF, WRITE_MESHES_MED_ON
hmgWriteCoarseMatricies :    WRITE_MATRICIES_OFF, WRITE_MATRICIES_ASCII_MATLAB, WRITE_MATRICIES_ASCII_DENSE
hmgWriteCoarseMeshesQuality: WRITE_MESHES_QUALITY_OFF, WRITE_MESHES_QUALITY_ON
hmgWritePerformanceMeasures: WRITE_PERFORMANCE_OFF, WRITE_PERFORMANCE_BASIC, WRITE_PERFORMANCE_DETAILED

*/

extern HMG_EXPORT PetscErrorCode HMGSetMonitor ( hmgInputDataPointer iHmgInputData,
                                                 hmgVisualizeCoarseMeshes iVisualizeCoarseMeshes,
                                                 hmgWriteCoarseMeshesMED iWriteCoarseMeshesMED,
                                                 hmgWriteCoarseMatricies iWriteCoarseMatricies,
                                                 hmgWriteCoarseMeshesQuality iWriteCoarseMeshesQuality,
                                                 hmgWritePerformanceMeasures iWritePerformanceMeasure);

#ifdef __cplusplus
}
#endif

#endif



