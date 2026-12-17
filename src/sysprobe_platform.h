#ifndef SYSPROBE_PLATFORM_H
#define SYSPROBE_PLATFORM_H

#if defined(__APPLE__) && defined(__MACH__)
    #define SYSPROBE_OS_MACOS 1
    #define SYSPROBE_OS_NAME "macos"
#elif defined(__linux__)
    #define SYSPROBE_OS_LINUX 1
    #define SYSPROBE_OS_NAME "linux"
#elif defined(_WIN32)
    #define SYSPROBE_OS_WINDOWS 1
    #define SYSPROBE_OS_NAME "windows"
#else
    #error "Unsupported OS"
#endif

#if defined(_M_X64) || defined(__x86_64__) || defined(__amd64__)
    #define SYSPROBE_ARCH_X64 1
    #define SYSPROBE_ARCH_NAME "x64"
    #define SYSPROBE_BITS 64
#elif defined(_M_ARM64) || defined(__aarch64__) || defined(_M_ARM64EC)
    #define SYSPROBE_ARCH_ARM64 1
    #define SYSPROBE_ARCH_NAME "arm64"
    #define SYSPROBE_BITS 64
#elif defined(_M_IX86) || defined(__i386__) || defined(__i686__)
    #define SYSPROBE_ARCH_X86 1
    #define SYSPROBE_ARCH_NAME "x86"
    #define SYSPROBE_BITS 32
#elif defined(_M_ARM) || defined(__arm__)
    #define SYSPROBE_ARCH_ARM 1
    #define SYSPROBE_ARCH_NAME "arm"
    #define SYSPROBE_BITS 32
#else
    #error "Unsupported architecture"
#endif

#if SYSPROBE_BITS == 64
    #define SYSPROBE_BITS_NAME "64"
#else
    #define SYSPROBE_BITS_NAME "32"
#endif

#if defined(_MSC_VER)
    #define SYSPROBE_COMPILER_MSVC 1
    #define SYSPROBE_COMPILER_NAME "msvc"
#elif defined(__clang__)
    #define SYSPROBE_COMPILER_CLANG 1
    #define SYSPROBE_COMPILER_NAME "clang"
#elif defined(__GNUC__)
    #define SYSPROBE_COMPILER_GCC 1
    #define SYSPROBE_COMPILER_NAME "gcc"
#else
    #define SYSPROBE_COMPILER_UNKNOWN 1
    #define SYSPROBE_COMPILER_NAME "unknown"
#endif

#if (defined(SYSPROBE_ARCH_X64) || defined(SYSPROBE_ARCH_ARM64)) && SYSPROBE_BITS != 64
    #error "64-bit architecture must have 64-bit pointer size"
#endif
#if (defined(SYSPROBE_ARCH_X86) || defined(SYSPROBE_ARCH_ARM)) && SYSPROBE_BITS != 32
    #error "32-bit architecture must have 32-bit pointer size"
#endif

#endif
