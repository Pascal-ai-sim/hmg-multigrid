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
// C++ Interface: testReadWriteMeshMed
//

#ifndef testReadWriteMeshMed_H_
#define testReadWriteMeshMed_H_

#include "hmgUnitTest.h"
#include "hmgExternalAPI.h"
#include "hmgMeshIO.h"

/*! \brief test the reading and writing of med files.
 *
 *  This also tests the conversion from the hmgMesh data structure to the hmgUnstructuredGrid.
 */

class HMG_EXPORT testReadWriteMeshMed : public hmgUnitTest
{
public:
	testReadWriteMeshMed();
	virtual ~testReadWriteMeshMed();

protected:

	testReadWriteMeshMed(const testReadWriteMeshMed& ){};

	void operator=(const testReadWriteMeshMed&) {};

	void ViewMesh(hmgUnstructuredGrid * iMeshVtk, const char * iMessage);

	virtual int RunTest();
	        int RunTestConvertElementConnectivity();
	        int CheckElementConversion(hmgElementType iElementType, int * iInputElement, int * iExpectedOutputElement, int iPointShift);
	virtual int CompareInputAndOutputMesh(hmgMeshPointer iInputMeshPointer, hmgMeshPointer iOutputMeshPointer,
	                                      hmgUnstructuredGrid * iInputMeshVtk, hmgUnstructuredGrid * iOutputMeshVtk);

	hmgMeshPointer   InputMeshPointer;
	hmgMeshPointer   OutputMeshPointer;

};

#endif /*testReadWriteMeshMed_H_*/
