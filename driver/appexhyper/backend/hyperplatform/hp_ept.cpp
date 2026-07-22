// Copyright (c) 2015-2022, Satoshi Tanda. All rights reserved.
// Use of this source code is governed by a MIT-style license that can be
// found in the LICENSE file.
//
// Adapted for APPEX Player HyperPlatform backend.
// Synced with HyperPlatform upstream ept.cpp.

#include <ntddk.h>
#include <intrin.h>

#include "inc/ia32_type.h"
#include "inc/common.h"

extern "C" {
void __stdcall AsmInvept(ULONG invept_type, const void* invept_descriptor);
}

static const auto kEptpPxiShift = 39ull;
static const auto kEptpPpiShift = 30ull;
static const auto kEptpPdiShift = 21ull;
static const auto kEptpPtiShift = 12ull;
static const auto kEptpPtxMask = 0x1ffull;
static const auto kEptpNumberOfPreallocatedEntries = 50;
static const auto kEptpMemoryTypeWb = 6;

struct EptData {
    EptPointer ept_pointer;
    EptCommonEntry* ept_pml4;
    EptCommonEntry** preallocated_entries;
    volatile long preallocated_entries_count;
};

static EptData* g_EptData = nullptr;

static ULONG64 UtilPaFromVa(void* va) { return MmGetPhysicalAddress(va).QuadPart; }
static void* UtilVaFromPa(ULONG64 pa) { PHYSICAL_ADDRESS p; p.QuadPart = pa; return MmGetVirtualForPhysical(p); }
static ULONG64 UtilPaFromPfn(ULONG64 pfn) { return pfn << 12; }
static void* UtilVaFromPfn(ULONG64 pfn) { return UtilVaFromPa(UtilPaFromPfn(pfn)); }
static ULONG64 UtilPfnFromPa(ULONG64 pa) { return pa >> 12; }
static ULONG64 UtilPfnFromVa(void* va) { return UtilPfnFromPa(UtilPaFromVa(va)); }

#define PAGE_SHIFT 12

static EptCommonEntry* EptpAllocateEptEntryFromPool()
{
    auto entry = (EptCommonEntry*)ExAllocatePoolZero(NonPagedPool, PAGE_SIZE, 'PpyH');
    if (entry) RtlZeroMemory(entry, PAGE_SIZE);
    return entry;
}

static EptCommonEntry* EptpAllocateEptEntryFromPreAllocated(EptData* ept_data)
{
    const auto count = InterlockedIncrement(&ept_data->preallocated_entries_count);
    if (count > kEptpNumberOfPreallocatedEntries) {
        KeBugCheckEx(UNEXPECTED_KERNEL_MODE_TRAP, 0, count, (ULONG_PTR)ept_data, 0);
    }
    return ept_data->preallocated_entries[count - 1];
}

static EptCommonEntry* EptpAllocateEptEntry(EptData* ept_data)
{
    if (ept_data) return EptpAllocateEptEntryFromPreAllocated(ept_data);
    return EptpAllocateEptEntryFromPool();
}

static void EptpInitTableEntry(EptCommonEntry* entry, ULONG table_level, ULONG64 physical_address)
{
    entry->Fields.read_access = 1;
    entry->Fields.write_access = 1;
    entry->Fields.execute_access = 1;
    entry->Fields.physical_address = UtilPfnFromPa(physical_address);
    if (table_level == 1) {
        entry->Fields.memory_type = kEptpMemoryTypeWb;
    }
}

static ULONG64 EptpAddressToPxeIndex(ULONG64 pa) { return (pa >> kEptpPxiShift) & kEptpPtxMask; }
static ULONG64 EptpAddressToPpeIndex(ULONG64 pa) { return (pa >> kEptpPpiShift) & kEptpPtxMask; }
static ULONG64 EptpAddressToPdeIndex(ULONG64 pa) { return (pa >> kEptpPdiShift) & kEptpPtxMask; }
static ULONG64 EptpAddressToPteIndex(ULONG64 pa) { return (pa >> kEptpPtiShift) & kEptpPtxMask; }

