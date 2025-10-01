#
# Find the MPE includes and library
#
# This module searches for the MPE header files and libraries
# MPE_INCLUDE_DIRS = where mpe.h can be found
# MPE_LIBRARIES    = the libraries to link against to use mpe with full paths
# MPE_FOUND        = If false, user will need to set mpe manually by running ccmake or cmake -i

FIND_PATH(MPE_INCLUDE_DIRS mpe.h
$ENV{PETSC_DIR}/externalpackages/mpe2-1.0.6p1/$ENV{HMG_PETSC_ARCH}/include
$ENV{PETSC_DIR}/include
/usr/local/include
/usr/include
)

#Find each library
FIND_LIBRARY(MPE_LIBRARIES
                NAMES ampe lmpe mpe mpe_collchk mpe_nompi mpe_nompi_null mpe_null tmpe
                PATHS $ENV{PETSC_DIR}/externalpackages/mpe2-1.0.6p1/$ENV{HMG_PETSC_ARCH}/lib
                      $ENV{PETSC_DIR}/lib
                      /usr/local/lib
                      /usr/lib
                DOC "mpe libraries to link with"
)

IF(MPE_INCLUDE_DIRS)
    IF(MPE_LIBRARIES)
        SET( MPE_FOUND "YES" )
    ENDIF(MPE_LIBRARIES)
ENDIF(MPE_INCLUDE_DIRS)
