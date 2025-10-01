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

#include "hmgErrorHandler.h"

#include <iostream>
#include "hmgDisplayWindow.h"

int hmgErrorHandler(int iLineNumber, const char * iFunctionName, const char * iFileName, const char * iSourceDirectoryName,
		            std::string & iErrorMessage)
{
	hmgDisplayWindow::DeleteGlobalInstance();

#ifdef HMG_ERROR_HANDLER_USE_PETSC

	/*
	PetscErrorCode  PetscError(int line,const char *func,const char* file,const char *dir,PetscErrorCode n,int p,const char *mess,...)

	Not Collective

	Input Parameters
		line 	- the line number of the error (indicated by __LINE__)
		func 	- the function where the error occured (indicated by __FUNCT__)
		dir 	- the directory of file (indicated by __SDIR__)
		file 	- the file in which the error was detected (indicated by __FILE__)
		mess 	- an error text string, usually just printed to the screen
		n 	- the generic error number
		p 	- 1 indicates the error was initially detected, 0 indicates this is a traceback from a previously detected error
		mess 	- formatted message string - aka printf
		*/

	return PetscError(iLineNumber, iFunctionName, iFileName, iSourceDirectoryName, 1, 1, iErrorMessage.c_str());

#else

	std::cout << iErrorMessage << std::endl;

#ifndef NDEBUG
	abort();
#else
	exit(1);
#endif

#endif
}
