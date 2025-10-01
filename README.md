# HMG - Hybrid Multigrid Library

[![License: BSD-3-Clause](https://img.shields.io/badge/License-BSD%203--Clause-blue.svg)](https://opensource.org/licenses/BSD-3-Clause)

A **Hybrid Multigrid (HMG)** preconditioner library that combines geometric and algebraic multigrid methods for efficient solution of large-scale sparse linear systems. This library was developed during my post-doctoral research and provides a external interface for PETSc-based scientific computing applications using VTK as the meshing data structure. The coarsening algorithm that I reimplemented was based on the work done in my PhD thesis but using VTK instead of my own data structure.

The work was done during my post-doc at the math department of Laval University (Quebec, Canada) 
https://giref.ulaval.ca/ in collaboration with Nicolas Tardieu of EDF R&D who was my technical supervisor.

You can find a short publication here: https://hal.science/hal-01409588/document 

Pascal Tremblay (https://www.linkedin.com/in/pascal-tremblay-ca/)

## Overview

HMG is a hybrid multigrid preconditioner that leverages both geometric and algebraic approaches to achieve optimal convergence which was confirmed for a heat transfer problem (linear convergence in the best case scenario). The library integrates seamlessly with [PETSc](https://petsc.org/) through the PCMG (Preconditioner Multigrid) interface, enabling any PETSc Krylov solver to utilize the hybrid multigrid preconditioner.

The library does not need to modify PETSc to be used and has been interfaced with Code Aster to test with a heat transfer
problem with a complex 3D pump design.

For development and debugging purposes, the library can be used without an FEM solver in a standalone mode.

### Key Features

- **Hybrid Approach**: Combines geometric mesh coarsening with algebraic multigrid techniques
- **PETSc Integration**: Full integration with PETSc's PCMG framework as an extension (without modifying PETSc)
- **Multiple Coarsening Strategies**:
  - Maximal Independent Set (MIS) for geometric coarsening
  - Algebraic MultiGrid (AMG) methods
- **VTK**: The mesh data structure is based on VTK on which the mesh coarsening is implemented
- **Multi-language Support**: Implemented in C++, but called from PETSc (C) and external API for Code Aster
- **Advanced Features**:
  - Variable unknowns per mesh node
  - Lagrange multiplier support (experimental)
  - Performance monitoring and mesh quality analysis
  - Configurable smoothers and cycle types

## Architecture

The library implements a multigrid hierarchy with the following components:

- **Mesh Management**: Advanced unstructured grid handling with preservation of the geometry.
- **Coarsening Algorithms**: Multiple mesh coarsening strategies with quality preservation (based on PhD thesis work)
- **Prolongation Operators**: Efficient interpolation between grid levels
- **Smoothers**: Various smoothing options including custom block-Jacobi implementations
- **Performance Optimization**: Optimized data structures and memory management

## Installation

The code was compiled on SUSE Linux in 2008, but I have not recompiled it lately, so some migration would be needed.

The ExternalLibraries directory contains a copy of the libraries needed to recompile the code, but some effort is needed to recompile it. It would perhaps be simpler to update all the libraries before attempting a recompilation.

If requested, I can port it to Ubuntu 24.04, but on my spare time (thank you for your understanding).

### Prerequisites

- **CMake** (≥ 2.6): Build system
- **PETSc** (≥ 2.3.3): Parallel sparse linear algebra
- **VTK** (≥ 5.0.4): Visualization and mesh processing
- **Optional**: MED libraries for mesh I/O (debugging)

### Build Instructions
ATTENTION: needs update because I last compiled it on Suse in 2008!!!

```bash
# Clone the repository
git clone https://github.com/Pascal-ai-sim/hmg-multigrid.git
cd hmg-multigrid/HMG

# Configure with CMake
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release

# Build the library
make -j$(nproc)

# Run tests
make test

# Generate documentation
make doc
```

### CMake Configuration Options

- `HMG_MED_IO_SUPPORT`: Enable MED file I/O for debugging (default: OFF)
- `BUILD_SHARED_LIBS`: Build shared libraries (default: follows VTK setting)
- `HMG_DEBUG_WITH_VIEWER`: Enable mesh viewer for debugging (default: ON)

## Usage

### C++ Example

```cpp
#include "hmgExternalAPI.h"
#include "petsc.h"

// Initialize PETSc and create KSP solver
KSP ksp;
KSPCreate(PETSC_COMM_WORLD, &ksp);

// Create HMG context
hmgInputDataPointer hmgData;
HMGCreate(ksp, &hmgData);

// Set mesh geometry
HMGSetMeshPoints(hmgData, dim, nPoints, coordinates, pointIds);
HMGSetMeshElements(hmgData, elementType, nElements, connectivity, elementIds);

// Configure multigrid options (optional)
HMGSetMultigridOptions(hmgData, hmg, PC_MG_MULTIPLICATIVE, 
                       PC_MG_CYCLE_V, PCILU, 2, 2, 3, 1000);

// Setup the preconditioner
HMGSetup(hmgData);

// Solve your system
KSPSolve(ksp, b, x);

// Cleanup
HMGDestroy(hmgData);
KSPDestroy(&ksp);
```

### Fortran Example

```fortran
#include "hmgExternalAPI_f.h"

integer :: hmgData, ksp, ierr

! Create KSP and HMG contexts
call KSPCreate(PETSC_COMM_WORLD, ksp, ierr)
call HMGCreate(ksp, hmgData, ierr)

! Set mesh data
call HMGSetMeshPoints(hmgData, dim, npoints, coords, pointids, ierr)
call HMGSetMeshElements(hmgData, elemtype, nelems, connectivity, elemids, ierr)

! Setup and solve
call HMGSetup(hmgData, ierr)
call KSPSolve(ksp, b, x, ierr)

! Cleanup
call HMGDestroy(hmgData, ierr)
call KSPDestroy(ksp, ierr)
```

## API Reference

### Core Functions

- `HMGCreate()`: Initialize HMG context
- `HMGSetMeshPoints()`: Define mesh geometry
- `HMGSetMeshElements()`: Set element connectivity
- `HMGSetup()`: Build multigrid hierarchy
- `HMGDestroy()`: Cleanup resources

### Configuration Functions

- `HMGSetMultigridOptions()`: Configure multigrid parameters
- `HMGSetUnknownsPerNodes()`: Set variable DOF per node
- `HMGSetLagrangeDegreesOfFreedom()`: Handle Lagrange multipliers
- `HMGSetMonitor()`: Enable performance monitoring

## Directory Structure

```
HMG/
├── ExternalAPI/        # C and Fortran interface
├── Testing/            # Unit tests and examples
├── RadixSort/          # Optimized sorting algorithms
├── CMakeLists.txt      # Build configuration
├── *.h, *.cpp          # Core library implementation
└── README_HMG.html     # Legacy documentation
ExternalLibraries       # External libraries used to develop the code
HMGAster                # The interface for HMG to be called from Code Aster (under the open source GPL license by EDF R&D)
HMGTestData             # The test data for development (can be used in standalone mode without an FEM solver)

```


## Testing

The library includes comprehensive unit tests:

```bash
# Run all tests
make test

# Run specific tests
./bin/testPreconditioner
./bin/testFortranExternalAPI
```

## Performance

HMG demonstrates excellent scalability and convergence properties:

- **Optimal Complexity**: Near-optimal O(N) computational complexity
- **Robust Convergence**: Mesh-independent convergence rates
- **Memory Efficient**: Optimized data structures minimize memory usage
- **Parallel Scalability**: Efficient parallel implementation via PETSc

## Contributing

Contributions are welcome! Please feel free to submit pull requests or open issues for:

- Bug reports and fixes
- Performance improvements
- Documentation enhancements
- New features and algorithms

## License

This project is licensed under the **BSD 3-Clause License** - see the [LICENSE](LICENSE) file for details.

```
Copyright (c) 2025, Pascal Tremblay (Pascal-ai-sim: pascal.tremblay.ai@gmail.com)
```

## Citation

If you use this software in your research, please cite the software and the related publication:

```bibtex
@software{hmg_multigrid_2025,
  author = {Pascal Tremblay},
  title = {HMG: Hybrid Multigrid Library for PETSc},
  url = {https://github.com/Pascal-ai-sim/hmg-multigrid},
  year = {2025},
  license = {BSD-3-Clause}
}

@misc{tardieu_tremblay_hmg_hal,
  author = {Nicolas Tardieu, Pascal Tremblay},
  title = {HMG, un solveur multigrille hybride géométrique-algébrique},
  url = {https://hal.science/hal-01409588/document},
  note = {HAL open archive},
  institution = {Universit{\'e} Laval, GIREF},
  type = {Technical Report}
}
```

## Acknowledgments

- Original development supported by post-doctoral research at Laval University (math department)
- Built upon the robust foundation of PETSc and VTK libraries
- Special thanks to EDF R&D and Nicolas Tardieu

## Related Projects

- **HMGAster**: Interface with Code_Aster finite element software (separate licensing)
- **PETSc**: Portable, Extensible Toolkit for Scientific Computation
- **VTK**: Visualization Toolkit for data processing and visualization
