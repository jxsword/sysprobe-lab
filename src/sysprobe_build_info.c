#include "sysprobe.h"
#include "sysprobe_platform.h"
#include <stdio.h>

int sysprobe_build_info(char *buf, size_t len) {
    if (!buf || len == 0) {
        return -1;
    }

    int written = snprintf(buf, len,
        "os=%s; arch=%s; bits=%s; compiler=%s",
        SYSPROBE_OS_NAME,
        SYSPROBE_ARCH_NAME,
        SYSPROBE_BITS_NAME,
        SYSPROBE_COMPILER_NAME
    );

    if (written < 0 || (size_t)written >= len) {
        buf[0] = '\0';
        return -1;
    }
    return 0;
}
