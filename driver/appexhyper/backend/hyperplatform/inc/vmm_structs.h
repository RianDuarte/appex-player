// Copyright (c) 2015-2022, Satoshi Tanda. All rights reserved.
// Use of this source code is governed by a MIT-style license that can be
// found in the LICENSE file.
//
// Adapted for APPEX Player HyperPlatform backend.

#pragma once

struct EptData;

struct VmControlStructure {
    union {
        ULONG32 All;
        struct {
            ULONG32 RevisionId : 31;
            ULONG32 ShadowIndicator : 1;
        } Fields;
    };
    UCHAR Data[0xFFC];
};

struct SharedProcessorData {
    volatile long reference_count;
    void* msr_bitmap;
    void* io_bitmap_a;
    void* io_bitmap_b;
};

struct ProcessorData {
    SharedProcessorData* shared_data;
    void* vmm_stack_limit;
    struct VmControlStructure* vmxon_region;
    struct VmControlStructure* vmcs_region;
    struct EptData* ept_data;
    ULONG64 GuestRip;
    ULONG64 GuestRsp;
    BOOLEAN VmxOn;
    BOOLEAN VmcsLoaded;
    BOOLEAN VmLaunched;
};

struct KtrapFrameX86 {
    ULONG DbgEbp;
    ULONG DbgEip;
    ULONG DbgArgMark;
    ULONG DbgArgPointer;
    ULONG TempSegCs;
    ULONG TempEsp;
    ULONG Dr0;
    ULONG Dr1;
    ULONG Dr2;
    ULONG Dr3;
    ULONG Dr6;
    ULONG Dr7;
    ULONG SegGs;
    ULONG SegEs;
    ULONG SegDs;
    ULONG Edx;
    ULONG Ecx;
    ULONG Eax;
    ULONG PreviousPreviousMode;
    ULONG ExceptionFrame;
    ULONG ExceptionList;
    ULONG PreviousMode;
    ULONG V86Es;
    ULONG V86Ds;
    ULONG V86Fs;
    ULONG V86Gs;
    ULONG Ebp;
    ULONG ExceptionAddress;
    ULONG PreviousEbp;
};

struct KtrapFrameX64 {
    ULONG64 DbgRbp;
    ULONG64 DbgRip;
    ULONG64 DbgArgMark;
    ULONG64 DbgArgPointer;
    ULONG64 TempSegCs;
    ULONG64 TempRsp;
    ULONG64 Dr0;
    ULONG64 Dr1;
    ULONG64 Dr2;
    ULONG64 Dr3;
    ULONG64 Dr6;
    ULONG64 Dr7;
    ULONG64 SegGs;
    ULONG64 SegEs;
    ULONG64 SegDs;
    ULONG64 Rax;
    ULONG64 Rcx;
    ULONG64 Rdx;
    ULONG64 R8;
    ULONG64 R9;
    ULONG64 R10;
    ULONG64 R11;
    ULONG64 R12;
    ULONG64 R13;
    ULONG64 R14;
    ULONG64 R15;
    ULONG64 PreviousPreviousMode;
    ULONG64 PreviousMode;
    ULONG64 Rbx;
    ULONG64 Rsi;
    ULONG64 Rdi;
    ULONG64 Ebp;
    ULONG64 ExceptionFrame;
    ULONG64 ExceptionList;
    ULONG64 PreviousMode2;
    ULONG64 V86Es;
    ULONG64 V86Ds;
    ULONG64 V86Fs;
    ULONG64 V86Gs;
    ULONG64 MachineFrame;
    ULONG64 Rbp;
    ULONG64 ExceptionAddress;
    ULONG64 PreviousRbp;
    UCHAR Padding[0x18];
};

struct MachineFrame {
    ULONG_PTR ip;
    ULONG_PTR cs;
    ULONG_PTR flags;
    ULONG_PTR sp;
    ULONG_PTR ss;
};

struct VmmInitialStack {
    struct GpRegisters {
        ULONG64 r15;
        ULONG64 r14;
        ULONG64 r13;
        ULONG64 r12;
        ULONG64 r11;
        ULONG64 r10;
        ULONG64 r9;
        ULONG64 r8;
        ULONG64 rdi;
        ULONG64 rsi;
        ULONG64 rbp;
        ULONG64 rsp_dummy;
        ULONG64 rbx;
        ULONG64 rdx;
        ULONG64 rcx;
        ULONG64 rax;
    } gp_regs;
    KtrapFrameX64 trap_frame;
    ProcessorData* processor_data;
};

struct GuestContext {
    VmmInitialStack* stack;
    VmmInitialStack::GpRegisters* gp_regs;
    ULONG_PTR ip;
    ULONG_PTR rflags;
    ULONG_PTR cr8;
    KIRQL irql;
    bool vm_continue;
};
