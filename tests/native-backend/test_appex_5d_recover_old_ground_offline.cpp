#include <cstdio>
#include <cstring>
#include <string>

// Check that 0x8F3 and 0x8F5 remain blocked
static bool
RunBlockedTokensCheck()
{
    const char* paths[] = {
        "..\\..\\driver\\appexhyper\\appex_5a_vmxonoff.c",
        "..\\..\\driver\\appexhyper\\appex_5b_vmxon_state.c",
        "..\\..\\driver\\appexhyper\\appex_5c_vmxon_controls.c",
        "..\\..\\driver\\appexhyper\\inc\\appex_5a_vmxonoff.h",
        "..\\..\\driver\\appexhyper\\inc\\appex_5b_vmxon_state.h",
        "..\\..\\driver\\appexhyper\\inc\\appex_5c_vmxon_controls.h"
    };
    const char* forbidden[] = {"0x8F3", "0x8F5"};
    std::string text;
    bool allLoaded = true;
    for (const char* p : paths) {
        FILE* f = nullptr;
        if (fopen_s(&f, p, "rb") != 0 || !f) { allLoaded = false; continue; }
        char buf[4096];
        while (true) { size_t n = fread(buf,1,sizeof(buf),f); if(n>0) text.append(buf,n); if(n<sizeof(buf)) break; }
        fclose(f);
    }
    bool pass = allLoaded;
    for (const char* t : forbidden) {
        if (text.find(t) != std::string::npos) { pass = false; }
    }
    std::printf("BLOCKED_TOKENS: loaded=%d pass=%d\n", allLoaded?1:0, pass?1:0);
    return pass;
}

// Check that 5E plan exists
static bool
Run5ePlanCheck()
{
    FILE* f = nullptr;
    bool exists = (fopen_s(&f, "..\\..\\docs\\bootfast\\BOOTFAST-5E-vmcs-region-allocation-plan.md", "rb") == 0 && f != nullptr);
    if (f) fclose(f);
    std::printf("5E_PLAN: exists=%d\n", exists?1:0);
    return exists;
}

static bool
RunFullCheck()
{
    bool pass = true;
    pass = RunBlockedTokensCheck() && pass;
    pass = Run5ePlanCheck() && pass;
    return pass;
}

int
main()
{
    bool pass = RunFullCheck();
    std::printf("%s\n", pass ? "PASS" : "FAIL");
    return pass ? 0 : 1;
}
