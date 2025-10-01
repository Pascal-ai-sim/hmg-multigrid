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
// C++ Interface: hmgMeshIO
//

#include "hmgMeshIO.h"

#include <cstdio>
#include <string>

#ifdef HMG_TETGEN_IO
#include "tetgen.h"
#endif

#include "hmgCheckMeshIntegrity.h"
#include "hmgMeshViewer.h"

//Vtk includes
#include "vtkIntArray.h"
#include "vtkPointData.h"
#include "vtkCellData.h"
#include "vtkPoints.h"
#include "vtkUnsignedCharArray.h"
#include "vtkIdTypeArray.h"
#include "vtkCellArray.h"
#include "vtkDataArray.h"
#include "vtkGenericCell.h"

#define HMG_POINT_EXTRA    '2'
#define HMG_POINT_USED     '1'
#define HMG_POINT_NOT_USED '0'

#define HMG_CELL_NOT_USED  '0'
#define HMG_CELL_USED      '1'

hmgMeshIO::hmgMeshIO()
{

}

hmgMeshIO::~hmgMeshIO()
{

}

bool hmgMeshIO::ConvertElementTypeVtkToHmg(int iVtkCellType, hmgElementType & oElementType)
{
	oElementType = NONE;

	switch (iVtkCellType)
	{
	case VTK_VERTEX:
		oElementType = VERTEX_1;
		break;
	case VTK_LINE:
		oElementType = EDGE_2;
		break;
	case VTK_QUADRATIC_EDGE:
		oElementType = EDGE_3;
		break;
	case VTK_TRIANGLE:
		oElementType = TRIANGLE_3;
		break;
	case VTK_QUADRATIC_TRIANGLE:
		oElementType = TRIANGLE_6;
		break;
	case VTK_TETRA:
		oElementType = TETRA_4;
		break;
	case VTK_QUADRATIC_TETRA:
		oElementType = TETRA_10;
		break;
	case VTK_QUAD:
		oElementType = QUAD_4;
		break;
	case VTK_QUADRATIC_QUAD:
		oElementType = QUAD_8;
		break;
	case VTK_HEXAHEDRON:
		oElementType = HEXA_8;
		break;
	case VTK_QUADRATIC_HEXAHEDRON:
		oElementType = HEXA_20;
		break;
	case VTK_PYRAMID:
		oElementType = PYRA_5;
		break;
	case VTK_QUADRATIC_PYRAMID:
		oElementType = PYRA_13;
		break;
	case VTK_WEDGE:
		oElementType = PENTA_6;
		break;
	case VTK_QUADRATIC_WEDGE:
		oElementType = PENTA_15;
		break;
	default:
		return false;
		break;
	}

	return true;
}

bool hmgMeshIO::ConvertElementTypeHmgToVtk(hmgElementType iElementType, int & oVtkCellType)
{
	oVtkCellType = -1;

	switch (iElementType)
	{
	case VERTEX_1:
		oVtkCellType = VTK_VERTEX;
		break;
	case EDGE_2:
		oVtkCellType = VTK_LINE;
		break;
	case EDGE_3:
		oVtkCellType = VTK_QUADRATIC_EDGE;
		break;
	case TRIANGLE_3:
		oVtkCellType = VTK_TRIANGLE;
		break;
	case TRIANGLE_6:
		oVtkCellType = VTK_QUADRATIC_TRIANGLE;
		break;
	case TETRA_4:
		oVtkCellType = VTK_TETRA;
		break;
	case TETRA_10:
		oVtkCellType = VTK_QUADRATIC_TETRA;
		break;
	case QUAD_4:
		oVtkCellType = VTK_QUAD;
		break;
	case QUAD_8:
		oVtkCellType = VTK_QUADRATIC_QUAD;
		break;
	case HEXA_8:
		oVtkCellType = VTK_HEXAHEDRON;
		break;
	case HEXA_20:
		oVtkCellType = VTK_QUADRATIC_HEXAHEDRON;
		break;
	case PYRA_5:
		oVtkCellType = VTK_PYRAMID;
		break;
	case PYRA_13:
		oVtkCellType = VTK_QUADRATIC_PYRAMID;
		break;
	case PENTA_6:
		oVtkCellType = VTK_WEDGE;
		break;
	case PENTA_15:
		oVtkCellType = VTK_QUADRATIC_WEDGE;
		break;
	default:
		return false;
		break;
	}

	return true;
}


#ifdef HMG_MED_IO

bool hmgMeshIO::ConvertElementTypeMedToHmg(med_geometrie_element iMedElementType, hmgElementType & oElementType)
{
	oElementType = NONE;

	switch (iMedElementType)
	{
	case MED_POINT1:
		oElementType = VERTEX_1;
		break;
	case MED_SEG2:
		oElementType = EDGE_2;
		break;
	case MED_SEG3:
		oElementType = EDGE_3;
		break;
	case MED_TRIA3:
		oElementType = TRIANGLE_3;
		break;
	case MED_TRIA6:
		oElementType = TRIANGLE_6;
		break;
	case MED_TETRA4:
		oElementType = TETRA_4;
		break;
	case MED_TETRA10:
		oElementType = TETRA_10;
		break;
	case MED_QUAD4:
		oElementType = QUAD_4;
		break;
	case MED_QUAD8:
		oElementType = QUAD_8;
		break;
	case MED_HEXA8:
		oElementType = HEXA_8;
		break;
	case MED_HEXA20:
		oElementType = HEXA_20;
		break;
	case MED_PYRA5:
		oElementType = PYRA_5;
		break;
	case MED_PYRA13:
		oElementType = PYRA_13;
		break;
	case MED_PENTA6:
		oElementType = PENTA_6;
		break;
	case MED_PENTA15:
		oElementType = PENTA_15;
		break;
	default:
		return false;
		break;
	}

	return true;
}

bool hmgMeshIO::ConvertElementTypeHmgToMed(hmgElementType iElementType, med_geometrie_element & oMedElementType)
{
	oMedElementType = MED_NONE;

	switch (iElementType)
	{
	case VERTEX_1:
		oMedElementType = MED_POINT1;
		break;
	case EDGE_2:
		oMedElementType = MED_SEG2;
		break;
	case EDGE_3:
		oMedElementType = MED_SEG3;
		break;
	case TRIANGLE_3:
		oMedElementType = MED_TRIA3;
		break;
	case TRIANGLE_6:
		oMedElementType = MED_TRIA6;
		break;
	case TETRA_4:
		oMedElementType = MED_TETRA4;
		break;
	case TETRA_10:
		oMedElementType = MED_TETRA10;
		break;
	case QUAD_4:
		oMedElementType = MED_QUAD4;
		break;
	case QUAD_8:
		oMedElementType = MED_QUAD8;
		break;
	case HEXA_8:
		oMedElementType = MED_HEXA8;
		break;
	case HEXA_20:
		oMedElementType = MED_HEXA20;
		break;
	case PYRA_5:
		oMedElementType = MED_PYRA5;
		break;
	case PYRA_13:
		oMedElementType = MED_PYRA13;
		break;
	case PENTA_6:
		oMedElementType = MED_PENTA6;
		break;
	case PENTA_15:
		oMedElementType = MED_PENTA15;
		break;
	default:
		return false;
		break;
	}

	return true;
}

//Ordering for points follow that of vtk (in general right hand rule for linear cells except for PENTA)
//As a reference, the extra points for quadratic cells are labeled in the order of the following edges

//EDGE_3:     (0,1)
//TRIANGLE_6: (0,1) (1,2) (2,0)
//TETRA_10:   (0,1) (1,2) (2,0) (0,3)  (1,3) (2,3)
//QUAD_8:     (0,1) (1,2) (2,3) (3,0)
//HEXA_20:    (0,1) (1,2) (2,3) (3,0)  (4,5) (5,6) (6,7) (7,4)  (0,4) (1,5) (2,6) (3,7)
//PYRA_13:    (0,1) (1,2) (2,3) (3,0)  (0,4) (1,4) (2,4) (3,4)
//PENTA_15:   (0,1) (1,2) (2,0) (3,4)  (4,5) (5,3) (0,3) (1,4)

