python ./config/configure.py --with-debugging=1 \
                             --with-shared=1 \
                             --download-mpi=/opt/HMG_dev/ExternalLibraries/BackUp/mpich2-1.0.5p4.tar.gz \
                             --download-superlu=/opt/HMG_dev/ExternalLibraries/BackUp/SuperLU_3.0-Jan_5_2006.tar.gz \
                             --download-superlu_dist=/opt/HMG_dev/ExternalLibraries/BackUp/SuperLU_DIST_2.0-Jan_5_2006.tar.gz \
                             --prefix=$PWD/Install 

export PETSC_DIR=/opt/HMG_dev/ExternalLibraries/petsc-2.3.3-p8
export PETSC_ARCH=linux-gnu-c-opt

make

make install
