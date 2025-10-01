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
// C++ Interface: hmgSortArray
//

#include "hmgSortArray.h"

#include "vtkIdTypeArray.h"
#include <time.h>

//Radix sort stuff by Pierre Terdiman
#include "RadixSort/StdAfx.h"

using namespace IceCore;

hmgSortArray::hmgSortArray ()
{
	BucketCount = NULL;
}

hmgSortArray::~hmgSortArray ()
{
	if(this ->BucketCount)
	{
		this ->BucketCount ->Delete();
		this ->BucketCount = NULL;
	}
}

// See Numerical Recepies p.330
void hmgSortArray::SortWithInsertion(int iN, double * ioArray)
{
	int       i;
	int       j;
	double a;

	//Pick out each element in turn
	for(j = 1; j < iN; ++j)
	{
		HMG_ASSERT2(j >= 0, j < iN);
		a = ioArray[j];
		i = j - 1;

		//Look for a place to insert it
		while( i >= 0 && ioArray[i] > a)
		{
			HMG_ASSERT2(i+1 >= 0, i+1 < iN);
			ioArray[i+1] = ioArray[i];
			--i;
		}

		//Insert it
		HMG_ASSERT2(i+1 >= 0, i+1 < iN);
		ioArray[i+1] = a;
	}
}

void hmgSortArray::SortWithInsertion(int iN, int * ioArray)
{
	int       i;
	int       j;
	int       a;

	//Pick out each element in turn
	for(j = 1; j < iN; ++j)
	{
		HMG_ASSERT2(j >= 0, j < iN);
		a = ioArray[j];
		i = j - 1;

		//Look for a place to insert it
		while( i >= 0 && ioArray[i] > a)
		{
			HMG_ASSERT2(i+1 >= 0, i+1 < iN);
			ioArray[i+1] = ioArray[i];
			--i;
		}

		//Insert it
		HMG_ASSERT2(i+1 >= 0, i+1 < iN);
		ioArray[i+1] = a;
	}
}

void hmgSortArray::SortWithInsertion(int iN, double * ioArray, int * ioSortedIds)
{
	int       i;
	int       j;
	double    a;
	int       b;

	//Pick out each element in turn
	for(j = 1; j < iN; ++j)
	{
		a = ioArray[j];
		b = ioSortedIds[j];
		i = j - 1;

		//Look for a place to insert it
		while( i >= 0 && ioArray[i] > a)
		{
			ioArray[i+1]     = ioArray[i];
			ioSortedIds[i+1] = ioSortedIds[i];
			--i;
		}
		//Insert it
		ioArray[i+1]     = a;
		ioSortedIds[i+1] = b;
	}
}

void hmgSortArray::SortWithInsertion(int iN, int * ioArray, int * ioSortedIds)
{
	int       i;
	int       j;
	int       a;
	int       b;

	//Pick out each element in turn
	for(j = 1; j < iN; ++j)
	{
		a = ioArray[j];
		b = ioSortedIds[j];
		i = j - 1;

		//Look for a place to insert it
		while( i >= 0 && ioArray[i] > a)
		{
			ioArray[i+1]     = ioArray[i];
			ioSortedIds[i+1] = ioSortedIds[i];
			--i;
		}
		//Insert it
		ioArray[i+1]     = a;
		ioSortedIds[i+1] = b;
	}
}


void hmgSortArray::AllocateBucket(int iMaxUniverseSize)
{
	if(this ->BucketCount == NULL)
	{
		this ->BucketCount = vtkIdTypeArray::New();
		this ->BucketCount ->Allocate(iMaxUniverseSize);
	}
	else
	{
		this ->BucketCount ->Resize(iMaxUniverseSize);
	}
}


void hmgSortArray::SortWithBucket(int iUniverseSize, int iN, int * ioArray)
{
	this ->BucketCount ->Resize(iUniverseSize);

	vtkIdType * count = this ->BucketCount ->GetPointer(0);

	for(int i = 0; i < iUniverseSize; ++i)
	{
		count[i] = 0;
	}

	for(int j = 0; j < iN; ++j)
	{
		++count[ioArray[j]];
	}

	for(int i = 0, j = 0; i < iUniverseSize; ++i)
	{
		for( ; count[i] > 0; --count[i])
		{
			ioArray[j++] = i;
		}
	}
}


void hmgSortArray::DeleteBucket()
{
	if(this ->BucketCount)
	{
		this ->BucketCount ->Delete();
		this ->BucketCount = NULL;
	}
}


void hmgSortArray::SortWithRadix(int iN, float * iArray, int * ioSortedOffsets)
{
	// Create sorter
	RadixSort RS;

	// Go for it
	const udword* Sorted = RS.Sort(iArray, iN).GetRanks();

	//Copy to output
	for(int index = 0; index < iN; ++index)
	{
		ioSortedOffsets[index] = Sorted[index];
	}

	// Print results
#if 0
	hmgMessageMacro(<<"Sorted values" << endl);

	for(int index = 0; index < iN; ++index)
	{
		hmgMessageMacro(<< iArray[Sorted[index]] << "\n");
	}
#endif
}


void hmgSortArray::SortWithRadix(int iN, unsigned int * iArray, int * ioSortedOffsets)
{
	// Create sorter
	RadixSort3 RS;

	// Go for it
	const udword* Sorted = RS.Sort(iArray, iN).GetRanks();

	//Copy to output
	for(int index = 0; index < iN; ++index)
	{
		ioSortedOffsets[index] = Sorted[index];
	}

	// Print results
#if 0
	hmgMessageMacro(<<"Sorted values" << endl);

	for(int index = 0; index < iN; ++index)
	{
		hmgMessageMacro(<< iArray[Sorted[index]] << "\n");
	}
#endif
}

void hmgSortArray::RandomizeIds(vtkIdTypeArray * ioIds)
{
	//STEP 1: Seed the randomization function ...
	srand( (unsigned)time( NULL ) );

	//STEP 2: Initialize the point ids
	int numIds = ioIds ->GetNumberOfTuples();

	//STEP 3: Randomized them by swapping ...
	int currentId;
	int randomIndex;
	int IdAtRandomIndex;

	for(int index = 0; index < numIds; ++index)
	{
		//Get point Id for index
		currentId       = ioIds ->GetValue(index);

		//Get point Id for random index
		randomIndex     = (double(rand()) / RAND_MAX) * (numIds -1);
		IdAtRandomIndex = ioIds ->GetValue(randomIndex);

		//Swap them
		ioIds ->SetValue(index,       IdAtRandomIndex);
		ioIds ->SetValue(randomIndex, currentId);
	}
}

