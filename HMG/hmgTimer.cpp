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
// C++ Interface: hmgTimer
//

#include "hmgTimer.h"

#include "vtkDoubleArray.h"

//-------------------------------------------------------------------------
hmgTimer::hmgTimer ()
{
	StartTime  = 0;
	EndTime    = 0;
	SplitTimes = vtkDoubleArray::New();
	SplitTimes ->Allocate(10);
	SplitTimes ->Resize(0);
}

//-------------------------------------------------------------------------
hmgTimer::~hmgTimer ()
{
	if(SplitTimes)
	{
		SplitTimes ->Delete();
		SplitTimes = NULL;
	}
}

//-------------------------------------------------------------------------
void hmgTimer::Initialize()
{
	this ->StartTime = 0;
	this ->EndTime   = 0;
	SplitTimes ->Resize(0);
}

//-------------------------------------------------------------------------
void hmgTimer::Start()
{
	this ->StartTime = clock();
	SplitTimes ->Resize(0);
}

//-------------------------------------------------------------------------
double hmgTimer::GetTime()
{
	clock_t time       = clock();
	double duration = (double) (time - this ->StartTime) / CLOCKS_PER_SEC;

	return duration;
}

//-------------------------------------------------------------------------
int hmgTimer::StoreSplitTime()
{
	double splitTime = this ->GetTime();
	int  splitTimeIndex = this ->SplitTimes ->GetNumberOfTuples();
	this ->SplitTimes ->InsertTupleValue(splitTimeIndex, &splitTime);

	return splitTimeIndex;
}

//-------------------------------------------------------------------------
void hmgTimer::Stop()
{
	this ->EndTime = clock();
}

//-------------------------------------------------------------------------
int hmgTimer::GetNumberOfSplitTimes()
{
	return this ->SplitTimes ->GetNumberOfTuples();
}

//-------------------------------------------------------------------------
double hmgTimer::GetSplitTime(int iSplitTimeIndex)
{
	double splitTime = this ->SplitTimes ->GetValue(iSplitTimeIndex);

	return splitTime;
}

//-------------------------------------------------------------------------
double hmgTimer::GetTotalTime()
{
	return double(this ->EndTime - this ->StartTime) / CLOCKS_PER_SEC;
}

//-------------------------------------------------------------------------
double hmgTimer::ComputeSplitTimeDifference(int iFirstSplitTimeindex, int iSecondSplitTimdeIndex)
{
	double firstSplitTime  = this ->SplitTimes ->GetValue(iFirstSplitTimeindex);
	double secondSplitTime = this ->SplitTimes ->GetValue(iSecondSplitTimdeIndex);

	double splitTimeDifference = HMG_ABS(secondSplitTime - firstSplitTime);

	return splitTimeDifference;
}

//-------------------------------------------------------------------------
void hmgTimer::ConvertSecondsToHours(double iSeconds,
									 int & oHours, int & oMinutes, double & oSeconds)
{
	oHours          = (int) floor(iSeconds/3600.0);
	double leftSecs =  iSeconds - oHours * 3600.0;
	oMinutes        = (int) floor(leftSecs/60.0);
	oSeconds        = leftSecs - oMinutes * 60.0;
}

//-------------------------------------------------------------------------
void hmgTimer::WriteTotalTime(char * iPreMessage)
{
	int       hours;
	int       minutes;
	double seconds;

	double totalTime = this ->GetTotalTime();

	this ->ConvertSecondsToHours(totalTime, hours, minutes, seconds);

	if(iPreMessage)
	{
		hmgMessageMacro(<< iPreMessage);
	}

	hmgMessageMacro(<<" Hrs: " << hours << " Mins: " << minutes << " Secs: " << seconds<< endl);
}

//-------------------------------------------------------------------------
void hmgTimer::PrintSelf(std::ostream& iPrintOstream, vtkIndent iIndent)
{
	iPrintOstream << iIndent << "Print your message here" << endl;
}