//NOTE: In vtk local point numbering starts at 0 and in med at 1, but this table is for swap index not point ids ...
static const int ElementLocalPointSwap[HMG_NUM_ELEMENT_TYPES-1][HMG_MAX_ELEMENT_NUM_POINTS]=
{
	{ 0, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},//VERTEX_1
	{ 0,  1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},//EDGE_2
	{ 0,  1,  2, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},//EDGE_3
	{ 0,  2,  1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},//TRIANGLE_3
	{ 0,  2,  1,  5,  4,  3, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},//TRIANGLE_6
	{ 0,  2,  1,  3, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},//TETRA_4
	{ 0,  2,  1,  3,  5,  6,  4,  7,  9,  8, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1}, //TETRA_10
	{ 0,  3,  2,  1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},//QUAD_4
	{ 0,  3,  2,  1,  7,  6,  5,  4, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},//QUAD_8
	{ 0,  3,  2,  1,  4,  7,  6,  5, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},//HEXA_8
	{ 0,  3,  2,  1,  4,  7,  6,  5, 11, 10,  9,  8, 15, 14, 13, 12, 16, 19, 18, 17},//HEXA_20
	{ 0,  3,  2,  1,  4, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},//PYRA_5
	{ 0,  3,  2,  1,  4,  8,  7,  6,  5,  9, 12, 11, 10, -1, -1, -1, -1, -1, -1, -1},//PYRA_13
	{ 0,  1,  2,  3,  4,  5, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},//PENTA_6
	{ 0,  1,  2,  3,  4,  5,  6,  7,  8,  9, 10, 11, 12, 13, 14, -1, -1, -1, -1, -1}//PENTA_15
};

void hmgMeshIO::ConvertElementConnectivityBetweenMedAndHmg(hmgElementType iElementType, int iNumElementPoints,
			                                               int * iInputElementConnectivity, int * oOutputElementConnectivity,
			                                               int iPointShift)
{
#ifndef NDEBUG
	int numElementPoints = -1;

	HMGGetElementNumberOfPoints(iElementType, &numElementPoints);

	HMG_ASSERT(numElementPoints == iNumElementPoints);
#endif

	int              tempElementPointIds[HMG_MAX_ELEMENT_NUM_POINTS];

	//Convert without writing to output in case input and output vector is the same
	for (int pointIndex = 0; pointIndex < iNumElementPoints; ++pointIndex)
	{
		tempElementPointIds[pointIndex] = iInputElementConnectivity[ElementLocalPointSwap[iElementType][pointIndex]] + iPointShift;
	}

	//Copy to output
	for (int pointIndex = 0; pointIndex < iNumElementPoints; ++pointIndex)
	{
		oOutputElementConnectivity[pointIndex] = tempElementPointIds[pointIndex];
	}
}

bool hmgMeshIO::ConvertMeshBetweenMedAndHmg(hmgMeshPointer ioMesh, bool iFromMed)
{
	hmgElementType   elementType;
	int              numElementPoints = -1;
	int            * inputElementConnectivity = NULL;
	int            * outputElementConnectivity = NULL;
	//Med start ids at 1 and hmg at 0
	//Hence, from med to hmg requires -1 and from hmg to med + 1
	int              pointShift = -1;

	if(iFromMed == false)
	{
		pointShift = +1;
	}

	//Shift points
	for(int pointId = 0; pointId < ioMesh ->NumberOfPoints; ++pointId)
	{
		ioMesh ->PointGlobalIds[pointId] += pointShift;
	}

	//Swap point ids for elements and shift the points at the same time
	int elementTypeIndex = -1;
	for(int typeIndex = 0; typeIndex < HMG_NUM_ELEMENT_TYPES; ++typeIndex)
	{
		if(ioMesh ->NumberOfElements[typeIndex] <= 0)
		{
			continue;
		}

		elementType = ioMesh ->ElementTypes[typeIndex];

		HMGGetElementTypeIndex(elementType, &elementTypeIndex);
		HMGGetElementNumberOfPoints(elementType, &numElementPoints);

		for (int elementIndex = 0; elementIndex < ioMesh ->NumberOfElements[elementTypeIndex]; ++elementIndex)
		{
			inputElementConnectivity  = ioMesh ->ElementsConnectivity[elementTypeIndex]+(elementIndex*numElementPoints);
			outputElementConnectivity = inputElementConnectivity;

			//Convert element
			this ->ConvertElementConnectivityBetweenMedAndHmg(elementType, numElementPoints,
					                                          inputElementConnectivity, outputElementConnectivity, pointShift);
		}

		//Shift also the element global ids
		for (int elementIndex = 0; elementIndex < ioMesh ->NumberOfElements[elementTypeIndex]; ++elementIndex)
		{
			ioMesh ->ElementsGlobalIds[elementTypeIndex][elementIndex] += pointShift;
		}
	}

	return true;
}

bool hmgMeshIO::ReadMeshMED(const std::string & iFileName, int iMeshIndex, hmgUnstructuredGrid * oMeshVtk)
{
	hmgMeshPointer meshPointer = NULL;


	if (HMGAllocateMesh(&meshPointer))
	{
		hmgErrorMacro(<<"Could not allocate mesh.");
		HMGFreeMesh(meshPointer);
		return false;
	}

	if (this ->ReadMeshMED(iFileName, iMeshIndex, meshPointer) == false)
	{
		hmgErrorMacro(<<"Could not read med file : " << iFileName);
		HMGFreeMesh(meshPointer);
		return false;
	}

	if (this ->CopyMeshHmgToVtk(meshPointer, oMeshVtk) == false)
	{
		hmgErrorMacro(<<"Could not convert output mesh.");
		HMGFreeMesh(meshPointer);
		return false;
	}

	HMGFreeMesh(meshPointer);
	return true;
}

