#define PETSCKSP_DLL

/*! \brief Implementation of a Petsc Jacobi preconditioner for a variable number of unknowns per mesh points.
 *
 *  This can be used by Petsc by specifying HMGPBJACOBI from HMGSetMultigridOptions see \file hmgExternalAPI.h
*
*/

/*
   Include files needed for the PCHMGPBJACOBI preconditioner:
     pcimpl.h - private include file intended for use by all preconditioners
 */

#include "private/pcimpl.h"   /*I "petscpc.h" I*/

/*
   Private context (data structure) for the PCHMGPBJACOBI preconditioner.

      iNumberOfMeshPoints:      number of mesh points in the mesh
       (must match what was passed to the method HMGSetMeshPoints)

      iNumberOfUnknownsPerMeshPoint: an array containing the number of unknowns for each mesh point
       - array of size iNumberOfMeshPoints

      iFirstIndexGlobalIdsPerMeshPoint: an array containing the first index in the array iUnknownGlobalIds for each mesh point.

      iNumberOfUnknowns: number of unknowns in the global problem excluding the number of
       rows in the matrix corresponding to the Lagrange multipliers

      iUnknownGlobalIds: array containing the global ids for the unknowns associated to the mesh
       mesh points. The global ids correspond to the position in the solution vector
       - this array is of size iNumberOfUnknowns

 */
typedef struct {
	PetscInt      iNumberOfMeshPoints;
	PetscInt*     iNumberOfUnknownsPerMeshPoint;
	PetscInt*     iFirstIndexGlobalIdsPerMeshPoint;
	PetscInt      iNumberOfUnknowns;
	PetscInt*     iUnknownGlobalIds;
} PC_HMGPBJACOBI;

#if (PETSC_VERSION_MAJOR == 3)
#include "petscmat.h"
#include "../src/inline/ilu.h"
#include "../src/mat/impls/aij/mpi/mpiaij.h"
#else
#include "petscmat.h"
#include "src/mat/impls/aij/mpi/mpiaij.h"
#include "src/inline/ilu.h"
#endif

/**********************************************************************/

EXTERN_C_BEGIN
#undef __FUNCT__
#define __FUNCT__ "PCHMGPBJACOBISetNumberOfMeshPoints_HMGPBJACOBI"
PetscErrorCode PETSCKSP_DLLEXPORT PCHMGPBJACOBISetNumberOfMeshPoints_HMGPBJACOBI(PC pc,int iNumberOfMeshPoints)
{
	PC_HMGPBJACOBI    *ihmg = (PC_HMGPBJACOBI*)pc->data;
	PetscFunctionBegin;
	ihmg->iNumberOfMeshPoints = iNumberOfMeshPoints;
	PetscFunctionReturn(0);
}
EXTERN_C_END

/**********************************************************************/
EXTERN_C_BEGIN
#undef __FUNCT__
#define __FUNCT__ "PCHMGPBJACOBISetNumberOfUnknownsPerMeshPoint_HMGPBJACOBI"
PetscErrorCode PETSCKSP_DLLEXPORT PCHMGPBJACOBISetNumberOfUnknownsPerMeshPoint_HMGPBJACOBI(PC pc,int* iNumberOfUnknownsPerMeshPoint)
{
	PC_HMGPBJACOBI    *ihmg = (PC_HMGPBJACOBI*)pc->data;
	PetscFunctionBegin;
	ihmg->iNumberOfUnknownsPerMeshPoint = iNumberOfUnknownsPerMeshPoint;
	PetscFunctionReturn(0);
}
EXTERN_C_END

/**********************************************************************/
EXTERN_C_BEGIN
#undef __FUNCT__
#define __FUNCT__ "PCHMGPBJACOBISetFirstIndexGlobalIdsPerMeshPoint_HMGPBJACOBI"
PetscErrorCode PETSCKSP_DLLEXPORT PCHMGPBJACOBISetFirstIndexGlobalIdsPerMeshPoint_HMGPBJACOBI(PC pc,int* iFirstIndexGlobalIdsPerMeshPoint)
{
	PC_HMGPBJACOBI    *ihmg = (PC_HMGPBJACOBI*)pc->data;
	PetscFunctionBegin;
	ihmg->iFirstIndexGlobalIdsPerMeshPoint = iFirstIndexGlobalIdsPerMeshPoint;
	PetscFunctionReturn(0);
}
EXTERN_C_END

