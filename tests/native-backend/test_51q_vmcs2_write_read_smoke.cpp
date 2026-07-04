// test_51q_vmcs2_write_read_smoke.cpp
// 5.1Q-VMCS2: Per-CPU VMWRITE/VMREAD basic field smoke

#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <winioctl.h>
#define APPEX_DEVICE L"\\\\.\\AppexHyper"
#define IOCTL_APPEX_51Q_VMCS2_WRITE_READ_SMOKE CTL_CODE(FILE_DEVICE_UNKNOWN,0x8CD,METHOD_BUFFERED,FILE_ANY_ACCESS)
#define APPEX_51Q_VMCS2_MAGIC  0x32514356ULL
#define APPEX_51Q_VMCS2_INPUT_MAGIC 0x32494356ULL

typedef struct { UINT64 M,S,E,A,R,I,N; } INP;
typedef struct { UINT32 Mag,Sz,Ver,Au; UINT64 Rt,Rq,Ex,Fm,Wm;
    UINT64 Ga,Ie,Ar,Ra,Rn,Rr; UINT64 Ac,Em,De,En,Cn,CEm,CCm,CFm,Sc;
    UINT64 VAM,VSM,VFM,VOAM,VOSM,VOFM,VAFM;
    UINT64 CRAM,CRPM,CRVM,CRFM,CSM,CPM;
    UINT64 VWAM,VWSM,VWFM,VWIEM; UINT64 VWFc,VWAFM;
    UINT64 VRAM,VRSM,VRFM,VRIEM,VRBM,VRMM;
    UINT64 GRW,GSW,GFW,HRW,HIW; UINT64 GRR,GSR,GFR,HRR,HIR;
    UINT64 VLE,VRE,VIE;
    UINT64 CSm,CCm2,CPm,ACF,ACV,ACR,AVR,AVCR;
    UINT32 LS,LFS,FFC,Ecm,EC,Pad; UINT64 I8B;
} R;

static int g=0,b=0;
static void c(const char* n,UINT64 a,UINT64 e){if(a==e){g++;printf("  PASS:%s=%llu\n",n,a);}else{b++;printf("  FAIL:%s=%llu(exp%llu)\n",n,a,e);}}
static void z(const char* n,UINT64 a){if(a){g++;printf("  PASS:%s=%llu\n",n,a);}else{b++;printf("  FAIL:%s=0\n",n);}}

int main(int argc,char*argv[]){
    BOOL en=0; for(int i=1;i<argc;i++)if(!strcmp(argv[i],"--enable-vmwrite-smoke-once"))en=1;
    printf("=== 5.1Q-VMCS2 VMWRITE/VMREAD Smoke ===\nMode: %s\n\n",en?"ENABLED":"BLOCKED");
    HANDLE h=CreateFileW(APPEX_DEVICE,GENERIC_READ|GENERIC_WRITE,0,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
    if(h==INVALID_HANDLE_VALUE){printf("FAIL:open err=%lu\n",GetLastError());return 1;}
    INP in={0}; if(en){in.M=APPEX_51Q_VMCS2_INPUT_MAGIC;in.S=sizeof(in);in.E=1;in.A=1;in.R=1;in.I=1;in.N=1;}
    R r; memset(&r,0,sizeof(r)); DWORD ret=0;
    BOOL ok=DeviceIoControl(h,IOCTL_APPEX_51Q_VMCS2_WRITE_READ_SMOKE,&in,en?sizeof(in):0,&r,sizeof(r),&ret,NULL);
    if(!ok){printf("FAIL:IOCTL err=%lu\n",GetLastError());CloseHandle(h);return 1;}
    c("Mag",r.Mag,APPEX_51Q_VMCS2_MAGIC);c("Sz",r.Sz,sizeof(r));c("Ver",r.Ver,1);
    if(!en){c("Exe",r.Ex,0);c("VWAM",r.VWAM,0);c("VRAM",r.VRAM,0);c("VLE",r.VLE,0);c("Fm",r.Fm,0);
        printf("\nBLOCKED:%d pass %d fail\n",g,b);CloseHandle(h);return b?1:0;}
    c("Gate",r.Ga,1);c("Exe",r.Ex,1);c("Au",r.Au,0);
    z("Ac",r.Ac);z("Em",r.Em);c("De",r.De,1);
    c("En==Ac",r.En,r.Ac);c("Cn==Ac",r.Cn,r.Ac);
    UINT64 e=r.Em;
    printf("\n--- VMXON/VMCLEAR/VMPTRLD ---\n");
    c("VSM==e",r.VSM,e);c("VFM",r.VFM,0);c("CSM==e",r.CSM,e);c("CPM==e",r.CPM,e);
    printf("\n--- VMWRITE ---\n");
    c("VWAM==e",r.VWAM,e);c("VWSM==e",r.VWSM,e);c("VWFM",r.VWFM,0);
    c("VWAFM==e",r.VWAFM,e);z("VWFc",r.VWFc);
    c("GRW",r.GRW,1);c("GSW",r.GSW,1);c("GFW",r.GFW,1);c("HRW",r.HRW,1);
    printf("\n--- VMREAD/Readback ---\n");
    c("VRAM==e",r.VRAM,e);c("VRSM",r.VRSM,e);c("VRFM",r.VRFM,0);
    c("VRBM==e",r.VRBM,e);c("VRMM",r.VRMM,0);
    c("GRR",r.GRR,1);c("GSR",r.GSR,1);c("GFR",r.GFR,1);
    printf("\n--- VMXOFF ---\n");
    c("VOSM==e",r.VOSM,e);c("VOFM",r.VOFM,0);c("VAFM",r.VAFM,0);
    c("Sc==e",r.Sc,e);
    printf("\n--- Forbidden ---\n");
    c("VLE",r.VLE,0);c("VRE",r.VRE,0);c("VIE",r.VIE,0);
    printf("\n--- Cleanup ---\n");
    c("ACF",r.ACF,1);c("ACV",r.ACV,1);c("CPm==e",r.CPm,e);
    c("CFm",r.CFm,0);c("Fm",r.Fm,0);
    printf("\n=== SUM: Pass=%d Fail=%d ===\n",g,b);
    CloseHandle(h);return b?1:0;
}
