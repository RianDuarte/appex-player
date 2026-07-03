#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstdio>
typedef LONG NTSTATUS;
#include "../../driver/appexhyper/inc/appexhyper.h"
#include <stddef.h>
int main() {
    printf("result=%llu\n", (unsigned long long)sizeof(APPEX_51H_FIRST_LINUX_VMLAUNCH_RESULT));
    printf("input=%llu\n", (unsigned long long)sizeof(APPEX_51H_FIRST_LINUX_VMLAUNCH_INPUT));
    printf("offset GuestStateReadyForVmEntry=%llu\n", (unsigned long long)offsetof(APPEX_51H_FIRST_LINUX_VMLAUNCH_RESULT, GuestStateReadyForVmEntry));
    printf("offset PreflightBlocked=%llu\n", (unsigned long long)offsetof(APPEX_51H_FIRST_LINUX_VMLAUNCH_RESULT, PreflightBlocked));
    printf("offset SmallPreflightEnabled=%llu\n", (unsigned long long)offsetof(APPEX_51H_FIRST_LINUX_VMLAUNCH_RESULT, SmallPreflightEnabled));
    printf("offset PoolAllocTag=%llu\n", (unsigned long long)offsetof(APPEX_51H_FIRST_LINUX_VMLAUNCH_RESULT, PoolAllocTag));
    printf("offset TEST_SYNTAX_ERROR_HERE=%llu\n", (unsigned long long)offsetof(APPEX_51H_FIRST_LINUX_VMLAUNCH_RESULT, TEST_SYNTAX_ERROR_HERE));
    return 0;
}
