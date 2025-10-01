#
# Find the MED includes and library
#
# This module searches for the MED header files and libraries
# MED_INCLUDE_DIRS = where med.h can be found
# MED_LIBRARY    = the libraries to link against to use mpe with full paths
# MED_FOUND        = If false, user will need to set mpe manually by running ccmake or cmake -i
# HDF5_INCLUDE_DIRS
# HDF5_LIBRARY
#
# If NO_DEFAULT_PATH is specified, then no additional paths are added to  
# the search

#set(CMAKE_FIND_LIBRARY_SUFFIXES ".a")

FIND_PATH(MED_INCLUDE_DIRS med.h
$ENV{HMG_MED_INCLUDE_DIRS}
#/usr/local/include
#/usr/include
#$ENV{HOME}/include
#$ENV{HOME}/Software/include
NO_DEFAULT_PATH
)

#Find each library
FIND_LIBRARY(MED_LIBRARY
             NAMES med
             PATHS $ENV{HMG_MED_LIBRARY}
                   #/usr/lib
                   #/usr/local/lib
                   #$ENV{HOME}/lib
                   #$ENV{HOME}/Software/lib
             DOC "med file IO libraries to link with"
             NO_DEFAULT_PATH
)

#Find hdf5 needed for med support
FIND_PATH(HDF5_INCLUDE_DIRS hdf5.h
$ENV{HMG_HDF5_INCLUDE_DIRS}
#/usr/local/include
#/usr/include
#$ENV{HOME}/include
#$ENV{HOME}/Software/include
NO_DEFAULT_PATH
)

#Find each library
FIND_LIBRARY(HDF5_LIBRARY
             NAMES hdf5
             PATHS $ENV{HMG_HDF5_LIBRARY}
                   #/usr/lib
                   #/usr/local/lib
                   #$ENV{HOME}/lib
                   #$ENV{HOME}/Software/lib
             DOC "med file IO libraries to link with"
             NO_DEFAULT_PATH
)


IF(MED_INCLUDE_DIRS)
    IF(MED_LIBRARY)
        SET( MED_FOUND "YES" )
        ADD_DEFINITIONS(-DHMG_MED_IO )
    ENDIF(MED_LIBRARY)
ENDIF(MED_INCLUDE_DIRS)
