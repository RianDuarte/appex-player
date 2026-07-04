// test_51q_vmcs1_clear_load_smoke.cpp
// 5.1Q-VMCS1: Per-CPU VMCS region + VMCLEAR/VMPTRLD smoke

#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <winioctl.h>

#define APPEX_DEVICE L"\\\\.\\AppexHyper"
#define IOCTL_APPEX_51Q_VMCS1_CLEAR_LOAD_SMOKE CTL_CODE(FILE_DEVICE_UNKNOWN,0x8CC,METHOD_BUFFERED,FILE_ANY_ACCESS)
#define APPEX_51Q_VMCS1_MAGIC  0x31514356ULL
#define APPEX_51Q_VMCS1_INPUT_MAGIC 0x31494356ULL

typedef struct { UINT64 M,S,E,A,R,I,N; } INP;
typedef struct _APPEX_51Q_VMCS1_RESULT {
    UINT32 Mag,Sz,Ver,Au; UINT64 Rt,Rq,Ex,Fm,Wm;
    UINT64 Ga,Ie,Ar,Ra,Rw,Rn;
    UINT64 Ac,Em,De,En,Cn,CEm,CCm,CFm,Sc;
    UINT64 VAM,VSM,VFM,VIEM,VAAVM;
    UINT64 VB,VR;
    UINT64 CRAM,CRPM,CRVM,CRFM,CRRFM,CRAMK,CRPAK,CRRWK,CRLD,CRDD;
    UINT64 CLAM,CLSM,CLFM,CLIEM;
    UINT64 CPAM,CPSM,CPFM,CPIEM;
    UINT64 VOAM,VOSM,VOFM,VOIEM,VOAVM,VAFM;
    UINT64 C4SAM,C4SSM,C4RAM,C4RSM,C4FMM,C4MM;
    UINT64 VWE,VLE,VRE,VIE;
    UINT64 CSM,CCM,CPM,ACF,ACV,ACR,AVR,AVCR;
    UINT32 LS,LFS,FFC,ECM,EC,Pad;
    UINT64 I8B1;
} R;

static int g=0,b=0;
static void c(const char* n,UINT64 a,UINT64 e){if(a==e){g++;printf("  PASS:%s=%llu\n",n,a);}else{b++;printf("  FAIL:%s=%llu(exp%llu)\n",n,a,e);}}
static void z(const char* n,UINT64 a){if(a){g++;printf("  PASS:%s=%llu\n",n,a);}else{b++;printf("  FAIL:%s=0\n",n);}}

int main(int argc,char*argv[]){
    BOOL en=0;
    for(int i=1;i<argc;i++)if(!strcmp(argv[i],"--enable-vmcs-smoke-once"))en=1;
    printf("=== 5.1Q-VMCS1 VMCLEAR/VMPTRLD Smoke ===\nMode: %s\n\n",en?"ENABLED":"BLOCKED");
    HANDLE h=CreateFileW(APPEX_DEVICE,GENERIC_READ|GENERIC_WRITE,0,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
    if(h==INVALID_HANDLE_VALUE){printf("FAIL:open err=%lu\n",GetLastError());return 1;}
    INP in={0}; if(en){in.M=APPEX_51Q_VMCS1_INPUT_MAGIC;in.S=sizeof(in);in.E=1;in.A=1;in.R=1;in.I=1;in.N=1;}
    R r; memset(&r,0,sizeof(r)); DWORD ret=0;
    BOOL ok=DeviceIoControl(h,IOCTL_APPEX_51Q_VMCS1_CLEAR_LOAD_SMOKE,&in,en?sizeof(in):0,&r,sizeof(r),&ret,NULL);
    if(!ok){printf("FAIL:IOCTL err=%lu sz=%lu\n",GetLastError(),(unsigned long)sizeof(r));CloseHandle(h);return 1;}

    c("Magic",r.Mag,APPEX_51Q_VMCS1_MAGIC); c("Sz",r.Sz,sizeof(r)); c("Ver",r.Ver,1);
    if(!en){
        c("Exe",r.Ex,0); c("CLAM",r.CLAM,0); c("CPAM",r.CPAM,0);
        c("VWE",r.VWE,0); c("VLE",r.VLE,0); c("Fm",r.Fm,0);
        printf("\nBLOCKED:%d pass %d fail\n",g,b);
        CloseHandle(h); return b?1:0;
    }

    c("Gate",r.Ga,1); c("Exe",r.Ex,1); c("Au",r.Au,0); c("Rt",r.Rt,1);
    z("Ac",r.Ac); z("Em",r.Em);
    c("De",r.De,1); c("En==Ac",r.En,r.Ac); c("Cn==Ac",r.Cn,r.Ac);

    UINT64 exp = r.Em; // ExpectedCpuMask

    printf("\n--- VMXON ---\n");
    c("VAM==exp",r.VAM,exp); c("VSM==exp",r.VSM,exp); c("VFM",r.VFM,0);

    printf("\n--- VMCS Region ---\n");
    c("CRAM==exp",r.CRAM,exp); c("CRVM==exp",r.CRVM,exp);
    c("CRFM==exp",r.CRFM,exp); c("CRAMK==exp",r.CRAMK,exp);
    c("CRPAK==exp",r.CRPAK,exp); c("CRRWK==exp",r.CRRWK,exp);
    c("CRLD",r.CRLD,0); c("CRDD",r.CRDD,0);

    printf("\n--- VMCLEAR ---\n");
    c("CLAM==exp",r.CLAM,exp); c("CLSM==exp",r.CLSM,exp); c("CLFM",r.CLFM,0);

    printf("\n--- VMPTRLD ---\n");
    c("CPAM==exp",r.CPAM,exp); c("CPSM==exp",r.CPSM,exp); c("CPFM",r.CPFM,0);

    printf("\n--- VMXOFF ---\n");
    c("VOAM==exp",r.VOAM,exp); c("VOSM==exp",r.VOSM,exp); c("VOFM",r.VOFM,0);
    c("VAFM",r.VAFM,0); c("Sc==exp",r.Sc,exp);

    printf("\n--- CR4 ---\n");
    c("C4SAM==exp",r.C4SAM,exp); c("C4SSM==exp",r.C4SSM,exp);
    c("C4FMM==exp",r.C4FMM,exp); c("C4MM",r.C4MM,0);

    printf("\n--- Forbidden ---\n");
    c("VWE",r.VWE,0); c("VLE",r.VLE,0); c("VRE",r.VRE,0); c("VIE",r.VIE,0);

    printf("\n--- Cleanup ---\n");
    c("ACF",r.ACF,1); c("ACV",r.ACV,1); c("ACR",r.ACR,1);
    c("AVR",r.AVR,1); c("AVCR",r.AVCR,1); c("CPM==exp",r.CPM,exp);
    c("CFm",r.CFm,0); c("Fm",r.Fm,0);

    printf("\n=== SUM: Pass=%d Fail=%d ===\n",g,b);
    CloseHandle(h); return b?1:0;
}
