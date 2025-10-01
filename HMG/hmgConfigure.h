#ifndef __hmgConfigure_h
#define __hmgConfigure_h

//Define the version number for the HMG library
#define HMG_VERSION_MAJOR 
#define HMG_VERSION_MINOR 

// Define hmg_SHARED if the library was built shared.
#if 0
# define HMG_SHARED
#endif

// Disable warning caused from static VTK and shared HMG.
#if defined(_MSC_VER) && defined(HMG_SHARED)
# pragma warning (disable: 4275) /* non-DLL-interface base class used */
#endif

// Setup export/import macro for DLL.  The symbol
// "HMG_EXPORTS" is defined by CMake when building source
// files for a shared library named "HMG".  For these
// sources we should export if building a shared library.  For other
// sources we should import if using a shared library.
// MODIFIED TO USE HMG_EXPORT RATHER THEN VTK_hmg_EXPORT
//
#if defined(_WIN32) && defined(HMG_SHARED)
#if defined(HMG_EXPORT)
#define HMG_EXPORT __declspec(dllexport)
#else
#define HMG_EXPORT __declspec(dllimport)
#endif
#else
#define HMG_EXPORT
#endif

#endif

