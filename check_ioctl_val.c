#include <windows.h>
#include <stdio.h>
#include "shared/appexhyper/appexhyper_contract.h"
#include "driver/appexhyper/inc/appexhyper.h"

int main() {
    printf("=== From contract (user-mode) ===\n");
    printf("APPEXHYPER_IOCTL_FUNC_VMCS_AUDIT_ONCE = 0x%X\n", APPEXHYPER_IOCTL_FUNC_VMCS_AUDIT_ONCE);
    printf("IOCTL_APPEXHYPER_VMCS_AUDIT_ONCE      = 0x%08lX (%lu)\n",
           (unsigned long)IOCTL_APPEXHYPER_VMCS_AUDIT_ONCE,
           (unsigned long)IOCTL_APPEXHYPER_VMCS_AUDIT_ONCE);
    return 0;
}
