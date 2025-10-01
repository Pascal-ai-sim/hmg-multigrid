//=======================================================================
//
// BSD 3-Clause License
//
// Copyright (c) 2025, Pascal Tremblay (Pascal-ai-sim: pascal.tremblay.ai@gmail.com)
//
// Redistribution and use in source and binary forms, with or without
// modification, are permitted provided that the following conditions are met:
//
// 1. Redistributions of source code must retain the above copyright notice, this
//    list of conditions and the following disclaimer.
//
// 2. Redistributions in binary form must reproduce the above copyright notice,
//    this list of conditions and the following disclaimer in the documentation
//    and/or other materials provided with the distribution.
//
// 3. Neither the name of the copyright holder nor the names of its
//    contributors may be used to endorse or promote products derived from
//    this software without specific prior written permission.
//
// THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
// AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
// IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
// DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE
// FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
// DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
// SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
// CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
// OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
// OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
//=======================================================================
//

#ifndef HMGSETUPPRECONDITIONER_H_
#define HMGSETUPPRECONDITIONER_H_

#include "hmgConfigure.h"

#include "hmgExternalAPI.h"
#include "hmgCoarseLevelData.h"
#include "hmgTimer.h"

class hmgUnstructuredGrid;
class hmgCoarsenMeshEdges;
class hmgComputeEdgeWeights;

/*! \brief Drive the setup of the preconditioner to be ready to be used by a KSP in Petsc.
 *
 *   This is called automatically by the functions in hmgExternalAPI.
 *
 */

class HMG_EXPORT hmgSetupPreconditioner
{
public:

	hmgSetupPreconditioner(hmgInputDataPointer iHmgInputData);
	virtual ~hmgSetupPreconditioner();

	/*! Execute - setup the preconditioner
	 *  This will setup the preconditioner, build coarse level meshes, the restriction and prolongation matrices
	 *  and properly setup PCMG to be ready for usage.
	 */
	int Execute();

private:
	hmgSetupPreconditioner(const hmgSetupPreconditioner&);  // Not implemented.
    void operator=(const hmgSetupPreconditioner&);  // Not implemented.

    int  ConvertAndPrepareFineMesh();
    int  PreparePreconditionnerToReceiveCoarseLevels(int iNumLevels, bool iUseDirectSolverOnCoarsestLevel);
    int  GenerateCoarseLevelsAndSetupPreconditioner();
    void RecoverFromErrorWithSimplePreconditioner(const char * iErrorMessage);

    int  ComputeCoarseMesh(hmgCoarseLevelData & iCoarseLevelData, int iCoarseLevelIndex);
    int  ComputeProlongationOperator(hmgCoarseLevelData & iCoarseLevelData, int iCoarseLevelIndex);
    void ComputeGalerkingProductForSystemMatrix(hmgCoarseLevelData & iCoarseLevelData, int iCoarseLevelIndex);
    void InitializeUnknownInformationForCoarseLevel(hmgCoarseLevelData & iCoarseLevelData);
    void PrepareUnknownInformationForCoarseLevel(hmgCoarseLevelData & iCoarseLevelData, int iCoarseLevelIndex);

    void VisualizeCoarseLevelsMeshes();
#ifdef HMG_MED_IO
    void WriteCoarseLevelsMeshes();
#endif
    void WriteCoarseLevelsMeshesQuality();
    void WriteCoarseLevelsMatricies();
    void WritePerformanceMeasures();

    hmgInputDataPointer     mHmgInputData;
    hmgUnstructuredGrid   * InitialFineMesh;
    bool                    InitialFineMeshQuadratic;
    hmgCoarsenMeshEdges   * CoarsenMeshEdges;
    hmgCoarseLevelData      CoarseLevelData;
    hmgComputeEdgeWeights * ComputeEdgeWeights;
    hmgTimer                Timer;

    //Indices for timing events
    int                     StartIndexCoarsenMesh;
    int                     EndIndexCoarsenMesh;
    double                  TotalTimeCoarsenMesh;

    int                     StartIndexProlongationOperator;
    int                     StopIndexProlongationOperator;
    double                  TotalTimeProlongationOperator;
};

#endif /*HMGSETUPPRECONDITIONER_H_*/
