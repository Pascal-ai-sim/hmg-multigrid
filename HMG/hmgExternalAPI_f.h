!=======================================================================
!
! BSD 3-Clause License
!
! Copyright (c) 2025, Pascal Tremblay (Pascal-ai-sim: pascal.tremblay.ai@gmail.com)
!
! Redistribution and use in source and binary forms, with or without
! modification, are permitted provided that the following conditions are met:
!
! 1. Redistributions of source code must retain the above copyright notice, this
!    list of conditions and the following disclaimer.
!
! 2. Redistributions in binary form must reproduce the above copyright notice,
!    this list of conditions and the following disclaimer in the documentation
!    and/or other materials provided with the distribution.
!
! 3. Neither the name of the copyright holder nor the names of its
!    contributors may be used to endorse or promote products derived from
!    this software without specific prior written permission.
!
! THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
! AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
! IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
! DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE
! FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
! DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
! SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
! CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
! OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
! OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
!=======================================================================
!

#ifndef HMGEXTERNALAPI_F_H_
#define HMGEXTERNALAPI_F_H_

#include "finclude/petscdef.h"

#define hmgInputDataPointer PetscFortranAddr

#define PCHMGPBJACOBI "HMGPBJACOBI"

!typedef enum {mis=1, hmg=2} HMGCoarseningType;
       integer mis, hmg
       parameter (mis=1, hmg=2)

!typedef enum {VERTEX_1=0, EDGE_2=1, EDGE_3=2, TRIANGLE_3=3, TRIANGLE_6=4, TETRA_4=5, TETRA_10=6,
!	          QUAD_4=7, QUAD_8=8, HEXA_8=9, HEXA_20=10, PYRA_5=11, PYRA_13=12, PENTA_6=13, PENTA_15=14, NONE=15} hmgElementType;
       integer VERTEX_1, EDGE_2, EDGE_3
       integer TRIANGLE_3, TRIANGLE_6
       integer TETRA_4, TETRA_10
       integer QUAD_4, QUAD_8
       integer HEXA_8, HEXA_20
       integer PYRA_5, PYRA_13
       integer PENTA_6, PENTA_15
       integer NONE
       parameter (VERTEX_1=0, EDGE_2=1, EDGE_3=2)
       parameter (TRIANGLE_3=3, TRIANGLE_6=4)
       parameter (TETRA_4=5, TETRA_10=6)
       parameter (QUAD_4=7, QUAD_8=8)
       parameter (HEXA_8=9, HEXA_20=10)
       parameter (PYRA_5=11, PYRA_13=12)
       parameter (PENTA_6=13, PENTA_15=14)
       parameter (NONE=15)

!typedef enum {VISU_OFF=0, VISU_ON=1} hmgVisualizeCoarseMeshes;
       integer VISU_OFF
       integer VISU_ON
       parameter (VISU_OFF=0, VISU_ON=1)

!typedef enum {WRITE_MESHES_MED_OFF=0, WRITE_MESHES_MED_ON=1} hmgWriteCoarseMeshesMED;
       integer WRITE_MESHES_MED_OFF
       integer WRITE_MESHES_MED_ON
       parameter (WRITE_MESHES_MED_OFF=0, WRITE_MESHES_MED_ON=1)

!typedef enum {WRITE_MATRICIES_OFF=0, WRITE_MATRICIES_ASCII_MATLAB=1, WRITE_MATRICIES_ASCII_DENSE=2} hmgWriteCoarseMatricies;
       integer WRITE_MATRICIES_OFF
       integer WRITE_MATRICIES_ASCII_MATLAB
       integer WRITE_MATRICIES_ASCII_DENSE
       parameter (WRITE_MATRICIES_OFF=0)
       parameter (WRITE_MATRICIES_ASCII_MATLAB=1)
       parameter (WRITE_MATRICIES_ASCII_DENSE=2)

!typedef enum {WRITE_MESHES_QUALITY_OFF=0, WRITE_MESHES_QUALITY_ON=1} hmgWriteCoarseMeshesQuality;
       integer WRITE_MESHES_QUALITY_OFF
       integer WRITE_MESHES_QUALITY_ON
       parameter (WRITE_MESHES_QUALITY_OFF=0)
       parameter (WRITE_MESHES_QUALITY_ON=1)

!typedef enum{WRITE_PERFORMANCE_OFF=0, WRITE_PERFORMANCE_BASIC=1, WRITE_PERFORMANCE_DETAILED=2} hmgWritePerformanceMeasures;
       integer WRITE_PERFORMANCE_OFF
       integer WRITE_PERFORMANCE_BASIC
       integer WRITE_PERFORMANCE_DETAILED
       parameter (WRITE_PERFORMANCE_OFF=0)
       parameter (WRITE_PERFORMANCE_BASIC=1)
       parameter (WRITE_PERFORMANCE_DETAILED=2)


#endif
