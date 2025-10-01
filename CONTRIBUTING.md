# Contributing to HMG

Thank you for your interest in contributing to the **Hybrid Multigrid (HMG)** library! This document provides guidelines for contributing to the project.

## Development Environment

The code has not been recompiled since 2008 and would need to be update to be ported, which I can do 
upon request (in my spart time ... thank you for your understanding).

### Prerequisites

Before contributing, ensure you have the required dependencies installed:

- **CMake** (≥ 2.6): Build system
- **PETSc** (≥ 2.3.3): Parallel sparse linear algebra
- **VTK** (≥ 5.0.4): Visualization and mesh processing
- **MPI**: Parallel computing support
- **C++ Compiler**: GCC or compatible compiler
- **Fortran Compiler**: For Fortran interface development

### Development Setup

**Note**: The current build system dates from 2008 and may require modernization for current systems.

1. **Clone the repository**
   ```bash
   git clone https://github.com/Pascal-ai-sim/hmg-multigrid.git
   cd hmg-multigrid/HMG
   ```

2. **Configure the build**
   ```bash
   mkdir build && cd build
   cmake .. -DCMAKE_BUILD_TYPE=Debug
   ```

3. **Build the library**
   ```bash
   make -j$(nproc)
   ```

4. **Run tests**
   ```bash
   make test
   ```

## How to Contribute

### Reporting Issues

- Use the GitHub issue tracker to report bugs
- Include detailed information about your environment
- Provide minimal reproducible examples when possible
- Search existing issues before creating new ones

### Submitting Changes

1. **Fork the repository** on GitHub
2. **Create a feature branch** from `main`:
   ```bash
   git checkout -b feature/your-feature-name
   ```
3. **Make your changes** following the coding guidelines
4. **Add tests** for new features or bug fixes
5. **Update documentation** as needed
6. **Commit your changes** with clear, descriptive messages
7. **Push to your fork** and **submit a pull request**

### Pull Request Process

1. Ensure your code compiles without warnings
2. Run the test suite and verify all tests pass
3. Update the README.md if you change functionality
4. Add yourself to the acknowledgments if making significant contributions
5. Your pull request will be reviewed by the maintainer

## Coding Standards

### Code Style

- Follow the existing C++ coding conventions in the codebase
- Use meaningful variable and function names
- Include comprehensive comments for complex algorithms
- Maintain consistency with the existing code structure

### File Headers

All new source files must include the BSD 3-Clause license header:

```cpp
//=======================================================================
//
// BSD 3-Clause License
//
// Copyright (c) 2025, Pascal Tremblay (Pascal-ai-sim: pascal.tremblay.ai@gmail.com)
//
// [Full license text as shown in existing files]
//=======================================================================
```

### Documentation

- Use Doxygen-style comments for API documentation
- Update relevant documentation for any API changes
- Include usage examples for new features

## Testing

### Writing Tests

- Add unit tests for new functionality in the `Testing/` directory
- Follow the existing test structure and naming conventions
- Test both C++ and Fortran interfaces when applicable

### Test Categories

- **Unit Tests**: Test individual components
- **Integration Tests**: Test component interactions
- **Performance Tests**: Verify performance characteristics

## Project Structure

Understanding the project structure helps in making meaningful contributions:

```
HMG/
├── ExternalAPI/        # C and Fortran interface
├── Testing/            # Unit tests and examples
├── RadixSort/          # Optimized sorting algorithms
├── CMakeLists.txt      # Build configuration
├── *.h, *.cpp         # Core library implementation
```

## Development Focus Areas

The following areas would benefit from contributions:

1. **Modernization**: Update build system and dependencies
2. **Performance**: Optimize algorithms and data structures  
3. **Documentation**: Improve API documentation and examples
4. **Testing**: Expand test coverage
5. **Portability**: Ensure compatibility with modern systems

## Communication

- Use GitHub issues for technical discussions
- Be respectful and constructive in all interactions
- Ask questions if anything is unclear

## Recognition

Contributors who make significant contributions will be acknowledged in:
- The README.md file
- Academic citations where appropriate
- Release notes

## License

By contributing to this project, you agree that your contributions will be licensed under the same BSD 3-Clause License that covers the project.

## Contact

For questions about contributing, please:
- Open a GitHub issue for technical questions
- Contact Pascal Tremblay via [LinkedIn](https://www.linkedin.com/in/pascal-tremblay-ca/) for other inquiries

Thank you for helping improve HMG!
