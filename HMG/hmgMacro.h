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

#ifndef HMGMACRO_H_
#define HMGMACRO_H_

#include <iostream>  // I/O
#include <fstream>   // file I/O
#include <iomanip>   // format manipulation
#include <string>
#include <cassert>
#include <sstream>
#include "hmgErrorHandler.h"

/*! \brief defines a few useful macro to write message, stop on errors or manipulat vectors.
*
*/

/*! hmgErrorMacro - write message to standard output and abort on error in debug mode
 *
 */
//NOTE: Could add writing to a log file, but there is none for now ...
//
#define hmgErrorMacro(x) \
{\
	std::stringstream _hmgStringStream; \
	_hmgStringStream << "ERROR: In " __FILE__ ", line " << __LINE__ << "\n" x << "\n" << std::endl; \
	std::string messageString;\
	messageString = _hmgStringStream.str();\
	hmgErrorHandler(__LINE__, __FUNCT__, __FILE__, __SDIR__, messageString);\
}

/*! hmgMessageMacro - write a message to the standard output
 *
 */

#ifndef NDEBUG

#define HMG_ASSERT(expr) \
	  if(!(expr)) \
	  { \
		 std::string messageString(#expr);\
		 hmgErrorHandler(__LINE__, __FUNCT__, __FILE__, __SDIR__, messageString);\
	  }

#define HMG_ASSERT2( firstExpr, secondExpr ) {HMG_ASSERT(firstExpr); HMG_ASSERT(secondExpr);}

#else

#define HMG_ASSERT( expr )

#define HMG_ASSERT2( firstExpr, secondExpr )

#endif

#define hmgMessageMacro(x) \
	std::cout x << "\n" << std::endl;

/*!
* Set built-in type.  Creates member Set"name"()
*/
#define hmgSetMacro(name,type) \
void Set##name (type _arg) \
  { \
   if (this->name != _arg) \
    { \
    this->name = _arg; \
    } \
  }

/*! hmgGetMacro
*   Get built-in type.  Creates member Get"name"() (e.g., GetVisibility());
*/
#define hmgGetMacro(name,type) \
type Get##name () { \
   return this->name; \
  }

/*! hmgSetClampMacro
 *
 */
#define hmgSetClampMacro(name,type,min,max) \
void Set##name (type _arg) \
  { \
   if (this->name != (_arg<min?min:(_arg>max?max:_arg))) \
    { \
    this->name = (_arg<min?min:(_arg>max?max:_arg)); \
    } \
  } \
type Get##name##MinValue () \
  { \
  return min; \
  } \
type Get##name##MaxValue () \
  { \
  return max; \
  }

/*! hmgSetStringMacro
*
*/
#define hmgSetStringMacro(name) \
virtual void Set##name (const std::string & _arg) \
  { \
   this->name = _arg; \
  }

/*! hmgGetStringMacro
* Get character string.  Creates member Get"name"()
* (e.g., const std::string & GetFilename());
*/
#define hmgGetStringMacro(name) \
const std::string & Get##name () { \
   return this->name; \
  }

/*! HMG_VCOPY
 *
 */
#define HMG_VCOPY(toV, fromV, dim) \
	assert(dim > 0); \
	for(int HMG_j = 0; HMG_j < dim; ++HMG_j) \
	{ (toV)[HMG_j] = (fromV)[HMG_j];}

// Set all component of a vector to a scalar
// toV = fromS
#define HMG_VSET(toV, fromS, dim) \
	assert(dim > 0); \
	for(int HMG_j = 0; HMG_j < dim; ++HMG_j) \
	{ (toV)[HMG_j] = fromS;}

// Set all component of a vector to zero
// This works for float and double, use HMG_VSET for other types
// toV = 0.0
#define HMG_VZERO(toV, dim) HMG_VSET(toV, 0.0, dim)

// Add two vector and copy it
// toV = fromVa + fromVb
#define HMG_VADD(toV, fromVa, fromVb, dim) \
	assert(dim > 0); \
	for(int HMG_j = 0; HMG_j < dim; ++HMG_j) \
	{ (toV)[HMG_j] = (fromVa)[HMG_j] + (fromVb)[HMG_j];}

