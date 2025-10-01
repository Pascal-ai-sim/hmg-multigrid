CMAKE_MINIMUM_REQUIRED(VERSION 2.0)

IF(COMMAND cmake_policy)
      cmake_policy(SET CMP0003 NEW)
ENDIF(COMMAND cmake_policy)

# Where is cmake?
IF(EXISTS $ENV{CMAKE_INSTALL_PREFIX})
  SET(CMAKE_INSTALL_PREFIX "$ENV{CMAKE_INSTALL_PREFIX}" CACHE STRING "CXX compiler.")
ENDIF(EXISTS $ENV{CMAKE_INSTALL_PREFIX})

ENABLE_LANGUAGE(Fortran)
# Project name (must not be changed)
PROJECT(hmg)

# Set the project version number
SET(HMG_MAJOR_VERSION 0)
SET(HMG_MINOR_VERSION 1)

# Enable testing
ENABLE_TESTING()

# Default build type
SET(CMAKE_BUILD_TYPE Release CACHE STRING "Build mode: Debug, Release or RelWithDebInfo" FORCE)
#SET(CMAKE_BUILD_TYPE RelWithDebInfo CACHE STRING "Build mode: Debug, Release or RelWithDebInfo" FORCE)
#SET(CMAKE_BUILD_TYPE Debug CACHE STRING "Build mode: Debug, Release or RelWithDebInfo" FORCE)

# On error open display for visual debugging or not
SET(HMG_DEBUG_WITH_VIEWER On CACHE BOOL "In debug mode only, open mesh viewer on error.")

#SET(CMAKE_CXX_FLAGS     "-Wall " CACHE STRING "Compiler warnings for CMAKE CXX " FORCE )
#SET(CMAKE_C_FLAGS       "-Wall " CACHE STRING "Compiler warnings for CMAKE CXX " FORCE )
#SET(CMAKE_Fortran_FLAGS "-Wall " CACHE STRING "Compiler warnings for CMAKE CXX " FORCE )
SET(CMAKE_CXX_FLAGS     " " CACHE STRING "Compiler warnings for CMAKE CXX " FORCE )
SET(CMAKE_C_FLAGS       " " CACHE STRING "Compiler warnings for CMAKE CXX " FORCE )
SET(CMAKE_Fortran_FLAGS " " CACHE STRING "Compiler warnings for CMAKE CXX " FORCE )

# In debug mode automatically add the array bound checking
# Option could be added to turn it on for large test cases in release mode ... may be later
IF(CMAKE_BUILD_TYPE STREQUAL "Debug")
    ADD_DEFINITIONS( -DHMG_ARRAY_BOUND_CHECKING )

    IF(HMG_DEBUG_WITH_VIEWER)
        ADD_DEFINITIONS( -DHMG_DEBUG_WITH_VIEWER)
    ENDIF(HMG_DEBUG_WITH_VIEWER)

ENDIF(CMAKE_BUILD_TYPE STREQUAL "Debug")

# Use petsc error handler behavior or not
SET(HMG_ERROR_HANDLER_USE_PETSC Off CACHE BOOL "Call petsc error handler on error")

IF(HMG_ERROR_HANDLER_USE_PETSC)
    ADD_DEFINITIONS( -DHMG_ERROR_HANDLER_USE_PETSC)
ENDIF(HMG_ERROR_HANDLER_USE_PETSC)

# List of sources for hmg project that goes into the libhmg.so library
SET(HMG_SRCS
ExternalAPI/hmgExternalAPI.c
ExternalAPI/ftn-auto/hmgExternalAPIf.c
ExternalAPI/ftn-custom/zhmgExternalAPI_f.c
RadixSort/IceRadix3Passes.cpp
RadixSort/IceRevisitedRadix.cpp
RadixSort/StdAfx.cpp
hmgBarycentricCoordinates.cpp
hmgCellAngle.cpp
hmgCellQuality.cpp
hmgCheckMeshIntegrity.cpp
hmgCoarseLevelData.cpp
hmgCoarsenMeshEdges.cpp
hmgCollapseEdge.cpp
hmgComputeWeights.cpp
hmgComputeEdgeWeights.cpp
hmgComputePointWeights.cpp
hmgConvertQuadraticMesh.cpp
hmgDisplayWindow.cpp
hmgErrorHandler.cpp
hmgInterpolationCurve.cpp
hmgMeshIO.cpp
hmgMeshViewer.cpp
hmgPrepareFineMesh.cpp
hmgProlongationOperator.cpp
hmgSetupPreconditioner.cpp
hmgSortArray.cpp
hmgSwapEdge.cpp
hmgTimer.cpp
hmgUnknownsPerNode.cpp
hmgUnstructuredGrid.cpp
hmgPBJacobi.c
)

# MED IO File support
#OPTION(HMG_MED_IO_SUPPORT "Support MED file IO for debugging purposes." On)
OPTION(HMG_MED_IO_SUPPORT "Support MED file IO for debugging purposes." Off)

