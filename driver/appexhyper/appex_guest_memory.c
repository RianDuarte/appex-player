// APPEXPlayer - Guest Memory Model
// AEHD-inspired static guest memory slot model.
// Reimplemented: no AEHD source code compiled; design adapted from
// analysis of kvm_memory_slot, kvm_userspace_memory_region,
// and kvm_memslots in third_party/android-emulator-hypervisor-driver/

#include <ntddk.h>
#include "inc/appex_guest_memory.h"

#define TOTAL_SLOTS 3

static const APPEX_GUEST_MEMORY_SLOT_DESCRIPTOR g_GuestMemorySlots[TOTAL_SLOTS] = {
    {
        .SlotId = 0,
        .GuestPhysicalBase = 0x00000000ULL,
        .Size = 0x00100000ULL,
        .Flags = APPEX_GUEST_MEMORY_SLOT_FLAG_READ |
                 APPEX_GUEST_MEMORY_SLOT_FLAG_WRITE |
                 APPEX_GUEST_MEMORY_SLOT_FLAG_ENABLED,
        .PageCount = 0x100,
        .Aligned = TRUE,
        .Description = "Low memory placeholder (1MB)"
    },
    {
        .SlotId = 1,
        .GuestPhysicalBase = 0x00100000ULL,
        .Size = 0x00800000ULL,
        .Flags = APPEX_GUEST_MEMORY_SLOT_FLAG_READ |
                 APPEX_GUEST_MEMORY_SLOT_FLAG_WRITE |
                 APPEX_GUEST_MEMORY_SLOT_FLAG_EXECUTE |
                 APPEX_GUEST_MEMORY_SLOT_FLAG_ENABLED,
        .PageCount = 0x800,
        .Aligned = TRUE,
        .Description = "Guest code/test region (8MB)"
    },
    {
        .SlotId = 2,
        .GuestPhysicalBase = 0x80000000ULL,
        .Size = 0x40000000ULL,
        .Flags = APPEX_GUEST_MEMORY_SLOT_FLAG_READ |
                 APPEX_GUEST_MEMORY_SLOT_FLAG_WRITE |
                 APPEX_GUEST_MEMORY_SLOT_FLAG_ENABLED |
                 APPEX_GUEST_MEMORY_SLOT_FLAG_DIRTY_LOG,
        .PageCount = 0x40000,
        .Aligned = TRUE,
        .Description = "Future Android RAM placeholder (1GB)"
    }
};

UINT32 AppexGetGuestMemorySlotCount(void)
{
    return TOTAL_SLOTS;
}

UINT32 AppexGetGuestMemorySlotCapacity(void)
{
    return APPEX_MAX_GUEST_MEMORY_SLOTS;
}

UINT64 AppexGetTotalPlannedGuestMemory(void)
{
    UINT64 total = 0;
    for (UINT32 i = 0; i < TOTAL_SLOTS; i++) {
        total += g_GuestMemorySlots[i].Size;
    }
    return total;
}

BOOLEAN AppexGuestMemoryModelReady(void)
{
    return TRUE;
}