// Substract two vectors and copy it
// toV = fromVa - fromVb
#define HMG_VSUB(toV, fromVa, fromVb, dim) \
	assert(dim > 0); \
	for(int HMG_j = 0; HMG_j < dim; ++HMG_j) \
	{ (toV)[HMG_j] = (fromVa)[HMG_j] - (fromVb)[HMG_j];}

// Multiply a vector by a scaling factor and copy it
// toV = fromS * fromV
#define HMG_VSCALE(toV, fromS, fromV, dim) \
	assert(dim > 0); \
	for(int HMG_j = 0; HMG_j < dim; ++HMG_j) \
	{ (toV)[HMG_j] = (fromS) * (fromV)[HMG_j];}

// Multiply a vector by a scaling factor, add it to another and copy it
// toV = fromVa + fromS * fromVb
#define HMG_VSCALE_ADD(toV, fromVa, fromS, fromVb, dim) \
	assert(dim > 0); \
	for(int HMG_j = 0; HMG_j < dim; ++HMG_j) \
	{ (toV)[HMG_j] = (fromVa)[HMG_j] + (fromS) * (fromVb)[HMG_j];}

// Negate a vector and copy it
// toV = - fromV
#define HMG_VNEG(toV, fromV, dim) \
	assert(dim > 0); \
	for(int HMG_j = 0; HMG_j < dim; ++HMG_j) \
	{ (toV)[HMG_j] = - (fromV)[HMG_j];}

// Return the dot product of two vectors
// toS = fromVa dot fromVb
#define HMG_VDOT(toS, fromVa, fromVb, dim) \
	assert(dim > 0); \
	toS = 0.0; \
	for(int HMG_j = 0; HMG_j < dim; ++HMG_j) \
	{ toS += fromVa[HMG_j] * fromVb[HMG_j];}

// Linear interpolation
// toV = fromV0 + fromT * (fromV1 - fromV0)
#define HMG_VLERP(toV, fromV0, fromT, fromV1, dim) \
	assert(dim > 0); \
	for(int HMG_j = 0; HMG_j < dim; ++HMG_j) \
	{ \
		(toV)[HMG_j] = (fromV0)[HMG_j] + (fromT) * ( (fromV1)[HMG_j] - (fromV0)[HMG_j] ); \
	}

// Norm squared of vector
#define HMG_VNORMSQRD(toS, fromV, dim) \
	HMG_VDOT((toS), (fromV), (fromV), dim)

// Make a vector unit normal
#define HMG_VNORMALIZE(toV, toLength, fromV, dim) \
	assert(dim > 0); \
	HMG_VDOT((toLength), (fromV), (fromV), dim) \
	if(toLength > 0.0) \
	{\
		toLength = sqrt(toLength);\
		double invLength = 1.0 / toLength;\
		HMG_VSCALE((toV), (invLength), (fromV), dim);\
	}

// Distance squared
#define HMG_VDISTSQRD(toS, fromVa, fromVb, dim) \
	assert(dim > 0); \
	toS = 0.0; \
	for(int HMG_j = 0; HMG_j < dim; ++HMG_j) \
	{ \
		toS += ( (fromVa)[HMG_j] - (fromVb)[HMG_j] ) * ( (fromVa)[HMG_j] - (fromVb)[HMG_j] ); \
	}

//-------------------------------------------------------------------------
// OTHER USEFUL MACROS
//
// Source: tool.h in "A Toolbox of Macro Funtioncs for Computer Graphics"
//         in Graphics Gems V
//-------------------------------------------------------------------------

//
// HMG_ABS(t) = Absolute value of 't'
// HMG_SGN(t) = Sign value of 't'
// HMG_FLOOR(t) = Map 't' to the default integer
// HMG_ROUND(t) = Map 't' to the nearest integer
//

#define HMG_ABS(t)          ((t) < 0 ? -(t) : (t))
#define HMG_SGN(t)          ((t) < 0 ? -1 : (t) > 0 ? 1 : 0)
#define HMG_FLOOR(t)        ((t) < 0 ? (int) ((t)-1.0) : (int) (t))
#define HMG_ROUND(t)        ((t) < 0 ? (int) ((t)-0.5) : (int) ((t)+0.5))

