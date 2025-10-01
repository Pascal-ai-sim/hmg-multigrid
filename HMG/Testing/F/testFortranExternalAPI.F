!
!   Description: Solves a tridiagonal linear system with KSP.
!
!/*T
!   Concepts: KSP^solving a system of linear equations
!   Processors: 1
!T*/
! -----------------------------------------------------------------------

      program main
      implicit none

! - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -
!                    Include files
! - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -
!
!  This program uses CPP for preprocessing, as indicated by the use of
!  PETSc include files in the directory petsc/include/finclude.  This
!  convention enables use of the CPP preprocessor, which allows the use
!  of the #include statements that define PETSc objects and variables.
!
!  Use of the conventional Fortran include statements is also supported
!  In this case, the PETsc include files are located in the directory
!  petsc/include/foldinclude.
!
!  Since one must be very careful to include each file no more than once
!  in a Fortran routine, application programmers must exlicitly list
!  each file needed for the various PETSc components within their
!  program (unlike the C/C++ interface).
!
!  See the Fortran section of the PETSc users manual for details.
!
!  The following include statements are required for KSP Fortran programs:
!     petsc.h       - base PETSc routines
!     petscvec.h    - vectors
!     petscmat.h    - matrices
!     petscksp.h    - Krylov subspace methods
!     petscpc.h     - preconditioners
!  Other include statements may be needed if using additional PETSc
!  routines in a Fortran program, e.g.,
!     petscviewer.h - viewers
!     petscis.h     - index sets
!
#include "finclude/petsc.h"
#include "finclude/petscvec.h"
#include "finclude/petscmat.h"
#include "finclude/petscksp.h"
#include "finclude/petscpc.h"
#include "finclude/petscmg.h"
#include "finclude/petscsys.h"
#include "hmgExternalAPI_f.h"
!
! - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -
!                   Variable declarations
! - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -
!
!  Variables:
!     ksp     - linear solver context
!     ksp      - Krylov subspace method context
!     pc       - preconditioner context
!     x, b, u  - approx solution, right-hand-side, exact solution vectors
!     A        - matrix that defines linear system
!     its      - iterations for convergence
!     norm     - norm of error in solution
!
      Vec              x,b,u
      Mat              A
      KSP              ksp
      PC               pc
      double precision norm,tol
      PetscErrorCode   ierr
      PetscInt         i,j,n,col(3)
      PetscInt         its,i1,i2,i3
      parameter        (n=20)
      PetscInt         NumPoints
      parameter        (NumPoints = n*n)
      PetscTruth       flg
      PetscMPIInt      size,rank
      PetscScalar      none_int,one,value(3)

      PetscReal        PointsCoords(NumPoints*2)
      PetscInt         PointsIds(NumPoints)
      PetscReal        h, xx, yy
      PetscInt         NumElements
      parameter        (NumElements = (n-1)*(n-1)*2)
      PetscInt         MeshElements(NumElements*3)
      PetscInt         ElementsIds(NumElements)
      PetscInt         index, indexId
      PetscInt         pointIndex
      PetscInt         firstIndex
      PetscInt         secondIndex

!   Declaration for hmg
      hmgInputDataPointer inputDataPointer

! - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -
!                 Beginning of program
! - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

      call PetscInitialize(PETSC_NULL_CHARACTER,ierr)
      call MPI_Comm_size(PETSC_COMM_WORLD,size,ierr)
      if (size .ne. 1) then
         call MPI_Comm_rank(PETSC_COMM_WORLD,rank,ierr)
         if (rank .eq. 0) then
            write(6,*) 'This is a uniprocessor example only!'
         endif
         SETERRQ(1,' ',ierr)
      endif
      none_int = -1.0
      one  = 1.0
      i1 = 1
      i2 = 2
      i3 = 3

! - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -
!         Create the underlying mesh
! - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -
!      The element size
       h = 0.1
       xx=0.
       yy=0.
!      First index is 0 in hmg
       index=0
       do 1 i=1, n
         xx = 0
         do 2 j=1, n
           PointsIds(index) = index
           pointIndex = (i-1)*n*2 + (j-1)*2 + 1
           PointsCoords( pointIndex  ) = xx
           PointsCoords( pointIndex +1) = yy
           xx = xx + h
           index = index + 1
 2       enddo
       yy = yy + h
 1     enddo