IF(HMG_MED_IO_SUPPORT)
    INCLUDE(FindMED.cmake)
    INCLUDE_DIRECTORIES(${MED_INCLUDE_DIRS} ${HDF5_INCLUDE_DIRS})
ELSE(HMG_MED_IO_SUPPORT)
    #Define it to avoid changing the command for linking
    SET(MED_LIBRARY "")
    SET(HDF5_LIBRARY "")
ENDIF(HMG_MED_IO_SUPPORT)

# PETSC Configuration
SET(HMG_PETSC_ARCH "$ENV{PETSC_ARCH}" CACHE STRING "Set name of the PETSC_ARCH (first directory name under PESTc/lib)")

INCLUDE(FindPETSc.cmake)

INCLUDE_DIRECTORIES(${PETSC_INCLUDE_DIRS} ${PETSC_INCLUDES} ${PETSC_INCLUDE_DIRS}/../bmake/${HMG_PETSC_ARCH} ${PETSC_INCLUDE_DIRS}/..)

#MPE Configuration for PETSc (this could probably be retrieved automatically
#    from some PETSc configuration files, but for now it must be specified manually)
#INCLUDE(FindMPE.cmake)
#FIND_PACKAGE(MPE REQUIRED)
#
#INCLUDE_DIRECTORIES(${MPE_INCLUDE_DIRS})

INCLUDE_DIRECTORIES(${MPI_INCLUDE_DIRS})

#Makefile options
SET(CMAKE_VERBOSE_MAKEFILE ON)

# List the kits from VTK that are needed by this project.
SET(VTK_LIBS
    vtkCommon vtkFiltering vtkGraphics vtkIO vtkRendering vtkHybrid
)

#Set the default input directory for the test data used in the unit tests
# If the environment variable HMG_DATA is present, use it
# Otherwise, use default
IF(EXISTS $ENV{HMG_DATA_DIR})
  SET(HMG_TEST_DATA_DIR "$ENV{HMG_DATA_DIR}" CACHE STRING "Directory for test data set to user defined location.")
ELSE(EXISTS $ENV{HMG_DATA_DIR})
  SET(HMG_TEST_DATA_DIR "${PROJECT_SOURCE_DIR}/Testing/Data" CACHE STRING "Directory for test data set to default location.")
ENDIF(EXISTS $ENV{HMG_DATA_DIR})


# Set the Fortran compiler since it is needed to test the Fortran interface
IF(EXISTS $ENV{CMAKE_Fortran_COMPILER})
  SET(CMAKE_Fortran_COMPILER "$ENV{CMAKE_Fortran_COMPILER}" CACHE STRING "Fortran compiler.")
ENDIF(EXISTS $ENV{CMAKE_Fortran_COMPILER})

# Set the C compiler
IF(EXISTS $ENV{CMAKE_C_COMPILER})
  SET(CMAKE_C_COMPILER "$ENV{CMAKE_C_COMPILER}" CACHE STRING "C compiler.")
ENDIF(EXISTS $ENV{CMAKE_C_COMPILER})

# Set the CXX compiler
IF(EXISTS $ENV{CMAKE_CXX_COMPILER})
  SET(CMAKE_CXX_COMPILER "$ENV{CMAKE_CXX_COMPILER}" CACHE STRING "CXX compiler.")
ENDIF(EXISTS $ENV{CMAKE_CXX_COMPILER})


#INCLUDE(FindPASTIX.cmake)
INCLUDE(FindMUMPS.cmake)

#-----------------------------------------------------------------------------
# Most users should not need to change anything below this line.

# Need to include class headers and the configuration header.
INCLUDE_DIRECTORIES(${PROJECT_SOURCE_DIR})
INCLUDE_DIRECTORIES(${PROJECT_BINARY_DIR})

# Setup output paths.
SET(LIBRARY_OUTPUT_PATH ${PROJECT_BINARY_DIR}/bin CACHE PATH
    "Single output directory for building all libraries.")
SET(EXECUTABLE_OUTPUT_PATH ${PROJECT_BINARY_DIR}/bin CACHE PATH
    "Single output directory for building all executables.")
MARK_AS_ADVANCED(LIBRARY_OUTPUT_PATH EXECUTABLE_OUTPUT_PATH)

# Find and load VTK settings.
SET (VTK_NO_LOAD_CMAKE_EXTENSIONS 1)
FIND_PACKAGE(VTK REQUIRED)
INCLUDE(${VTK_USE_FILE})

# Give user option of building shared or static libraries.  Default to
# the choice made for VTK.
OPTION(BUILD_SHARED_LIBS "Build with shared libraries."
       ${VTK_BUILD_SHARED_LIBS})

# Set HMG_BUILD_SHARED_LIBS to 1 or 0 for use in creating the
# configuration header.
IF(BUILD_SHARED_LIBS)
  SET(HMG_BUILD_SHARED_LIBS_CONFIG 1)
