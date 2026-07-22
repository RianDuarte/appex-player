// VM-execution control consistency validator
// Intel SDM Volume 3C Sections 26.2.1.1 through 26.2.1.5
// Writes to volatile g_DiagVmptrstPa (never optimized away)
#include <ntddk.h>
#include <intrin.h>
#include "inc/appex_ref_vmcs.h"
#include "inc/appex_bootfast_3b2_runtime_result.h"

extern UINT8 AppexRefVmread(UINT64 Field, UINT64* Value, UINT64* InstructionError);
extern volatile UINT64 g_DiagVmptrstPa;

__declspec(noinline)
VOID AppexValidateVmxConsistency(volatile APPEX_BOOTFAST_3B2_RUNTIME_RESULT* Res)
{
    UINT64 pinV=0,proV=0,secV=0,exV=0,enV=0;
    AppexRefVmread(0x4000,&pinV,0); AppexRefVmread(0x4002,&proV,0);
    AppexRefVmread(0x401E,&secV,0); AppexRefVmread(0x400C,&exV,0);
    AppexRefVmread(0x4012,&enV,0);
    UINT32 pin=(UINT32)pinV,pro=(UINT32)proV,sec=(UINT32)secV;
    UINT32 ex=(UINT32)exV,en=(UINT32)enV;
    UINT32 fr=0; UINT64 fv=0,fe=0;
    #define F(R,V,E) do{fr=R;fv=V;fe=E;goto FL;}while(0)

    if(pin&(1<<7))F(1,pin,0);
    if(pin&(1<<6))F(2,pin,0);
    if(pro&(1<<25))F(10,pro,0);
    if(pro&(1<<24))F(11,pro,0);
    if(pro&(1<<28))F(12,pro,0);
    if(pro&(1<<21))F(13,pro,0);
    if(pro&(1UL<<31)){
        if(sec&(1<<1))F(30,sec,0);
        if((sec&(1<<1))==0){
            if(sec&(1<<0))F(31,sec,0);
            if(sec&(1<<4))F(32,sec,0);
            if(sec&(1<<5))F(33,sec,0);
            if(sec&(1<<7))F(34,sec,0);
            if(sec&(1<<8))F(35,sec,0);
            if(sec&(1<<9))F(36,sec,0);
            if(sec&(1<<17))F(37,sec,0);
            if(sec&(1<<22))F(38,sec,0);
        }
        if(sec&(1<<12)&&(sec&(1<<1))==0)F(39,sec,0);
        if(sec&(1<<20))F(40,sec,0);
        if(sec&(1<<13)&&(sec&(1<<1))==0)F(70,sec,0);
        if(sec&(1<<14))F(71,sec,0);
    }
    if(ex&(1<<12))F(50,ex,0);
    if(ex&(1<<18))F(51,ex,0);
    if(ex&(1<<19))F(52,ex,0);
    if(ex&(1<<20))F(53,ex,0);
    if(ex&(1<<21))F(54,ex,0);
    if(en&(1<<2))F(60,en,0);
    if(en&(1<<13))F(61,en,0);
    if(en&(1<<14))F(62,en,0);
    if(en&(1<<15))F(63,en,0);
    if(en&(1<<16))F(64,en,0);

    g_DiagVmptrstPa = 0xCAFECAFECAFECAFEULL;
    return;
FL:
    g_DiagVmptrstPa = ((UINT64)fr<<56)|((fv&0xFFFFFF)<<32)|(fe&0xFFFFFFFF);
    #undef F
}