bool hmgMeshIO::ReadMeshMED(const std::string & iFileName, int iMeshIndex, hmgMeshPointer oMesh)
{
	if(oMesh == NULL)
	{
		hmgErrorMacro(<<"Must allocate hmgMesh before oMeshMED.");
		return false;
	}

	//NOTE: Since this is meant to be used for debugging purposes only some information about the mesh
	//      being read is displayed.
	//
	//      Furthermore, the information about the mesh is gather in HMG struct and then passed
	//      to the method ConvertMeshHMGToVTK to test the same API that is used when the
	//      hmg preconditioner inputs comes from a FEM code rather than reading a mesh.
	hmgMessageMacro(<< "Reading file name : " << iFileName);

	//STEP 1: Open the med file
	med_idt fileID = MEDouvrir((char *)iFileName.c_str(), MED_LECTURE);
	if(fileID < 0)
	{
		hmgErrorMacro(<< "Unable to open MED file for reading.");
		return false;
	}

	//STEP 2: Read the number of meshes in the file
	int numberOfMeshes = MEDnMaa(fileID);
	if(iMeshIndex >= numberOfMeshes)
	{
		hmgErrorMacro(<< "Cannot find mesh index " << iMeshIndex << ". Number of meshes found in file is " << numberOfMeshes );
		return false;
	}

	//STEP 3: Read the mesh information
	med_int      meshDimension;
	med_maillage meshType;

	if(MEDmaaInfo(fileID, iMeshIndex + 1, oMesh ->MeshName, &meshDimension, &meshType, oMesh ->MeshDescription) < 0)
	{
		hmgErrorMacro(<<"Could not read mesh information.");
		return false;
	}

	oMesh ->Dim = meshDimension;

	if(meshType == MED_NON_STRUCTURE)
	{
		hmgMessageMacro(<<"Reading non structured med file \n"
				        << "meshDimension " << meshDimension
				        << "oMesh ->MeshName      " << oMesh ->MeshName);
	}
	else
	{
		hmgErrorMacro(<< "Structured mesh not supported.");
		return false;
	}

	//STEP 4: Read the nodes
	//STEP 4.1: Read the number of nodes
	med_int numNodes = MEDnEntMaa(fileID, oMesh ->MeshName, MED_COOR, MED_NOEUD, MED_NONE, MED_NOD);

	if(numNodes < 0)
	{
		hmgErrorMacro(<< "Could not read the number of med nodes.");
		return false;
	}
	else if(numNodes == 0)
	{
		hmgErrorMacro(<<"No nodes to read in this mesh file.");
		return false;
	}

	//STEP 4.2: Read the nodes coordinates and nodes global id

	//Allocate memory for what is stored in hmgMesh
	if(HMGAllocatePoints(oMesh, meshDimension, numNodes))
	{
		hmgErrorMacro(<<"Could not allocate memory for points.");
		return false;
	}

	med_repere coordinateType;

	if(MEDcoordLire(fileID, oMesh ->MeshName, meshDimension, oMesh ->PointCoords, MED_FULL_INTERLACE,
			        MED_ALL, 0, 0, &coordinateType, oMesh->CoordinateNames, oMesh->CoordinateUnit) < 0)
	{
		hmgErrorMacro(<<"Could not read MED node coordinates.");
		return false;
	}

	oMesh ->CoordinateType = (PetscInt) coordinateType;

	//Read the node numbers if they are available. Otherwise, set the global ids
	//to the order in which the nodes appear with the first id being 1.
	med_int *oMedIntVec = new med_int[numNodes];
	this->ConvertPetscIntToMedInt(oMesh ->PointGlobalIds, oMedIntVec, numNodes);
	
	//if(MEDnumLire(fileID, oMesh ->MeshName, oMesh ->PointGlobalIds, numNodes, MED_NOEUD, MED_NONE) < 0)
	if(MEDnumLire(fileID, oMesh ->MeshName, oMedIntVec, numNodes, MED_NOEUD, MED_NONE) < 0)
	{
		hmgMessageMacro(<<"Node global ids are not available so a default value is used.");

		for(int i = 0; i < numNodes; ++i)
		{
			oMesh ->PointGlobalIds[i] = i+1;//Ids start at 1 for med ...
		}
	}
	delete oMedIntVec;

	//STEP 5: Read the elements
	//Loop of the types of med elements (except the MED_NONE
	med_geometrie_element medElementTypeArray[MED_NBR_GEOMETRIE_MAILLE] =
	{ MED_POINT1, MED_SEG2, MED_SEG3, MED_TRIA3, MED_TRIA6, MED_QUAD4,
			MED_QUAD8, MED_TETRA4, MED_TETRA10, MED_HEXA8, MED_HEXA20,
			MED_PENTA6, MED_PENTA15, MED_PYRA5, MED_PYRA13 };

	char medElementNamesArray[MED_NBR_GEOMETRIE_MAILLE] [MED_TAILLE_NOM+1] =
	{ "MED_POINT1", "MED_SEG2", "MED_SEG3", "MED_TRIA3", "MED_TRIA6",
			"MED_QUAD4", "MED_QUAD8", "MED_TETRA4", "MED_TETRA10", "MED_HEXA8",
			"MED_HEXA20", "MED_PENTA6", "MED_PENTA15", "MED_PYRA5",
			"MED_PYRA13" };

	for(int medTypeIndex = 0; medTypeIndex < MED_NBR_GEOMETRIE_MAILLE-1; ++medTypeIndex)
	{
		med_geometrie_element medElementType = medElementTypeArray[medTypeIndex];

		int numberOfElements = MEDnEntMaa(fileID, oMesh ->MeshName, MED_CONN, MED_MAILLE, medElementType, MED_NOD);

		if(numberOfElements <= 0)
		{
			continue;
		}

		hmgElementType elementType;

		if(this ->ConvertElementTypeMedToHmg(medElementType, elementType) == false)
		{
			HMGFreePoints(oMesh);
			HMGFreeElementsAllTypes(oMesh);
			hmgErrorMacro(<< "Med file contains unsupported elements of type :" << medElementNamesArray[medElementType]);
			return false;
		}

		int newElementTypeIndex = -1;
		if(HMGAllocateElementsOfType(oMesh, elementType, numberOfElements, &newElementTypeIndex))
		{
			HMGFreePoints ( oMesh );
			HMGFreeElementsAllTypes(oMesh);
			hmgErrorMacro(<< "Could not allocate memory to read med elements");
			return false;
		}

		if(MEDconnLire(fileID, oMesh ->MeshName, meshDimension, oMesh ->ElementsConnectivity[newElementTypeIndex], MED_FULL_INTERLACE, 0, MED_ALL,
				       MED_MAILLE, medElementType, MED_NOD) < 0)
		{
			HMGFreePoints ( oMesh );
			HMGFreeElementsAllTypes(oMesh);
			hmgErrorMacro(<< "Could not read MED element connectivities");
			return false;
		}

		if(MEDnumLire(fileID, oMesh ->MeshName, oMesh->ElementsGlobalIds[newElementTypeIndex], numberOfElements, MED_MAILLE, medElementType) < 0)
		{
			hmgMessageMacro(<<"Could not read med element global ids, so a default one is used.");

			for (int i = 0; i < numberOfElements; ++i)
			{
				oMesh ->ElementsGlobalIds[newElementTypeIndex][i] = i + 1;//Ids start at 1 for med ...
			}
		}
	}

	//Families are not read because they are not used

	//STEP 7: Close the file
	if(MEDfermer(fileID) < 0)
	{
		HMGFreePoints ( oMesh );
		HMGFreeElementsAllTypes(oMesh);
		hmgErrorMacro(<< "Unable to close the med file id : " << fileID << " named : " << iFileName);
		return false;
	}

	//STEP 8: Convert the element connectivity from med to hmg
	this ->ConvertMeshBetweenMedAndHmg(oMesh, true);

	return true;
}

void hmgMeshIO::ConvertPetscIntToMedInt(PetscInt* iPetsIntVec, med_int* oMedIntVec, int iNbTerms)
{
        for(int i=0; i<iNbTerms; ++i)
	{
	       (oMedIntVec)[i]=(iPetsIntVec)[i];
	}
}

bool hmgMeshIO::WriteMeshMED(const std::string & iFileName, hmgUnstructuredGrid * iMeshVtk)
{
	hmgMeshPointer meshPointer = NULL;

	if(HMGAllocateMesh(&meshPointer))
	{
		hmgErrorMacro(<<"Could not allocate mesh.");
		HMGFreeMesh(meshPointer);
		return false;
	}

	if(this ->CopyMeshVtkToHmg(iMeshVtk, meshPointer) == false)
	{
		hmgErrorMacro(<<"Error converting input mesh from vtk to hmg before writing.");
		HMGFreeMesh(meshPointer);
		return false;
	}

	bool success = WriteMeshMED(iFileName, meshPointer);
	HMGFreeMesh(meshPointer);

	return success;
}

