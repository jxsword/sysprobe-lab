#ifndef SYSPROBE_H
#define SYSPROBE_H

#include <stddef.h>

#if defined(_WIN32) || defined(__CYGWIN__)
    #if defined(SYSPROBE_BUILD_SHARED)
        #define SYSPROBE_API __declspec(dllexport)
    #elif defined(SYSPROBE_SHARED)
        #define SYSPROBE_API __declspec(dllimport)
    #elif defined(SYSPROBE_STATIC)
        #define SYSPROBE_API
    #else
        #define SYSPROBE_API
    #endif
#else
    #if defined(SYSPROBE_BUILD_SHARED) || defined(SYSPROBE_SHARED) || defined(SYSPROBE_STATIC)
        #define SYSPROBE_API __attribute__((visibility("default")))
    #else
        #define SYSPROBE_API
    #endif
#endif

#ifdef __cplusplus
extern "C" {
#endif

SYSPROBE_API int sysprobe_build_info(char *buf, size_t len);
SYSPROBE_API int sysprobe_cpu_model(char *buf, size_t len);

#ifdef __cplusplus
}
#endif

#endif
