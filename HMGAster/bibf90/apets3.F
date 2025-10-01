      SUBROUTINE APETS3(ACTION,KPTSC)
      IMPLICIT NONE
!           CONFIGURATION MANAGEMENT OF EDF VERSION                  
!& MODIF APETS3 PETSC  DATE 23/11/2010   AUTEUR DESOZA T.DESOZA 
! ================================================================== 
! COPYRIGHT (C) 1991 - 2008  EDF R&D              WWW.CODE-ASTER.ORG 
!                                                                    
! THIS PROGRAM IS FREE SOFTWARE; YOU CAN REDISTRIBUTE IT AND/OR      
! MODIFY IT UNDER THE TERMS OF THE GNU GENERAL PUBLIC LICENSE AS     
! PUBLISHED BY THE FREE SOFTWARE FOUNDATION; EITHER VERSION 2 OF THE 
! LICENSE, OR (AT YOUR OPTION) ANY LATER VERSION.                    
! THIS PROGRAM IS DISTRIBUTED IN THE HOPE THAT IT WILL BE USEFUL,    
! BUT WITHOUT ANY WARRANTY; WITHOUT EVEN THE IMPLIED WARRANTY OF     
! MERCHANTABILITY OR FITNESS FOR A PARTICULAR PURPOSE. SEE THE GNU   
! GENERAL PUBLIC LICENSE FOR MORE DETAILS.                           
!                                                                    
! YOU SHOULD HAVE RECEIVED A COPY OF THE GNU GENERAL PUBLIC LICENSE  
! ALONG WITH THIS PROGRAM; IF NOT, WRITE TO : EDF R&D CODE_ASTER,    
!    1 AVENUE DU GENERAL DE GAULLE, 92141 CLAMART CEDEX, FRANCE.     
! ================================================================== 
      CHARACTER*(*) ACTION
      INTEGER      KPTSC
!--------------------------------------------------------------
!
!---------------------------------------------------------------

#ifdef _HAVE_PETSC

!================================================================
#include "include/finclude/petsc.h"
#include "include/finclude/petscvec.h"
#include "include/finclude/petscmat.h"
#include "include/finclude/petscksp.h"
#include "include/finclude/petscpc.h"
#include "include/finclude/petscmg.h"
#include "hmgExternalAPI_f.h"
!================================================================
! --- DECLARATIONS NORMALISEES JEVEUX ----------------------------
      INTEGER ZI
      COMMON /IVARJE/ZI(1)
      REAL*8 ZR
      COMMON /RVARJE/ZR(1)
      COMPLEX*16 ZC
      COMMON /CVARJE/ZC(1)
      LOGICAL ZL
      COMMON /LVARJE/ZL(1)
      CHARACTER*8 ZK8
      CHARACTER*16 ZK16
      CHARACTER*24 ZK24
      CHARACTER*32 ZK32, JEXNUM, JEXATR
      CHARACTER*80 ZK80
      COMMON /KVARJE/ZK8(1),ZK16(1),ZK24(1),ZK32(1),ZK80(1)
!================================================================
! DECLARATIONS DE VARIABLES
!
      INTEGER NMXINS
      PARAMETER (NMXINS=5)

      INTEGER JSLVK,JSLVR,JSLVI
      INTEGER NIREMP,NSMDI
      INTEGER ITLISS,NBNIV
      INTEGER JREFA,JCOOR,JCONX,JPOIN,JTYPM

      CHARACTER*8  NOMA,LISSEU,DERAF,CYCL
      CHARACTER*24 PRECON
      CHARACTER*19 NOMAT,NOSOLV,SOLVBD
      CHARACTER*14 NONU
      CHARACTER*4  KBID

      REAL*8 FILLIN

!
!     -- ON STOCKE AU PLUS NMXINS INSTANCES DE PETSC
!     -- PLUS PRECISEMENT LES MATRICES, SOLVEURS, ETC
      CHARACTER*19 NOMATS(NMXINS),NOSOLS(NMXINS)
      CHARACTER*14 NONUS(NMXINS)
      Mat      Ap(NMXINS)
      KSP      Kp(NMXINS)
      COMMON /SPETSC/ Ap,Kp,NOMATS,NOSOLS,NONUS
      
      
!      -- SUBROUTINES EXTERNES POUR L'UTILISATION DU 
!      -- PRECONDITIONNEUR SIMPLE PRECISION LDLT_SP 
       external LDSP1
       external LDSP2