//
// HMG_ZERO(a)    = Test if a =  0 with a given tolerance
// HMG_SAME(a,b)  = Test if a =  b with a given tolerance
// HMG_LESS(a,b)  = Test if a <  b with a given tolerance
// HMG_MORE(a,b)  = Test if a >  b with a given tolerance

#define HMG_ZERO_TOL(a,t)   ((a) > -(t) && (a) < (t))
#define HMG_SAME_TOL(a,b,t) ((a) > (b)-(t) && (a) < (b)+(t))
#define HMG_LESS_TOL(a,b,t) ((a) < (b)-(t))
#define HMG_MORE_TOL(a,b,t) ((a) > (b)+(t))

//
// HMG_IN(t,lo,hi)    = Test if t >  lo and t <  hi
// HMG_OUT(t,lo,hi)   = Test if t <  lo  or t >  hi
// HMG_CLAMP(t,lo,hi) = Clamp a value 't' to the range [lo,hi]
//

#define HMG_IN(t,lo,hi)     ((t) > (lo) && (t) < (hi))
#define HMG_OUT(t,lo,hi)    ((t) < (lo) || (t) > (hi))
#define HMG_CLAMP(t,lo,hi)  ((t) < (lo) ? (lo) : (t) > (hi) ? (hi) : (t))

//
// HMG_MIN(a,b) = Minimum of values 'a' and 'b'
// HMG_MAX(a,b) = Maximum of values 'a' and 'b'
// HMG_MINMIN(a,b,c) = Minimum of values 'a', 'b' and 'c'
// HMG_MAXMAX(a,b,c) = Maximum of values 'a', 'b' and 'c'
//

#define HMG_MIN(a,b)        ((a) < (b) ? (a) : (b))
#define HMG_MAX(a,b)        ((a) > (b) ? (a) : (b))
#define HMG_MINMIN(a,b,c)   ((a) < (b) ? MIN (a,c) : MIN (b,c))
#define HMG_MAXMAX(a,b,c)   ((a) > (b) ? MAX (a,c) : MAX (b,c))

//
// HMG_LERP(t,a,b) = Linear interpolation between 'a' and 'b' using 't' (0<=t<=1)
// ==> LERP(0) = a, LERP(1) = b
//
// HMG_HERP(t,a,b) = Hermite interpolation between 'a' and 'b' using 't' (0<=t<=1)
// ==> HERP(0) = a, HERP'(0) = 0, HERP(1) = b, HERP'(1) = 0
//
// HMG_CERP(t,a,b) = Cardinal interpolation between 'a' and 'b' using 't' (0<=t<=1)
// ==> CERP(0) = a, CERP'(0) = 0.5*(b-aa), HERP(1) = b, HERP'(1) = 0.5*(bb-a)

#define HMG_LERP(t,a,b)       ((a) + ((b)-(a))*(t))
#define HMG_HERP(t,a,b)       ((a) + ((b)-(a))*(t)*(t)*(3.0-(t)-(t)))
#define HMG_CERP(t,aa,a,b,bb) ((a) + 0.5*(t)*((b)-(aa)+(t)*(2.0*(aa)-5.0*(a)\
                          +4.0*(b)-(bb)+(t)*((bb)-3.0*(b)+3.0*(a)-(aa)))))

//
// HMG_SWAP(a,b,t) = Swap 'a' and 'b' using 't' as temporary variable
//
// Warning : The Gem given by B. Wyvill in "Graphics Gems I" should not be used
//           because it is compiler-dependent when using non-integer variables!
//

#define HMG_SWAP(a,b,t)     ((t) = (a), (a) = (b), (b) = (t))

//
// Useful constants
//
#define HMG_PI                 3.14159265358979

#define HMG_DEGREES_TO_RADIANS 0.017453292519943295

//Could eventually be moved to another file
#include "hmgArray.h"

/*! hmgCoords
 *
 *  Represents a 3D point coords
 */
typedef hmgArray<double, 3> hmgCoords;


#endif /*HMGMACRO_H_*/