bool hmgMeshIO::WriteMeshMED(const std::string & iFileName, hmgMeshPointer iMesh)
{
	hmgMessageMacro(<< "Writing file name : " << iFileName);

	//Convert the iMesh to the med format
	this ->ConvertMeshBetweenMedAndHmg(iMesh, false);

	//STEP 1: Open med file
	med_idt fileID = MEDouvrir((char *)iFileName.c_str(), MED_CREATION);
	if(fileID < 0)
	{
		hmgErrorMacro(<< "Unable to open med file : " << iFileName);
		this ->ConvertMeshBetweenMedAndHmg(iMesh, true);
		return false;
	}

	//STEP 2: Write header
	if(MEDfichDesEcr(fileID, (char*) "Med file generated by hmg") < 0)
	{
		hmgErrorMacro(<<"Unable to to write med file header.");
		this ->ConvertMeshBetweenMedAndHmg(iMesh, true);
		return false;
	}

	//STEP 3: Create the mesh in the med file
	if(MEDmaaCr(fileID, iMesh ->MeshName, iMesh ->Dim, MED_NON_STRUCTURE, iMesh ->MeshDescription) < 0)
	{
		hmgErrorMacro(<<"Could not create med mesh");
		this ->ConvertMeshBetweenMedAndHmg(iMesh, true);
		return false;
	}

	//STEP 4: Create simple families and write them
	//Create empty family
	char    emptyFamilyName[HMG_SIZE_NAME] = {"F_Empty"};
	if(MEDfamCr(fileID, iMesh ->MeshName, emptyFamilyName, 0,0,0,0,0,0,0) < 0)
	{
		hmgErrorMacro(<<"Could not create a med family.");
		return false;
	}

	//Create family for points
	int maxFamilySize = iMesh ->NumberOfPoints;
	med_int pointFamilyId       = 1;
	char    pointFamilyName[HMG_SIZE_NAME] = {"PointFamily"};
	if(MEDfamCr(fileID, iMesh ->MeshName, pointFamilyName, pointFamilyId, 0, 0, 0, 0, 0, 0) < 0)
	{
		hmgErrorMacro(<<"Could not create med family for points.");
		return false;
	}

	//Create families for elements
	med_int elementFamilyIds[HMG_NUM_ELEMENT_TYPES];
	char    elementFamilyNames[HMG_NUM_ELEMENT_TYPES][HMG_SIZE_NAME];

	for(int elementTypeIndex = 0; elementTypeIndex < HMG_NUM_ELEMENT_TYPES; ++elementTypeIndex)
	{
		if(iMesh ->NumberOfElements[elementTypeIndex] <= 0)
		{
			continue;
		}

		hmgElementType elementType = iMesh ->ElementTypes[elementTypeIndex];
		elementFamilyIds[elementType] = - (elementTypeIndex + 1);
		HMGGetElementTypeName(elementType, elementFamilyNames[elementType]);

		if(iMesh ->NumberOfElements[elementTypeIndex] > maxFamilySize)
		{
			maxFamilySize = iMesh ->NumberOfElements[elementTypeIndex];
		}

		if(MEDfamCr(fileID, iMesh ->MeshName, elementFamilyNames[elementType],
				    elementFamilyIds[elementType],0,0,0,0,0,0) < 0)
		{
			hmgErrorMacro(<<"Could not create med family for elements.");
			return false;
		}
	}

	//STEP 5: Write mesh nodes

	//Create a temporary array to store families and write all point families to the same family
	//In Code_Aster point families are > 0, element families < 0 and no family is

	med_int * familyIds = (med_int *) malloc (sizeof(med_int) * maxFamilySize);
	if(familyIds == NULL)
	{
		hmgErrorMacro(<<"Could not allocate memory for families.");
		return false;
	}

	for(int pointId = 0; pointId < iMesh ->NumberOfPoints; ++pointId)
	{
		familyIds[pointId] = pointFamilyId;
	}

	if(MEDnoeudsEcr(fileID, iMesh ->MeshName, iMesh ->Dim, iMesh ->PointCoords, MED_FULL_INTERLACE,
			        med_repere(iMesh ->CoordinateType), iMesh ->CoordinateNames, iMesh ->CoordinateUnit,
			        0, MED_FAUX, iMesh ->PointGlobalIds, MED_VRAI, familyIds, iMesh ->NumberOfPoints) < 0)
	{
		hmgErrorMacro(<<"Could not write the mesh points.");
		free(familyIds);
		return false;
	}

	//Write elements with family
	hmgElementType        elementType;
	med_geometrie_element medElementType;

	for(int elementTypeIndex = 0; elementTypeIndex < HMG_NUM_ELEMENT_TYPES; ++elementTypeIndex)
	{
		if(iMesh ->NumberOfElements[elementTypeIndex] <= 0)
		{
			continue;
		}

		elementType = iMesh ->ElementTypes[elementTypeIndex];

		this ->ConvertElementTypeHmgToMed(elementType, medElementType);

		for (int elementId = 0; elementId < iMesh ->NumberOfElements[elementTypeIndex]; ++elementId)
		{
			familyIds[elementId] = elementFamilyIds[elementType];
		}

		if(MEDelementsEcr(fileID, iMesh ->MeshName, iMesh ->Dim, iMesh ->ElementsConnectivity[elementTypeIndex], MED_FULL_INTERLACE,
				         0, MED_FAUX, iMesh ->ElementsGlobalIds[elementTypeIndex], MED_VRAI, familyIds,
				         iMesh ->NumberOfElements[elementTypeIndex], MED_MAILLE, medElementType, MED_NOD) < 0)
		{
			hmgErrorMacro(<<"Could not write med elements.");
			free(familyIds);
			return false;
		}
	}

	//Close the file
	if(MEDfermer(fileID) < 0)
	{
	    hmgErrorMacro(<<"Could not close file after writing.");

	    return false;
	}

	//Convert back the mesh to leave it in the format that was pass to WriteMED
	this ->ConvertMeshBetweenMedAndHmg(iMesh, true);

	free(familyIds);
	return true;
}

#endif

