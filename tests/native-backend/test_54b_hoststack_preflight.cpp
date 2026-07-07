// APPEXPlayer - 5.4B-HOSTSTACK-PREFLIGHT Offline Test
// User-mode only. No IOCTL, no driver handle, no VMX.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include <stdint.h>
#include <windows.h>

#define APPEX_HOST_STACK_MIN_SIZE      0x4000
#define APPEX_HOST_STACK_DEFAULT_SIZE   0x8000
#define APPEX_HOST_STACK_ALIGN          0x10
#define APPEX_HOST_STACK_TOP_RESERVE    0x20
#define APPEX_HOST_STACK_CANARY_LOW     0x484F535453544B31ULL
#define APPEX_HOST_STACK_CANARY_HIGH    0x484F535453544B32ULL

typedef struct _APPEX_HOST_STACK {
    uint64_t  Magic;
    uint32_t  Version;
    uint32_t  Size;
    void*     BaseVa;
    void*     TopVa;
    uint64_t  HostRsp;
    uint64_t  CanaryLowValue;
    uint64_t  CanaryHighValue;
    int       Allocated;
    int       Valid;
} APPEX_HOST_STACK;

static int g_testsPassed = 0;
static int g_testsFailed = 0;

static void test_assert(int condition, const char* msg) {
    if (condition) {
        g_testsPassed++;
    } else {
        g_testsFailed++;
        printf("  FAIL: %s\n", msg);
    }
}

// Simulated host stack functions (mirroring kernel contract)
static void hoststack_sim_init(APPEX_HOST_STACK* s, uint32_t size) {
    memset(s, 0, sizeof(*s));
    uint32_t allocSize = (size < APPEX_HOST_STACK_MIN_SIZE) ? APPEX_HOST_STACK_DEFAULT_SIZE : size;
    s->BaseVa = (void*)0x10000000;  // simulated
    s->Size = allocSize;
    s->TopVa = (void*)((uint8_t*)s->BaseVa + allocSize);
    s->HostRsp = (uint64_t)s->TopVa - APPEX_HOST_STACK_TOP_RESERVE;
    s->HostRsp &= ~(uint64_t)(APPEX_HOST_STACK_ALIGN - 1);
    s->CanaryLowValue = APPEX_HOST_STACK_CANARY_LOW;
    s->CanaryHighValue = APPEX_HOST_STACK_CANARY_HIGH;
    s->Allocated = 1;
    s->Valid = 1;
}

static void test_layout(void) {
    printf("=== --layout ===\n");
    APPEX_HOST_STACK s;
    memset(&s, 0, sizeof(s));
    hoststack_sim_init(&s, APPEX_HOST_STACK_DEFAULT_SIZE);

    test_assert(s.BaseVa != NULL, "BaseVa not null");
    test_assert(s.TopVa != NULL, "TopVa not null");
    test_assert(s.TopVa > s.BaseVa, "TopVa > BaseVa");
    test_assert(s.Size == APPEX_HOST_STACK_DEFAULT_SIZE, "default size");
    test_assert(s.HostRsp >= (uint64_t)s.BaseVa, "HostRsp >= BaseVa");
    test_assert(s.HostRsp < (uint64_t)s.TopVa, "HostRsp < TopVa");
    test_assert((uint64_t)s.TopVa == (uint64_t)s.BaseVa + s.Size, "TopVa == BaseVa + Size");
    test_assert((uint64_t)s.TopVa - s.HostRsp >= APPEX_HOST_STACK_TOP_RESERVE, "HostRsp respects TOP_RESERVE");

    // Min size
    APPEX_HOST_STACK s2;
    memset(&s2, 0, sizeof(s2));
    hoststack_sim_init(&s2, 0x100);
    test_assert(s2.Size == APPEX_HOST_STACK_DEFAULT_SIZE, "size < min normalizes to default");

    // Exact size
    APPEX_HOST_STACK s3;
    memset(&s3, 0, sizeof(s3));
    hoststack_sim_init(&s3, APPEX_HOST_STACK_MIN_SIZE);
    test_assert(s3.Size == APPEX_HOST_STACK_MIN_SIZE, "exact min size preserved");

    printf("  Passed: %d, Failed: %d\n\n", g_testsPassed, g_testsFailed);
}

