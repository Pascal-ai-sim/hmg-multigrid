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

#ifndef HMGCOARSELEVELDATA_H_
#define HMGCOARSELEVELDATA_H_

#include "hmgConfigure.h"
#include "hmgMacro.h"

#include "hmgExternalAPI.h"
#include "hmgUnstructuredGrid.h"
#include <vector>

class hmgUnknownsPerNode;

/*! \brief Stores coarse level data for the multigrid.
 *
 *  Information stored includes:
 *  - the mesh
 *  - the system matrix
 *  - the prolongation operator (except for the coarsest level)
 *  - the information for the unknowns associated to each mesh point
 *
 */

class HMG_EXPORT hmgCoarseLevelData
{
public:
	hmgCoarseLevelData();
	virtual ~hmgCoarseLevelData();

	/*! Initialize()
	 *
	 *  Initialize (frees all data structure)
	 */
	void Initialize();

	/*! SetNumberOfCoarseLevels
	 *
	 *  Allocates memory for the number of specified levels
	 */
	void SetNumberOfCoarseLevels(int iNumberOfLevels);

	/*! GetNumberofCoarseLevels
	 *
	 */
	int GetNumberOfCoarseLevels();

	/*! Resize
	 *
	 */
	void Resize(int iNumberOfLevels);

	/*! Set/GetUnstructuredGrid
	 *
	 */
	void SetMesh(int iLevelIndex, hmgUnstructuredGrid * iMesh);
	hmgUnstructuredGrid * GetMesh(int iLevelIndex);

	/*! Set/GetSytemMatrix
	 *
	 *  This only stores the pointer ... not copy of the matrix is done
	 */
	void SetSytemMatrix(int iLevelIndex, Mat iSystemMatrix);
	Mat GetSystemMatrix(int iLevelIndex);

	/*! Set/GetProlongationMatrix
	 *
	 *  The restriction operator to go from the current level to the next
	 */
	void SetProlongationMatrix(int iLevelIndex, Mat iProlongationMatrix);
	Mat GetProlongationMatrix(int iLevelIndex);

	/*! Set/GetUnknownsInformation
	 *
	 */
	void SetUnknownsInformation(int iLevelIndex, hmgUnknownsPerNode * iUnknownsPerNode);
	hmgUnknownsPerNode * GetUnknownsInformation(int iLevelIndex);

protected:
	hmgCoarseLevelData(const hmgCoarseLevelData& ){};
	void operator=(const hmgCoarseLevelData&) {};

	std::vector<hmgUnstructuredGrid*> MeshArray;
	std::vector<Mat>                  SystemMatrixArray;
	std::vector<Mat>                  ProlongationMatrixArray;
	std::vector<hmgUnknownsPerNode *> UnknownsPerNodeArray;
};

#endif /* HMGCOARSELEVELDATA_H_ */
