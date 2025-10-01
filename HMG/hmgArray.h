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

#ifndef HMGARRAY_H_
#define HMGARRAY_H_

//Include files
#include "hmgConfigure.h"

#include "hmgMacro.h"

//Forward declarations

/*! \brief An array of fix size with bound checking in debug mode

   hmgArray is an array of fix size that has bound checking in debug mode
   and that is meant to be used as a replacement for c arrays.

   Note that a lot of C++ iterators and operators are not defined (for now). This class
   is meant to be compatible with the use of macros found hmgMathMacro.h in which c arrays
   and hmgArray can be mixed.

*/

template <class Type, int Size>
class HMG_EXPORT hmgArray
{
public:

	/*! GetSize
	 */
	int GetSize() {return Size;};

	/*! operator[]
	 */
	Type & operator[](int iIndex)
	{
#ifdef HMG_ARRAY_BOUND_CHECKING
		if(iIndex < 0 || iIndex >= Size)
		{
			hmgErrorMacro(<<"Out of bound error in hmgArray ... re-run in debugger.\n");
		}
#endif
		return CArray[iIndex];
	}

	// Description:
	// Return the CArray for compatibility with some libraries ...
	Type * GetPointer() { return CArray;};

	hmgArray(){};

	~hmgArray(){};

protected:

	hmgArray(const hmgArray& ){};

	void operator=(const hmgArray&) {};

	Type CArray[Size];

private:

};

#endif
