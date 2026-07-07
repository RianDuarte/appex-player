#include <stdio.h>
#include <stddef.h>
typedef struct { unsigned long long Magic; unsigned int Version; int Status; unsigned int GateAllow; unsigned int HardBlockActive; unsigned int RuntimeBlocked; unsigned int BlockedBeforeAllocation; unsigned int BlockedBeforeVmxon; unsigned int BlockedBeforeVmcs; unsigned int BlockedBeforeVmlaunch; unsigned int BlockedBeforeVmresume; unsigned int VmxonAttempted; unsigned int VmlaunchAttempted; unsigned int VmresumeAttempted; unsigned int VmcsWriteAttempted; unsigned int DriverLoadedForRuntime; unsigned int HostStackContractPresent; unsigned int Stub4ContractPresent; unsigned int TransitionContextContractPresent; unsigned int AsmContractPresent; unsigned int NoRuntimeExecuted; unsigned int NoVmEntryExecuted; unsigned int NoVmcsTouched; unsigned long long BuildMarker; } R;
int main() { R r;
printf("sizeof=%zu\n", sizeof(r));
printf("Magic=%zu\n", offsetof(R, Magic));
printf("GateAllow=%zu\n", offsetof(R, GateAllow));
printf("HardBlockActive=%zu\n", offsetof(R, HardBlockActive));
printf("RuntimeBlocked=%zu\n", offsetof(R, RuntimeBlocked));
printf("HostStack=%zu\n", offsetof(R, HostStackContractPresent));
printf("Stub4=%zu\n", offsetof(R, Stub4ContractPresent));
printf("Transition=%zu\n", offsetof(R, TransitionContextContractPresent));
printf("Asm=%zu\n", offsetof(R, AsmContractPresent));
printf("NoVmEntry=%zu\n", offsetof(R, NoVmEntryExecuted));
printf("BuildMarker=%zu\n", offsetof(R, BuildMarker));
return 0; }