//#define HMG_PRINT_MESH
bool hmgMeshIO::CopyMeshHmgToVtk(hmgMeshPointer iMesh, hmgUnstructuredGrid * oMeshVtk)
{
	HMG_ASSERT(oMeshVtk != NULL);

	oMeshVtk ->Initialize();

	//STEP 1: Allocate memory for vtk points
	vtkPoints * pointsVtk = vtkPoints::New();

	pointsVtk ->Allocate(iMesh ->NumberOfPoints, 0.1 * iMesh ->NumberOfPoints);
	pointsVtk ->SetNumberOfPoints(iMesh ->NumberOfPoints);

	//STEP 2: Copy the points from hmg to vtk knowing that vtk stores them in float by default
	//Copy points one at a time because vtk stores them in float by default (not double)
	double pointCoords[3];
	pointCoords[2] = 0.0;
	int pointIndex;

	for(int pointId = 0; pointId < iMesh ->NumberOfPoints; ++pointId)
	{
		pointIndex = pointId * iMesh ->Dim;

#ifdef HMG_PRINT_MESH
		cout <<"PointId : " << pointId << " : ";
#endif

		for(int coordIndex = 0; coordIndex < iMesh ->Dim; ++coordIndex)
		{
			pointCoords[coordIndex] = iMesh ->PointCoords[pointIndex+coordIndex];
#ifdef HMG_PRINT_MESH
			cout << pointCoords[coordIndex] << " ";
#endif
		}

#ifdef HMG_PRINT_MESH
		cout << endl;
#endif

		pointsVtk ->SetPoint(pointId, pointCoords);

	}

	//STEP 3: Set the points to vtk mesh
	oMeshVtk ->SetPoints(pointsVtk);

	//STEP 4: Copy the global point ids
	//NOTE: Point data inherits from vtkDataSetAttributes

	//verify if you need to use int or long ...
	std::string pointGlobalIdsDataName = oMeshVtk ->GetPointGlobalIdsDataName();

	vtkIntArray * pointGlobalIds = vtkIntArray::New();
	pointGlobalIds ->SetName(pointGlobalIdsDataName.c_str());
	pointGlobalIds ->Allocate(iMesh ->NumberOfPoints, 0.1 * iMesh ->NumberOfPoints);

	int * writePointGlobalIds = pointGlobalIds ->WritePointer(0, iMesh ->NumberOfPoints);

	HMG_ASSERT(sizeof(int) == sizeof(PetscInt));

	memcpy(writePointGlobalIds, iMesh ->PointGlobalIds, sizeof(int) * iMesh ->NumberOfPoints);

	oMeshVtk ->GetPointData() ->AddArray(pointGlobalIds);

#ifdef HMG_PRINT_MESH
	for (int pointIndex = 0; pointIndex < iMesh ->NumberOfPoints; ++pointIndex)
	{
		cout << "PointGlobalIds[ " << pointIndex << " ] = " << writePointGlobalIds[pointIndex] << endl;
	}
#endif

	//STEP 5: Allocate memory pass cells directly to vtk
	// Use method vtkUnstructuredGrid::SetCells(vtkUnsignedCharArray *cellTypes, vtkIdTypeArray *cellLocations,
    //vtkCellArray *cells);

	//Count the total number of elements and the total space needed in the vtkCellArray
	//knowning that it stores entries in the form (npts,p0,p1,...p(npts-1) for each element
	int totalNumberOfElements       = 0;
	int totalNumberOfElementsPoints = 0; //Including npts, not only the element points ids
	hmgElementType elementType;

	for (int elementTypeIndex = 0; elementTypeIndex < HMG_NUM_ELEMENT_TYPES; ++elementTypeIndex)
	{
		if(iMesh ->NumberOfElements[elementTypeIndex] <= 0)
		{
			continue;
		}

		elementType = iMesh ->ElementTypes[elementTypeIndex];

		totalNumberOfElements       += iMesh ->NumberOfElements[elementTypeIndex];
		totalNumberOfElementsPoints += iMesh ->NumberOfElements[elementTypeIndex] * ( hmgElementTypeNumberOfPoints[elementType] + 1);
	}

	vtkUnsignedCharArray * cellTypes         = vtkUnsignedCharArray::New();
	vtkIdTypeArray       * cellLocations     = vtkIdTypeArray::New();
	vtkCellArray         * cellsArray        = vtkCellArray::New();
	vtkIdTypeArray       * cellsPointIds     = vtkIdTypeArray::New();

	cellTypes     ->Allocate(totalNumberOfElements, 0.1 * totalNumberOfElements);
	cellTypes     ->SetNumberOfValues(totalNumberOfElements);

	cellLocations ->Allocate(totalNumberOfElements, 0.1 * totalNumberOfElements);
	cellLocations ->SetNumberOfValues(totalNumberOfElements);
	//cells is not allocated because the SetCells method is used ...
	cellsPointIds ->Allocate(totalNumberOfElementsPoints, 0.1 * totalNumberOfElementsPoints);
	cellsPointIds ->SetNumberOfValues(totalNumberOfElementsPoints);

	//Allocate memory to store the global element ids
	std::string elementGlobalIdsDataName = oMeshVtk ->GetElementsGlobalIdsDataName();

	vtkIntArray * elementGlobalIds = vtkIntArray::New();
	elementGlobalIds ->SetName(elementGlobalIdsDataName.c_str());
	elementGlobalIds ->Allocate(totalNumberOfElements, 0.1 * totalNumberOfElements);

	int * writeElementGlobalIds = elementGlobalIds ->WritePointer(0, totalNumberOfElements);

	//Need to copy because npts must be added in vtkCellArray
	int cellType;
	int cellLoc   = 0;
	int cellIndex = 0;
	int elementNumPoints;

	for (int elementTypeIndex = 0; elementTypeIndex < HMG_NUM_ELEMENT_TYPES; ++elementTypeIndex)
	{
		if(iMesh ->NumberOfElements[elementTypeIndex] <= 0)
		{
			continue;
		}

		elementType = iMesh ->ElementTypes[elementTypeIndex];

		this->ConvertElementTypeHmgToVtk(elementType, cellType);
		HMG_ASSERT(cellType != -1);

		for (int elementIndex = 0; elementIndex < iMesh ->NumberOfElements[elementTypeIndex]; ++elementIndex)
		{
			cellTypes ->SetValue(cellIndex, cellType);
			cellLocations ->SetValue(cellIndex, cellLoc);

			//Set the number of points for the cell
			elementNumPoints = hmgElementTypeNumberOfPoints[elementType];
			cellsPointIds ->SetValue(cellLoc, elementNumPoints);

			//Copy the global element id
			writeElementGlobalIds[cellIndex] = iMesh ->ElementsGlobalIds[elementTypeIndex][elementIndex];

#ifdef HMG_PRINT_MESH
			cout << "Element " << writeElementGlobalIds[cellIndex] << " : ";
#endif

			//Set the point ids
			for (int pointIndex = 0; pointIndex < elementNumPoints; ++pointIndex)
			{
				cellsPointIds ->SetValue(cellLoc+1+pointIndex, iMesh ->ElementsConnectivity[elementTypeIndex][elementIndex*elementNumPoints+pointIndex]);
#ifdef HMG_PRINT_MESH
				cout << iMesh ->ElementsConnectivity[elementTypeIndex][elementIndex*elementNumPoints+pointIndex] << ", ";
#endif
			}

#ifdef HMG_PRINT_MESH
			cout << endl;
#endif

			HMG_ASSERT(cellsPointIds ->GetValue(cellLoc) == elementNumPoints);

			cellLoc += elementNumPoints + 1;
			++cellIndex;
		}
	}

	cellsArray ->SetCells(totalNumberOfElements, cellsPointIds);
	oMeshVtk ->SetCells(cellTypes, cellLocations, cellsArray);
	oMeshVtk ->GetCellData() ->AddArray(elementGlobalIds);

	HMG_ASSERT(oMeshVtk ->GetNumberOfCells() == totalNumberOfElements);

#ifndef NDEBUG
#if 0
	hmgMeshViewer meshViewer;

	vtkIndent indent = vtkIndent();

	oMeshVtk ->PrintSelf(cout, indent);

	meshViewer.Initialize(oMeshVtk);
	meshViewer.DrawMesh();
	meshViewer.OpenWindow();
	meshViewer.Clear();

#endif

	hmgCheckMeshIntegrity checkMeshIntegrity;

	checkMeshIntegrity.Initialize(oMeshVtk);
	checkMeshIntegrity.SetMeshHasBoundaryCells(false);
	checkMeshIntegrity.SetCheckTopology(false);
	checkMeshIntegrity.SetCheckFaceOrientation(false);
	hmgMessageMacro(<<"Volumes are not checked yet");
	checkMeshIntegrity.SetCheckVolumes(false);

	checkMeshIntegrity.SetDrawMeshOnError(true);//Need to pass a global option for this ... batch more or interactive debugging?

	if(checkMeshIntegrity.CheckMesh())
	{
		hmgErrorMacro(<<"Check vtk mesh after conversion failed.");
		return 1;
	}
#endif

	oMeshVtk ->CopyMeshInfoFrom(iMesh);

	oMeshVtk ->BuildLinks();

	pointsVtk        ->Delete();
	pointGlobalIds   ->Delete();
	cellTypes        ->Delete();
	cellLocations    ->Delete();
	cellsArray       ->Delete();
	cellsPointIds    ->Delete();
	elementGlobalIds ->Delete();

	return true;
}

