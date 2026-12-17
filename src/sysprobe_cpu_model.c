#if defined(_WIN32) || defined(__CYGWIN__)
    #define _CRT_SECURE_NO_WARNINGS
    #include <windows.h>
#endif

#include "sysprobe.h"
#include "sysprobe_platform.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

static void sysprobe_trim(char *s) {
    if (!s) return;
    char *end = s + strlen(s) - 1;
    while (end >= s && (*end == '\n' || *end == '\r' || *end == ' ' || *end == '\t')) {
        *end-- = '\0';
    }
    char *start = s;
    while (*start == ' ' || *start == '\t') start++;
    if (start != s) memmove(s, start, strlen(start) + 1);
    char *dst = s;
    char *src = s;
    int space = 0;
    while (*src) {
        if (*src == ' ' || *src == '\t') {
            if (!space) {
                *dst++ = ' ';
                space = 1;
            }
        } else {
            *dst++ = *src;
            space = 0;
        }
        src++;
    }
    *dst = '\0';
}

#if defined(SYSPROBE_OS_WINDOWS)

#if defined(_MSC_VER)
    #include <intrin.h>
#else
    #include <cpuid.h>
#endif

#if defined(SYSPROBE_ARCH_X64) || defined(SYSPROBE_ARCH_X86)
static int sysprobe_cpuid_windows_brand(char *buf, size_t len) {
    unsigned int regs[4] = {0};
    char brand[48] = {0};

#if defined(_MSC_VER)
    __cpuid((int*)regs, 0x80000000);
    if (regs[0] < 0x80000004) return -1;
    __cpuid((int*)regs, 0x80000002);
    memcpy(brand + 0, regs, 16);
    __cpuid((int*)regs, 0x80000003);
    memcpy(brand + 16, regs, 16);
    __cpuid((int*)regs, 0x80000004);
    memcpy(brand + 32, regs, 16);
#else
    if (!__get_cpuid(0x80000000, regs, regs+1, regs+2, regs+3)) return -1;
    if (regs[0] < 0x80000004) return -1;
    __get_cpuid(0x80000002, regs, regs+1, regs+2, regs+3);
    memcpy(brand + 0, regs, 16);
    __get_cpuid(0x80000003, regs, regs+1, regs+2, regs+3);
    memcpy(brand + 16, regs, 16);
    __get_cpuid(0x80000004, regs, regs+1, regs+2, regs+3);
    memcpy(brand + 32, regs, 16);
#endif

    sysprobe_trim(brand);
    if (brand[0] == '\0') return -1;
    strncpy(buf, brand, len - 1);
    buf[len - 1] = '\0';
    return 0;
}
#endif

static int sysprobe_registry_windows(char *buf, size_t len) {
    HKEY hKey;
    DWORD type = REG_SZ;
    DWORD size = (DWORD)len;
    const char *paths[] = {
        "HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0",
        "HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\1"
    };
    for (size_t i = 0; i < sizeof(paths)/sizeof(paths[0]); i++) {
        if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, paths[i], 0, KEY_READ, &hKey) == ERROR_SUCCESS) {
            if (RegQueryValueExA(hKey, "ProcessorNameString", NULL, &type, (LPBYTE)buf, &size) == ERROR_SUCCESS) {
                RegCloseKey(hKey);
                sysprobe_trim(buf);
                if (buf[0] != '\0') return 0;
            }
            RegCloseKey(hKey);
        }
    }
    return -1;
}

int sysprobe_cpu_model(char *buf, size_t len) {
    if (!buf || len == 0) return -1;
    buf[0] = '\0';

#if defined(SYSPROBE_ARCH_X64) || defined(SYSPROBE_ARCH_X86)
    if (sysprobe_cpuid_windows_brand(buf, len) == 0) return 0;
#endif

    if (sysprobe_registry_windows(buf, len) == 0) return 0;

    strncpy(buf, "Unknown", len - 1);
    buf[len - 1] = '\0';
    return -1;
}

#elif defined(SYSPROBE_OS_LINUX)

#include <sys/utsname.h>

static int sysprobe_proc_cpuinfo(char *buf, size_t len) {
    FILE *f = fopen("/proc/cpuinfo", "r");
    if (!f) return -1;
    char line[512];
    const char *keys[] = {"model name", "Processor", "Hardware"};
    while (fgets(line, sizeof(line), f)) {
        for (size_t i = 0; i < sizeof(keys)/sizeof(keys[0]); i++) {
            if (strncmp(line, keys[i], strlen(keys[i])) == 0 && line[strlen(keys[i])] == ':') {
                char *val = line + strlen(keys[i]) + 1;
                while (*val == ' ' || *val == '\t') val++;
                strncpy(buf, val, len - 1);
                buf[len - 1] = '\0';
                fclose(f);
                sysprobe_trim(buf);
                return 0;
            }
        }
    }
    fclose(f);
    return -1;
}

static int sysprobe_uname_fallback(char *buf, size_t len) {
    struct utsname u;
    if (uname(&u) == 0) {
        strncpy(buf, u.machine, len - 1);
        buf[len - 1] = '\0';
        return 0;
    }
    return -1;
}

int sysprobe_cpu_model(char *buf, size_t len) {
    if (!buf || len == 0) return -1;
    buf[0] = '\0';

    if (sysprobe_proc_cpuinfo(buf, len) == 0) return 0;
    if (sysprobe_uname_fallback(buf, len) == 0) return 0;

    strncpy(buf, "Unknown", len - 1);
    buf[len - 1] = '\0';
    return -1;
}

#elif defined(SYSPROBE_OS_MACOS)

#include <sys/sysctl.h>

static int sysprobe_sysctl_brand(char *buf, size_t len) {
    size_t size = len;
    if (sysctlbyname("machdep.cpu.brand_string", buf, &size, NULL, 0) == 0) {
        sysprobe_trim(buf);
        if (buf[0] != '\0') return 0;
    }
    return -1;
}

static int sysprobe_sysctl_model(char *buf, size_t len) {
    size_t size = len;
    if (sysctlbyname("hw.model", buf, &size, NULL, 0) == 0) {
        sysprobe_trim(buf);
        if (buf[0] != '\0') return 0;
    }
    return -1;
}

static int sysprobe_sysctl_machine(char *buf, size_t len) {
    size_t size = len;
    if (sysctlbyname("hw.machine", buf, &size, NULL, 0) == 0) {
        sysprobe_trim(buf);
        if (buf[0] != '\0') return 0;
    }
    return -1;
}

int sysprobe_cpu_model(char *buf, size_t len) {
    if (!buf || len == 0) return -1;
    buf[0] = '\0';

    if (sysprobe_sysctl_brand(buf, len) == 0) return 0;
    if (sysprobe_sysctl_model(buf, len) == 0) return 0;
    if (sysprobe_sysctl_machine(buf, len) == 0) return 0;

    strncpy(buf, "Unknown", len - 1);
    buf[len - 1] = '\0';
    return -1;
}

#else

int sysprobe_cpu_model(char *buf, size_t len) {
    if (!buf || len == 0) return -1;
    strncpy(buf, "Unknown", len - 1);
    buf[len - 1] = '\0';
    return -1;
}

#endif

