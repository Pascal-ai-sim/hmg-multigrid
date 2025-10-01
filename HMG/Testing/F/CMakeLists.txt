enable_language(Fortran)

SET(HMG_SRCS
testFortranExternalAPI.F
)

SET(CMAKE_Fortran_FLAGS "${CMAKE_Fortran_FLAGS} -ffixed-line-length-none")

#Main program to run with switches
ADD_EXECUTABLE(testFortranExternalAPI ${HMG_SRCS} )

SET_TARGET_PROPERTIES(testFortranExternalAPI PROPERTIES LINKER_LANGUAGE CXX)


# Adding fortran standard libraries
IF(CMAKE_COMPILER_IS_GNUG77)
    SET(LIB_FORTRAN gfortran)
ELSE(CMAKE_COMPILER_IS_GNUG77)
    SET(LIB_FORTRAN ifcore ifport)
ENDIF(CMAKE_COMPILER_IS_GNUG77)

# For making connection betwen main and MAIN__
IF(CMAKE_COMPILER_IS_GNUG77)
    SET(LIB_FORTRAN_BEGIN libgfortranbegin.a)
ELSE(CMAKE_COMPILER_IS_GNUG77)
    SET(LIB_FORTRAN_BEGIN for_main.o)
ENDIF(CMAKE_COMPILER_IS_GNUG77)

# Getting the full path to LIB_FORTRAN_BEGIN
EXEC_PROGRAM(
    ${CMAKE_C_COMPILER}
    ARGS -print-file-name=${LIB_FORTRAN_BEGIN}
    OUTPUT_VARIABLE LIB_FORTRAN_BEGIN
    RETURN_VALUE ret
)
TARGET_LINK_LIBRARIES(testFortranExternalAPI ${LIB_FORTRAN} ${LIB_FORTRAN_BEGIN})



TARGET_LINK_LIBRARIES(testFortranExternalAPI ${PROJECT_NAME} ${VTK_LIBS} ${PETSC_LIBRARIES} ${PETSC_LIBRARIES} ${MUMPS_LIBRARIES} ${MPI_LIBRARY} ${MPE_LIBRARY} ${MED_LIBRARY} ${HDF5_LIBRARY} ${BLAS_LIBRARY} ${LAPACK_LIBRARY} ${MPI_LIBRARY})

#Add tests that can be run automatically by calling make test (using ctest)

#Order of argument is important (they are process in order and the number of argument is arbitrary ... can be chained)
ADD_TEST(TestFortranExternalAPI_8
${EXECUTABLE_OUTPUT_PATH}/testFortranExternalAPI
)