/**********************************************************************/
EXTERN_C_BEGIN
#undef __FUNCT__
#define __FUNCT__ "PCHMGPBJACOBISetNumberOfUnknowns_HMGPBJACOBI"
PetscErrorCode PETSCKSP_DLLEXPORT PCHMGPBJACOBISetNumberOfUnknowns_HMGPBJACOBI(PC pc,int iNumberOfUnknowns)
{
	PC_HMGPBJACOBI    *ihmg = (PC_HMGPBJACOBI*)pc->data;
	PetscFunctionBegin;
	ihmg->iNumberOfUnknowns = iNumberOfUnknowns;
	PetscFunctionReturn(0);
}
EXTERN_C_END

/**********************************************************************/
EXTERN_C_BEGIN
#undef __FUNCT__
#define __FUNCT__ "PCHMGPBJACOBISetUnknownGlobalIds_HMGPBJACOBI"
PetscErrorCode PETSCKSP_DLLEXPORT PCHMGPBJACOBISetUnknownGlobalIds_HMGPBJACOBI(PC pc,int* iUnknownGlobalIds)
{
	PC_HMGPBJACOBI    *ihmg = (PC_HMGPBJACOBI*)pc->data;
	PetscFunctionBegin;
	ihmg->iUnknownGlobalIds = iUnknownGlobalIds;
	PetscFunctionReturn(0);
}
EXTERN_C_END

/**********************************************************************/
#undef __FUNCT__
#define __FUNCT__ "PCHMGPBJACOBISetNumberOfMeshPoints"
PetscErrorCode PETSCKSP_DLLEXPORT PCHMGPBJACOBISetNumberOfMeshPoints(PC pc,int iNumberOfMeshPoints)
{
	PetscErrorCode ierr,(*f)(PC,int);
	PetscFunctionBegin;
	ierr = PetscObjectQueryFunction((PetscObject)pc,"PCHMGPBJACOBISetNumberOfMeshPoints_C",(void (**)(void))&f);CHKERRQ(ierr);
	if (f) {
		ierr = (*f)(pc,iNumberOfMeshPoints);CHKERRQ(ierr);
	} else {
		SETERRQ(1, "<<<<<<<<<< Pointer de fonction nulle!!!");
	}
	PetscFunctionReturn(0);
}

/**********************************************************************/
#undef __FUNCT__
#define __FUNCT__ "PCHMGPBJACOBISetNumberOfUnknownsPerMeshPoint"
PetscErrorCode PETSCKSP_DLLEXPORT PCHMGPBJACOBISetNumberOfUnknownsPerMeshPoint(PC pc,int* iNumberOfUnknownsPerMeshPoint)
{
	PetscErrorCode ierr,(*f)(PC,int* iNumberOfUnknownsPerMeshPoint);
	PetscFunctionBegin;
	ierr = PetscObjectQueryFunction((PetscObject)pc,"PCHMGPBJACOBISetNumberOfUnknownsPerMeshPoint_C",(void (**)(void))&f);CHKERRQ(ierr);
	if (f) {
		ierr = (*f)(pc,iNumberOfUnknownsPerMeshPoint);CHKERRQ(ierr);
	}
	PetscFunctionReturn(0);
}

/**********************************************************************/
#undef __FUNCT__
#define __FUNCT__ "PCHMGPBJACOBISetFirstIndexGlobalIdsPerMeshPoint"
PetscErrorCode PETSCKSP_DLLEXPORT PCHMGPBJACOBISetFirstIndexGlobalIdsPerMeshPoint(PC pc,int* iFirstIndexGlobalIdsPerMeshPoint)
{
	PetscErrorCode ierr,(*f)(PC,int* iFirstIndexGlobalIdsPerMeshPoint);
	PetscFunctionBegin;
	ierr = PetscObjectQueryFunction((PetscObject)pc,"PCHMGPBJACOBISetFirstIndexGlobalIdsPerMeshPoint_C",(void (**)(void))&f);CHKERRQ(ierr);
	if (f) {
		ierr = (*f)(pc,iFirstIndexGlobalIdsPerMeshPoint);CHKERRQ(ierr);
	}
	PetscFunctionReturn(0);
}

/**********************************************************************/
#undef __FUNCT__
#define __FUNCT__ "PCHMGPBJACOBISetNumberOfUnknowns"
PetscErrorCode PETSCKSP_DLLEXPORT PCHMGPBJACOBISetNumberOfUnknowns(PC pc,int iNumberOfUnknowns)
{
	PetscErrorCode ierr,(*f)(PC,int iNumberOfUnknowns);
	PetscFunctionBegin;
	ierr = PetscObjectQueryFunction((PetscObject)pc,"PCHMGPBJACOBISetNumberOfUnknowns_C",(void (**)(void))&f);CHKERRQ(ierr);
	if (f) {
		ierr = (*f)(pc,iNumberOfUnknowns);CHKERRQ(ierr);
	}
	PetscFunctionReturn(0);
}