bool hmgMeshIO::CopyMeshVtkToHmg(hmgUnstructuredGrid * iMeshVtk, hmgMeshPointer oMesh)
{
	HMG_ASSERT(iMeshVtk != NULL);
	HMG_ASSERT(oMesh != NULL);

	//STEP 1: Copy the mesh info to the hmgMesh and retrieve the vtk mesh
	iMeshVtk ->CopyMeshInfoTo(oMesh);

	//STEP 2: Copy the points coordinates and global ids
	vtkPoints * inputPoints = iMeshVtk ->GetPoints();

	if(HMGAllocatePoints(oMesh, oMesh ->Dim, inputPoints  ->GetNumberOfPoints()))
	{
		hmgErrorMacro(<<"Could not allocate mesh points");
		return false;
	}

	//Copy points one at a time because vtk stores them in float by default (not double)
	double pointCoords[3];
	int pointIndex;

	for(int pointId = 0; pointId < oMesh ->NumberOfPoints; ++pointId)
	{
		inputPoints ->GetPoint(pointId, pointCoords);

		pointIndex = pointId * oMesh ->Dim;

		for(int coordIndex = 0; coordIndex < oMesh ->Dim; ++coordIndex)
		{
			oMesh ->PointCoords[pointIndex+coordIndex] = pointCoords[coordIndex];
		}
	}

	//Retrieve the array fo point ids
	std::string pointGlobalIdsDataName = iMeshVtk ->GetPointGlobalIdsDataName();

	vtkPointData * pointDataVtk = iMeshVtk ->GetPointData();

	vtkDataArray * pointGlobalIdsVtkData = pointDataVtk ->GetArray(pointGlobalIdsDataName.c_str());

	if(pointGlobalIdsVtkData == NULL)
	{
		hmgMessageMacro(<<"Point global ids are not set on vtk, so they are regenerated");

		for (int pointId = 0; pointId < oMesh ->NumberOfPoints; ++pointId)
		{
			oMesh ->PointGlobalIds[pointId] = pointId + 1;
		}
	}
	else
	{
		vtkIntArray * pointGlobalIdsVtk = vtkIntArray::SafeDownCast(pointGlobalIdsVtkData);
		HMG_ASSERT(pointGlobalIdsVtk != NULL);

		int * readGlobalIdsVtk = pointGlobalIdsVtk ->GetPointer(0);

		//Vtk uses int for vtkIntArray ...
		HMG_ASSERT(sizeof(int) == sizeof(PetscInt));

		memcpy(oMesh ->PointGlobalIds, readGlobalIdsVtk, sizeof(PetscInt)*oMesh ->NumberOfPoints);
	}

	//STEP 4: Copy the element connectivity and global ids

	//STEP 4.1 Count the number of elements of each type
	int            numberOfElements[HMG_NUM_ELEMENT_TYPES];
	int            elementTypeIndicies[HMG_NUM_ELEMENT_TYPES];

	HMG_VZERO(numberOfElements, HMG_NUM_ELEMENT_TYPES);
	HMG_VSET(elementTypeIndicies, -1, HMG_NUM_ELEMENT_TYPES);

	int numCells = iMeshVtk ->GetNumberOfCells();
	int cellType = -1;
	hmgElementType elementType;
	for (int cellId = 0; cellId < numCells; ++cellId)
	{
		cellType = iMeshVtk ->GetCellType(cellId);

		this ->ConvertElementTypeVtkToHmg(cellType, elementType);
		HMG_ASSERT(elementType != NONE);

		++numberOfElements[elementType];
	}

	//STEP 4.2: Allocate memory for each element type
	int newElementTypeIndex = -1;
	for (int elementTypeIndex = 0; elementTypeIndex < HMG_NUM_ELEMENT_TYPES; ++elementTypeIndex)
	{
		//Copy them in order (which is not always the case)
		elementType = hmgElementType(elementTypeIndex);

		if(numberOfElements[elementType] <= 0)
		{
			continue;
		}

		if(HMGAllocateElementsOfType(oMesh, elementType, numberOfElements[elementType], &newElementTypeIndex))
		{
			hmgErrorMacro(<<"Could not allocate elements");
			HMGFreeMesh(oMesh);
			return false;
		}
	}

	//STEP 4.3: Copy elements connectivity and global point ids
	std::string elementGlobalIdsDataName = iMeshVtk ->GetElementsGlobalIdsDataName();

	vtkCellData  * cellDataVtk          = iMeshVtk ->GetCellData();
	vtkDataArray * cellGlobalIdsVtkData = cellDataVtk ->GetArray(elementGlobalIdsDataName.c_str());

	vtkIntArray * cellGlobalIdsVtk = vtkIntArray::SafeDownCast(cellGlobalIdsVtkData);

	vtkGenericCell * genericCell = vtkGenericCell::New();

	int newElementIndex[HMG_NUM_ELEMENT_TYPES];
	HMG_VZERO(newElementIndex, HMG_NUM_ELEMENT_TYPES);
	int elementIndex = -1;

	int numPointsPerElement = -1;
	int createElementGlobalIds = 0;
	for (int cellId = 0; cellId < numCells; ++cellId)
	{
		cellType = iMeshVtk ->GetCellType(cellId);

		this ->ConvertElementTypeVtkToHmg(cellType, elementType);
		HMG_ASSERT(elementType != NONE);

		iMeshVtk ->GetCell(cellId, genericCell);

		//Copy connectivity
		elementIndex = newElementIndex[elementType]++;

		HMG_ASSERT(elementIndex >= 0);
		numPointsPerElement = hmgElementTypeNumberOfPoints[elementType];

		int numCellPoints = genericCell ->GetNumberOfPoints();
		for (int pointIndex = 0; pointIndex < numCellPoints; ++pointIndex)
		{
			oMesh ->ElementsConnectivity[elementType][elementIndex*numPointsPerElement+pointIndex] = genericCell ->GetPointId(pointIndex);
		}

		if(cellGlobalIdsVtk)
		{
			oMesh ->ElementsGlobalIds[elementType][elementIndex] = cellGlobalIdsVtk ->GetValue(cellId);
		}
		else
		{
			oMesh ->ElementsGlobalIds[elementType][elementIndex] = ++createElementGlobalIds;
		}
	}

	genericCell ->Delete();
	genericCell = NULL;

	return true;
}

vtkIntArray * hmgMeshIO::GetPointGlobalIds(hmgUnstructuredGrid * iMeshVtk)
{
	return vtkIntArray::SafeDownCast(iMeshVtk ->GetPointData() ->GetArray("hmgMesh_PointGlobalIds"));
}

vtkIntArray * hmgMeshIO::GetGlobalElementsIds(hmgUnstructuredGrid * iMeshVtk)
{
	return vtkIntArray::SafeDownCast(iMeshVtk ->GetCellData() ->GetArray("hmgMesh_ElementsGlobalIds"));
}

