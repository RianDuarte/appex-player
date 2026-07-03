#define WIN32_LEAN_AND_MEAN
#include <windows.h>
typedef LONG NTSTATUS;
#include "../../driver/appexhyper/inc/appexhyper.h"
#include <cstdio>
int main() {
    printf("result=%llu\n", (unsigned long long)sizeof(APPEX_51H_FIRST_LINUX_VMLAUNCH_RESULT));
    printf("input=%llu\n", (unsigned long long)sizeof(APPEX_51H_FIRST_LINUX_VMLAUNCH_INPUT));
    return 0;
}
