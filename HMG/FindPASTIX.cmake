# Add Pastix/Scotch support

SET(PASTIX_FOUND 1)

IF(EXISTS $ENV{CMAKE_PASTIX_LIBRARY})
  
  SET(PASTIX_SEARCH_LIBS pastix scotch scotcherr scotcherrexit scotchmetis)
  
  FOREACH(LIB ${PASTIX_SEARCH_LIBS})
    
    FIND_LIBRARY("PASTIX_${LIB}_LIBRARY"
                 NAMES ${LIB}
                 PATHS $ENV{CMAKE_PASTIX_LIBRARY}
                 DOC "parallel direct solver to link with"
                 )
                 
    IF(PASTIX_${LIB}_LIBRARY)
       LIST(APPEND PASTIX_LIBRARIES ${PASTIX_${LIB}_LIBRARY})
       MESSAGE(STATUS "Found a pastix library")
    ELSE(PASTIX_${LIB}_LIBRARY)
       SET(PASTIX_FOUND 0)
       MESSAGE(SEND_ERROR "pastix libary not found")
    ENDIF(PASTIX_${LIB}_LIBRARY)
    
  ENDFOREACH(LIB)

ENDIF(EXISTS $ENV{CMAKE_PASTIX_LIBRARY})
