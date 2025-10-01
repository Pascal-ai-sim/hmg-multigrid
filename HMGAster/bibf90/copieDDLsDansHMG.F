      SUBROUTINE copieDDLsDansHMG ( inputDataPointer, NOMA,KPTSC, ierr )
C-----------------------------------------------------------------------
C     TRANSFERT DES DDLS DE CODE_ASTER VERS HMG
C
C-----------------------------------------------------------------------
C     ENTREE:
C       inputDataPointer  : POINTEUR VERS LA SD HMG
C       KPTSC (I)         : INDICE DES INSTANCES PETSC DANS Ap,Kp
C
C     SORTIE:
C       ierr   : CODE RETOUR
C-----------------------------------------------------------------------
C
      IMPLICIT NONE
C
C 0.1. ==> ARGUMENTS
C
      CHARACTER*8   NOMA
      INTEGER*4     ierr
      INTEGER      KPTSC
C
#ifdef _HAVE_PETSC

C================================================================
C INCLUDE POUR HMG
#include "include/finclude/petsc.h"
#include "include/finclude/petscvec.h"
#include "include/finclude/petscmat.h"
#include "include/finclude/petscksp.h"
#include "include/finclude/petscpc.h"
#include "hmgExternalAPI_f.h"
C================================================================
      hmgInputDataPointer   inputDataPointer
C 0.2. ==> COMMUNS
C
C     ----------- COMMUNS NORMALISES  JEVEUX  --------------------------
      INTEGER ZI
      CHARACTER*8  ZK8
      CHARACTER*16 ZK16
      CHARACTER*24 ZK24
      CHARACTER*32 ZK32
      CHARACTER*80 ZK80
      REAL*8 ZR
      COMMON /RVARJE/ZR(1)
      COMMON /IVARJE/ZI(1)
      COMMON /KVARJE/ZK8(1),ZK16(1),ZK24(1),ZK32(1),ZK80(1)
      INTEGER*4 ZI4
      COMMON /I4VAJE/ZI4(1)
      CHARACTER*32     JEXNUM, JEXNOM, JEXATR, JEXR8
C     -----  FIN  COMMUNS NORMALISES  JEVEUX --------------------------
C
C 0.3. ==> VARIABLES LOCALES
C
      INTEGER NMXINS
      PARAMETER (NMXINS=5)
C
      CHARACTER*6 NOMPRO
      PARAMETER ( NOMPRO = 'HMGDDL' )
C
      INTEGER NUMNO, NEQ,IBID
      INTEGER IER, NBNOE,JPRNO,JNUEQ,JDELG,JNBDDL,JDDL1,JDDLPH
      INTEGER I, TYP,NBPHYS,NBLAGR,POSDDL,NUMDDL,DDL1
      INTEGER IFM, NIVINF,IRET, NEC,JDDLLA,NBDDL
C
      CHARACTER*14 NONU
      CHARACTER*8 K8BID,NOMGD
      CHARACTER*19 PRCHNO
      CHARACTER*1 K1BID
!
!     -- ON STOCKE AU PLUS NMXINS INSTANCES DE PETSC
!     -- PLUS PRECISEMENT LES MATRICES, SOLVEURS, ETC
      CHARACTER*19 NOMATS(NMXINS),NOSOLS(NMXINS)
      CHARACTER*14 NONUS(NMXINS)
      Mat      Ap(NMXINS)
      KSP      Kp(NMXINS)
      COMMON /SPETSC/ Ap,Kp,NOMATS,NOSOLS,NONUS
!=================================================================

C====
C 1. PREALABLES
C====
C
      CALL JEMARQ()
C
      CALL INFNIV ( IFM, NIVINF )