#ifdef HMG_TETGEN_IO
bool hmgMeshIO::CopyMeshVtkToTetgenio(hmgUnstructuredGrid * iMesh, vtkUnsignedCharArray * iSelectCellMarker,
										vtkUnsignedCharArray * iPointMarker, tetgenio * oMeshTetgenio,
										tetgenio * oExtraPointsTetgenio, vtkIdTypeArray * oVtkToTetgenPointIdMapping,
										vtkIdTypeArray * oVtkToTetgenCellIdMapping)
{
	//TODO Add all cell types ... copy the triangles, edges and vertex cells into facets

	int numMeshPoints = iMesh ->GetNumberOfPoints();
	int numMeshCells  = iMesh ->GetNumberOfCells();

	//STEP 1: Count the number of mesh points for the surface mesh and the number of mesh points
	//        to be added to the mesh after it has been generated
	int numTetgenPoints      = 0;
	int numTetgenExtraPoints = 0;

	unsigned char pointMark;
	for (int pointId = 0; pointId < numMeshPoints; ++pointId)
	{
		if (iMesh ->IsPointDeleted(pointId) == true)
		{
			continue;
		}

		pointMark = iPointMarker ->GetValue(pointId);

		if (pointMark == HMG_POINT_EXTRA)
		{
			++numTetgenExtraPoints;
		}
		else if (pointMark == HMG_POINT_USED)
		{
			++numTetgenPoints;
		}
	}

	bool allocatedPointMarker = false;

	if(iPointMarker == NULL)
	{
		iPointMarker = vtkUnsignedCharArray::New();
		iPointMarker ->Allocate(numTetgenExtraPoints);

		for (int pointId = 0; pointId < numTetgenExtraPoints; ++pointId)
		{
			iPointMarker ->SetValue(pointId, HMG_POINT_NOT_USED);
		}

		allocatedPointMarker = true;
	}

	//STEP 2: Evaluate the space for allocating facets
	int         cellTopoDim;
	vtkIdType   numCellPoints;
	vtkIdType * cellPointIds;

	hmgArray<int, 4> numTetgenSimplex;
	HMG_VZERO(numTetgenSimplex, 4);

	int numCells = iMesh ->GetNumberOfCells();
	for (int cellId = 0; cellId < numCells; ++cellId)
	{
		if( iMesh ->IsCellDeleted(cellId) == true                            ||
		   (iSelectCellMarker != NULL && iSelectCellMarker ->GetValue(cellId) == HMG_CELL_NOT_USED)  )
		{
			continue;
		}

#ifndef NDEBUG
		int cellType = iMesh ->GetCellType(cellId);

		HMG_ASSERT(cellType == VTK_VERTEX || cellType == VTK_LINE || cellType == VTK_TRIANGLE || cellType == VTK_TETRA);
#endif

		cellTopoDim = iMesh ->GetCellTopologicalDimension(cellId);

		++numTetgenSimplex[cellTopoDim];
	}

	//STEP 3: Allocate memory for tetgenio and for cell and point ids mapping
	HMG_ASSERT(oMeshTetgenio != NULL);

	//Allocate space for point coordinates
	oMeshTetgenio ->numberofpoints = numTetgenPoints;
	oMeshTetgenio ->pointlist      = new REAL[numTetgenPoints*3];

	//For storing vtk point ids
	oMeshTetgenio ->pointmarkerlist = new int[numTetgenPoints];

	//For storing extra points
	if(numTetgenExtraPoints > 0)
	{
		HMG_ASSERT(oExtraPointsTetgenio != NULL);

		oExtraPointsTetgenio ->numberofpoints  = numTetgenExtraPoints;
		oExtraPointsTetgenio ->pointlist       = new REAL[numTetgenExtraPoints*3];
		oExtraPointsTetgenio ->pointmarkerlist = new int[numTetgenExtraPoints];
	}

	//For storing mapping
	oVtkToTetgenPointIdMapping ->Resize(numMeshPoints);

	//STEP 4: Copy the points to tetgen
	int currentTetgenPointId = 0;
	int currentTetgenExtraPointId = 0;
	hmgCoords pointCoords;

	for (int pointId = 0; pointId < numMeshPoints; ++pointId)
	{
		pointMark = iPointMarker ->GetValue(pointId);

		if (pointMark == HMG_POINT_USED)
		{
			iMesh ->GetPoint(pointId, pointCoords.GetPointer());
			for (int pointIndex = 0; pointIndex < 3; ++pointIndex)
			{
				oMeshTetgenio ->pointmarkerlist[currentTetgenPointId * 3 + pointIndex] = pointCoords[pointIndex];
			}

			oMeshTetgenio ->pointmarkerlist[currentTetgenPointId] = pointId;

			oVtkToTetgenPointIdMapping ->SetValue(pointId, currentTetgenPointId);
			++currentTetgenPointId;
		}
		else if (pointMark == HMG_POINT_EXTRA)
		{
			iMesh ->GetPoint(pointId, pointCoords.GetPointer());
			for (int pointIndex = 0; pointIndex < 3; ++pointIndex)
			{
				oExtraPointsTetgenio ->pointmarkerlist[currentTetgenExtraPointId * 3 + pointIndex] = pointCoords[pointIndex];
			}

			oExtraPointsTetgenio ->pointmarkerlist[currentTetgenExtraPointId] = pointId;

			oVtkToTetgenPointIdMapping ->SetValue(pointId, currentTetgenExtraPointId);
			++currentTetgenExtraPointId;
		}
	}

	//STEP 5: Allocate memory for cells

	//Edges are not used b
	oMeshTetgenio ->numberofedges  = numTetgenSimplex[1];
	oMeshTetgenio ->edgelist       = new int[oMeshTetgenio ->numberofedges * 2];
	oMeshTetgenio ->edgemarkerlist = new int[oMeshTetgenio ->numberofedges];

	//Triangles
	//CONVENTION TO GE RESPECTED WHEN DELETING THE TETGENIO
	// * The first face contains the pointer to the global array for polygon
	// * The first polygone contains the pointer to the global polygon vertices array
	//It is done this way to avoid allocating faces and its polygon and polygon vertices
	//one by one, which is very slow. Here, only one 3 calls to new are required

	//NOTE: The way memory is allocated is faster, but does not tetgeio::deinitialize to be used
	//      or any delete [] facePointer ->polygonlist ...
	oMeshTetgenio ->numberoffacets  = numTetgenSimplex[2];
	oMeshTetgenio ->facetlist       = new tetgenio::facet[oMeshTetgenio ->numberoffacets];
	oMeshTetgenio ->facetmarkerlist = new int[oMeshTetgenio ->numberoffacets];

	//Initialize all the facets
	for (int facetId = 0; facetId < oMeshTetgenio ->numberoffacets; ++facetId)
	{
		oMeshTetgenio ->init(&oMeshTetgenio ->facetlist[facetId]);
	}

	//Allocate memory for polygons in facets
	oMeshTetgenio ->facetlist ->polygonlist              = new tetgenio::polygon[oMeshTetgenio ->numberoffacets];

	//Allocate memory for polygon vertices knowing that only triangles are stored
	oMeshTetgenio ->facetlist ->polygonlist ->vertexlist = new int[oMeshTetgenio ->numberoffacets*3];

	//Allocate memory for tetras
	oMeshTetgenio ->numberoftetrahedra = numTetgenSimplex[3];
	oMeshTetgenio ->tetrahedronlist    = new int[oMeshTetgenio ->numberoftetrahedra*4];

	oVtkToTetgenCellIdMapping  ->Resize(numMeshCells);

	//STEP 6: Copy the cells to tetgen knowning that the Tetgen facets are already initialized
	int                 currentTetgenFacetId = 0;
	int                 currentTetgenEdgeId  = 0;
	int                 currentTetgenTetraId = 0;
	tetgenio::facet   * facetPointer   = NULL;
	tetgenio::polygon * polygonPointer = NULL;
	int                 cellType;

	for (int cellId = 0; cellId < numMeshCells; ++cellId)
	{
		if (iMesh ->IsCellDeleted(cellId)                              == true ||
			(iSelectCellMarker != NULL && iSelectCellMarker ->GetValue(cellId) == HMG_CELL_NOT_USED))
		{
			continue;
		}

		cellType = iMesh ->GetCellType(cellId);

		if(cellType == VTK_TRIANGLE)
		{
			facetPointer = &oMeshTetgenio ->facetlist[currentTetgenFacetId];
			//Method oMeshTetgenio::init(facet *) has already been called

			facetPointer ->numberofpolygons = 1;
			//This overwrites the first pointer for the first facet, but it is the same value ...
			facetPointer ->polygonlist = &oMeshTetgenio ->facetlist ->polygonlist[currentTetgenFacetId];
			polygonPointer = facetPointer ->polygonlist;

			oMeshTetgenio ->init(polygonPointer);
			polygonPointer ->numberofvertices = 3;
			polygonPointer ->vertexlist = &oMeshTetgenio ->facetlist ->polygonlist ->vertexlist[currentTetgenFacetId*3];

			iMesh ->GetCellPoints(cellId, numCellPoints, cellPointIds);

			for (int pointIndex = 0; pointIndex < numCellPoints; ++pointIndex)
			{
				polygonPointer ->vertexlist[pointIndex] = oVtkToTetgenPointIdMapping ->GetValue(cellPointIds[pointIndex]);
			}

			oMeshTetgenio ->facetmarkerlist[currentTetgenFacetId] = cellId;

			++currentTetgenFacetId;
		}
		else if(cellType == VTK_LINE)
		{
			iMesh ->GetCellPoints(cellId, numCellPoints, cellPointIds);

			for (int pointIndex = 0; pointIndex < numCellPoints; ++pointIndex)
			{
				oMeshTetgenio ->edgelist[currentTetgenEdgeId*2+pointIndex] = oVtkToTetgenPointIdMapping ->GetValue(cellPointIds[pointIndex]);
			}

			oMeshTetgenio ->edgemarkerlist[currentTetgenEdgeId] = cellId;

			++currentTetgenEdgeId;
		}
		else if(cellType == VTK_TETRA)
		{
			iMesh ->GetCellPoints(cellId, numCellPoints, cellPointIds);

			for (int pointIndex = 0; pointIndex < numCellPoints; ++pointIndex)
			{
				oMeshTetgenio ->tetrahedronlist[currentTetgenTetraId * 4 + pointIndex]= oVtkToTetgenPointIdMapping ->GetValue(cellPointIds[pointIndex]);
			}

			++currentTetgenTetraId;
		}
	}
}