!      The element connectivity
       index = 1
!      First index is 0 in hmg
       indexId = 1
       do 3 i=1, n-1
         do 4 j=1, n-1
!          1st element of the block
           firstIndex  = (i-1)*n + j
           secondIndex = (i  )*n + j
!          The -1 is because first index starts at 0 in hmg
           MeshElements(index + 0) = firstIndex  + 0 -1
           MeshElements(index + 1) = firstIndex  + 1 -1
           MeshElements(index + 2) = secondIndex + 1 -1
!          2nd element of the block
           MeshElements(index + 3) = firstIndex  + 0 -1
           MeshElements(index + 4) = secondIndex + 1 -1
           MeshElements(index + 5) = secondIndex + 0 -1
!          Element Ids
           ElementsIds(indexId + 0) = indexId
           ElementsIds(indexId + 1) = indexId + 1
           index = index + 6
           indexId = indexId + 2
 4       enddo
 3     enddo


! - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -
!         Compute the matrix and right-hand-side vector that define
!         the linear system, Ax = b.
! - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

!  Create matrix.  When using MatCreate(), the matrix format can
!  be specified at runtime.

      call MatCreate(PETSC_COMM_WORLD,A,ierr)
      call MatSetSizes(A,PETSC_DECIDE,PETSC_DECIDE,
     &                 NumPoints,NumPoints,ierr)
      call MatSetFromOptions(A,ierr)

!  Assemble matrix.
!   - Note that MatSetValues() uses 0-based row and column numbers
!     in Fortran as well as in C (as set here in the array "col").

      value(1) = -1.0
      value(2) = 2.0
      value(3) = -1.0
      do 50 i=1,NumPoints-2
         col(1) = i-1
         col(2) = i
         col(3) = i+1
         call MatSetValues(A,i1,i,i3,col,value,INSERT_VALUES,ierr)
  50  continue
      i = NumPoints - 1
      col(1) = NumPoints - 2
      col(2) = NumPoints - 1
      call MatSetValues(A,i1,i,i2,col,value,INSERT_VALUES,ierr)
      i = 0
      col(1) = 0
      col(2) = 1
      value(1) = 2.0
      value(2) = -1.0
      call MatSetValues(A,i1,i,i2,col,value,INSERT_VALUES,ierr)
      call MatAssemblyBegin(A,MAT_FINAL_ASSEMBLY,ierr)
      call MatAssemblyEnd(A,MAT_FINAL_ASSEMBLY,ierr)

!  Create vectors.  Note that we form 1 vector from scratch and
!  then duplicate as needed.

      call VecCreate(PETSC_COMM_WORLD,x,ierr)
      call VecSetSizes(x,PETSC_DECIDE,NumPoints,ierr)
      call VecSetFromOptions(x,ierr)
      call VecDuplicate(x,b,ierr)
      call VecDuplicate(x,u,ierr)

!  Set exact solution; then compute right-hand-side vector.

      call VecSet(u,one,ierr)
      call MatMult(A,u,b,ierr)

! - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -
!          Create the linear solver and set various options
! - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

!  Create linear solver context

      call KSPCreate(PETSC_COMM_WORLD,ksp,ierr)
      CHKERRQ(ierr)

!  Set operators. Here the matrix that defines the linear system
!  also serves as the preconditioning matrix.

      call KSPSetOperators(ksp,A,A,DIFFERENT_NONZERO_PATTERN,ierr)

!  Set linear solver defaults for this problem (optional).
!   - By extracting the KSP and PC contexts from the KSP context,
!     we can then directly directly call any KSP and PC routines
!     to set various options.
!   - The following four statements are optional; all of these
!     parameters could alternatively be specified at runtime via
!     KSPSetFromOptions();

!  Previous calls to preconditioner are removed to use HMG instead
!      call KSPGetPC(ksp,pc,ierr)
!      call PCSetType(pc,PCJACOBI,ierr)
      tol = 1.d-7
      call KSPSetTolerances(ksp,tol,PETSC_DEFAULT_DOUBLE_PRECISION,
     &     PETSC_DEFAULT_DOUBLE_PRECISION, PETSC_DEFAULT_INTEGER, ierr)