!     -- ON RECUPERE DANS LE COMMON L'INSTANCE COURANTE
      NONU=NONUS(KPTSC)

      CALL JELIRA(NONU//'.SMOS.SMDI','LONMAX',NEQ,K8BID)


C====
C 1.1 RECUPERATION DES INFORMATIONS SUR LE MAILLAGE
C====
C
C     --- NBNOE = NOMBRE DE NOEUDS DU MAILLAGE (RECUPERATION VALEUR)
      CALL DISMOI('F','NB_NO_MAILLA',NOMA,'MAILLAGE',NBNOE,K8BID,IER)
C
C     --- DESTRUCTION DE ZONES DE TRAVAIL
      CALL JEEXIN(NOMPRO//'.NBDDL',IRET)
      IF(IRET.NE.0) CALL JEDETR(NOMPRO//'.NBDDL')
      CALL JEEXIN(NOMPRO//'.DDL1',IRET)
      IF(IRET.NE.0) CALL JEDETR(NOMPRO//'.DDL1')
      CALL JEEXIN(NOMPRO//'.NUMDDL',IRET)
      IF(IRET.NE.0) CALL JEDETR(NOMPRO//'.NUMDDL')
      CALL JEEXIN(NOMPRO//'.PHYS',IRET)
      IF(IRET.NE.0) CALL JEDETR(NOMPRO//'.PHYS')
      CALL JEEXIN(NOMPRO//'.LAGR',IRET)
      IF(IRET.NE.0) CALL JEDETR(NOMPRO//'.LAGR')
      
C     --- RECUPERATION DES OBJETS LIES A LA NUMEROTATION
      CALL DISMOI('F','PROF_CHNO',NONU,'NUME_DDL',IBID,PRCHNO,IBID)
      CALL JENONU(JEXNOM(PRCHNO//'.LILI','&MAILLA'),IBID)
      CALL JEVEUO(JEXNUM(PRCHNO//'.PRNO',IBID),'L',JPRNO)
      CALL JEVEUO(PRCHNO//'.NUEQ','L',JNUEQ)
      CALL JEVEUO(PRCHNO//'.DELG','L',JDELG)

C     --- OBTENTION DU NOMBRE D'ENTIERS CODES POUR LA GRANDEUR
      CALL DISMOI('F','NOM_GD',PRCHNO(1:14),'NUME_DDL',IBID,NOMGD,IER)
      CALL DISMOI('F','NB_EC',NOMGD,'GRANDEUR',NEC,K8BID,IER)

C     --- COMPTAGE DES INCONNUES PHYSIQUES ET LAGRANGE
      CALL WKVECT(NOMPRO//'.LAGR',  'V V S', NEQ, JDDLLA)
      NBPHYS=0
      NBLAGR=0
      DO 5 I=1,NEQ
        IF (ZI(JDELG-1+I).EQ.0) THEN
          NBPHYS=NBPHYS+1
        ELSE
          ZI4(JDDLLA+NBLAGR)=I
          NBLAGR=NBLAGR+1
        ENDIF
 5    CONTINUE

C     --- ALLOCATION DE ZONES DE TRAVAIL
      CALL WKVECT(NOMPRO//'.NBDDL', 'V V S', NBNOE,  JNBDDL)
      CALL WKVECT(NOMPRO//'.DDL1',  'V V S', NBNOE,  JDDL1)
      CALL WKVECT(NOMPRO//'.PHYS',  'V V S', NBPHYS, JDDLPH)

C     --- STOCKAGE DES NUMÉROS DES DDLS PORTES PAR LES NOEUDS
      DDL1=0
      DO 10 NUMNO = 1, NBNOE
        
C        NOMBRE DE DDLS DE CE NOEUD
         NBDDL=ZI(JPRNO+(NUMNO-1)*(2+NEC)-1+2)
         ZI4(JNBDDL-1+NUMNO) = NBDDL

C        PREMIER INDEX DES DDLS DE CE NOEUD
         ZI4(JDDL1-1+NUMNO)=DDL1

C        NUMEROS DES DDLS DE CE NOEUD
         POSDDL = ZI(JPRNO+(NUMNO-1)*(2+NEC)-1+1)
         DO 20 I=1,NBDDL
           NUMDDL = ZI(JNUEQ-1+POSDDL+I-1)
C          ON STOCKE LES NUMEROS D'INCONNUES A PARTIR DE 0 (D'OU NUMDDL"-1")
           ZI4(JDDLPH+DDL1+I-1)=NUMDDL-1
 20      CONTINUE
         DDL1=DDL1+NBDDL

 10   CONTINUE

Cextern HMG_EXPORT PetscErrorCode HMGSetUnknownsPerNodes ( hmgInputDataPointer iHmgInputData, PetscInt iNumberOfMeshPoints,
C                                                          PetscInt * iNumberOfUnknownsPerMeshPoints, PetscInt * iFirstIndexGlobalIdsPerMeshPoint,
C                                                          PetscInt iNumberOfUnknowns, PetscInt * iUnknownGlobalIds );

      
C      do 99 NUMNO = 1, NBNOE
C        write(6,*) 'Num noued = ',NUMNO
C        write(6,*) 'Nb DDL    = ',ZI4(JNBDDL-1+NUMNO)
C        write(6,*) '1er index = ',ZI4(JDDL1-1+NUMNO)
C        write(6,*) 'Num DDL   = ',ZI4(JDDLPH+NUMNO-1)
C        write(6,*) ''
C99    continue
      
      
      call HMGSetUnknownsPerNodes (inputDataPointer, NBNOE,ZI4(JNBDDL),
     &                             ZI4(JDDL1), NBPHYS, ZI4(JDDLPH), 
     &                             ierr )



      IF (NBLAGR.GT.0) THEN
        call HMGSetLagrangeDegreesOfFreedom (inputDataPointer, NBLAGR,
     &                                       ZI4(JDDLLA), ierr)
      ENDIF

C====
C 4. LA FIN
C====
C      Il ne faut pas détruire des objets passés à HMG avant d'avoir appelé HMGSetup
C      On fait donc la destruction dans apets3.F
C      CALL JEDETC('V','&&'//NOMPRO,1)

      CALL JEDEMA()
C
#endif
C
      END