ELSE(BUILD_SHARED_LIBS)
  SET(HMG_BUILD_SHARED_LIBS_CONFIG 0)
ENDIF(BUILD_SHARED_LIBS)

IF(VTK_FOUND)

    INCLUDE_DIRECTORIES(${VTK_INCLUDE_DIRS})


  # If this is a build tree, provide an option for putting this
  # project's executables and libraries in with VTK's.
  IF (EXISTS ${VTK_DIR}/bin)
    OPTION(USE_VTK_OUTPUT_PATHS
     "Use VTK's output directory for this project's executables and libraries."
     OFF)
    MARK_AS_ADVANCED (USE_VTK_OUTPUT_PATHS)
    IF (USE_VTK_OUTPUT_PATHS)
      SET (LIBRARY_OUTPUT_PATH ${VTK_DIR}/bin)
      SET (EXECUTABLE_OUTPUT_PATH ${VTK_DIR}/bin)
    ENDIF (USE_VTK_OUTPUT_PATHS)
  ENDIF (EXISTS ${VTK_DIR}/bin)

  # Create the header to configure the classes.
  CONFIGURE_FILE(${PROJECT_SOURCE_DIR}/hmgConfigure.h.in
                 ${PROJECT_BINARY_DIR}/hmgConfigure.h
                 @ONLY IMMEDIATE)

   # Create the library.
  ADD_LIBRARY(${PROJECT_NAME} ${HMG_SRCS})
  TARGET_LINK_LIBRARIES(${PROJECT_NAME} ${VTK_LIBS} ${PETSC_LIBRARIES} ${PASTIX_LIBRARIES} ${MPI_LIBRARY} ${MPE_LIBRARY} ${MED_LIBRARY} ${HDF5_LIBRARY})

  ADD_SUBDIRECTORY(Testing)

ENDIF(VTK_FOUND)

# Add target to generate the doxygen documentation from the command "make doc"
FIND_PACKAGE(Doxygen)

CONFIGURE_FILE(${PROJECT_SOURCE_DIR}/Doxyfile.in
               ${PROJECT_SOURCE_DIR}/Doxyfile)

ADD_CUSTOM_TARGET(doc ${DOXYGEN_EXECUTABLE} ${PROJECT_SOURCE_DIR}/Doxyfile)

# Set other linker flags if necessary (for instance, it can be usefull for PETSc prerequisites)
IF(EXISTS $ENV{CMAKE_EXE_LINKER_FLAGS})
  SET(CMAKE_EXE_LINKER_FLAGS "$ENV{CMAKE_EXE_LINKER_FLAGS}")
ENDIF(EXISTS $ENV{CMAKE_EXE_LINKER_FLAGS})
 
#Eclipse: For filtering error message from gcc properly
IF(CMAKE_COMPILER_IS_GNUCC)
  SET(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -fmessage-length=0")
  SET(CMAKE_Fortran_FLAGS "${CMAKE_Fortran_FLAGS} -ffixed-line-length-none")
ENDIF(CMAKE_COMPILER_IS_GNUCC)

IF(CMAKE_COMPILER_IS_GNUCXX)
  SET(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fmessage-length=0")
  SET(CMAKE_Fortran_FLAGS "${CMAKE_Fortran_FLAGS} -ffixed-line-length-none")
ENDIF(CMAKE_COMPILER_IS_GNUCXX)


# Add Blas and Lapack support
IF(EXISTS $ENV{CMAKE_BLAS_LIBRARY})
  FIND_LIBRARY(BLAS_LIBRARY
               NAMES blas
               PATHS $ENV{CMAKE_BLAS_LIBRARY}
               DOC "blas to link with"
               )
ENDIF(EXISTS $ENV{CMAKE_BLAS_LIBRARY})

IF(EXISTS $ENV{CMAKE_LAPACK_LIBRARY})
  FIND_LIBRARY(LAPACK_LIBRARY
               NAMES lapack
               PATHS $ENV{CMAKE_LAPACK_LIBRARY}
               DOC "lapack to link with"
               )
ENDIF(EXISTS $ENV{CMAKE_LAPACK_LIBRARY})


# Add SuperLU and SuperLU_Dist support
IF(EXISTS $ENV{CMAKE_SUPERLU_LIBRARY})
  FIND_LIBRARY(SUPERLU_LIBRARY
               NAMES superlu_3.0
               PATHS $ENV{CMAKE_SUPERLU_LIBRARY}
               DOC "sequential direct solver to link with"
               )
ENDIF(EXISTS $ENV{CMAKE_SUPERLU_LIBRARY})

IF(EXISTS $ENV{CMAKE_SUPERLUDIST_LIBRARY})
  FIND_LIBRARY(SUPERLUDIST_LIBRARY
               NAMES superlu_dist_2.0
               PATHS $ENV{CMAKE_SUPERLUDIST_LIBRARY}
               DOC "Parallel direct solver to link with"
               )
ENDIF(EXISTS $ENV{CMAKE_SUPERLUDIST_LIBRARY})

