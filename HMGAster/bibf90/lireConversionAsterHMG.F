      SUBROUTINE lireConversionAsterHMG ( NBTYP,  NOMTYP, NNOTYP,
     &                                    TYPHMG, MODNUM,
     &                                    NUANOM, NUMNOA )
C ---------------------------------------------------------------------
C     RECUP DES NOMS/NBNO DES TYPES DE MAILLES DANS LE CATALOGUE
C     ET RECUP DES TYPE GEO CORRESPONDANT POUR HMG
C
C     SORTIE:
C       NBTYP  : NOMBRE DE TYPES DE MAILLES ASTER 
C       NOMTYP : NOM ASTER POUR LE TYPE ASTER NUMERO ITYP 
C       NNOTYP : NOMBRE DE NOEUDS POUR LE TYPE ASTER NUMERO ITYP 
C       TYPHMG : TYPE HMG POUR LE TYPE ASTER NUMERO ITYP LIE A L'ORDRE
C                DEFINI DANS LE CATALOGUE TYPE_MAILLE.CATA
C       MODNUM : INDICATEUR SI LA SPECIFICATION DE NUMEROTATION DES
C                NOEUDS DES MAILLES EST DIFFERENTES ENTRE ASTER ET HMG:
C                     MODNUM = 0 : NUMEROTATION IDENTIQUE
C                     MODNUM = 1 : NUMEROTATION DIFFERENTE
C       NUANOM : TABLEAU DE CORRESPONDANCE DES NOEUDS (HMG/ASTER).
C                NUANOM(ITYP,J): NUMERO DANS ASTER DU J IEME NOEUD
C                DE LA MAILLE DE TYPE ITYP DANS HMG.
C       NUMNOA : TABLEAU DE CORRESPONDANCE DES NOEUDS (HMG/ASTER).
C                NUMNOA(ITYP,J) : NUMERO DANS HMG DU J IEME NOEUD
C                DE LA MAILLE DE TYPE ITYP D'ASTER
C ---------------------------------------------------------------------
C     CETTE ROUTINE EST TRES INSPIREE DE LRMTYP
C ---------------------------------------------------------------------
      IMPLICIT NONE
C
      INTEGER NTYMAX
      PARAMETER (NTYMAX = 56)
      INTEGER NNOMAX
      PARAMETER (NNOMAX=27)
C
C 0.1. ==> ARGUMENTS
C
      INTEGER NBTYP
      INTEGER NNOTYP(NTYMAX)
      INTEGER MODNUM(NTYMAX)
      INTEGER NUANOM(NTYMAX,NNOMAX), NUMNOA(NTYMAX,NNOMAX)
C
      INTEGER*4 TYPHMG(NTYMAX)
C
      CHARACTER*8 NOMTYP(NTYMAX)
C
C 0.2. ==> COMMUNS
C
C     ----- DEBUT COMMUNS NORMALISES  JEVEUX  --------------------------
      INTEGER            ZI
      COMMON  / IVARJE / ZI(1)
      REAL*8             ZR
      COMMON  / RVARJE / ZR(1)
      COMPLEX*16         ZC
      COMMON  / CVARJE / ZC(1)
      LOGICAL            ZL
      COMMON  / LVARJE / ZL(1)
      CHARACTER*8        ZK8
      CHARACTER*16                ZK16
      CHARACTER*24                          ZK24
      CHARACTER*32                                    ZK32
      CHARACTER*80                                              ZK80
      COMMON  / KVARJE / ZK8(1) , ZK16(1) , ZK24(1) , ZK32(1) , ZK80(1)
      CHARACTER*32     JEXNUM
C     -----  FIN  COMMUNS NORMALISES  JEVEUX  --------------------------
C
C 0.3. ==> VARIABLES LOCALES
C
C
      INTEGER NUMHMG(NTYMAX)
      INTEGER IAUX, JAUX
      INTEGER ITYP
      CHARACTER*8 NOMAST(NTYMAX)
      CHARACTER*1 K1
