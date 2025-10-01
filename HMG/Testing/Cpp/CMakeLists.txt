
#
SET(HMG_SRCS
hmgRun.cpp
hmgParseCommand.cpp
hmgUnitTest.cpp
testCoarsenMesh.cpp
testCollapseEdge.cpp
testPreconditioner.cpp
testPrepareFineMesh.cpp
testProlongationOperator.cpp
testReadWriteMeshMed.cpp
)

#Main program to run with switches
ADD_EXECUTABLE(hmgRun ${HMG_SRCS} )

# Adding fortran standard libraries
IF(CMAKE_COMPILER_IS_GNUG77)
    SET(LIB_FORTRAN gfortran)
ELSE(CMAKE_COMPILER_IS_GNUG77)
    SET(LIB_FORTRAN ifcore ifport)
ENDIF(CMAKE_COMPILER_IS_GNUG77)
TARGET_LINK_LIBRARIES(hmgRun ${LIB_FORTRAN})


TARGET_LINK_LIBRARIES(hmgRun ${PROJECT_NAME} ${VTK_LIBS} ${PETSC_LIBRARIES} ${PETSC_LIBRARIES} ${MUMPS_LIBRARIES} ${MPI_LIBRARY} ${MED_LIBRARY} ${HDF5_LIBRARY} ${BLAS_LIBRARY} ${LAPACK_LIBRARY})

#Add tests that can be run automatically by calling make test (using ctest)

#Order of argument is important (they are process in order and the number of argument is arbitrary ... can be chained)
ADD_TEST(TestReadWriteMeshMed_1
${EXECUTABLE_OUTPUT_PATH}/hmgRun
--ReadMesh ${HMG_TEST_DATA_DIR}/MixedTopo-3D2D1D.med
--RunTest testReadWriteMeshMed
)

ADD_TEST(TestPrepareFineMesh_2
${EXECUTABLE_OUTPUT_PATH}/hmgRun
--ReadMesh ${HMG_TEST_DATA_DIR}/MixedTopo-3D2D1D.med
--RunTest testPrepareFineMesh
)

ADD_TEST(TestCollapseEdge_3
${EXECUTABLE_OUTPUT_PATH}/hmgRun
--ReadMesh ${HMG_TEST_DATA_DIR}/MixedTopo-3D2D1D.med
--RunTest testPrepareFineMesh
)

ADD_TEST(TestCoarsenMesh_4
${EXECUTABLE_OUTPUT_PATH}/hmgRun
--ReadMesh ${HMG_TEST_DATA_DIR}/MixedTopo-3D2D1D.med
--RunTest testPrepareFineMesh
)

ADD_TEST(TestCoarsenMesh_5
${EXECUTABLE_OUTPUT_PATH}/hmgRun
--ReadMesh ${HMG_TEST_DATA_DIR}/Maillage-HMG-curve-coarse.med
--RunTest testPrepareFineMesh
)

ADD_TEST(TestCoarsenMesh_6
${EXECUTABLE_OUTPUT_PATH}/hmgRun
--ReadMesh ${HMG_TEST_DATA_DIR}/Maillage-HMG-curve-fine.med
--RunTest testPrepareFineMesh
)

ADD_TEST(TestProlongationOperator_7 
${EXECUTABLE_OUTPUT_PATH}/hmgRun 
--SetInputDirectory ${HMG_TEST_DATA_DIR}/
--RunTest testProlongationOperator 
)

ADD_TEST(TestCoarsenMeshQuadratic_8
${EXECUTABLE_OUTPUT_PATH}/hmgRun 
--ReadMesh ${HMG_TEST_DATA_DIR}/cube-4-4-4-quadratic.med
--RunTest testCoarsenMesh 
)


#Add tests for testPreconditioner

