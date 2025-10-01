python ./config/configure.py --with-debugging=0 \
                             --with-mpi-dir=/local00/aster_gfortran_mpi/public/mpich2-1.1.1p1 \
                             --with-shared=0 \
                             --download-scalapack=/local00/tardieu/HMG_dev/ExternalLibraries/BackUp/scalapack.tgz \
                             --download-blacs=/local00/tardieu/HMG_dev/ExternalLibraries/BackUp/blacs-dev.tar.gz \
                             --with-mumps=1 \
                             --with-mumps-lib=[/local00/aster_gfortran_mpi/public/mumps-4.8.4_mpich/lib/libcmumps.a,/local00/aster_gfortran_mpi/public/mumps-4.8.4_mpich/lib/libdmumps.a,/local00/aster_gfortra
n_mpi/public/mumps-4.8.4_mpich/lib/libmumps_common.a,/local00/aster_gfortran_mpi/public/mumps-4.8.4_mpich/lib/libpord.a,/local00/aster_gfortran_mpi/public/mumps-4.8.4_mpich/lib/libsmumps.a,/local00/aster_gfo
rtran_mpi/public/mumps-4.8.4_mpich/lib/libzmumps.a,/local00/aster_gfortran_mpi/public/metis-4.0/libmetis.a] \
                             --with-mumps-include=/local00/aster_gfortran_mpi/public/mumps-4.8.4_mpich/include \
                             --prefix=$PWD/Install


export PETSC_DIR=/local00/tardieu/HMG_dev/ExternalLibraries/petsc-2.3.3-p6-MUMPS
export PETSC_ARCH=linux-gnu-c-opt

make

make install

source /aster/NEW10/profile.sh
source /aster/NEW10/impi.sh

python ./config/configure.py --with-x=0 \
                             --with-cc=/logiciels/impi/bin64/mpiicc \
                             --with-fc=/logiciels/impi/bin64/mpiifort \
                             --with-debugging=1 \
                             --with-blas-lapack-dir=/logiciels/intel/mkl/10.2.1.017/lib/em64t \
                             --with-shared=0 \
                             --download-scalapack=/home/tardieu/HMG_dev/ExternalLibraries/BackUp/scalapack.tgz \
                             --download-blacs=/home/tardieu/HMG_dev/ExternalLibraries/BackUp/blacs-dev.tar.gz \
                             --with-mumps=1 \
      --with-mumps-lib=[/aster/impi/MUMPS_4.9.2_scotch_5.1.11_esmumps/lib/libcmumps.a,/aster/impi/MUMPS_4.9.2_scotch_5.1.11_esmumps/lib/libdmumps.a,/aster/impi/MUMPS_4.9.2_scotch_5.1.11_esmumps/lib/libmumps_common.a,/aster/impi/MUMPS_4.9.2_scotch_5.1.11_esmumps/lib/libpord.a,/aster/impi/MUMPS_4.9.2_scotch_5.1.11_esmumps/lib/libsmumps.a,/aster/impi/MUMPS_4.9.2_scotch_5.1.11_esmumps/lib/libzmumps.a,/aster/public/metis-4.0/libmetis.a,/aster/public/scotch_5.1.11_esmumps/lib/libesmumps.a,/aster/public/scotch_5.1.11_esmumps/lib/libscotch.a,/aster/public/scotch_5.1.11_esmumps/lib/libscotcherr.a,/aster/public/scotch_5.1.11_esmumps/lib/libscotcherrexit.a,/aster/public/scotch_5.1.11_esmumps/lib/libscotchmetis.a,/logiciels/intel/Compiler/11.1/046/mkl/lib/em64t/libmkl_scalapack_lp64.a,/logiciels/intel/Compiler/11.1/046/mkl/lib/em64t/libmkl_blacs_intelmpi_lp64.a,/logiciels/intel/Compiler/11.1/046/mkl/lib/em64t/libmkl_intel_lp64.a,/logiciels/intel/Compiler/11.1/046/mkl/lib/em64t/libmkl_sequential.a,/logiciels/intel/Compiler/11.1/046/mkl/lib/em64t/libmkl_core.a,/logiciels/intel/Compiler/11.1/046/lib/intel64/libguide.a] \
                             --with-mumps-include=/aster/public/MUMPS_4.9.2_scotch_5.1.11_esmumps/include/ \
                             --with-gnu-compilers=0 \
                             --with-vendor-compilers=intel \
                             --configModules=PETSc.Configure \
                             --optionsModule=PETSc.compilerOptions



PETSC_ARCH=linux-gnu-c-debug; export PETSC_ARCH 
PETSC_DIR=/home/tardieu/HMG_dev/ExternalLibraries/petsc-2.3.3-p6; export PETSC_DIR