C
C 0.4. ==> INITIALISATIONS
C
C     CORRESPONDANCE DES NUMEROS DE TYPE DE GEOMETRIE ENTRE ASTER ET HMG
C     (LIE A L'ORDRE DEFINI DANS LE CATALOGUE TYPE_MAILLE.CATA)
      DATA NOMAST  /'POI1    ','SEG2    ','SEG22   ','SEG3    ',
     &              'SEG33   ','SEG4    ',
     &                         'TRIA3   ','TRIA33  ','TRIA6   ',
     &              'TRIA66  ','TRIA7   ','QUAD4   ','QUAD44  ',
     &              'QUAD8   ','QUAD88  ','QUAD9   ','QUAD99  ',
     &              'TETRA4  ','TETRA10 ','PENTA6  ','PENTA15 ',
     &              'PENTA18 ','PYRAM5  ','PYRAM13 ','HEXA8   ',
     &              'HEXA20  ','HEXA27  ','TR3QU4  ','QU4TR3  ',
     &              'TR6TR3  ','TR3TR6  ','TR6QU4  ','QU4TR6  ',
     &              'TR6QU8  ','QU8TR6  ','TR6QU9  ','QU9TR6  ',
     &              'QU8TR3  ','TR3QU8  ','QU8QU4  ','QU4QU8  ',
     &              'QU8QU9  ','QU9QU8  ','QU9QU4  ','QU4QU9  ',
     &              'QU9TR3  ','TR3QU9  ','SEG32   ','SEG23   ',
     &              'QU4QU4  ','TR3TR3  ','HE8HE8  ','PE6PE6  ',
     &              'TE4TE4  ','QU8QU8  ','TR6TR6  '/
      DATA NUMHMG  /0,         1,         0,         2,
     &              0,         0,
     &                         3,         0,         4,
     &              0,         0,         7,         0,
     &              8,         0,         0,         0,
     &              5,         6,         13,        14,
     &              0,         11,        12,        9,
     &             10,         0,         0,         0,
     &              0,         0,         0,         0,
     &              0,         0,         0,         0,
     &              0,         0,         0,         0,
     &              0,         0,         0,         0,
     &              0,         0,         0,         0,
     &              0,         0,         0,         0,
     &              0,         0,         0/
C     typedef enum {VERTEX_1=0,
C                   EDGE_2=1,       EDGE_3=2,
C                   TRIANGLE_3=3,   TRIANGLE_6=4,
C                   TETRA_4=5,      TETRA_10=6,
C	            QUAD_4=7,       QUAD_8=8,
C                   HEXA_8=9,       HEXA_20=10,
C                   PYRA_5=11,      PYRA_13=12,
C                   PENTA_6=13,     PENTA_15=14,
C                   NONE=15} hmgElementType;
C     ------------------------------------------------------------------
      CALL JEMARQ ( )

C====
C 1. CHANGEMENT DE CONVENTION DANS LES CONNECTIVITES ENTRE ASTER ET HMG
C====
C
C     VERIFICATION QUE LE CATALOGUE EST ENCORE COHERENT AVEC LE FORTRAN
C
      CALL JELIRA('&CATA.TM.NOMTM','NOMMAX',IAUX,K1)
      IF ( NTYMAX .NE. IAUX ) THEN
         CALL U2MESS('F','MED_38')
      ENDIF
C
C     NBNO ET NUMERO HMG PAR TYPE DE MAILLE 
C
      DO 1 ITYP = 1,NTYMAX
         CALL JENUNO (JEXNUM('&CATA.TM.NOMTM',ITYP),NOMTYP(ITYP))
         IF ( NOMAST(ITYP) .NE. NOMTYP(ITYP) ) THEN
           CALL U2MESS('F','MED_39')
         ENDIF
         CALL JEVEUO (JEXNUM('&CATA.TM.NBNO' ,ITYP),'L',JAUX)
         NNOTYP(ITYP) = ZI(JAUX)
         TYPHMG(ITYP) = NUMHMG(ITYP)
  1   CONTINUE
C
C====
C 2. CHANGEMENT DE CONVENTION DANS LES CONNECTIVITES ENTRE ASTER ET HMG
C====
C
C 2.1. ==> PAR DEFAUT, LES DEUX NUMEROTATIONS SONT IDENTIQUES
C          MAIS ON SE LAISSE LA POSSIBILITE POUR LE FUTUR
C
      DO 311 , IAUX = 1 , NTYMAX
        MODNUM(IAUX) = 0
        DO 312 , JAUX = 1 , NNOMAX
          NUANOM(IAUX,JAUX) = 0
          NUMNOA(IAUX,JAUX) = 0
  312   CONTINUE
  311 CONTINUE
C
C====
C 3. LA FIN
C====
      CALL JEDEMA ( )
C
      END