!     -- COMMON POUR L'UTILISATION DU PRECONDITIONNEUR
!     -- SIMPLE PRECISION LDLT_SP
      COMMON /LDLTSP/xlocal,xscatt,xglobal,SOLVBD,NOMAT,NOSOLV
      
C     Voir si on ne peut pas mettre ce pointeur dans une adresse JEVEUX
      COMMON /CHMG/ inputDataPointer
!=================================================================
!  Variables PETSc
!
!  A       - matrix that defines linear system
!  ksp    - KSP context
!  x, b - approx solution, RHS vectors
!
      PetscMPIInt rang,size,ier
      PetscInt fill,ierr,NEQ
      PetscReal fillp
      Vec xlocal,xglobal
      VecScatter   xscatt
      Mat A
      KSP ksp,kspp
      PC  pc,pcp
      PCType  pcliss
      PetscInt monDeraf
      PetscInt monCycl
C     Declaration for hmg
      hmgInputDataPointer inputDataPointer
!=================================================================
      CALL JEMARQ()

!     -- ON RECUPERE DANS LE COMMON L'INSTANCE COURANTE
      NOMAT=NOMATS(KPTSC)
      NOSOLV=NOSOLS(KPTSC)
      NONU=NONUS(KPTSC)
      A=Ap(KPTSC)
      ksp=Kp(KPTSC)

      CALL JEVEUO(NOSOLV//'.SLVK','L',JSLVK)
      CALL JEVEUO(NOSOLV//'.SLVR','L',JSLVR)
      CALL JEVEUO(NOSOLV//'.SLVI','L',JSLVI)
      PRECON = ZK24(JSLVK-1+2)
      LISSEU = ZK24(JSLVK-1+7)
      DERAF  = ZK24(JSLVK-1+8)
      CYCL   = ZK24(JSLVK-1+9)
      FILLIN = ZR(JSLVR-1+3)
      NIREMP = ZI(JSLVI-1+3)
      NBNIV  = ZI(JSLVI-1+4)
      ITLISS = ZI(JSLVI-1+5)

      fill=NIREMP
      fillp=FILLIN

!     ----- RECUPERE LE RANG DU PROCESSUS
      CALL MPI_COMM_RANK(PETSC_COMM_WORLD, rang, ier)
      CALL MPI_COMM_SIZE(PETSC_COMM_WORLD, size, ier)
      
!     -- TRAITEMENT PARTICULIER DU PRECONDITIONNEUR LDLT_SP
!     -----------------------------------------------------
      IF (PRECON.EQ.'LDLT_SP') THEN
        IF (ACTION.EQ.'PRERES') THEN
!         LDLT_SP EST MIS EN OEUVRE PAR DES APPELS A 2 ROUTINES EXTERNES
          call KSPGetPC(ksp,pc,ierr)
          call PCSetType(pc,PCSHELL,ierr)
          call PCShellSetSetUp(pc,LDSP1,ierr)
          call PCShellSetApply(pc,LDSP2,ierr)
!         CREATION DES VECTEURS TEMPORAIRES UTILISES DANS LDLT_SP
          CALL JELIRA(NONU//'.SMOS.SMDI','LONMAX',NSMDI,KBID)
          NEQ=NSMDI
          call VecCreateMPI(PETSC_COMM_WORLD,PETSC_DECIDE,NEQ,xlocal,
     &                                                             ierr)
          CALL ASSERT(ierr.EQ.0)
          call VecCreateSeq(PETSC_COMM_SELF,NEQ,xglobal,ierr)
          CALL ASSERT(ierr.EQ.0)
          call VecScatterCreateToAll(xlocal,xscatt,xglobal,ierr)
          CALL ASSERT(ierr.EQ.0)
!         CREATION SOLVEUR BIDON SIMPLE PRECISION
          SOLVBD=ZK24(JSLVK-1+3)
          CALL CRSMSP(SOLVBD,NOMAT)
!         INSTANCIATION DU PRECONDITIONNEUR
          call PCSetUp(pc,ierr)
          CALL ASSERT(ierr.EQ.0)
        ELSE IF (ACTION.EQ.'RESOUD') THEN
!         CREATION SOLVEUR BIDON SIMPLE PRECISION
          SOLVBD=ZK24(JSLVK-1+3)
          CALL CRSMSP(SOLVBD,NOMAT)
        ENDIF
        GOTO 999
      ENDIF


!     -- TRAITEMENT DES AUTRES PRECONDITIONNEURS
!     ------------------------------------------
      IF (size.GT.1) THEN
         IF (ACTION.NE.'RESOUD') GOTO 999
! EN PARALLELE, ON NE PREPARE PAS LE PRECONDITIONNEUR TT DE SUITE
! CAR ON NE VEUT PAS ETRE OBLIGE D'APPELER KSPSetUp
         kspp=ksp
         call KSPGetPC(kspp,pcp,ierr)
         call PCSetType(pcp,PCBJACOBI,ierr)
         call KSPSetUp(kspp,ierr)
         call PCBJacobiGetSubKSP(pcp,PETSC_NULL_INTEGER,
     &                               PETSC_NULL_INTEGER,ksp,ierr)
      ELSE
! size.LE.1 i.e. SEQUENTIEL
         IF (ACTION.NE.'PRERES') GOTO 999
      END IF

!     -- choix du preconditionneur :
!     -------------------------------
! ("LDLT_INC","JACOBI","SOR"),defaut="LDLT_INC" ),
      call KSPGetPC(ksp,pc,ierr)
      IF (PRECON.eq.'LDLT_INC') THEN
         call PCSetType(pc,PCILU,ierr)
         call PCFactorSetLevels(pc,fill,ierr)
         call PCFactorSetFill(pc,fillp,ierr)
         call PCFactorSetMatOrderingType(pc,MATORDERING_NATURAL,ierr)
      ELSEIF (PRECON.eq.'JACOBI') THEN
         call PCSetType(pc,PCJACOBI,ierr)
      ELSEIF (PRECON.eq.'SOR') THEN
         call PCSetType(pc,PCSOR,ierr)
      ELSEIF (PRECON.eq.'HMG') THEN
! ------------------------------------------------------------
!     -- Preparation de hmg (voir hmgExternalAPI.h)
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

C        Recuperation du maillage
         CALL JEVEUO(NOMAT//'.REFA','L',JREFA)
         NOMA=ZK24(JREFA-1+1)
C        --- RECUPERATION DES VECTEURS COORDONNEES DES NOEUDS JCOOR
C                         DU  VECTEUR DES CONNECTIVITES
C                         DU  POINTEUR SUR LES CONNECTIVITES
C                         DU  POINTEUR SUR LES TYPES DE MAILLE
         CALL JEVEUO(NOMA//'.COORDO    .VALE'        ,'L',JCOOR)
         CALL JEVEUO(NOMA//'.CONNEX'                 ,'L',JCONX)
         CALL JEVEUO(JEXATR(NOMA//'.CONNEX','LONCUM'),'L',JPOIN)
         CALL JEVEUO(NOMA//'.TYPMAIL        '        ,'L',JTYPM)

         call copieMaillageDansHMG(inputDataPointer, NOMA, ZR(JCOOR),
     &                            ZI(JCONX), ZI(JPOIN), ZI(JTYPM), ierr)
         CALL ASSERT(ierr.EQ.0)
         
         call copieDDLsDansHMG ( inputDataPointer, NOMA, KPTSC, ierr )
         CALL ASSERT(ierr.EQ.0)
         
         
!------------------------------------------------------------------------------------------------------------------
!   Specifies the criteria used to select the mesh points that are promotted from a fine
!   mesh to the next coarse level mesh in the multigrid.
!
!   iHMG: the hmg context
!
!   iCoarseningType: the type of mesh coarsening used in the hybrid multigrid method.
!    - "mis" is for Maximal Independent Set
!    - "hmg" is for Hybrid Algebraic-Geometric MultiGrid.
!
!   iPCMGType: the PETSc multigrid type (from PCMGType doc):
!    - PC_MG_MULTIPLICATIVE (default)  - traditional V or W cycle as determined by PCMGSetCycles()
!    - PC_MG_ADDITIVE  - the additive multigrid preconditioner where all levels are smoothed before
!      updating the residual. This only uses the down smoother, in the preconditioner the upper smoother
!      is ignored
!    - PC_MG_FULL - same as multiplicative except one also performs grid sequencing, that is starts on
!      the coarsest grid, performs a cycle, interpolates to the next, performs a cycle etc
!    - PC_MG_KASKADE - like full multigrid except one never goes back to a coarser level from a finer
!
!   iNumberOfLevels: number of levels in the multigrid. The minimum value is 2 which corresponds to
!     only one coarse mesh created (the number of levels includes the fine mesh).
!     For letting hmg automatically determine the number of levels set it to -1
!
!   iPCMGCycleType: the type of multigrid cycle ( PC_MG_V_CYCLE or PC_MG_W_CYCLE )
!
!   iNumberOfPreSmoothing: number of smoothing before multigrid correction
!
!   iNumberOfPostSmooth: number of smoothing after multigrid correction
!
!   iMinNumberOfPointsForCoarsestMesh: specify the tentative minimum number of points that must be present in the coarse mesh.
!                                      During the construction of the multigrid, if a coarse mesh has fewer mesh points than
!                                      the specified value, no other coarse level will be generated even if the iNumberOfLevels
!                                      has not been reached yet.
!------------------------------------------------------------------------------------------------------------------
         IF (CYCL.eq.'V') THEN
           monCycl=PC_MG_V_CYCLE
         ELSEIF (CYCL.eq.'W') THEN
           monCycl=PC_MG_W_CYCLE
         ELSE 
            write(6,*) 'Cycle non reconnu......'
            call abort
         ENDIF
         
         IF (LISSEU.eq.'LDLT_INC') THEN
           pcliss=PCILU
         ELSEIF (LISSEU.eq.'JACOBI') THEN
           pcliss=PCJACOBI
         ELSEIF (LISSEU.eq.'SOR') THEN
           pcliss=PCSOR
         ELSEIF (LISSEU.eq.'BLOCJACO') THEN
           pcliss=PCHMGPBJACOBI
         ELSEIF (LISSEU.eq.'ASM') THEN
           pcliss=PCASM
         ELSE 
            write(6,*) 'Lisseur non reconnu......'
            call abort
         ENDIF
         
         IF (DERAF.eq.'ISOTROPE') THEN
           monDeraf=mis
         ELSEIF (DERAF.eq.'ANISOTRO') THEN
           monDeraf=hmg
         ELSE 
            write(6,*) 'Deraffinement non reconnu......'
            call abort
         ENDIF
         
         call HMGSetMultigridOptions(inputDataPointer, monDeraf,  
     &                               PC_MG_MULTIPLICATIVE,monCycl,
C     &                               PC_MG_FULL,monCycl,
     &                               pcliss, ITLISS, ITLISS, NBNIV,
     &                               200, ierr)
         CALL ASSERT(ierr.EQ.0)
         
!------------------------------------------------------------------------------------------------------------------
!  Prints out information concerning the execution of HMG.
!  Available options:
!
!  hmgVisualizeCoarseMeshes:    VISU_OFF, VISU_ON
!  hmgWriteCoarseMeshesMED:     WRITE_MESHES_MED_OFF, WRITE_MESHES_MED_ON
!  hmgWriteCoarseMatricies :    WRITE_MATRICIES_OFF, WRITE_MATRICIES_ASCII_MATLAB, WRITE_MATRICIES_ASCII_DENSE
!  hmgWriteCoarseMeshesQuality: WRITE_MESHES_QUALITY_OFF, WRITE_MESHES_QUALITY_ON
!  hmgWritePerformanceMeasures: WRITE_PERFORMANCE_OFF, WRITE_PERFORMANCE_BASIC, WRITE_PERFORMANCE_DETAILED
!------------------------------------------------------------------------------------------------------------------


         call HMGSetMonitor(inputDataPointer ,VISU_OFF,
     &                      WRITE_MESHES_MED_OFF,
     &                      WRITE_MATRICIES_OFF,
     &                      WRITE_MESHES_QUALITY_OFF, 
     &                      WRITE_PERFORMANCE_DETAILED, ierr)
         CALL ASSERT(ierr.EQ.0)
         
         call PetscOptionsSetValue('-pc_mg_monitor','',ierr)
         CALL ASSERT(ierr.EQ.0)
         
         call HMGSetup(inputDataPointer, ierr)
         CALL ASSERT(ierr.EQ.0)
         
         
C         On détruire les objets passés à HMG dans copieMaillageDansHMG.F
         CALL JEDETC('V','&&HMGMAI',1)
C         On détruire les objets passés à HMG dans copieDDLsDansHMG.F
         CALL JEDETC('V','&&HMGDDL',1)
         
         
      ELSE
         CALL ASSERT(.FALSE.)
      ENDIF
      call PCSetUp(pc,ierr)
      CALL ASSERT(ierr.EQ.0)

      
      
999   CONTINUE

      CALL JEDEMA()

#endif

      END
