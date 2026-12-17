#include "sysprobe.h"
#include <stdio.h>

int main(void) {
    char buf[256];

    if (sysprobe_build_info(buf, sizeof(buf)) == 0) {
        printf("build_info: %s\n", buf);
    } else {
        printf("build_info: <error>\n");
    }

    if (sysprobe_cpu_model(buf, sizeof(buf)) == 0) {
        printf("cpu_model: %s\n", buf);
    } else {
        printf("cpu_model: Unknown\n");
    }

    return 0;
}
