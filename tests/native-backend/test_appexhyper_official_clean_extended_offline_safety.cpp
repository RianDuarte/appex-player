#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <Windows.h>

static const char *g_SourceFile = __FILE__;

static int g_Passed = 0;
static int g_Failed = 0;

static void Test(const char *name, int condition) {
    if (condition) {
        printf("  PASS: %s\n", name);
        g_Passed++;
    } else {
        printf("  FAIL: %s\n", name);
        g_Failed++;
    }
}

static int CheckIoctlsInFile(const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) return -1;
    fseek(f, 0, SEEK_END);
    long len = ftell(f);
    fseek(f, 0, SEEK_SET);
    char *buf = (char *)malloc(len + 1);
    if (!buf) { fclose(f); return -1; }
    fread(buf, 1, len, f);
    buf[len] = 0;
    fclose(f);
    int isHeader = (strstr(path, ".h") != NULL);
    int has900 = (strstr(buf, "0x900") != NULL) || (strstr(buf, "IOCTL_APPEXHYPER_OFFICIAL_BUILD_IDENTITY") != NULL);
    int has901 = (strstr(buf, "0x901") != NULL) || (strstr(buf, "IOCTL_APPEXHYPER_OFFICIAL_PING") != NULL);
    int has902 = (strstr(buf, "0x902") != NULL) || (strstr(buf, "IOCTL_APPEXHYPER_OFFICIAL_GET_VERSION") != NULL);
    int has906 = (strstr(buf, "0x906") != NULL) || (strstr(buf, "IOCTL_APPEXHYPER_OFFICIAL_GET_STATUS") != NULL);
    int has907 = (strstr(buf, "0x907") != NULL) || (strstr(buf, "IOCTL_APPEXHYPER_OFFICIAL_GET_SAFETY_FLAGS") != NULL);
    int has908 = (strstr(buf, "0x908") != NULL) || (strstr(buf, "IOCTL_APPEXHYPER_OFFICIAL_GET_BUILD_INFO") != NULL);
    int has903 = (strstr(buf, "0x903") != NULL);
    int has905 = (strstr(buf, "0x905") != NULL);
    int has8F2 = (strstr(buf, "0x8F2") != NULL) || (strstr(buf, "0x8f2") != NULL);
    int has8F3 = (strstr(buf, "0x8F3") != NULL) || (strstr(buf, "0x8f3") != NULL);
    int has8F4 = (strstr(buf, "0x8F4") != NULL) || (strstr(buf, "0x8f4") != NULL);
    int has8F5 = (strstr(buf, "0x8F5") != NULL) || (strstr(buf, "0x8f5") != NULL);
    int hasVMXON = (strstr(buf, "VMXON") != NULL);
    int hasVMXOFF = (strstr(buf, "VMXOFF") != NULL);
    int hasVMLAUNCH = (strstr(buf, "VMLAUNCH") != NULL);
    int hasVMRESUME = (strstr(buf, "VMRESUME") != NULL);
    int hasVMPTRLD = (strstr(buf, "VMPTRLD") != NULL);
    int hasVMCLEAR = (strstr(buf, "VMCLEAR") != NULL);
    int hasVMREAD = (strstr(buf, "VMREAD") != NULL);
    int hasVMWRITE = (strstr(buf, "VMWRITE") != NULL);
    int hasHyperP = (strstr(buf, "HyperPlatform(") != NULL) || (strstr(buf, "#include \"HyperPlatform") != NULL) || (strstr(buf, "#include <HyperPlatform") != NULL);
    int hasLegacyDrv = (strstr(buf, "driver/appexhyper/driver.c") != NULL) || (strstr(buf, "driver\\appexhyper\\driver.c") != NULL);
    int hasLegacyDisp = (strstr(buf, "appex_ioctl_dispatch") != NULL);
    free(buf);
    Test("IOCTL 0x900 present", has900);
    Test("IOCTL 0x901 present", has901);
    Test("IOCTL 0x902 present", has902);
    Test("IOCTL 0x906 present", has906);
    Test("IOCTL 0x907 present", has907);
    Test("IOCTL 0x908 present", has908);
    Test("IOCTL 0x903 absent", !has903);
    Test("IOCTL 0x905 absent", !has905);
    Test("IOCTL 0x8F2 absent", !has8F2);
    Test("IOCTL 0x8F3 absent", !has8F3);
    Test("IOCTL 0x8F4 absent", !has8F4);
    Test("IOCTL 0x8F5 absent", !has8F5);
    Test("VMXON absent", !hasVMXON);
    Test("VMXOFF absent", !hasVMXOFF);
    Test("VMLAUNCH absent", !hasVMLAUNCH);
    Test("VMRESUME absent", !hasVMRESUME);
    Test("VMPTRLD absent", !hasVMPTRLD);
    Test("VMCLEAR absent", !hasVMCLEAR);
    Test("VMREAD absent", !hasVMREAD);
    Test("VMWRITE absent", !hasVMWRITE);
    Test("HyperPlatform absent", !hasHyperP);
    Test("Legacy driver.c not included", !hasLegacyDrv);
    Test("Legacy appex_ioctl_dispatch not included", !hasLegacyDisp);
    return has903 || has905 || has8F2 || has8F3 || has8F4 || has8F5 ||
           hasVMXON || hasVMLAUNCH || hasVMRESUME || hasHyperP ||
           hasLegacyDrv || hasLegacyDisp;
}

int main() {
    printf("========================================\n");
    printf("APPEXHyper Clean Extended - Offline Safety Test\n");
    printf("BOOTFAST-CORE-CLEAN-INTEGRATION-EXTENDED1\n");
    printf("========================================\n\n");

    const char *headerPath = "driver\\appexhyper_official_clean\\appexhyper_official_clean.h";
    const char *sourcePath = "driver\\appexhyper_official_clean\\appexhyper_official_clean.c";

    printf("Scanning header: %s\n", headerPath);
    printf("------------------------------------------------\n");
    int headerFail = CheckIoctlsInFile(headerPath);
    printf("\n");

    printf("Scanning source: %s\n", sourcePath);
    printf("------------------------------------------------\n");
    int sourceFail = CheckIoctlsInFile(sourcePath);
    printf("\n");

    printf("========================================\n");
    printf("Results: %d passed, %d failed\n", g_Passed, g_Failed);
    printf("========================================\n");

    return (g_Failed > 0 || headerFail || sourceFail) ? 1 : 0;
}