! ------------------------------------------------------------
!     -- Preparation for hmg (see hmgExternalAPI.h for documentation)
!        The functions must be called in the following order
!         - PETSc function KSPCreate and others to prepare
!         - HMGCreate
!         - HMGSetMeshPoints
!         - HMGSetMeshElements
!         - optional methods that can be called in any order
!         -# HMGSetMultigridOptions
!         -# HMGSetUnknownsPerNodes
!         -# HMGSetLagrangeDegreesOfFreedom
!         -# HMGSetMonitor
!         - HMGSetup
!         - HMGDestroy
!         - PETSc KSPSolve and others to cleanup etc.
! ------------------------------------------------------------
      call HMGCreate(ksp, inputDataPointer, ierr)
      CHKERRQ(ierr)

!     For this simple exemple the dimension of the mesh is always 2
      call HMGSetMeshPoints ( inputDataPointer, 2, NumPoints,
     &                        PointsCoords, PointsIds, ierr)
      CHKERRQ(ierr)

!
      call HMGSetMeshElements (inputDataPointer, TRIANGLE_3,NumElements,
     &                          MeshElements, ElementsIds, ierr )
      CHKERRQ(ierr)

!     mis: maximal indepedent set
!     hmg: hybrid multigrid with amg type criteria for the selection
!     of coarse points

	  call HMGSetMultigridOptions(inputDataPointer, mis,
     &                            PC_MG_MULTIPLICATIVE,
#if (PETSC_VERSION_MAJOR == 3)
     &                            PC_MG_CYCLE_W,
#else
     &                            PC_MG_W_CYCLE,
#endif
     &                            PCSOR,
     &                            2, 2, 3, 100, ierr)
      CHKERRQ(ierr)

!     Could add HMGSetUnknownsPerNodes


!     Could add HMGSetLagrangeDegreesOfFreedom

!     Add -> HMGSetMonitor
	  call HMGSetMonitor(inputDataPointer, VISU_ON,
     &                   WRITE_MESHES_MED_OFF,
     &                   WRITE_MATRICIES_OFF,
     &                   WRITE_MESHES_QUALITY_OFF,
     &                   WRITE_PERFORMANCE_OFF, ierr)
      CHKERRQ(ierr)

!  Add -> HMGSetup
      call HMGSetup(inputDataPointer, ierr)
      CHKERRQ(ierr)

!  Set runtime options, e.g.,
!      -ksp_type <type> -pc_type <type> -ksp_monitor -ksp_rtol <rtol>
!  These options will override those specified above as long as
!  KSPSetFromOptions() is called _after_ any other customization
!  routines.

      call KSPSetFromOptions(ksp,ierr)

      call PetscOptionsSetValue('-pc_mg_monitor','',ierr)
      
      call KSPMonitorSet(ksp,KSPMonitorTrueResidualNorm,
     &         PETSC_NULL_OBJECT,PETSC_NULL_FUNCTION,ierr)

! - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -
!                      Solve the linear system
! - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

      call KSPSolve(ksp,b,x,ierr)

!  View solver info; we could instead use the option -ksp_view

      call KSPView(ksp,PETSC_VIEWER_STDOUT_WORLD,ierr)

! - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -
!                      Check solution and clean up
! - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

!  Check the error

      call VecAXPY(x,none_int,u,ierr)
      call VecNorm(x,NORM_2,norm,ierr)
      call KSPGetIterationNumber(ksp,its,ierr)
      if (norm .gt. 1.e-12) then
        write(6,100) norm,its
      else
        write(6,200) its
      endif
 100  format('Norm of error = ',e10.4,',  Iterations = ',i5)
 200  format('Norm of error < 1.e-12,Iterations = ',i5)

!  Free work space.  All PETSc objects should be destroyed when they
!  are no longer needed.

!  Add -> HMGDestroy
      call HMGDestroy(inputDataPointer, ierr)
      CHKERRQ(ierr)

      call VecDestroy(x,ierr)
      call VecDestroy(u,ierr)
      call VecDestroy(b,ierr)
      call MatDestroy(A,ierr)
      call KSPDestroy(ksp,ierr)
      call PetscFinalize(ierr)

      end
