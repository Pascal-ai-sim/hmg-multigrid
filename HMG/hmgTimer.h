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

#ifndef HMGTIMER_H_
#define HMGTIMER_H_

//Include files
#include "hmgConfigure.h"
#include "hmgMacro.h"

#include "vtkIndent.h"
#include "time.h"

//Forward declarations
class vtkDoubleArray;

/*! \brief Measure the CPU clock thicks to evaluate the performance of a program.
 *
 */

class HMG_EXPORT hmgTimer
{
public:

	hmgTimer();
	virtual ~hmgTimer();

	/*! Initialize
	 *
	 *  This will reset the split times
	 */
	void Initialize();

	/*! Start
	 *
	 *  Start the timer
	 */
	void Start();

	/*! GetTime
	 *
	 *  Get the current time since the start in seconds
	 */
	double GetTime();

	/*! StoreSplitTime
	 *
	 * Store the split time at the moment it is called and also returns the index for that split time
	 */
	int StoreSplitTime();

	/*! Stop
	 *  Stop the timer and returns the number of seconds since Start was called
	 */
	void Stop();

	/*! GetNumberOfSplitTimes
	 *
	 */
	int GetNumberOfSplitTimes();

	/*! GetSplitTime
	 *
	 */
	double GetSplitTime(int iSplitTimeIndex);

	/*! GetTotalTime
	 *
	 */
	double GetTotalTime();

	/*! ComputeSplitTimeDifference
	 *
	 *  Compute the difference, in seconds, between two split time indicies
	 */
	double ComputeSplitTimeDifference(int iFirstSplitTimeindex, int iSecondSplitTimdeIndex);

	/*! ConvertSecondsToHours
	 *
	 * Converts the time from seconds to hours, minutes and seconds ...
	 */
	void ConvertSecondsToHours(double iSeconds, int & oHours, int & oMinutes, double & oSeconds);

	/*! WriteTotalTime
	 *
	 */
	void WriteTotalTime(char * iPreMessage = NULL);

	/*! PrintSelf
	 *
	 */
	virtual void PrintSelf(std::ostream & iPrintOstream, vtkIndent iIndent);

protected:
	hmgTimer(const hmgTimer& iObjectTemplate){};

	void operator=(const hmgTimer&) {};

	clock_t           StartTime;
	clock_t           EndTime;
	vtkDoubleArray  * SplitTimes;

private:

};


#endif /* HMGTIMER_H_ */
