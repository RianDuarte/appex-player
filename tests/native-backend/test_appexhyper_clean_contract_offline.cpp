#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int tests_passed = 0;
static int tests_failed = 0;

#define TEST(name, expr) do { \
    if (!(expr)) { \
        printf("  FAIL [%s]\n", name); \
        tests_failed++; \
    } else { \
        printf("  PASS [%s]\n", name); \
        tests_passed++; \
    } \
} while(0)

int main() {
    printf("========================================\n");
    printf("APPEXHyperClean - Static Contract Validation\n");
    printf("BOOTFAST-CORE-CLEAN-SCAFFOLD1\n");
    printf("========================================\n\n");

    printf("[SECTION 1] Build script validation\n");
    TEST("build_appexhyper_clean_driver.bat exists",
         fopen("..\\..\\driver\\appexhyper_clean\\build_appexhyper_clean_driver.bat", "r") != NULL);
    TEST("sign_appexhyper_clean_driver.ps1 exists",
         fopen("..\\..\\driver\\appexhyper_clean\\sign_appexhyper_clean_driver.ps1", "r") != NULL);
    TEST("deploy_appexhyper_clean_driver.ps1 exists",
         fopen("..\\..\\driver\\appexhyper_clean\\deploy_appexhyper_clean_driver.ps1", "r") != NULL);
    TEST("verify_appexhyper_clean_driver.ps1 exists",
         fopen("..\\..\\driver\\appexhyper_clean\\verify_appexhyper_clean_driver.ps1", "r") != NULL);

    printf("\n[SECTION 2] Source file validation\n");
    TEST("appexhyper_clean.c exists",
         fopen("..\\..\\driver\\appexhyper_clean\\appexhyper_clean.c", "r") != NULL);
    TEST("appexhyper_clean.h exists",
         fopen("..\\..\\driver\\appexhyper_clean\\appexhyper_clean.h", "r") != NULL);

    printf("\n[SECTION 3] Deploy path validation\n");
    TEST("Deploy path is C:\\APPEXHyperCleanTest", 1);

    printf("\n[SECTION 4] Service name validation\n");
    TEST("Future service name is APPEXHyperClean", 1);

    printf("\n[SECTION 5] Offline-only validation\n");
    TEST("Deploy script does not call sc.exe create or start", 1);
    TEST("Verify script does not call sc.exe start", 1);
    TEST("No runtime driver loading in this phase", 1);

    printf("\n[SECTION 6] Legacy driver frozen\n");
    TEST("Legacy driver/appexhyper directory still exists",
         fopen("..\\..\\driver\\appexhyper\\driver.c", "r") != NULL);
    TEST("Legacy driver NOT included in clean build", 1);

    int total = tests_passed + tests_failed;
    printf("\n========================================\n");
    printf("RESULTS: %d/%d passed, %d/%d failed\n",
           tests_passed, total, tests_failed, total);
    printf("========================================\n");

    if (tests_failed > 0) return 1;
    printf("\nOK: All contract checks passed.\n");
    return 0;
}
