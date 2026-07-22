// Copyright (c) 2015-2022, Satoshi Tanda. All rights reserved.
// Use of this source code is governed by a MIT-style license that can be
// found in the LICENSE file.

#pragma once

extern "C" {

bool __stdcall AsmInitializeVm(
    void (*vm_initialization_routine)(ULONG_PTR, ULONG_PTR, void*),
    void* context);

void __stdcall AsmVmmEntryPoint();

unsigned char __stdcall AsmInvept(
    unsigned long invept_type,
    const void* invept_descriptor);

unsigned char __stdcall AsmInvvpid(
    unsigned long invvpid_type,
    const void* invvpid_descriptor);

void __stdcall AsmInvalidateInternalCaches();

unsigned short __stdcall AsmReadCS();
unsigned short __stdcall AsmReadSS();
unsigned short __stdcall AsmReadDS();
unsigned short __stdcall AsmReadES();
unsigned short __stdcall AsmReadFS();
unsigned short __stdcall AsmReadGS();
unsigned short __stdcall AsmReadLDTR();
unsigned short __stdcall AsmReadTR();
void __stdcall AsmWriteCR2(ULONG_PTR cr2_value);
void __stdcall AsmReadGdtr(void* gdtr);
void __stdcall AsmReadIdtr(void* idtr);

unsigned char __stdcall AsmVmxCall(
    ULONG_PTR hypercall_number,
    void* context);

void __stdcall AsmWriteGDT(const void* gdtr);
void __stdcall AsmWriteLDTR(unsigned short local_segment_selector);
unsigned short __stdcall AsmReadLDTR();
void __stdcall AsmWriteTR(unsigned short task_register);
unsigned short __stdcall AsmReadTR();
void __stdcall AsmWriteES(unsigned short segment_selector);
unsigned short __stdcall AsmReadES();
void __stdcall AsmWriteCS(unsigned short segment_selector);
unsigned short __stdcall AsmReadCS();
void __stdcall AsmWriteSS(unsigned short segment_selector);
unsigned short __stdcall AsmReadSS();
void __stdcall AsmWriteDS(unsigned short segment_selector);
unsigned short __stdcall AsmReadDS();
void __stdcall AsmWriteFS(unsigned short segment_selector);
unsigned short __stdcall AsmReadFS();
void __stdcall AsmWriteGS(unsigned short segment_selector);
unsigned short __stdcall AsmReadGS();
ULONG_PTR __stdcall AsmLoadAccessRightsByte(ULONG_PTR segment_selector);

unsigned char __stdcall AsmRunVmOnce();

void __stdcall AsmRunVmOnceTrampoline();

} // extern "C"