/**********************************************************************/
#undef __FUNCT__
#define __FUNCT__ "PCHMGPBJACOBISetUnknownGlobalIds"
PetscErrorCode PETSCKSP_DLLEXPORT PCHMGPBJACOBISetUnknownGlobalIds(PC pc,int* iUnknownGlobalIds)
{
	PetscErrorCode ierr,(*f)(PC,int* iUnknownGlobalIds);
	PetscFunctionBegin;
	ierr = PetscObjectQueryFunction((PetscObject)pc,"PCHMGPBJACOBISetUnknownGlobalIds_C",(void (**)(void))&f);CHKERRQ(ierr);
	if (f) {
		ierr = (*f)(pc,iUnknownGlobalIds);CHKERRQ(ierr);
	}
	PetscFunctionReturn(0);
}

/**********************************************************************/


/*
   Currently only implemented for aij matrices and directly access aij
  data structures.
 */

#define MaxBS 8

#undef __FUNCT__
#define __FUNCT__ "PCApply_HMGPBJACOBI"
static PetscErrorCode PCApply_HMGPBJACOBI(PC pc,Vec x,Vec y)
{
	PC_HMGPBJACOBI    *ihmg = (PC_HMGPBJACOBI*)pc->data;
	PetscErrorCode    ierr;
	PetscInt          i, k, lNumberOfMeshPoints=ihmg->iNumberOfMeshPoints, lCurrentBS;
	PetscInt          lFirstIndex,lRowIndices[MaxBS];
	PetscScalar       *xx,*yy;
	Mat               A = pc->pmat;
	PetscScalar       *lDiagMatArray[MaxBS], x0, x1, x2, x3, x4, x5, x6;

	PetscFunctionBegin;

	for(i=0; i<MaxBS; i++)
	{
		lDiagMatArray[i] = PETSC_NULL;
	}

	for(i=0; i<lNumberOfMeshPoints; i++)
	{
		lCurrentBS = ihmg->iNumberOfUnknownsPerMeshPoint[i];
		if (lCurrentBS == 0)
		{
			SETERRQ(PETSC_ERR_SUP,"Block size 0!");
		} else if (lCurrentBS > MaxBS)
		{
			SETERRQ1(PETSC_ERR_SUP,"Block size > %D!", MaxBS);
		} else
		{
			if (lDiagMatArray[lCurrentBS] == PETSC_NULL) {
				ierr = PetscMalloc(lCurrentBS*lCurrentBS*sizeof(PetscScalar), &lDiagMatArray[lCurrentBS]); CHKERRQ(ierr);
			}
		}
	}


	ierr = VecGetArray(x,&xx);CHKERRQ(ierr);
	ierr = VecGetArray(y,&yy);CHKERRQ(ierr);

	for (i=0; i<lNumberOfMeshPoints; i++)
	{
		lCurrentBS	= ihmg->iNumberOfUnknownsPerMeshPoint[i];
		lFirstIndex	= ihmg->iFirstIndexGlobalIdsPerMeshPoint[i];

		for (k=0; k<lCurrentBS; k++)
		{
			lRowIndices[k] = ihmg->iUnknownGlobalIds[lFirstIndex+k];
		}

		ierr = MatGetValues(A, lCurrentBS, lRowIndices,
		                    lCurrentBS, lRowIndices,
		                    lDiagMatArray[lCurrentBS]);
		CHKERRQ(ierr);

		switch (lCurrentBS)
		{
		case 1:
			if (lDiagMatArray[lCurrentBS] == 0) SETERRQ(PETSC_ERR_SUP,"Argh!! Zero on the diagonal!");
			x0 = xx[ihmg->iUnknownGlobalIds[lFirstIndex + 0]];
			yy[ihmg->iUnknownGlobalIds[lFirstIndex + 0]] =  x0/lDiagMatArray[lCurrentBS][0];
			//        printf("lDiagMatArray[lCurrentBS][0]        = %f \n",lDiagMatArray[lCurrentBS][0]);
			//        printf("x0                                  = %f \n",x0);
			//        printf("yy[ihmg->iUnknownGlobalIds[%d + 0]] = %f \n",lFirstIndex,yy[ihmg->iUnknownGlobalIds[lFirstIndex + 0]]);
			break;
		case 2:
#if (PETSC_VERSION_MAJOR == 3)
			ierr = Kernel_A_gets_inverse_A_2(lDiagMatArray[lCurrentBS], 0.0); CHKERRQ(ierr);
#else
			ierr = Kernel_A_gets_inverse_A_2(lDiagMatArray[lCurrentBS]); CHKERRQ(ierr);
#endif
			x0 = xx[ihmg->iUnknownGlobalIds[lFirstIndex + 0]];
			x1 = xx[ihmg->iUnknownGlobalIds[lFirstIndex + 1]];
			yy[ihmg->iUnknownGlobalIds[lFirstIndex + 0]] = lDiagMatArray[lCurrentBS][0]*x0 + lDiagMatArray[lCurrentBS][2]*x1;
			yy[ihmg->iUnknownGlobalIds[lFirstIndex + 1]] = lDiagMatArray[lCurrentBS][1]*x0 + lDiagMatArray[lCurrentBS][3]*x1;
			break;
		case 3:
#if (PETSC_VERSION_MAJOR == 3)
			ierr = Kernel_A_gets_inverse_A_3(lDiagMatArray[lCurrentBS], 0.0); CHKERRQ(ierr);
#else
			ierr = Kernel_A_gets_inverse_A_3(lDiagMatArray[lCurrentBS]); CHKERRQ(ierr);
#endif
			x0 = xx[ihmg->iUnknownGlobalIds[lFirstIndex + 0]];
			x1 = xx[ihmg->iUnknownGlobalIds[lFirstIndex + 1]];
			x2 = xx[ihmg->iUnknownGlobalIds[lFirstIndex + 2]];
			yy[ihmg->iUnknownGlobalIds[lFirstIndex + 0]] = lDiagMatArray[lCurrentBS][0]*x0 + lDiagMatArray[lCurrentBS][3]*x1 + lDiagMatArray[lCurrentBS][6]*x2;
			yy[ihmg->iUnknownGlobalIds[lFirstIndex + 1]] = lDiagMatArray[lCurrentBS][1]*x0 + lDiagMatArray[lCurrentBS][4]*x1 + lDiagMatArray[lCurrentBS][7]*x2;
			yy[ihmg->iUnknownGlobalIds[lFirstIndex + 2]] = lDiagMatArray[lCurrentBS][2]*x0 + lDiagMatArray[lCurrentBS][5]*x1 + lDiagMatArray[lCurrentBS][8]*x2;
			break;
		case 4:
#if (PETSC_VERSION_MAJOR == 3)
			ierr = Kernel_A_gets_inverse_A_4(lDiagMatArray[lCurrentBS], 0.0); CHKERRQ(ierr);
#else
			ierr = Kernel_A_gets_inverse_A_4(lDiagMatArray[lCurrentBS]); CHKERRQ(ierr);
#endif
			x0 = xx[ihmg->iUnknownGlobalIds[lFirstIndex + 0]];
			x1 = xx[ihmg->iUnknownGlobalIds[lFirstIndex + 1]];
			x2 = xx[ihmg->iUnknownGlobalIds[lFirstIndex + 2]];
			x3 = xx[ihmg->iUnknownGlobalIds[lFirstIndex + 3]];
			yy[ihmg->iUnknownGlobalIds[lFirstIndex + 0]] = lDiagMatArray[lCurrentBS][0]*x0 + lDiagMatArray[lCurrentBS][4]*x1 + lDiagMatArray[lCurrentBS][8]*x2  + lDiagMatArray[lCurrentBS][12]*x3;
			yy[ihmg->iUnknownGlobalIds[lFirstIndex + 1]] = lDiagMatArray[lCurrentBS][1]*x0 + lDiagMatArray[lCurrentBS][5]*x1 + lDiagMatArray[lCurrentBS][9]*x2  + lDiagMatArray[lCurrentBS][13]*x3;
			yy[ihmg->iUnknownGlobalIds[lFirstIndex + 2]] = lDiagMatArray[lCurrentBS][2]*x0 + lDiagMatArray[lCurrentBS][6]*x1 + lDiagMatArray[lCurrentBS][10]*x2 + lDiagMatArray[lCurrentBS][14]*x3;
			yy[ihmg->iUnknownGlobalIds[lFirstIndex + 3]] = lDiagMatArray[lCurrentBS][3]*x0 + lDiagMatArray[lCurrentBS][7]*x1 + lDiagMatArray[lCurrentBS][11]*x2 + lDiagMatArray[lCurrentBS][15]*x3;
			break;
		case 5:
#if (PETSC_VERSION_MAJOR == 3)
			ierr = Kernel_A_gets_inverse_A_5(lDiagMatArray[lCurrentBS], 0.0); CHKERRQ(ierr);
#else
			ierr = Kernel_A_gets_inverse_A_5(lDiagMatArray[lCurrentBS]); CHKERRQ(ierr);
#endif
			x0 = xx[ihmg->iUnknownGlobalIds[lFirstIndex + 0]];
			x1 = xx[ihmg->iUnknownGlobalIds[lFirstIndex + 1]];
			x2 = xx[ihmg->iUnknownGlobalIds[lFirstIndex + 2]];
			x3 = xx[ihmg->iUnknownGlobalIds[lFirstIndex + 3]];
			x4 = xx[ihmg->iUnknownGlobalIds[lFirstIndex + 4]];
			yy[ihmg->iUnknownGlobalIds[lFirstIndex + 0]] = lDiagMatArray[lCurrentBS][0]*x0 + lDiagMatArray[lCurrentBS][5]*x1 + lDiagMatArray[lCurrentBS][10]*x2  + lDiagMatArray[lCurrentBS][15]*x3 + lDiagMatArray[lCurrentBS][20]*x4;
			yy[ihmg->iUnknownGlobalIds[lFirstIndex + 1]] = lDiagMatArray[lCurrentBS][1]*x0 + lDiagMatArray[lCurrentBS][6]*x1 + lDiagMatArray[lCurrentBS][11]*x2  + lDiagMatArray[lCurrentBS][16]*x3 + lDiagMatArray[lCurrentBS][21]*x4;
			yy[ihmg->iUnknownGlobalIds[lFirstIndex + 2]] = lDiagMatArray[lCurrentBS][2]*x0 + lDiagMatArray[lCurrentBS][7]*x1 + lDiagMatArray[lCurrentBS][12]*x2  + lDiagMatArray[lCurrentBS][17]*x3 + lDiagMatArray[lCurrentBS][22]*x4;
			yy[ihmg->iUnknownGlobalIds[lFirstIndex + 3]] = lDiagMatArray[lCurrentBS][3]*x0 + lDiagMatArray[lCurrentBS][8]*x1 + lDiagMatArray[lCurrentBS][13]*x2  + lDiagMatArray[lCurrentBS][18]*x3 + lDiagMatArray[lCurrentBS][23]*x4;
			yy[ihmg->iUnknownGlobalIds[lFirstIndex + 4]] = lDiagMatArray[lCurrentBS][4]*x0 + lDiagMatArray[lCurrentBS][9]*x1 + lDiagMatArray[lCurrentBS][14]*x2  + lDiagMatArray[lCurrentBS][19]*x3 + lDiagMatArray[lCurrentBS][24]*x4;
			break;
		case 6:
#if (PETSC_VERSION_MAJOR == 3)
			ierr = Kernel_A_gets_inverse_A_6(lDiagMatArray[lCurrentBS], 0.0); CHKERRQ(ierr);
#else
			ierr = Kernel_A_gets_inverse_A_6(lDiagMatArray[lCurrentBS]); CHKERRQ(ierr);
#endif
			x0 = xx[ihmg->iUnknownGlobalIds[lFirstIndex + 0]];
			x1 = xx[ihmg->iUnknownGlobalIds[lFirstIndex + 1]];
			x2 = xx[ihmg->iUnknownGlobalIds[lFirstIndex + 2]];
			x3 = xx[ihmg->iUnknownGlobalIds[lFirstIndex + 3]];
			x4 = xx[ihmg->iUnknownGlobalIds[lFirstIndex + 4]];
			x5 = xx[ihmg->iUnknownGlobalIds[lFirstIndex + 5]];
			yy[ihmg->iUnknownGlobalIds[lFirstIndex + 0]] = lDiagMatArray[lCurrentBS][0]*x0 + lDiagMatArray[lCurrentBS][6]*x1  + lDiagMatArray[lCurrentBS][12]*x2  + lDiagMatArray[lCurrentBS][18]*x3 + lDiagMatArray[lCurrentBS][24]*x4 + lDiagMatArray[lCurrentBS][30]*x5;
			yy[ihmg->iUnknownGlobalIds[lFirstIndex + 1]] = lDiagMatArray[lCurrentBS][1]*x0 + lDiagMatArray[lCurrentBS][7]*x1  + lDiagMatArray[lCurrentBS][13]*x2  + lDiagMatArray[lCurrentBS][19]*x3 + lDiagMatArray[lCurrentBS][25]*x4 + lDiagMatArray[lCurrentBS][31]*x5;
			yy[ihmg->iUnknownGlobalIds[lFirstIndex + 2]] = lDiagMatArray[lCurrentBS][2]*x0 + lDiagMatArray[lCurrentBS][8]*x1  + lDiagMatArray[lCurrentBS][14]*x2  + lDiagMatArray[lCurrentBS][20]*x3 + lDiagMatArray[lCurrentBS][26]*x4 + lDiagMatArray[lCurrentBS][32]*x5;
			yy[ihmg->iUnknownGlobalIds[lFirstIndex + 3]] = lDiagMatArray[lCurrentBS][3]*x0 + lDiagMatArray[lCurrentBS][9]*x1  + lDiagMatArray[lCurrentBS][15]*x2  + lDiagMatArray[lCurrentBS][21]*x3 + lDiagMatArray[lCurrentBS][27]*x4 + lDiagMatArray[lCurrentBS][33]*x5;
			yy[ihmg->iUnknownGlobalIds[lFirstIndex + 4]] = lDiagMatArray[lCurrentBS][4]*x0 + lDiagMatArray[lCurrentBS][10]*x1 + lDiagMatArray[lCurrentBS][16]*x2  + lDiagMatArray[lCurrentBS][22]*x3 + lDiagMatArray[lCurrentBS][28]*x4 + lDiagMatArray[lCurrentBS][34]*x5;
			yy[ihmg->iUnknownGlobalIds[lFirstIndex + 5]] = lDiagMatArray[lCurrentBS][5]*x0 + lDiagMatArray[lCurrentBS][11]*x1 + lDiagMatArray[lCurrentBS][17]*x2  + lDiagMatArray[lCurrentBS][23]*x3 + lDiagMatArray[lCurrentBS][29]*x4 + lDiagMatArray[lCurrentBS][35]*x5;
			break;
		case 7:
#if (PETSC_VERSION_MAJOR == 3)
			ierr = Kernel_A_gets_inverse_A_7(lDiagMatArray[lCurrentBS], 0.0); CHKERRQ(ierr);
#else
			ierr = Kernel_A_gets_inverse_A_7(lDiagMatArray[lCurrentBS]); CHKERRQ(ierr);
#endif
			x0 = xx[ihmg->iUnknownGlobalIds[lFirstIndex + 0]];
			x1 = xx[ihmg->iUnknownGlobalIds[lFirstIndex + 1]];
			x2 = xx[ihmg->iUnknownGlobalIds[lFirstIndex + 2]];
			x3 = xx[ihmg->iUnknownGlobalIds[lFirstIndex + 3]];
			x4 = xx[ihmg->iUnknownGlobalIds[lFirstIndex + 4]];
			x5 = xx[ihmg->iUnknownGlobalIds[lFirstIndex + 5]];
			x6 = xx[ihmg->iUnknownGlobalIds[lFirstIndex + 6]];
			yy[ihmg->iUnknownGlobalIds[lFirstIndex + 0]] = lDiagMatArray[lCurrentBS][0]*x0 + lDiagMatArray[lCurrentBS][7]*x1  + lDiagMatArray[lCurrentBS][14]*x2  + lDiagMatArray[lCurrentBS][21]*x3 + lDiagMatArray[lCurrentBS][28]*x4 + lDiagMatArray[lCurrentBS][35]*x5 + lDiagMatArray[lCurrentBS][42]*x5;
			yy[ihmg->iUnknownGlobalIds[lFirstIndex + 1]] = lDiagMatArray[lCurrentBS][1]*x0 + lDiagMatArray[lCurrentBS][8]*x1  + lDiagMatArray[lCurrentBS][15]*x2  + lDiagMatArray[lCurrentBS][22]*x3 + lDiagMatArray[lCurrentBS][29]*x4 + lDiagMatArray[lCurrentBS][36]*x5 + lDiagMatArray[lCurrentBS][43]*x5;
			yy[ihmg->iUnknownGlobalIds[lFirstIndex + 2]] = lDiagMatArray[lCurrentBS][2]*x0 + lDiagMatArray[lCurrentBS][9]*x1  + lDiagMatArray[lCurrentBS][16]*x2  + lDiagMatArray[lCurrentBS][23]*x3 + lDiagMatArray[lCurrentBS][30]*x4 + lDiagMatArray[lCurrentBS][37]*x5 + lDiagMatArray[lCurrentBS][44]*x5;
			yy[ihmg->iUnknownGlobalIds[lFirstIndex + 3]] = lDiagMatArray[lCurrentBS][3]*x0 + lDiagMatArray[lCurrentBS][10]*x1 + lDiagMatArray[lCurrentBS][17]*x2  + lDiagMatArray[lCurrentBS][24]*x3 + lDiagMatArray[lCurrentBS][31]*x4 + lDiagMatArray[lCurrentBS][38]*x5 + lDiagMatArray[lCurrentBS][45]*x5;
			yy[ihmg->iUnknownGlobalIds[lFirstIndex + 4]] = lDiagMatArray[lCurrentBS][4]*x0 + lDiagMatArray[lCurrentBS][11]*x1 + lDiagMatArray[lCurrentBS][18]*x2  + lDiagMatArray[lCurrentBS][25]*x3 + lDiagMatArray[lCurrentBS][32]*x4 + lDiagMatArray[lCurrentBS][39]*x5 + lDiagMatArray[lCurrentBS][46]*x5;
			yy[ihmg->iUnknownGlobalIds[lFirstIndex + 5]] = lDiagMatArray[lCurrentBS][5]*x0 + lDiagMatArray[lCurrentBS][12]*x1 + lDiagMatArray[lCurrentBS][19]*x2  + lDiagMatArray[lCurrentBS][26]*x3 + lDiagMatArray[lCurrentBS][33]*x4 + lDiagMatArray[lCurrentBS][40]*x5 + lDiagMatArray[lCurrentBS][47]*x5;
			yy[ihmg->iUnknownGlobalIds[lFirstIndex + 6]] = lDiagMatArray[lCurrentBS][6]*x0 + lDiagMatArray[lCurrentBS][13]*x1 + lDiagMatArray[lCurrentBS][20]*x2  + lDiagMatArray[lCurrentBS][27]*x3 + lDiagMatArray[lCurrentBS][34]*x4 + lDiagMatArray[lCurrentBS][41]*x5 + lDiagMatArray[lCurrentBS][48]*x5;
			break;
		}
	}

	ierr = VecRestoreArray(x,&xx);CHKERRQ(ierr);
	ierr = VecRestoreArray(y,&yy);CHKERRQ(ierr);

	PetscFunctionReturn(0);
}
/* -------------------------------------------------------------------------- */