static EptCommonEntry* EptpConstructTables(EptCommonEntry* table, ULONG table_level,
    ULONG64 physical_address, EptData* ept_data)
{
    switch (table_level) {
    case 4: {
        auto& entry = table[EptpAddressToPxeIndex(physical_address)];
        if (!entry.All) {
            auto pdpt = EptpAllocateEptEntry(ept_data);
            if (!pdpt) return nullptr;
            EptpInitTableEntry(&entry, table_level, UtilPaFromVa(pdpt));
        }
        return EptpConstructTables(
            (EptCommonEntry*)UtilVaFromPfn(entry.Fields.physical_address),
            table_level - 1, physical_address, ept_data);
    }
    case 3: {
        auto& entry = table[EptpAddressToPpeIndex(physical_address)];
        if (!entry.All) {
            auto pdt = EptpAllocateEptEntry(ept_data);
            if (!pdt) return nullptr;
            EptpInitTableEntry(&entry, table_level, UtilPaFromVa(pdt));
        }
        return EptpConstructTables(
            (EptCommonEntry*)UtilVaFromPfn(entry.Fields.physical_address),
            table_level - 1, physical_address, ept_data);
    }
    case 2: {
        auto& entry = table[EptpAddressToPdeIndex(physical_address)];
        if (!entry.All) {
            auto pt = EptpAllocateEptEntry(ept_data);
            if (!pt) return nullptr;
            EptpInitTableEntry(&entry, table_level, UtilPaFromVa(pt));
        }
        return EptpConstructTables(
            (EptCommonEntry*)UtilVaFromPfn(entry.Fields.physical_address),
            table_level - 1, physical_address, ept_data);
    }
    case 1: {
        auto& entry = table[EptpAddressToPteIndex(physical_address)];
        EptpInitTableEntry(&entry, table_level, physical_address);
        return &entry;
    }
    default: return nullptr;
    }
}

static void EptpDestructTables(EptCommonEntry* table, ULONG table_level)
{
    for (auto i = 0ul; i < 512; ++i) {
        const auto entry = table[i];
        if (entry.Fields.physical_address) {
            auto sub_table = (EptCommonEntry*)UtilVaFromPfn(entry.Fields.physical_address);
            switch (table_level) {
            case 4:
            case 3:
                EptpDestructTables(sub_table, table_level - 1);
                break;
            case 2:
                ExFreePool(sub_table);
                break;
            }
        }
    }
    ExFreePool(table);
}

static EptCommonEntry* EptpGetEptPtEntry(EptCommonEntry* table, ULONG table_level, ULONG64 physical_address)
{
    if (!table) return nullptr;
    switch (table_level) {
    case 4: {
        auto& entry = table[EptpAddressToPxeIndex(physical_address)];
        if (!entry.All) return nullptr;
        return EptpGetEptPtEntry(
            (EptCommonEntry*)UtilVaFromPfn(entry.Fields.physical_address),
            table_level - 1, physical_address);
    }
    case 3: {
        auto& entry = table[EptpAddressToPpeIndex(physical_address)];
        if (!entry.All) return nullptr;
        return EptpGetEptPtEntry(
            (EptCommonEntry*)UtilVaFromPfn(entry.Fields.physical_address),
            table_level - 1, physical_address);
    }
    case 2: {
        auto& entry = table[EptpAddressToPdeIndex(physical_address)];
        if (!entry.All) return nullptr;
        return EptpGetEptPtEntry(
            (EptCommonEntry*)UtilVaFromPfn(entry.Fields.physical_address),
            table_level - 1, physical_address);
    }
    case 1: {
        return &table[EptpAddressToPteIndex(physical_address)];
    }
    default: return nullptr;
    }
}