bool hmgMeshIO::CopyMeshTetgenioToVtk(tetgenio * iMeshTetgenio, hmgUnstructuredGrid * oMesh,
										vtkIdTypeArray * oCopiedPointMarkerList, vtkIdTypeArray * oCopiedCellMarkerList,
										vtkIdTypeArray * oTetgentoVtkCellIdMapping)
{
	//TODO Make sure that Tetgen copies all the triangle faces to trifaces and also edges and vertex cells
	//     that were part of the degenerated facets ... if not you won't be able to preserved them like
	//     you want.
	//NOTE: Tetgen outputs trifaces not facets (see examples p.54 in user manual)

	//STEP 1: Evaluate total space needed for oMesh
	int meshDimension   = iMeshTetgenio ->mesh_dim;

	//Tetgen is expected to be used only for 3-D meshes ...
	HMG_ASSERT(meshDimension == 3);

	int numTetgenPoints      = iMeshTetgenio ->numberofpoints;
	int numTetgenCells       = iMeshTetgenio ->numberofedges + iMeshTetgenio ->numberoftrifaces + iMeshTetgenio ->numberoftetrahedra;
	int numTetgenCellsPoints = iMeshTetgenio ->numberofedges      * 2
	                         + iMeshTetgenio ->numberoftrifaces   * 3
	                         + iMeshTetgenio ->numberoftetrahedra * 4;

	//STEP 2: Copy the points and if iMeshTetgenio ->pointmarkerlist is available, copy that as well
	//        into oCopiedPointMarkerList
	vtkPoints * pointsVtk = vtkPoints::New();

	pointsVtk ->Allocate(numTetgenPoints);
	pointsVtk ->SetNumberOfPoints(numTetgenPoints);

	hmgCoords pointCoords;
	pointCoords[2] = 0.0;

	memcpy(pointsVtk ->GetVoidPointer(0), iMeshTetgenio ->pointlist, sizeof(double)*numTetgenPoints);

	if(iMeshTetgenio ->pointmarkerlist)
	{
		oCopiedPointMarkerList ->Resize(numTetgenPoints);
		memcpy(oCopiedPointMarkerList ->GetVoidPointer(0), iMeshTetgenio ->pointmarkerlist, sizeof(int)*numTetgenPoints);
	}
	else
	{
		oCopiedPointMarkerList ->Reset();
	}

	oMesh ->SetPoints(pointsVtk);

	//STEP 3: Copy the cells, set the cell ids mapping and copy the iMeshTetgenio ->edgemarkerlist
	//        and iMeshTetgenio ->facetmarkerlist into oCopiedCellMarkerList
	vtkUnsignedCharArray * cellTypes         = vtkUnsignedCharArray::New();
	vtkIdTypeArray       * cellLocations     = vtkIdTypeArray::New();
	vtkCellArray         * cellsArray        = vtkCellArray::New();
	vtkIdTypeArray       * cellsPointIds     = vtkIdTypeArray::New();

	cellTypes     ->Allocate(numTetgenCells, 0.1 * numTetgenCells);
	cellTypes     ->SetNumberOfValues(numTetgenCells);

	cellLocations ->Allocate(numTetgenCells, 0.1 * numTetgenCells);
	cellLocations ->SetNumberOfValues(numTetgenCells);
	//cells is not allocated because the SetCells method is used ...
	cellsPointIds ->Allocate(numTetgenCellsPoints, 0.1 * numTetgenCellsPoints);
	cellsPointIds ->SetNumberOfValues(numTetgenCellsPoints);

	oCopiedCellMarkerList ->Resize(numTetgenCells);

	int   cellType;
	int   cellLoc = 0;
	int   cellIndex = 0;
	int   numberOfElements;
	int   elementNumPoints;
	int * elementPointIds = NULL;
	int * elementMarker   = NULL;

	//TODO What if you convert the mesh to a quadratic one with the Tetgen option?
	//Check what Tetgen does and handle that properly ...
	//Perhpas it is best to do that from hmg, because extra points will not have a mapping from
	//the initial input points.
	for (int elementIndex = 0; elementIndex < 3; ++elementIndex)
	{
		if(elementIndex == 0)
		{
			cellType         = VTK_LINE;
			elementPointIds  = iMeshTetgenio ->edgelist;
			elementMarker    = iMeshTetgenio ->edgemarkerlist;
			numberOfElements = iMeshTetgenio ->numberofedges;
			elementNumPoints = 2;
		}
		else if(elementIndex == 1)
		{
			cellType         = VTK_TRIANGLE;
			elementPointIds  = iMeshTetgenio ->trifacelist;
			//TODO Verify what will be in this because the input what facets, not triangles ...
			elementMarker    = iMeshTetgenio ->trifacemarkerlist;
			numberOfElements = iMeshTetgenio ->numberoftrifaces;
			elementNumPoints = 3;
		}
		else if(elementIndex == 2)
		{
			cellType         = VTK_TETRA;
			elementPointIds  = iMeshTetgenio ->tetrahedronlist;
			elementMarker    = NULL;
			numberOfElements = iMeshTetgenio ->numberoftetrahedra;
			elementNumPoints = 4;
		}

		for (int elementIndex = 0; elementIndex < numberOfElements; ++elementIndex)
		{
			cellTypes     ->SetValue(cellIndex, cellType);
			cellLocations ->SetValue(cellIndex, cellLoc);

			cellsPointIds ->SetValue(cellLoc, elementNumPoints);

			//Copy the element marker if there is one
			if(elementMarker)
			{
				oCopiedCellMarkerList ->SetValue(cellIndex, elementMarker[elementIndex]);
			}

			//Set the point ids (no mapping needed since they are the same)
			for (int pointIndex = 0; pointIndex < elementNumPoints; ++pointIndex)
			{
				cellsPointIds ->SetValue(cellLoc+1+pointIndex, elementPointIds[elementIndex*elementNumPoints+pointIndex]);
			}

			HMG_ASSERT(cellsPointIds ->GetValue(cellLoc) == elementNumPoints);

			cellLoc += elementNumPoints + 1;
			++cellIndex;
		}
	}

	cellsArray ->SetCells(numTetgenCells, cellsPointIds);
	oMesh ->SetCells(cellTypes, cellLocations, cellsArray);

	HMG_ASSERT(oMesh ->GetNumberOfCells() == numTetgenCells);

	pointsVtk     ->Delete();
	cellTypes     ->Delete();
	cellLocations ->Delete();
	cellsArray    ->Delete();
	cellsPointIds ->Delete();
}

void hmgMeshIO::DeinitializeTetgenio(tetgenio * iTetgenio)
{
	//STEP 1: Delete the facets that was allocated in one block and set pointer to NULL
	if(iTetgenio ->facetlist)
	{
		delete [] iTetgenio ->facetlist ->polygonlist ->vertexlist;
		iTetgenio ->facetlist ->polygonlist ->vertexlist = NULL;

		delete [] iTetgenio ->facetlist ->polygonlist;
		iTetgenio ->facetlist ->polygonlist = NULL;

		delete [] iTetgenio ->facetlist;
		iTetgenio ->facetlist = NULL;
	}

	//STEP 2: The rest can be deleted with the standard tetgenio method
	iTetgenio ->deinitialize();
}

#endif



