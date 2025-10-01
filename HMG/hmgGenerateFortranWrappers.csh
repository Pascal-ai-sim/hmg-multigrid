#!/bin/csh

#This does not need to be rerun unless the hmgExternalAPI.c has changed
#To be compatible with PETSc and properly treat the PETSc types, it makes use
#of a Python program that was copied from the petsc-dev/bin/maint directory
#and modified. See PETSc_generatefortranstubs.py for details

#Generate the fortran wrapper ( the output file: ExternalAPI/ftn-auto/hmgExternalAPIf.c )
#This requires that bfor be installed (sowing packa)
#You can download it from http://www-unix.mcs.anl.gov/~gropp/projects/software/sowing/
#or install a package from your distribution

./Utilities/PETSc_generatefortranstubs.py bfort ExternalAPI