#undef __FUNCT__
#define __FUNCT__ "PCSetUp_HMGPBJACOBI"
static PetscErrorCode PCSetUp_HMGPBJACOBI(PC pc)
{
	PetscErrorCode    ierr;
	PetscMPIInt       size;
	PetscTruth        seqaij,mpiaij,aij;
	Mat               A = pc->pmat;
#if (PETSC_VERSION_MAJOR == 3)
    MPI_Comm          comm;
#endif

	PetscFunctionBegin;
	ierr = PetscTypeCompare((PetscObject)pc->pmat,MATSEQAIJ,&seqaij);CHKERRQ(ierr);
	ierr = PetscTypeCompare((PetscObject)pc->pmat,MATMPIAIJ,&mpiaij);CHKERRQ(ierr);
	ierr = PetscTypeCompare((PetscObject)pc->pmat,MATAIJ,&aij);CHKERRQ(ierr);
	if (!seqaij && !mpiaij && !aij) {
		SETERRQ(PETSC_ERR_SUP,"Currently only supports AIJ matrices");
	}
#if (PETSC_VERSION_MAJOR == 3)
    ierr = PetscObjectGetComm((PetscObject)pc,&comm); CHKERRQ(ierr);
    ierr = MPI_Comm_size(comm,&size); CHKERRQ(ierr);
#else
	ierr = MPI_Comm_size(pc->comm,&size);CHKERRQ(ierr);
#endif
	if (mpiaij || (aij && (size > 1))) A = ((Mat_MPIAIJ*)A->data)->A;
#if (PETSC_VERSION_MAJOR == 3)
	if (A->rmap->n != A->cmap->n) SETERRQ(PETSC_ERR_SUP,"Supported only for square matrices and square storage");
#else
	if (A->rmap.n != A->cmap.n) SETERRQ(PETSC_ERR_SUP,"Supported only for square matrices and square storage");
#endif

	pc->ops->apply = PCApply_HMGPBJACOBI;

	PetscFunctionReturn(0);
}
/* -------------------------------------------------------------------------- */
#undef __FUNCT__
#define __FUNCT__ "PCDestroy_HMGPBJACOBI"
static PetscErrorCode PCDestroy_HMGPBJACOBI(PC pc)
{
	PC_HMGPBJACOBI    *ihmg = (PC_HMGPBJACOBI*)pc->data;
	PetscErrorCode ierr;

	PetscFunctionBegin;
	/*
      Free the private data structure that was hanging off the PC
	 */
	ierr = PetscFree(ihmg);CHKERRQ(ierr);
	PetscFunctionReturn(0);
}
/* -------------------------------------------------------------------------- */
/*MC
     PCHMGPBJACOBI - Point block Jacobi with variable block size

   Level: beginner

  Concepts: point block Jacobiwith variable block size

   Notes: Only implemented for the AIJ matrix formats.

.seealso:  PCCreate(), PCSetType(), PCType (for list of available types), PC

M*/

