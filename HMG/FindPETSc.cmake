#
# Find the PETSc includes and library
#
# This module searches for the PETSc header files and libraries
# PETSC_INCLUDE_DIRS  = where petsc.h can be found
# PETSC_LIBRARIES_DIR = where all the PETSc library can be found (used for -L option with linker)
# PETSC_LIBRARIES     = the libraries to link against without full paths and no "lib" prefix or ".so" postfix
# PETSC_FOUND         = If false, user will need to set PETSC manually by running ccmake or cmake -i
#
# TODO: 1) Modify the search for MPI to look into petsconf file with line MPI_INCLUDE = to use the same version as PETSc


#Find the directory where the header files are
FIND_PATH(PETSC_INCLUDE_DIRS petsc.h
"$ENV{PETSC_DIR}/include"
/usr/local/include
/usr/include
)

#Find each of PETSc libarary: petsc petsccontrib petscdm petscksp petscmat petscsnes petscts petscvec
#Promote these to the CMakeLists?
SET(PETSC_SEARCH_LIBS petsc petsccontrib petscdm petscksp petscmat petscsnes petscts petscvec)
SET(PETSC_SEARCH_PATHS /usr/lib /usr/local/lib "$ENV{PETSC_DIR}/lib" "$ENV{PETSC_DIR}/lib/${HMG_PETSC_ARCH}")

#Set to found by default
SET(PETSC_FOUND 1)

FOREACH(LIB ${PETSC_SEARCH_LIBS})

    FIND_LIBRARY("PETSC_${LIB}_LIBRARY"
                 NAMES ${LIB}
                 PATHS ${PETSC_SEARCH_PATHS}
                 )

    #Mark the intermediate variable as advanced to avoid bothering the user when running ccmake
    MARK_AS_ADVANCED(PETSC_${LIB}_LIBRARY)

    #If one library is found, add it to the list for linking. Otherwise, set petsc_found to false
    IF(PETSC_FOUND)
       IF(PETSC_${LIB}_LIBRARY)
          LIST(APPEND PETSC_LIBRARIES ${PETSC_${LIB}_LIBRARY})
          MESSAGE(STATUS "Found a petsc library")
       ELSE(PETSC_${LIB}_LIBRARY)
          SET(PETSC_FOUND 0)
          MESSAGE(SEND_ERROR "Petsc libary not found")
       ENDIF(PETSC_${LIB}_LIBRARY)
    ENDIF(PETSC_FOUND)

ENDFOREACH(LIB)

#Find where is the MPI used by PETSc

#TODO: The config file "${PETSC_INCLUDE_DIRS}/../bmake/${PETSC_ARCH}/petsconf" could be used and
#parse to find the line "MPI_INCLUDE = ..."

#For now, I will do something simpler that is copied from FindMPI.cmake in the cmake distribution
#with only a few added directories

IF(PETSC_FOUND)
    # - Find MPI
    # This module looks for MPI (Message Passing Interface) support
    # it will define the following values
    #  MPI_INCLUDE_PATH = where mpi.h can be found
    #  MPI_LIBRARY    = the library to link in (mpi mpich etc)

    SET(MPI_SEARCH_PATHS $ENV{MPI_LIBRARY})
    
    FIND_PATH(MPI_INCLUDE_DIRS mpi.h
          $ENV{MPI_INCLUDE_DIRS}
	      #/usr/local/include
          #/usr/include
          #/usr/include/mpi
          #/usr/local/mpi/include
          #"$ENV{ProgramFiles}/MPICH/SDK/Include"
          #"$ENV{ProgramFiles}/MPICH2/include"
          #"C:/Program Files/MPICH/SDK/Include"
          #"${PETSC_INCLUDE_DIRS}/../externalpackages/mpich2-1.0.5p4/${HMG_PETSC_ARCH}/include"
          NO_DEFAULT_PATH
    )

    FIND_LIBRARY(MPI_LIBRARY
             NAMES mpich
             PATHS $ENV{MPI_LIBRARY} 
	         #/usr/lib /usr/local/lib /usr/local/mpi/lib
             #"$ENV{ProgramFiles}/MPICH/SDK/Lib"
             #"$ENV{ProgramFiles}/MPICH2/Lib"
             #"C:/Program Files/MPICH/SDK/Lib"
             #"${PETSC_INCLUDE_DIRS}/../externalpackages/mpich2-1.0.5p4/${HMG_PETSC_ARCH}/lib"
             NO_DEFAULT_PATH
    )

ENDIF(PETSC_FOUND)









