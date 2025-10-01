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

#ifndef HMGSORTARRAY_H_
#define HMGSORTARRAY_H_

//Include files
#include "hmgConfigure.h"
#include "hmgMacro.h"

//Forward declarations
class vtkIdTypeArray;
class vtkPoints;

/*! \brief Sort an array in O(n) for large arrays (or O(n^2) for very small arrays).
 *
 */

class HMG_EXPORT hmgSortArray
{
public:
	hmgSortArray();
	virtual ~hmgSortArray();

	/*! SortWithInsertion
	 *  Sort the array in ascending order
	 */
	static void SortWithInsertion(int iN, double * ioArray);
	static void SortWithInsertion(int iN, int * ioArray);

	/*! SortWithInsertion
	 *
	 * Sort the array in ascending order and preserve the corresponding
	 * SortedIds at the same time. For example, you could have a value at
	 * each point of a cell in ioArray, the corresponding cell point ids in ioSortedIds
	 * so that once the sorting is done you can traverse the points ids in
	 * increasing order of values found in ioArray.
	 *
	 */
	static void SortWithInsertion(int iN, double * ioArray, int * ioSortedIds);
	static void SortWithInsertion(int iN, int       * ioArray, int * ioSortedIds);

	/*! SortWithBucket
	*   Sort using buckets
	*/
	void SortWithBucket(int iUniverseSize, int iN, int * ioArray);
	void DeleteBucket();

	/*! SortWithRadix
	*
	* Perform sort using radix sort
	* Both flow array iArray and ioSortedIds must be preallocated and of size iN at the minimum.
	* For very small input, use SortWithInsertion, but for large input this is better.
	* NOTE: ioOffsetIds are in ascending order ...
	 *
	 */
    void SortWithRadix(int iN, float * iArray, int * ioSortedOffsets);
	void SortWithRadix(int iN, unsigned int   * iArray, int * ioSortedOffsets);

	/*!
	 *
	 */
	static void RandomizeIds(vtkIdTypeArray * ioIds);

protected:
	hmgSortArray(const hmgSortArray& ){};
	void operator=(const hmgSortArray&) {};

	void AllocateBucket(int iMaxUniverseSize);

	vtkIdTypeArray * BucketCount;

private:
};

#endif /* HMGSORTARRAY_H_ */
