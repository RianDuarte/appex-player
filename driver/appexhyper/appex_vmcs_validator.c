// VM-entry state validator - separate compilation unit
// Prevents MSVC optimizer from eliminating stores across call boundary
#include <ntddk.h>
#include <intrin.h>
#include "inc/appex_ref_vmcs.h"
#include "inc/appex_bootfast_3b2_vmcs_plan.h"
#include "inc/appex_bootfast_3b2_runtime_result.h"
#include "inc/appex_bootfast_vmx.h"

extern UINT8 AppexRefVmread(UINT64 Field, UINT64* Value, UINT64* InstructionError);
extern volatile UINT64 g_DiagVmptrstPa;

__declspec(noinline)
VOID AppexValidateVmEntry(volatile APPEX_BOOTFAST_3B2_RUNTIME_RESULT* Res)
{
    UINT64 c0f0=__readmsr(0x486), c0f1=__readmsr(0x487);
    UINT64 c4f0=__readmsr(0x488), c4f1=__readmsr(0x489);
    UINT64 gc0=0,gc4=0,grf=0;
    UINT64 ca=0,sa=0,da=0,ea=0,ta=0,ia=0,ac=0,gl=0,il=0;
    AppexRefVmread(0x6800,&gc0,0); AppexRefVmread(0x6804,&gc4,0);
    AppexRefVmread(0x6820,&grf,0);
    AppexRefVmread(0x4816,&ca,0);  AppexRefVmread(0x4818,&sa,0);
    AppexRefVmread(0x481A,&da,0);  AppexRefVmread(0x4814,&ea,0);
    AppexRefVmread(0x4822,&ta,0);
    AppexRefVmread(0x4824,&ia,0);  AppexRefVmread(0x4826,&ac,0);
    AppexRefVmread(0x4810,&gl,0);  AppexRefVmread(0x4812,&il,0);
    UINT64 fv=0,fe=0; UINT32 fr=0;
    #define V(R,V,E) do{fr=R;fv=V;fe=E;goto F;}while(0)

    if ((gc0 & c0f0) != c0f0) V(1,gc0,c0f0);
    if ((gc0 & ~c0f1) != 0)   V(2,gc0,c0f1);
    if ((gc4 & c4f0) != c4f0) V(3,gc4,c4f0);
    if ((gc4 & ~c4f1) != 0)   V(4,gc4,c4f1);
    if ((grf & 2) == 0)        V(5,grf,2);
    if (ac != 0)               V(6,ac,0);
    if (ia != 0)               V(7,ia,0);
    if ((ca & 0x10) == 0)      V(8,ca,0x10);
    if ((ca & 0x08) == 0)      V(9,ca,0x18);
    if ((ca & 0x80) == 0)      V(10,ca,0x80);
    if ((ca & 0x60) != 0)      V(11,ca,0x00);
    if ((ca & 0x1000) && (ca & 0x4000)) V(12,ca,0);
    if (((sa>>5)&3) != ((ca>>5)&3)) V(13,sa,ca);
    if ((ta & 0x0F) != 0x0B)   V(14,ta,0x0B);
    if ((ta & 0x80) == 0)      V(15,ta,0x80);
    // DS/ES usable -> present
    { UINT32 sa2[2]={da,ea};
      for (int si=0;si<2;si++){ if (sa2[si]!=0x10000 && (sa2[si]&0x80)==0) V(20+si,sa2[si],0x80); }}
    if (gl==0||gl>0xFFFF) V(30,gl,0);
    if (il==0||il>0xFFFF) V(31,il,0);

    g_DiagVmptrstPa = 0xBABEBABECAFEBABEULL;
    return;
    F:
    g_DiagVmptrstPa = ((UINT64)fr << 56) | ((fv & 0xFFFFFF) << 32) | (fe & 0xFFFFFFFF);
    #undef V
}
