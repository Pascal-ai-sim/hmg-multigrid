#!/bin/bash


export HMG_ROOT_DIR=/home/tardieu/HMG_dev


export PETSC_DIR=/aster/public/petsc-2.3.3-p8/

#export PETSC_ARCH=linux-gnu-c-debug
export PETSC_ARCH=linux-gnu-c-opt

#export CC=/usr/bin/gcc
#export CXX=/usr/bin/c++
#export FC=/usr/bin/f95
export CC=/logiciels/intel/Compiler/11.1/046/bin/intel64/icc
export CXX=/logiciels/intel/Compiler/11.1/046/bin/intel64/icpc
export FC=/logiciels/intel/Compiler/11.1/046/bin/intel64/ifort
export CMAKE_C_COMPILER=$CC
export CMAKE_CXX_COMPILER=$CXX
export CMAKE_Fortran_COMPILER=$FC

export HMG_DATA_DIR=$HMG_ROOT_DIR/HMGTestData

export HMG_MED_LIBRARY=/aster/public/med-2.3.6-hdf5-1.6.9/lib/
export HMG_MED_INCLUDE_DIRS=/aster/public/med-2.3.6-hdf5-1.6.9/include/

export HMG_HDF5_LIBRARY=/aster/public/hdf5-1.6.9/lib/
export HMG_HDF5_INCLUDE_DIRS=/aster/public/hdf5-1.6.9/include/

export MPI_LIBRARY=/home/logiciels/impi/lib64/
export MPI_INCLUDE_DIRS=/home/logiciels/impi/include64/

export VTK_DIR=$HMG_ROOT_DIR/ExternalLibraries/VTK

export CMAKE_BLAS_LIBRARY=/logiciels/intel/mkl/10.2.1.017/lib/em64t
export CMAKE_LAPACK_LIBRARY=/logiciels/intel/mkl/10.2.1.017/lib/em64t

export CMAKE_MUMPS_LIBRARY=/aster/public/MUMPS_4.9.2_scotch_5.1.11_esmumps/lib

#export CMAKE_SUPERLU_LIBRARY=$PETSC_DIR/../externalpackages/SuperLU_3.0-Jan_5_2006/$PETSC_ARCH
#export CMAKE_SUPERLUDIST_LIBRARY=$PETSC_DIR/../externalpackages/SuperLU_DIST_2.0-Jan_5_2006/$PETSC_ARCH

#export CMAKE_PASTIX_LIBRARY=$PETSC_DIR/lib

ccmake . -G "Eclipse CDT4 - Unix Makefiles"
#/usr/local/bin/ccmake . -G "Eclipse CDT4 - Unix Makefiles"