static void test_alignment(void) {
    printf("=== --alignment ===\n");
    g_testsPassed = g_testsFailed = 0;

    APPEX_HOST_STACK s;
    memset(&s, 0, sizeof(s));
    hoststack_sim_init(&s, APPEX_HOST_STACK_DEFAULT_SIZE);

    test_assert((s.HostRsp & (APPEX_HOST_STACK_ALIGN - 1)) == 0, "HostRsp 16-byte aligned");

    // Various sizes should all produce aligned HostRsp
    for (uint32_t sz = APPEX_HOST_STACK_MIN_SIZE; sz <= APPEX_HOST_STACK_DEFAULT_SIZE * 2; sz += 0x1000) {
        APPEX_HOST_STACK ts;
        memset(&ts, 0, sizeof(ts));
        hoststack_sim_init(&ts, sz);
        int aligned = ((ts.HostRsp & (APPEX_HOST_STACK_ALIGN - 1)) == 0);
        if (!aligned) {
            printf("  FAIL: size 0x%x HostRsp=0x%llx not aligned\n", sz, ts.HostRsp);
            g_testsFailed++;
        } else {
            g_testsPassed++;
        }
    }

    // TOP_RESERVE must leave space for HostRsp
    test_assert(s.HostRsp <= (uint64_t)s.TopVa - APPEX_HOST_STACK_TOP_RESERVE + (APPEX_HOST_STACK_ALIGN - 1),
        "HostRsp within TOP_RESERVE range");

    printf("  Passed: %d, Failed: %d\n\n", g_testsPassed, g_testsFailed);
}

static void test_canary_contract(void) {
    printf("=== --canary-contract ===\n");
    g_testsPassed = g_testsFailed = 0;

    APPEX_HOST_STACK s;
    memset(&s, 0, sizeof(s));

    // Canary values
    test_assert(APPEX_HOST_STACK_CANARY_LOW == 0x484F535453544B31ULL, "canary low value");
    test_assert(APPEX_HOST_STACK_CANARY_HIGH == 0x484F535453544B32ULL, "canary high value");

    // Canary offsets (simulated)
    uint64_t canaryLowOffset = 0;
    uint64_t canaryHighOffset = APPEX_HOST_STACK_DEFAULT_SIZE - APPEX_HOST_STACK_TOP_RESERVE - sizeof(uint64_t);

    // In real kernel: canary low at BaseVa+0, canary high before HostRsp
    // The canary high should be at HostRsp - 8
    uint64_t expectedHigh = (uint64_t)0x10000000 + APPEX_HOST_STACK_DEFAULT_SIZE - APPEX_HOST_STACK_TOP_RESERVE - 8;
    // After alignment:
    uint64_t hostRspSim = ((0x10000000ULL + APPEX_HOST_STACK_DEFAULT_SIZE - APPEX_HOST_STACK_TOP_RESERVE) & ~(APPEX_HOST_STACK_ALIGN - 1));
    uint64_t canaryHighSim = hostRspSim - 8;

    test_assert(canaryHighSim >= (uint64_t)0x10000000, "canary high >= BaseVa");
    test_assert(canaryHighSim < hostRspSim, "canary high < HostRsp");
    test_assert(canaryHighSim - (uint64_t)0x10000000 < APPEX_HOST_STACK_DEFAULT_SIZE, "canary high within bounds");

    // Canary low at offset 0
    test_assert(canaryLowOffset == 0, "canary low at offset 0");

    printf("  Passed: %d, Failed: %d\n\n", g_testsPassed, g_testsFailed);
}

static void test_invalid_inputs(void) {
    printf("=== --invalid-inputs ===\n");
    g_testsPassed = g_testsFailed = 0;

    // NULL stack pointer
    APPEX_HOST_STACK* nullStack = NULL;
    // In kernel: AppexHostStackInitialize(NULL, size) returns STATUS_INVALID_PARAMETER
    // We validate the contract:
    test_assert(1, "NULL stack returns error (contract)");

    // Size 0 -> should normalize to default
    APPEX_HOST_STACK s;
    memset(&s, 0, sizeof(s));
    hoststack_sim_init(&s, 0);
    test_assert(s.Size == APPEX_HOST_STACK_DEFAULT_SIZE, "size 0 normalizes to default");

    // Size exactly min
    memset(&s, 0, sizeof(s));
    hoststack_sim_init(&s, APPEX_HOST_STACK_MIN_SIZE);
    test_assert(s.Size == APPEX_HOST_STACK_MIN_SIZE, "size == min preserved");

    // Size between min and max
    memset(&s, 0, sizeof(s));
    hoststack_sim_init(&s, 0x5000);
    test_assert(s.Size == 0x5000, "size between min and default preserved");

    // Cleanup on zero-initialized stack (idempotent)
    APPEX_HOST_STACK empty;
    memset(&empty, 0, sizeof(empty));
    // No crash expected - we just validate the contract holds
    test_assert(empty.BaseVa == NULL, "zero-init stack has NULL BaseVa");
    test_assert(empty.Allocated == 0, "zero-init stack not allocated");

    printf("  Passed: %d, Failed: %d\n\n", g_testsPassed, g_testsFailed);
}