extern "C" NTSTATUS HpEptInit(ULONG64 maxPhysicalAddress)
{
    if (g_EptData) return STATUS_SUCCESS;

    auto ept_data = (EptData*)ExAllocatePoolZero(NonPagedPool, sizeof(EptData), 'PpyH');
    if (!ept_data) return STATUS_INSUFFICIENT_RESOURCES;
    RtlZeroMemory(ept_data, sizeof(EptData));

    auto ept_pml4 = (EptCommonEntry*)ExAllocatePoolZero(NonPagedPool, PAGE_SIZE, 'PpyH');
    if (!ept_pml4) { ExFreePool(ept_data); return STATUS_INSUFFICIENT_RESOURCES; }
    RtlZeroMemory(ept_pml4, PAGE_SIZE);

    ept_data->ept_pointer.All = 0;
    ept_data->ept_pointer.Fields.memory_type = kEptpMemoryTypeWb;
    ept_data->ept_pointer.Fields.page_walk_length_minus_1 = 3;
    ept_data->ept_pointer.Fields.enable_access_dirty_flags = 1;
    ept_data->ept_pointer.Fields.physical_address = UtilPfnFromPa(UtilPaFromVa(ept_pml4));

    // Map from 0 to maxPhysicalAddress (limited to 4GB for boot)
    ULONG64 limit = (maxPhysicalAddress > 0 && maxPhysicalAddress < 0x100000000ull)
        ? maxPhysicalAddress : 0x100000000ull;
    for (ULONG64 addr = 0; addr < limit; addr += PAGE_SIZE) {
        if (!EptpConstructTables(ept_pml4, 4, addr, nullptr)) {
            EptpDestructTables(ept_pml4, 4);
            ExFreePool(ept_data);
            return STATUS_UNSUCCESSFUL;
        }
    }

    // APIC base
    ULONG64 apicBase = __readmsr(0x1B) & ~0xFFFull;
    if (apicBase < limit && apicBase > 0) {
        if (!EptpConstructTables(ept_pml4, 4, apicBase, nullptr)) {
            EptpDestructTables(ept_pml4, 4);
            ExFreePool(ept_data);
            return STATUS_UNSUCCESSFUL;
        }
    }

    // Pre-allocate entries
    ept_data->preallocated_entries = (EptCommonEntry**)ExAllocatePoolZero(
        NonPagedPool, sizeof(EptCommonEntry*) * kEptpNumberOfPreallocatedEntries, 'PpyH');
    if (!ept_data->preallocated_entries) {
        EptpDestructTables(ept_pml4, 4);
        ExFreePool(ept_data);
        return STATUS_INSUFFICIENT_RESOURCES;
    }
    RtlZeroMemory(ept_data->preallocated_entries, sizeof(EptCommonEntry*) * kEptpNumberOfPreallocatedEntries);

    for (auto i = 0ul; i < kEptpNumberOfPreallocatedEntries; ++i) {
        auto entry = EptpAllocateEptEntry(nullptr);
        if (!entry) {
            for (auto j = 0ul; j < i; ++j) ExFreePool(ept_data->preallocated_entries[j]);
            ExFreePool(ept_data->preallocated_entries);
            EptpDestructTables(ept_pml4, 4);
            ExFreePool(ept_data);
            return STATUS_INSUFFICIENT_RESOURCES;
        }
        ept_data->preallocated_entries[i] = entry;
    }

    ept_data->ept_pml4 = ept_pml4;
    ept_data->preallocated_entries_count = 0;
    g_EptData = ept_data;

    return STATUS_SUCCESS;
}

extern "C" ULONG64 HpEptGetPointer()
{
    if (!g_EptData) return 0;
    return g_EptData->ept_pointer.All;
}

extern "C" NTSTATUS HpEptActivate()
{
    if (!g_EptData) return STATUS_INVALID_DEVICE_STATE;

    __vmx_vmwrite(0x0000201A, g_EptData->ept_pointer.All);

    size_t secCtl = 0;
    __vmx_vmread(0x0000401E, &secCtl);
    secCtl |= (1 << 1);
    __vmx_vmwrite(0x0000401E, secCtl);

    InvEptDescriptor desc = {};
    desc.eptp = 0;
    AsmInvept(1, &desc);

    return STATUS_SUCCESS;
}

extern "C" VOID HpEptTerminate()
{
    if (!g_EptData) return;

    EptpDestructTables(g_EptData->ept_pml4, 4);
    for (auto i = 0ul; i < kEptpNumberOfPreallocatedEntries; ++i) {
        if (g_EptData->preallocated_entries[i]) {
            ExFreePool(g_EptData->preallocated_entries[i]);
        }
    }
    ExFreePool(g_EptData->preallocated_entries);
    ExFreePool(g_EptData);
    g_EptData = nullptr;
}

extern "C" NTSTATUS HpEptHandleViolation(ULONG64 faultPa)
{
    if (!g_EptData) return STATUS_INVALID_DEVICE_STATE;

    if (!EptpConstructTables(g_EptData->ept_pml4, 4, faultPa, g_EptData)) {
        return STATUS_UNSUCCESSFUL;
    }

    InvEptDescriptor desc = {};
    desc.eptp = 0;
    AsmInvept(1, &desc);

    return STATUS_SUCCESS;
}
