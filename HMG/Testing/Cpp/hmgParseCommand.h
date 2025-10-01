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
// C++ Interface: hmgParseCommand
//
// A simple command parser purely for testing and debugging purposes

#ifndef HMGPARSECOMMAND_H_
#define HMGPARSECOMMAND_H_

#include "hmgConfigure.h"
#include "hmgMacro.h"
#include "hmgMeshIO.h"
#include <vector>
#include <string>
#include "petscmat.h"
#include "petscvec.h"

class vtkUnstructuredGrid;

/*! \brief Command line parser for hmgRun
 *
 * This is only used for testing and debugging purposes (it is used to run the unit tests).
 *
 * When hmg is used as a library, this is not used.
 *
 */

class HMG_EXPORT hmgParseCommand
{
public:
	hmgParseCommand();
	virtual ~hmgParseCommand();

	void PrintHelp() {this ->RunCommandPrintHelp();};

#ifdef HMG_MED_IO
	/*! ExecuteCommands
	 */
	int ExecuteCommands(int iNumArguments, char * iArguments[]);
#endif

private:
	hmgParseCommand(const hmgParseCommand&);  // Not implemented.
    void operator=(const hmgParseCommand&);  // Not implemented.

    void FreeMemory();

    void InitializeArguments(int iNumArguments, char * iArguments[]);
    int  RunCommandPrintHelp();
    int  RunCommandSetInputDirectory(std::string & iFileInputDirectory);
#ifdef HMG_MED_IO
    int  RunCommandReadMeshHMG(std::string & iReadFileName, hmgMeshPointer * oMeshPointer);
    int  RunCommandReadMesh(std::string & iReadFileName, hmgUnstructuredGrid * oMeshVtk);
    int  RunCommandWriteMesh(std::string & iWriteFileName, hmgUnstructuredGrid * iMeshVtk);
#endif
    int  RunCommandRunTest(std::string & iTestName, hmgUnstructuredGrid * iMeshVtk);
    int  RunCommandViewMesh(hmgUnstructuredGrid * iMeshVtk);
    int  RunCommandCheckMeshIntegrity(hmgUnstructuredGrid * iMeshVtk);
    int  RunCommandReadPetscMatBinary(std::string & iReadFileName, Mat * oPetscMat);
    int  RunCommandReadPetscVecBinary(std::string & iReadFileName, Vec * oPetscVec);

    void SetCurrentMeshVtk(hmgUnstructuredGrid * iMeshVtk);

    std::string                CurrentMeshFileName;
    std::vector<std::string>   ArgumentsNames;
    std::string                FileInputDirectory;
    Mat                        MatPetsc;
    Vec                        VecPetsc;
    hmgMeshPointer             MeshPointer;
    hmgUnstructuredGrid      * MeshVtk;
    bool                       InitializedPetscFromParser;
};

#endif /*HMGPARSECOMMAND_H_*/