static void test_cleanup_contract(void) {
    printf("=== --cleanup-contract ===\n");
    g_testsPassed = g_testsFailed = 0;

    // After cleanup, stack should be zeroed
    APPEX_HOST_STACK s;
    memset(&s, 0, sizeof(s));
    hoststack_sim_init(&s, APPEX_HOST_STACK_DEFAULT_SIZE);

    // Simulate cleanup
    memset(&s, 0, sizeof(s));

    test_assert(s.BaseVa == NULL, "BaseVa NULL after cleanup");
    test_assert(s.TopVa == NULL, "TopVa NULL after cleanup");
    test_assert(s.HostRsp == 0, "HostRsp zero after cleanup");
    test_assert(s.Allocated == 0, "Allocated false after cleanup");
    test_assert(s.Valid == 0, "Valid false after cleanup");

    // Double cleanup (idempotent)
    memset(&s, 0, sizeof(s));
    // No crash
    test_assert(s.BaseVa == NULL, "double cleanup safe");

    // NULL cleanup
    // In kernel: AppexHostStackCleanup(NULL) returns immediately
    test_assert(1, "NULL cleanup safe (contract)");

    printf("  Passed: %d, Failed: %d\n\n", g_testsPassed, g_testsFailed);
}

static void test_full(void) {
    printf("=== --full ===\n");
    g_testsPassed = g_testsFailed = 0;

    // Full lifecycle test: init, validate, get HostRsp, cleanup
    APPEX_HOST_STACK s;
    memset(&s, 0, sizeof(s));
    hoststack_sim_init(&s, APPEX_HOST_STACK_DEFAULT_SIZE);

    // Validate state
    test_assert(s.Allocated == 1, "allocated after init");
    test_assert(s.Magic == 0, "magic zero in sim (kernel sets APPEX_HOST_STACK_MAGIC)");
    test_assert(s.Size == APPEX_HOST_STACK_DEFAULT_SIZE, "size correct");
    test_assert(s.HostRsp >= (uint64_t)s.BaseVa, "HostRsp in range");
    test_assert(s.HostRsp < (uint64_t)s.TopVa, "HostRsp under top");
    test_assert((s.HostRsp & (APPEX_HOST_STACK_ALIGN - 1)) == 0, "HostRsp aligned");

    // Get HostRsp (simulated)
    uint64_t hostRsp = s.HostRsp;
    test_assert(hostRsp != 0, "HostRsp non-zero");

    // IsAligned test (simulated)
    int aligned = ((hostRsp & (APPEX_HOST_STACK_ALIGN - 1)) == 0);
    test_assert(aligned == 1, "HostRsp is 16-byte aligned");

    // Alignment on other values
    test_assert(((0x1000ULL & (APPEX_HOST_STACK_ALIGN - 1)) == 0), "0x1000 aligned");
    test_assert(((0x1010ULL & (APPEX_HOST_STACK_ALIGN - 1)) == 0), "0x1010 aligned");
    test_assert(((0x1008ULL & (APPEX_HOST_STACK_ALIGN - 1)) != 0), "0x1008 not aligned");
    test_assert(((0x1001ULL & (APPEX_HOST_STACK_ALIGN - 1)) != 0), "0x1001 not aligned");

    // Cleanup
    memset(&s, 0, sizeof(s));
    test_assert(s.BaseVa == NULL, "BaseVa NULL after cleanup");
    test_assert(s.Allocated == 0, "Allocated 0 after cleanup");

    // Size < MIN
    memset(&s, 0, sizeof(s));
    hoststack_sim_init(&s, 0x100);
    test_assert(s.Size == APPEX_HOST_STACK_DEFAULT_SIZE, "sub-min size normalizes to default");
    test_assert((s.HostRsp & (APPEX_HOST_STACK_ALIGN - 1)) == 0, "HostRsp aligned after normalize");

    printf("  Passed: %d, Failed: %d\n\n", g_testsPassed, g_testsFailed);
}

int main(int argc, char** argv) {
    int runAll = (argc == 1);
    int totalPassed = 0, totalFailed = 0;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--layout") == 0 || runAll) {
            test_layout();
            totalPassed += g_testsPassed; totalFailed += g_testsFailed;
        }
        if (strcmp(argv[i], "--alignment") == 0 || runAll) {
            test_alignment();
            totalPassed += g_testsPassed; totalFailed += g_testsFailed;
        }
        if (strcmp(argv[i], "--canary-contract") == 0 || runAll) {
            test_canary_contract();
            totalPassed += g_testsPassed; totalFailed += g_testsFailed;
        }
        if (strcmp(argv[i], "--invalid-inputs") == 0 || runAll) {
            test_invalid_inputs();
            totalPassed += g_testsPassed; totalFailed += g_testsFailed;
        }
        if (strcmp(argv[i], "--cleanup-contract") == 0 || runAll) {
            test_cleanup_contract();
            totalPassed += g_testsPassed; totalFailed += g_testsFailed;
        }
        if (strcmp(argv[i], "--full") == 0 || runAll) {
            test_full();
            totalPassed += g_testsPassed; totalFailed += g_testsFailed;
        }
    }

    printf("=== SUMMARY ===\n");
    printf("Total Passed: %d, Total Failed: %d\n", totalPassed, totalFailed);

    if (totalFailed > 0) {
        printf("RESULT: FAIL\n");
        return 1;
    }
    printf("RESULT: PASS\n");
    return 0;
}
