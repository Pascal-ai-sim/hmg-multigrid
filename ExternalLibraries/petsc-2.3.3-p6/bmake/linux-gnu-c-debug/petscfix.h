#if !defined(INCLUDED_PETSCFIX_H)
#define INCLUDED_PETSCFIX_H

#if defined(__cplusplus)
extern "C" {
}
#else
#include <stddef.h> 
void *_intel_fast_memcpy(void *,const void *,size_t);
#include <stddef.h> 
void *_intel_fast_memset(void *, int, size_t);
#endif
#endif
