# Add MUMPS support


SET(MUMPS_FOUND 1)

IF(EXISTS $ENV{CMAKE_MUMPS_LIBRARY})

  FIND_PATH(MUMPS_INCLUDE_DIRS dmumps_root.h
  $ENV{CMAKE_MUMPS_LIBRARY}/../include
  )

  SET(MUMPS_SEARCH_LIBS cmumps dmumps mumps_common pord smumps zmumps metis esmumps scotch scotcherr scotcherrexit scotchmetis mkl_blacs_intelmpi_lp64 mkl_scalapack_lp64 mkl_intel_lp64 mkl_sequential mkl_core guide )

  FOREACH(LIB ${MUMPS_SEARCH_LIBS})

    FIND_LIBRARY("MUMPS_${LIB}_LIBRARY"
                 NAMES ${LIB}
                 PATHS /aster/impi/MUMPS_4.9.2_scotch_5.1.11_esmumps/lib /aster/public/scotch_5.1.11_esmumps/lib /logiciels/intel/Compiler/11.1/046/mkl/lib/ /aster/public/metis-4.0/ /logiciels/intel/Compiler/11.1/046/mkl/lib/em64t/ /logiciels/intel/Compiler/11.1/046/lib/intel64/
                 NO_DEFAULT_PATH
                 )

    IF(MUMPS_${LIB}_LIBRARY)
       LIST(APPEND MUMPS_LIBRARIES ${MUMPS_${LIB}_LIBRARY})
       MESSAGE(STATUS "Found a MUMPS library")
    ELSE(MUMPS_${LIB}_LIBRARY)
       SET(MUMPS_FOUND 0)
       MESSAGE(SEND_ERROR "MUMPS library not found")
    ENDIF(MUMPS_${LIB}_LIBRARY)

  ENDFOREACH(LIB)

ENDIF(EXISTS $ENV{CMAKE_MUMPS_LIBRARY})

