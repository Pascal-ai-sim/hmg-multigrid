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
// C++ Interface: hmgCoarsenMesh
//

#include "hmgCoarseLevelData.h"

#include "hmgUnknownsPerNode.h"

hmgCoarseLevelData::hmgCoarseLevelData()
{

}

hmgCoarseLevelData::~hmgCoarseLevelData()
{
	int numLevels = this ->GetNumberOfCoarseLevels();

	for (int level = 0; level < numLevels; ++level)
	{
		if(this ->MeshArray[level] != NULL)
		{
			this ->MeshArray[level] ->Delete();
			this ->MeshArray[level] = NULL;
		}

		//System matrix freed by PCMG
		//Prolongation matrix freed by PCMG

		//Delete the hmgUnknownsPerNode here because they were allocated in this class
		hmgUnknownsPerNode * unknownsPerNode = this ->GetUnknownsInformation(level);

		if (unknownsPerNode)
		{
			delete unknownsPerNode;
			unknownsPerNode = NULL;

			this ->SetUnknownsInformation(level, NULL);
		}
	}

	this ->Initialize();
}

void hmgCoarseLevelData::Initialize()
{
	//NOTE: The memory pointed by the members of these array is not allocated in this class so it is not freed here
	this ->MeshArray.clear();
	this ->SystemMatrixArray.clear();
	this ->ProlongationMatrixArray.clear();
	this ->UnknownsPerNodeArray.clear();
}

void hmgCoarseLevelData::SetNumberOfCoarseLevels(int iNumberOfLevels)
{
	this ->MeshArray.resize(iNumberOfLevels);
	this ->SystemMatrixArray.resize(iNumberOfLevels);
	this ->ProlongationMatrixArray.resize(iNumberOfLevels);
	this ->UnknownsPerNodeArray.resize(iNumberOfLevels);

	for (int level = 0; level < iNumberOfLevels; ++level)
	{
		this ->MeshArray               [level] = NULL;
		this ->SystemMatrixArray       [level] = NULL;
		this ->ProlongationMatrixArray [level] = NULL;
		this ->UnknownsPerNodeArray    [level] = NULL;
	}
}

int hmgCoarseLevelData::GetNumberOfCoarseLevels()
{
	return this ->MeshArray.size();
}

void hmgCoarseLevelData::Resize(int iNumberOfLevels)
{
	this ->MeshArray.resize(iNumberOfLevels);
	this ->SystemMatrixArray.resize(iNumberOfLevels);
	this ->ProlongationMatrixArray.resize(iNumberOfLevels);
	this ->UnknownsPerNodeArray.resize(iNumberOfLevels);
}

void hmgCoarseLevelData::SetMesh(int iLevelIndex, hmgUnstructuredGrid * iMesh)
{
	this ->MeshArray[iLevelIndex] = iMesh;
	this ->MeshArray[iLevelIndex] ->Register(NULL);
}

hmgUnstructuredGrid * hmgCoarseLevelData::GetMesh(int iLevelIndex)
{
	return this ->MeshArray[iLevelIndex];
}

void hmgCoarseLevelData::SetSytemMatrix(int iLevelIndex, Mat iSystemMatrix)
{
	this ->SystemMatrixArray[iLevelIndex] = iSystemMatrix;
}

Mat hmgCoarseLevelData::GetSystemMatrix(int iLevelIndex)
{
	return this ->SystemMatrixArray[iLevelIndex];
}

void hmgCoarseLevelData::SetProlongationMatrix(int iLevelIndex, Mat iProlongationMatrix)
{
	this ->ProlongationMatrixArray[iLevelIndex] = iProlongationMatrix;
}

Mat hmgCoarseLevelData::GetProlongationMatrix(int iLevelIndex)
{
	return this ->ProlongationMatrixArray[iLevelIndex];
}

void hmgCoarseLevelData::SetUnknownsInformation(int iLevelIndex, hmgUnknownsPerNode * iUnknownsPerNode)
{
	this ->UnknownsPerNodeArray[iLevelIndex] = iUnknownsPerNode;
}

hmgUnknownsPerNode * hmgCoarseLevelData::GetUnknownsInformation(int iLevelIndex)
{
	return this ->UnknownsPerNodeArray[iLevelIndex];
}
