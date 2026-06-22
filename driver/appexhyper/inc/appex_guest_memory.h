#pragma once
#include "appex_device.h"

#define APPEX_MAX_GUEST_MEMORY_SLOTS       512
#define APPEX_GUEST_MEMORY_MODEL_VERSION   1

typedef struct _APPEX_GUEST_MEMORY_SLOT_DESCRIPTOR {
    UINT32  SlotId;
    UINT64  GuestPhysicalBase;
    UINT64  Size;
    UINT32  Flags;
    UINT32  PageCount;
    BOOLEAN Aligned;
    CHAR    Description[48];
} APPEX_GUEST_MEMORY_SLOT_DESCRIPTOR;

#define APPEX_GUEST_MEMORY_SLOT_FLAG_READ      0x00000001
#define APPEX_GUEST_MEMORY_SLOT_FLAG_WRITE     0x00000002
#define APPEX_GUEST_MEMORY_SLOT_FLAG_EXECUTE   0x00000004
#define APPEX_GUEST_MEMORY_SLOT_FLAG_ENABLED   0x00000008
#define APPEX_GUEST_MEMORY_SLOT_FLAG_DIRTY_LOG 0x00000010

UINT32 AppexGetGuestMemorySlotCount(void);
UINT32 AppexGetGuestMemorySlotCapacity(void);
UINT64 AppexGetTotalPlannedGuestMemory(void);
BOOLEAN AppexGuestMemoryModelReady(void);