EXTERN_C_BEGIN
#undef __FUNCT__
#define __FUNCT__ "PCCreate_HMGPBJACOBI"
PetscErrorCode PETSCKSP_DLLEXPORT PCCreate_HMGPBJACOBI(PC pc)
{
	PC_HMGPBJACOBI    *ihmg;
	PetscErrorCode ierr;

	PetscFunctionBegin;

	/*
     Creates the private data structure for this preconditioner and
     attach it to the PC object.
	 */
	ierr      = PetscNew(PC_HMGPBJACOBI,(void **)&ihmg);CHKERRQ(ierr);
	pc->data  = (void*)ihmg;

	/*
     Logs the memory usage; this is not needed but allows PETSc to
     monitor how much memory is being used for various purposes.
	 */
	ierr = PetscLogObjectMemory(pc,sizeof(PC_HMGPBJACOBI));CHKERRQ(ierr);

	/*
      Set the pointers for the functions that are provided above.
      Now when the user-level routines (such as PCApply(), PCDestroy(), etc.)
      are called, they will automatically call these functions.  Note we
      choose not to provide a couple of these functions since they are
      not needed.
	 */
	pc->ops->apply               = 0; /*set depending on the block size */
	pc->ops->applytranspose      = 0;
	pc->ops->setup               = PCSetUp_HMGPBJACOBI;
	pc->ops->destroy             = PCDestroy_HMGPBJACOBI;
	pc->ops->setfromoptions      = 0;
	pc->ops->view                = 0;
	pc->ops->applyrichardson     = 0;
	pc->ops->applysymmetricleft  = 0;
	pc->ops->applysymmetricright = 0;

	ierr = PetscObjectComposeFunctionDynamic((PetscObject)pc,"PCHMGPBJACOBISetNumberOfMeshPoints_C",
	                                         "PCHMGPBJACOBISetNumberOfMeshPoints_HMGPBJACOBI",
	                                         PCHMGPBJACOBISetNumberOfMeshPoints_HMGPBJACOBI);
	CHKERRQ(ierr);

	ierr = PetscObjectComposeFunctionDynamic((PetscObject)pc,"PCHMGPBJACOBISetNumberOfUnknownsPerMeshPoint_C",
	                                         "PCHMGPBJACOBISetNumberOfUnknownsPerMeshPoint_HMGPBJACOBI",
	                                         PCHMGPBJACOBISetNumberOfUnknownsPerMeshPoint_HMGPBJACOBI);
	CHKERRQ(ierr);

	ierr = PetscObjectComposeFunctionDynamic((PetscObject)pc,"PCHMGPBJACOBISetFirstIndexGlobalIdsPerMeshPoint_C",
	                                         "PCHMGPBJACOBISetFirstIndexGlobalIdsPerMeshPoint_HMGPBJACOBI",
	                                         PCHMGPBJACOBISetFirstIndexGlobalIdsPerMeshPoint_HMGPBJACOBI);
	CHKERRQ(ierr);

	ierr = PetscObjectComposeFunctionDynamic((PetscObject)pc,"PCHMGPBJACOBISetNumberOfUnknowns_C",
	                                         "PCHMGPBJACOBISetNumberOfUnknowns_HMGPBJACOBI",
	                                         PCHMGPBJACOBISetNumberOfUnknowns_HMGPBJACOBI);
	CHKERRQ(ierr);

	ierr = PetscObjectComposeFunctionDynamic((PetscObject)pc,"PCHMGPBJACOBISetUnknownGlobalIds_C",
	                                         "PCHMGPBJACOBISetUnknownGlobalIds_HMGPBJACOBI",
	                                         PCHMGPBJACOBISetUnknownGlobalIds_HMGPBJACOBI);
	CHKERRQ(ierr);

	PetscFunctionReturn(0);
}
EXTERN_C_END


