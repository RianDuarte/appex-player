APPEX_48R_MAX_EXITS EQU 32

EXTERN g_VmlaunchResultPtr:QWORD
EXTERN g_VmlaunchOrigRsp:QWORD
EXTERN g_VmlaunchContRip:QWORD
EXTERN g_VmxEntryOrigRsp:QWORD
EXTERN g_VmxEntryContRip:QWORD
EXTERN AppexVmExitHandler:PROC
EXTERN AppexVmexitSafeCapture:PROC
EXTERN g_SafeStageMarker:QWORD
EXTERN g_SafeStageVmxoffStatus:QWORD
EXTERN g_Stage0Breadcrumb:QWORD
EXTERN g_Stage0VmxoffStatus:QWORD
EXTERN g_VmlaunchSavedCr8:QWORD
EXTERN g_VmlaunchSavedRflags:QWORD
EXTERN g_VmlaunchCr8BeforeReturn:QWORD
EXTERN g_VmlaunchCr8AfterRestore:QWORD
EXTERN g_VmlaunchRflagsBeforeRestore:QWORD
EXTERN g_VmlaunchRflagsAfterRestore:QWORD
EXTERN g_Stage1ExitReason:QWORD
EXTERN g_Stage1ExitQualification:QWORD
EXTERN g_Stage1InstructionLen:QWORD
EXTERN g_Stage1GuestRip:QWORD
EXTERN g_Stage1GuestRsp:QWORD
EXTERN g_Stage1VmreadStatusExitReason:QWORD
EXTERN g_Stage1VmreadStatusInstructionLen:QWORD
EXTERN g_Stage1VmreadStatusExitQualification:QWORD
EXTERN g_Stage1VmreadStatusGuestRip:QWORD
EXTERN g_Stage1VmreadStatusGuestRsp:QWORD
EXTERN g_Stage2ExitReason:QWORD
EXTERN g_Stage2InstructionLen:QWORD
EXTERN g_Stage2GuestRipBefore:QWORD
EXTERN g_Stage2GuestRipExpected:QWORD
EXTERN g_Stage2GuestRipAfterVmwrite:QWORD
EXTERN g_Stage2VmreadStatusExitReason:QWORD
EXTERN g_Stage2VmreadStatusInstructionLen:QWORD
EXTERN g_Stage2VmreadStatusGuestRipBefore:QWORD
EXTERN g_Stage2VmwriteStatusGuestRip:QWORD
EXTERN g_Stage2VmreadStatusGuestRipAfter:QWORD

; Fase 4.8A: First VMLAUNCH CPUID exit globals
EXTERN g_FirstLaunchExitReason:QWORD
EXTERN g_FirstLaunchExitQualification:QWORD
EXTERN g_FirstLaunchGuestRip:QWORD
EXTERN g_FirstLaunchGuestRsp:QWORD
EXTERN g_FirstLaunchGuestRflags:QWORD
EXTERN g_FirstLaunchInstructionLen:QWORD
EXTERN g_FirstLaunchVmxoffStatus:QWORD
EXTERN g_FirstLaunchVmreadStatus:QWORD
EXTERN g_FirstLaunchPhase:QWORD

; Fase 5.1V: First controlled VMLAUNCH HLT exit globals
EXTERN g_51vExitReason:QWORD
EXTERN g_51vExitQualification:QWORD
EXTERN g_51vGuestRipOnExit:QWORD
EXTERN g_51vGuestRspOnExit:QWORD
EXTERN g_51vGuestRflagsOnExit:QWORD
EXTERN g_51vVmreadStatus:QWORD
EXTERN g_51vVmexitPhase:QWORD

; Fase 5.1W: Hardened VMLAUNCH restore context globals
EXTERN g_51wActiveRestoreContext:QWORD
EXTERN g_51wExitReason:QWORD
EXTERN g_51wExitQualification:QWORD
EXTERN g_51wGuestRipOnExit:QWORD
EXTERN g_51wGuestRspOnExit:QWORD
EXTERN g_51wGuestRflagsOnExit:QWORD
EXTERN g_51wVmreadStatus:QWORD
EXTERN g_51wVmexitPhase:QWORD

; Fase 4.8D: first controlled VMRESUME globals
EXTERN g_48dExitCount:QWORD
EXTERN g_48dFirstExitReason:QWORD
EXTERN g_48dFirstInstructionLen:QWORD
EXTERN g_48dGuestRipBeforeAdvance:QWORD
EXTERN g_48dGuestRipAfterAdvance:QWORD
EXTERN g_48dGuestRipReadbackAfterWrite:QWORD
EXTERN g_48dGuestRipReadbackMatchesTarget:QWORD
EXTERN g_48dVmreadGuestRipAfterWriteStatus:QWORD
EXTERN g_48dVmwriteGuestRipStatus:QWORD
EXTERN g_48dVmresumeStatus:QWORD
EXTERN g_48dVmresumeCount:QWORD
EXTERN g_48dSecondExitReason:QWORD
EXTERN g_48dSecondInstructionLen:QWORD
EXTERN g_48dFinalGuestRip:QWORD
EXTERN g_48dFinalGuestRsp:QWORD
EXTERN g_48dFinalGuestRflags:QWORD
EXTERN g_48dVmInstructionErrorAfterResume:QWORD
EXTERN g_48dFinalVmclearStatus:QWORD
EXTERN g_48dVmxoffStatus:QWORD
EXTERN g_48dVmcsPa:QWORD

; Fase 4.8E: limited CPUID, CPUID, HLT VMEXIT loop globals
EXTERN g_48eExitCount:QWORD
EXTERN g_48eVmresumeCount:QWORD
EXTERN g_48eExitReason:QWORD
EXTERN g_48eExitInstructionLen:QWORD
EXTERN g_48eExitRipBeforeAdvance:QWORD
EXTERN g_48eExitRipTarget:QWORD
EXTERN g_48eExitRipReadbackAfterWrite:QWORD
EXTERN g_48eExitRipReadbackMatchesTarget:QWORD
EXTERN g_48eVmwriteGuestRipStatus:QWORD
EXTERN g_48eVmreadGuestRipAfterWriteStatus:QWORD
EXTERN g_48eVmresumeStatus:QWORD
EXTERN g_48eVmInstructionErrorAfterResume:QWORD
EXTERN g_48eFinalVmclearStatus:QWORD
EXTERN g_48eVmxoffStatus:QWORD
EXTERN g_48eVmcsPa:QWORD

; Fase 4.8F: CPUID emulation basic globals
EXTERN g_48fFirstExitReason:QWORD
EXTERN g_48fFirstInstLen:QWORD
EXTERN g_48fGuestRipBefore:QWORD
EXTERN g_48fGuestRipTarget:QWORD
EXTERN g_48fGuestRipReadback:QWORD
EXTERN g_48fGuestRipMatch:QWORD
EXTERN g_48fVmwriteStatus:QWORD
EXTERN g_48fVmreadStatus:QWORD
EXTERN g_48fGprRax:QWORD
EXTERN g_48fGprRcx:QWORD
EXTERN g_48fGprResultRax:QWORD
EXTERN g_48fGprResultRbx:QWORD
EXTERN g_48fGprResultRcx:QWORD
EXTERN g_48fGprResultRdx:QWORD
EXTERN g_48fVmresumeCount:QWORD
EXTERN g_48fSecondExitReason:QWORD
EXTERN g_48fSecondInstLen:QWORD
EXTERN g_48fFinalGuestRip:QWORD
EXTERN g_48fVmInstructionErrorAfterResume:QWORD
EXTERN g_48fFinalVmclearStatus:QWORD
EXTERN g_48fVmxoffStatus:QWORD
EXTERN g_48fVmcsPa:QWORD
EXTERN g_48fGuestContext:QWORD

; Fase 4.8G: CPUID multi-leaf globals
EXTERN g_48gExitCount:QWORD
EXTERN g_48gCpuidExitCount:QWORD
EXTERN g_48gVmresumeCount:QWORD
EXTERN g_48gExitReason:QWORD
EXTERN g_48gExitInstructionLen:QWORD
EXTERN g_48gExitRip:QWORD
EXTERN g_48gCpuidOutputEax:QWORD
EXTERN g_48gCpuidOutputEbx:QWORD
EXTERN g_48gCpuidOutputEcx:QWORD
EXTERN g_48gCpuidOutputEdx:QWORD
EXTERN g_48gRipTarget:QWORD
EXTERN g_48gRipReadback:QWORD
EXTERN g_48gRipReadbackMatchesTarget:QWORD
EXTERN g_48gVmwriteGuestRipStatus:QWORD
EXTERN g_48gVmreadGuestRipAfterWriteStatus:QWORD
EXTERN g_48gVmresumeStatus:QWORD
EXTERN g_48gVmInstructionErrorAfterResume:QWORD
EXTERN g_48gFinalVmclearStatus:QWORD
EXTERN g_48gVmxoffStatus:QWORD
EXTERN g_48gVmcsPa:QWORD
EXTERN Appex48gCpuidHandler:PROC

; Fase 4.8H: basic RDMSR emulation globals
EXTERN g_48hExitCount:QWORD
EXTERN g_48hVmresumeCount:QWORD
EXTERN g_48hFirstExitReason:QWORD
EXTERN g_48hFirstInstLen:QWORD
EXTERN g_48hMsrIndex:QWORD
EXTERN g_48hMsrValue:QWORD
EXTERN g_48hMsrOutputEax:QWORD
EXTERN g_48hMsrOutputEdx:QWORD
EXTERN g_48hGuestRipBefore:QWORD
EXTERN g_48hGuestRipTarget:QWORD
EXTERN g_48hGuestRipReadback:QWORD
EXTERN g_48hGuestRipMatch:QWORD
EXTERN g_48hVmwriteStatus:QWORD
EXTERN g_48hVmreadStatus:QWORD
EXTERN g_48hVmresumeStatus:QWORD
EXTERN g_48hSecondExitReason:QWORD
EXTERN g_48hSecondInstLen:QWORD
EXTERN g_48hFinalGuestRip:QWORD
EXTERN g_48hVmInstructionErrorAfterResume:QWORD
EXTERN g_48hFinalVmclearStatus:QWORD
EXTERN g_48hVmxoffStatus:QWORD
EXTERN g_48hVmcsPa:QWORD

; Fase 4.8I: basic WRMSR emulation globals
EXTERN g_48iExitCount:QWORD
EXTERN g_48iVmresumeCount:QWORD
EXTERN g_48iFirstExitReason:QWORD
EXTERN g_48iFirstInstLen:QWORD
EXTERN g_48iMsrIndex:QWORD
EXTERN g_48iMsrInputEax:QWORD
EXTERN g_48iMsrInputEdx:QWORD
EXTERN g_48iMsrWrittenValue:QWORD
EXTERN g_48iGuestRipBefore:QWORD
EXTERN g_48iGuestRipTarget:QWORD
EXTERN g_48iGuestRipReadback:QWORD
EXTERN g_48iGuestRipMatch:QWORD
EXTERN g_48iVmwriteStatus:QWORD
EXTERN g_48iVmreadStatus:QWORD
EXTERN g_48iVmresumeStatus:QWORD
EXTERN g_48iSecondExitReason:QWORD
EXTERN g_48iSecondInstLen:QWORD
EXTERN g_48iFinalGuestRip:QWORD
EXTERN g_48iVmInstructionErrorAfterResume:QWORD
EXTERN g_48iFinalVmclearStatus:QWORD
EXTERN g_48iVmxoffStatus:QWORD
EXTERN g_48iVmcsPa:QWORD

; Fase 4.8J: basic CR3 access emulation globals
EXTERN g_48jExitCount:QWORD
EXTERN g_48jVmresumeCount:QWORD
EXTERN g_48jFirstExitReason:QWORD
EXTERN g_48jFirstExitQualification:QWORD
EXTERN g_48jCrNumber:QWORD
EXTERN g_48jCrAccessType:QWORD
EXTERN g_48jCrAccessGpr:QWORD
EXTERN g_48jCr3InputValue:QWORD
EXTERN g_48jEmulatedGuestCr3:QWORD
EXTERN g_48jFirstInstLen:QWORD
EXTERN g_48jGuestRipBefore:QWORD
EXTERN g_48jGuestRipTarget:QWORD
EXTERN g_48jGuestRipReadback:QWORD
EXTERN g_48jGuestRipMatch:QWORD
EXTERN g_48jVmwriteStatus:QWORD
EXTERN g_48jVmreadStatus:QWORD
EXTERN g_48jVmresumeStatus:QWORD
EXTERN g_48jSecondExitReason:QWORD
EXTERN g_48jSecondInstLen:QWORD
EXTERN g_48jFinalGuestRip:QWORD
EXTERN g_48jVmInstructionErrorAfterResume:QWORD
EXTERN g_48jFinalVmclearStatus:QWORD
EXTERN g_48jVmxoffStatus:QWORD
EXTERN g_48jVmcsPa:QWORD

EXTERN g_48kExitCount:QWORD
EXTERN g_48kVmresumeCount:QWORD
EXTERN g_48kFirstExitReason:QWORD
EXTERN g_48kFirstExitQualification:QWORD
EXTERN g_48kCrNumber:QWORD
EXTERN g_48kCrAccessType:QWORD
EXTERN g_48kCrAccessGpr:QWORD
EXTERN g_48kCrInputValue:QWORD
EXTERN g_48kEmulatedGuestCr0:QWORD
EXTERN g_48kEmulatedGuestCr4:QWORD
EXTERN g_48kFirstInstLen:QWORD
EXTERN g_48kGuestRipBefore:QWORD
EXTERN g_48kGuestRipTarget:QWORD
EXTERN g_48kGuestRipReadback:QWORD
EXTERN g_48kGuestRipMatch:QWORD
EXTERN g_48kVmwriteStatus:QWORD
EXTERN g_48kVmreadStatus:QWORD
EXTERN g_48kVmresumeStatus:QWORD
EXTERN g_48kSecondExitReason:QWORD
EXTERN g_48kSecondInstLen:QWORD
EXTERN g_48kFinalGuestRip:QWORD
EXTERN g_48kVmInstructionErrorAfterResume:QWORD
EXTERN g_48kFinalVmclearStatus:QWORD
EXTERN g_48kVmxoffStatus:QWORD
EXTERN g_48kVmcsPa:QWORD

EXTERN g_48lExitCount:QWORD
EXTERN g_48lVmresumeCount:QWORD
EXTERN g_48lFirstExitReason:QWORD
EXTERN g_48lFirstExitQualification:QWORD
EXTERN g_48lEptViolationRead:QWORD
EXTERN g_48lEptViolationWrite:QWORD
EXTERN g_48lEptViolationExecute:QWORD
EXTERN g_48lEptReadable:QWORD
EXTERN g_48lEptWritable:QWORD
EXTERN g_48lEptExecutable:QWORD
EXTERN g_48lGuestPhysicalAddress:QWORD
EXTERN g_48lGuestLinearAddress:QWORD
EXTERN g_48lGuestLinearAddressValid:QWORD
EXTERN g_48lGuestRip:QWORD
EXTERN g_48lFirstInstLen:QWORD
EXTERN g_48lExpectedViolation:QWORD
EXTERN g_48lControlledStop:QWORD
EXTERN g_48lVmInstructionErrorAfterResume:QWORD
EXTERN g_48lFinalVmclearStatus:QWORD
EXTERN g_48lVmxoffStatus:QWORD
EXTERN g_48lVmcsPa:QWORD

EXTERN g_48mExitCount:QWORD
EXTERN g_48mVmresumeCount:QWORD
EXTERN g_48mFirstExitReason:QWORD
EXTERN g_48mFirstExitQualification:QWORD
EXTERN g_48mEptViolationRead:QWORD
EXTERN g_48mEptViolationWrite:QWORD
EXTERN g_48mEptViolationExecute:QWORD
EXTERN g_48mGuestPhysicalAddress:QWORD
EXTERN g_48mGuestLinearAddress:QWORD
EXTERN g_48mGuestLinearAddressValid:QWORD
EXTERN g_48mGuestRipAtViolation:QWORD
EXTERN g_48mEptEntryBefore:QWORD
EXTERN g_48mEptEntryAfter:QWORD
EXTERN g_48mEptMappedOnDemand:QWORD
EXTERN g_48mInveptAttempted:QWORD
EXTERN g_48mInveptSucceeded:QWORD
EXTERN g_48mVmresumeStatus:QWORD
EXTERN g_48mSecondExitReason:QWORD
EXTERN g_48mFinalGuestRip:QWORD
EXTERN g_48mGuestRaxAfterResume:QWORD
EXTERN g_48mExpectedLoadedValue:QWORD
EXTERN g_48mLoadedValueMatches:QWORD
EXTERN g_48mVmInstructionErrorAfterResume:QWORD
EXTERN g_48mFinalVmclearStatus:QWORD
EXTERN g_48mVmxoffStatus:QWORD
EXTERN g_48mVmcsPa:QWORD
EXTERN g_48mEptPtVa:QWORD
EXTERN g_48mNewEptEntry:QWORD
EXTERN g_48mEptp:QWORD
EXTERN g_48mInveptType:QWORD
EXTERN g_48mInveptVmfailValid:QWORD
EXTERN g_48mInveptVmfailInvalid:QWORD
EXTERN g_48mVmresumeAttempted:QWORD
EXTERN g_48mVmresumeVmfailValid:QWORD
EXTERN g_48mVmresumeVmfailInvalid:QWORD
EXTERN g_48mGuestRipBeforeResume:QWORD
EXTERN g_48mGuestRspBeforeResume:QWORD
EXTERN g_48mGuestCr0BeforeResume:QWORD
EXTERN g_48mGuestCr3BeforeResume:QWORD
EXTERN g_48mGuestCr4BeforeResume:QWORD
EXTERN g_48mGuestRflagsBeforeResume:QWORD
EXTERN g_48mGuestInterruptibilityBeforeResume:QWORD
EXTERN g_48mGuestActivityStateBeforeResume:QWORD
EXTERN g_48mEptPointerBeforeResume:QWORD

EXTERN g_48nExitCount:QWORD
EXTERN g_48nVmresumeCount:QWORD
EXTERN g_48nFirstExitReason:QWORD
EXTERN g_48nFirstExitQualification:QWORD
EXTERN g_48nIoPort:QWORD
EXTERN g_48nIoSize:QWORD
EXTERN g_48nIoDirection:QWORD
EXTERN g_48nIoStringInstruction:QWORD
EXTERN g_48nIoRepPrefixed:QWORD
EXTERN g_48nIoOperandEncoding:QWORD
EXTERN g_48nSerialByte:QWORD
EXTERN g_48nSerialBufferLength:QWORD
EXTERN g_48nGuestRipBeforeAdvance:QWORD
EXTERN g_48nFirstInstLen:QWORD
EXTERN g_48nGuestRipTarget:QWORD
EXTERN g_48nGuestRipReadback:QWORD
EXTERN g_48nSecondExitReason:QWORD
EXTERN g_48nFinalGuestRip:QWORD
EXTERN g_48nVmInstructionErrorAfterResume:QWORD
EXTERN g_48nFinalVmclearStatus:QWORD
EXTERN g_48nVmxoffStatus:QWORD
EXTERN g_48nVmcsPa:QWORD

; Fase 4.8O: Basic COM1 UART IN OUT globals
EXTERN g_48oExitCount:QWORD
EXTERN g_48oVmresumeCount:QWORD
EXTERN g_48oExitReason:QWORD
EXTERN g_48oExitQualification:QWORD
EXTERN g_48oIoPort:QWORD
EXTERN g_48oIoDirection:QWORD
EXTERN g_48oIoSizeBytes:QWORD
EXTERN g_48oIoStringInstruction:QWORD
EXTERN g_48oIoRepPrefixed:QWORD
EXTERN g_48oIoOperandEncoding:QWORD
EXTERN g_48oOutSerialByte:QWORD
EXTERN g_48oSerialBufferLength:QWORD
EXTERN g_48oInReturnedValue:QWORD
EXTERN g_48oGuestAlAfterIn:QWORD
EXTERN g_48oGuestRaxBeforeIn:QWORD
EXTERN g_48oGuestRaxAfterInWrite:QWORD
EXTERN g_48oHostContextRestoredMarker:QWORD
EXTERN g_48oCleanupPathId:QWORD
EXTERN g_48oVmresumeFailPathUsed:QWORD
EXTERN g_48oRipBefore:QWORD
EXTERN g_48oInstructionLength:QWORD
EXTERN g_48oRipTarget:QWORD
EXTERN g_48oRipReadback:QWORD
EXTERN g_48oFinalExitReason:QWORD
EXTERN g_48oFinalGuestRip:QWORD
EXTERN g_48oVmInstructionErrorAfterResume:QWORD
EXTERN g_48oFinalVmclearStatus:QWORD
EXTERN g_48oVmxoffStatus:QWORD
EXTERN g_48oVmcsPa:QWORD

; Fase 4.8P: basic exception #PF decode globals
EXTERN g_48pExitCount:QWORD
EXTERN g_48pVmresumeCount:QWORD
EXTERN g_48pFirstExitReason:QWORD
EXTERN g_48pExitQualification:QWORD
EXTERN g_48pVmExitIntrInfo:QWORD
EXTERN g_48pVmExitIntrErrorCode:QWORD
EXTERN g_48pIdtVectoringInfo:QWORD
EXTERN g_48pGuestRip:QWORD
EXTERN g_48pGuestLinearAddress:QWORD
EXTERN g_48pGuestLinearAddressCaptured:QWORD
EXTERN g_48pGuestCr2Value:QWORD
EXTERN g_48pGuestCr2Captured:QWORD
EXTERN g_48pExpectedException:QWORD
EXTERN g_48pControlledStop:QWORD
EXTERN g_48pFinalVmclearStatus:QWORD
EXTERN g_48pVmxoffStatus:QWORD
EXTERN g_48pVmcsPa:QWORD

; Fase 4.8Q: basic #PF injection to guest handler globals
EXTERN g_48qExitCount:QWORD
EXTERN g_48qVmresumeCount:QWORD
EXTERN g_48qFirstExitReason:QWORD
EXTERN g_48qFirstVmExitIntrInfo:QWORD
EXTERN g_48qFirstErrorCode:QWORD
EXTERN g_48qFirstExitQualification:QWORD
EXTERN g_48qGuestRipAtPf:QWORD
EXTERN g_48qPfExpected:QWORD
EXTERN g_48qInjectionPrepared:QWORD
EXTERN g_48qVmEntryIntrInfo:QWORD
EXTERN g_48qVmEntryExceptionErrorCode:QWORD
EXTERN g_48qVmEntryControlsValid:QWORD
EXTERN g_48qVmresumeExecuted:QWORD
EXTERN g_48qVmresumeSucceeded:QWORD
EXTERN g_48qSecondExitReason:QWORD
EXTERN g_48qSecondVmExitIntrInfo:QWORD
EXTERN g_48qSecondErrorCode:QWORD
EXTERN g_48qSecondExitQualification:QWORD
EXTERN g_48qHandlerMagicRax:QWORD
EXTERN g_48qFinalGuestRip:QWORD
EXTERN g_48qVmInstructionErrorAfterResume:QWORD
EXTERN g_48qFinalVmclearStatus:QWORD
EXTERN g_48qVmxoffStatus:QWORD
EXTERN g_48qVmcsPa:QWORD

; Fase 4.8R: minimal guest kernel harness globals
EXTERN g_48rExitCount:QWORD
EXTERN g_48rVmresumeCount:QWORD
EXTERN g_48rExitReason:QWORD
EXTERN g_48rExitQualification:QWORD
EXTERN g_48rGuestRip:QWORD
EXTERN g_48rExitInstructionLength:QWORD
EXTERN g_48rSerialBufferLength:QWORD
EXTERN g_48rSerialByte:QWORD
EXTERN g_48rCpuidExitSeen:QWORD
EXTERN g_48rCpuidLeaf0Seen:QWORD
EXTERN g_48rRdmsrExitSeen:QWORD
EXTERN g_48rRdmsrIndex:QWORD
EXTERN g_48rRdmsrValue:QWORD
EXTERN g_48rWrmsrExitSeen:QWORD
EXTERN g_48rWrmsrIndex:QWORD
EXTERN g_48rWrmsrValue:QWORD
EXTERN g_48rPageFaultSeen:QWORD
EXTERN g_48rPageFaultInjected:QWORD
EXTERN g_48rPfLinearAddress:QWORD
EXTERN g_48rHandlerMagicRax:QWORD
EXTERN g_48rFinalExitReason:QWORD
EXTERN g_48rFinalGuestRip:QWORD
EXTERN g_48rVmExitIntrInfo:QWORD
EXTERN g_48rVmExitIntrErrorCode:QWORD
EXTERN g_48rVmEntryIntrInfo:QWORD
EXTERN g_48rVmEntryExceptionErrorCode:QWORD
EXTERN g_48rVmInstructionErrorAfterResume:QWORD
EXTERN g_48rFinalVmclearStatus:QWORD
EXTERN g_48rVmxoffStatus:QWORD
EXTERN g_48rVmcsPa:QWORD
EXTERN g_49bPendingTimerInject:QWORD
EXTERN g_49dPendingSingleInject:QWORD
EXTERN g_49fPendingSafeInt20Inject:QWORD
EXTERN g_49fGuestRflagsAtCpuid:QWORD
EXTERN g_49fGuestInterruptibilityAtCpuid:QWORD
EXTERN g_49fGuestActivityStateAtCpuid:QWORD
EXTERN g_49fSafetyChecksPassed:QWORD
EXTERN g_49fInjectSkipReason:QWORD
EXTERN g_49gPendingStiInt20Inject:QWORD
EXTERN g_49gGuestRflagsAtCpuid:QWORD
EXTERN g_49gGuestInterruptibilityAtCpuid:QWORD
EXTERN g_49gGuestActivityStateAtCpuid:QWORD
EXTERN g_49gSafetyChecksPassed:QWORD
EXTERN g_49gInjectSkipReason:QWORD
EXTERN g_49hPendingTicks:QWORD
EXTERN g_49hDeliveredTicks:QWORD
EXTERN g_49hTickGuestRflags:QWORD
EXTERN g_49hTickGuestIF:QWORD
EXTERN g_49hTickInterruptibility:QWORD
EXTERN g_49hTickSafetyPassed:QWORD
EXTERN g_49iPendingTicks:QWORD
EXTERN g_49iDeliveredTicks:QWORD
EXTERN g_49iTickGuestRflags:QWORD
EXTERN g_49iTickGuestIF:QWORD
EXTERN g_49iTickInterruptibility:QWORD
EXTERN g_49iTickSafetyPassed:QWORD
EXTERN g_49jPendingTicks:QWORD
EXTERN g_49jDeliveredTicks:QWORD
EXTERN g_49jLastHltGuestRflags:QWORD
EXTERN g_49jLastHltInterruptibility:QWORD
EXTERN g_49jLastHltInjectPrepared:QWORD
EXTERN g_49kPendingTicks:QWORD
EXTERN g_49kDeliveredTicks:QWORD
EXTERN g_49lVirqPendingMap:QWORD
EXTERN g_49lVirqVector:QWORD
EXTERN g_49lVirqInjectedCount:QWORD
EXTERN g_49lVirqPendingCount:QWORD
EXTERN g_49mVlapicEnabled:QWORD
EXTERN g_49mVlapicTimerVector:QWORD
EXTERN g_49mVlapicCurrentCount:QWORD
EXTERN g_49mVlapicTicksGenerated:QWORD
EXTERN g_49nVpitEnabled:QWORD
EXTERN g_49nVpitCh0CurrentCount:QWORD
EXTERN g_49nVpitCh0TicksGenerated:QWORD
EXTERN g_49nVpitIrq0RaisedCount:QWORD
EXTERN g_49oPitCommandWritten:QWORD
EXTERN g_49oPitCommandValue:QWORD
EXTERN g_49oPitCh0LowByte:QWORD
EXTERN g_49oPitCh0HighByte:QWORD
EXTERN g_49oPitReloadValue:QWORD
EXTERN g_49oPitProgrammedByGuest:QWORD
EXTERN g_49oPitPort43Count:QWORD
EXTERN g_49oPitPort40Count:QWORD
EXTERN g_49oPitLobyteReceived:QWORD
EXTERN g_49pVpicEnabled:QWORD
EXTERN g_49pVpicIrq0Vector:QWORD
EXTERN g_49pVpicIrq0RaisedCount:QWORD
EXTERN g_49pVpicIrq0PendingCount:QWORD
EXTERN g_49pVpicIrq0DeliveredCount:QWORD
EXTERN g_49qPicCmdPortCount:QWORD
EXTERN g_49qPicDataPortCount:QWORD
EXTERN g_49qPicIcw1:QWORD
EXTERN g_49qPicIcw2BaseVector:QWORD
EXTERN g_49qPicIcw3:QWORD
EXTERN g_49qPicIcw4:QWORD
EXTERN g_49qPicMask:QWORD
EXTERN g_49qPicInitStep:QWORD
EXTERN g_49qPicInitialized:QWORD
EXTERN g_49qPicEoiCount:QWORD
EXTERN g_49qLastIoGuestRax:QWORD
EXTERN g_49qLastIoPort:QWORD
EXTERN g_49qIoTracePort:QWORD
EXTERN g_49qIoTraceValue:QWORD
EXTERN g_49qIoTraceIndex:QWORD
EXTERN g_49qIoTraceRax:QWORD
EXTERN g_49qCleanSerial:QWORD
EXTERN g_49qCleanSerialLen:QWORD
EXTERN g_49rIrq0MaskedDropCount:QWORD
EXTERN g_49sIoApicEnabled:QWORD
EXTERN g_49sIoApicRedirVector:QWORD
EXTERN g_49sIoApicRedirMasked:QWORD
EXTERN g_49sIoApicPin0RaisedCount:QWORD
EXTERN g_49sIoApicPin0PendingCount:QWORD
EXTERN g_49sIoApicPin0DeliveredCount:QWORD
EXTERN g_49sIoApicPin0MaskedDropCount:QWORD
EXTERN g_49tIoApicMmioEnabled:QWORD
EXTERN g_49tIoRegSel:QWORD
EXTERN g_49tIoWinWrites:QWORD
EXTERN g_49tIoApicRedirLow:QWORD
EXTERN g_49tIoApicRedirHigh:QWORD
EXTERN g_49tIoApicVector:QWORD
EXTERN g_49tIoApicMasked:QWORD
EXTERN g_49tGuestProgrammedIoApic:QWORD
EXTERN g_49tEptViolationCount:QWORD
EXTERN g_49uLapicMmioEnabled:QWORD
EXTERN g_49uLapicEoiWriteCount:QWORD
EXTERN g_49uLapicLastEoiValue:QWORD
EXTERN g_49uGuestUsedLapicEoi:QWORD
EXTERN g_49uLapicMmioWriteCount:QWORD
EXTERN g_49vLapicId:QWORD
EXTERN g_49vLapicVersion:QWORD
EXTERN g_49vLapicTpr:QWORD
EXTERN g_49vLapicSvr:QWORD
EXTERN g_49vLapicSvrEnabled:QWORD
EXTERN g_49vLapicLvtTimer:QWORD
EXTERN g_49vLapicLvtTimerVector:QWORD
EXTERN g_49vLapicLvtTimerMasked:QWORD
EXTERN g_49vLapicInitialCount:QWORD
EXTERN g_49vLapicCurrentCount:QWORD
EXTERN g_49vLapicDivideConfig:QWORD
EXTERN g_49vLapicMmioReadCount:QWORD
EXTERN g_49vGuestProgrammedLapic:QWORD
EXTERN g_49wLapicTimerStarted:QWORD
EXTERN g_49wLapicTimerGeneratedCount:QWORD
EXTERN g_49wLapicTimerDeliveredCount:QWORD
EXTERN g_50aLapicMaxDeliveryCount:QWORD
EXTERN g_50aLapicDeliveryLimitReached:QWORD
EXTERN g_50aGlobalTickCount:QWORD
EXTERN g_50aGlobalTickLimit:QWORD
EXTERN g_50aLapicCountSetCount:QWORD
EXTERN g_50aLapicCountDecCount:QWORD
EXTERN g_50aLapicTimerRearmBlockedCount:QWORD
EXTERN g_50aLapicTimerExpired:QWORD
EXTERN g_50aPhaseActive:QWORD
EXTERN g_50aHitCheck49j:QWORD
EXTERN g_50aHitCheck49k:QWORD
EXTERN g_50aHitCheck49n:QWORD
EXTERN g_50aHitCheck49m:QWORD
EXTERN g_50aHitCheck49l:QWORD
EXTERN g_50aNoInjectionMode:QWORD
EXTERN g_50aInjectionWriteCount:QWORD
EXTERN g_50aFirstExitRip:QWORD
EXTERN g_50aFirstCom1Byte:QWORD
EXTERN g_50aFirstCom1Rip:QWORD
EXTERN g_50aFirstCom1Set:QWORD
EXTERN g_50aExitTraceIndex:QWORD
EXTERN g_50aExitTraceReason:QWORD
EXTERN g_50aExitTraceRip:QWORD
EXTERN g_50aExitTracePort:QWORD
EXTERN g_50aExitTraceValue8:QWORD
EXTERN g_50aExitTracePath:QWORD
; 5.0B - EOI Exception
EXTERN g_50bPhaseActive:QWORD
EXTERN g_50bExceptionExitCount:QWORD
EXTERN g_50bLastExceptionVector:QWORD
EXTERN g_50bLastExceptionRip:QWORD
EXTERN g_50bLastExceptionErrorCode:QWORD
EXTERN g_50bLastLapicEoiRip:QWORD
EXTERN g_50bLastLapicEoiValue:QWORD
EXTERN g_49xCpuidLeaf1Count:QWORD
EXTERN g_49xIa32ApicBaseMsr:QWORD
EXTERN g_49xApicBaseRdmsrCount:QWORD
EXTERN g_49xApicBaseWrmsrCount:QWORD
EXTERN g_49xApicBaseLastWrite:QWORD
EXTERN g_49xApicBaseEnabled:QWORD
EXTERN g_49qDebugRdmsrRax:QWORD
EXTERN g_AppexRuntimeFlightRecorder:QWORD

.CODE

;==============================================================================
; AppexGuestCpuidCodeAsm - executable guest smoke-test code in driver .text.
; Guest should VMEXIT on CPUID before reaching HLT. The infinite jump is a
; last-resort fallback if neither exit happens.
;==============================================================================
AppexGuestCpuidCodeAsm PROC
    cpuid
    hlt
@@:
    jmp @B
AppexGuestCpuidCodeAsm ENDP

;==============================================================================
; AppexAsmReadGdtr — Read GDTR via SGDT
; RCX = pointer to APPEX_DTR (USHORT Limit + UINT64 Base)
; Stores: 2-byte limit at [rcx], 8-byte base at [rcx+2]
;==============================================================================
AppexAsmReadGdtr PROC
    sgdt [rcx]
    ret
AppexAsmReadGdtr ENDP

;==============================================================================
; AppexAsmReadIdtr — Read IDTR via SIDT
; RCX = pointer to APPEX_DTR (USHORT Limit + UINT64 Base)
; Stores: 2-byte limit at [rcx], 8-byte base at [rcx+2]
;==============================================================================
AppexAsmReadIdtr PROC
    sidt [rcx]
    ret
AppexAsmReadIdtr ENDP

;==============================================================================
; AppexAsmReadTr — Read TR selector via STR
; RCX = pointer to USHORT
; Stores: 16-bit TR selector at [rcx]
;==============================================================================
AppexAsmReadTr PROC
    str word ptr [rcx]
    ret
AppexAsmReadTr ENDP

;==============================================================================
; Segment selector helpers
;==============================================================================
AppexAsmReadCs PROC
    xor eax, eax
    mov ax, cs
    ret
AppexAsmReadCs ENDP

AppexAsmReadSs PROC
    xor eax, eax
    mov ax, ss
    ret
AppexAsmReadSs ENDP

AppexAsmReadDs PROC
    xor eax, eax
    mov ax, ds
    ret
AppexAsmReadDs ENDP

AppexAsmReadEs PROC
    xor eax, eax
    mov ax, es
    ret
AppexAsmReadEs ENDP

AppexAsmReadFs PROC
    xor eax, eax
    mov ax, fs
    ret
AppexAsmReadFs ENDP

AppexAsmReadGs PROC
    xor eax, eax
    mov ax, gs
    ret
AppexAsmReadGs ENDP

;==============================================================================
; AppexAsmReadLdtr — Read LDTR selector via SLDT
; RCX = pointer to USHORT
;==============================================================================
AppexAsmReadLdtr PROC
    sldt word ptr [rcx]
    ret
AppexAsmReadLdtr ENDP

;==============================================================================
; AppexVmexitStubAsm — HOST_RIP target after VMEXIT
;
; On entry: RSP = HOST_RSP (dedicated host stack from Fase 4.5B)
;
; 1. Calls AppexVmExitHandler(ResultPtr) to read exit info + VMXOFF
; 2. Restores original RSP from g_VmlaunchOrigRsp
; 3. Jumps to continuation at g_VmlaunchContRip
;
; No reliance on _AddressOfReturnAddress as HOST_RSP.
;==============================================================================
AppexVmexitStubAsm PROC
    ; Load result pointer from global into RCX (first arg)
    mov rcx, QWORD PTR [g_VmlaunchResultPtr]
    
    ; Allocate shadow space + align stack on host stack
    sub rsp, 28h
    
    ; Call C handler (reads exit info, stores results, does VMXOFF)
    call AppexVmExitHandler
    
    ; Cleanup shadow space
    add rsp, 28h
    
    ; Restore original RSP (IOCTL handler's stack)
    mov rsp, QWORD PTR [g_VmlaunchOrigRsp]
    
    ; Jump to continuation (AppexVmlaunchContinuation)
    jmp QWORD PTR [g_VmlaunchContRip]
AppexVmexitStubAsm ENDP

;==============================================================================
; UCHAR AppexVmlaunchSafeEnterAsm(void)
;
; Called normally from C after the safe VMCS HOST_RSP/HOST_RIP fields are ready.
; This wrapper owns the post-VMEXIT continuation: it saves a known ASM stack
; point in g_VmlaunchOrigRsp and stores an internal label in g_VmlaunchContRip.
;
; Return AL:
;   0 = VMLAUNCH entered guest and returned here after safe VMEXIT capture
;   1 = VMfailValid
;   2 = VMfailInvalid
;==============================================================================
AppexVmlaunchSafeEnterAsm PROC
    push rbx
    push rbp
    push rsi
    push rdi
    push r12
    push r13
    push r14
    push r15
    sub rsp, 20h

    mov QWORD PTR [g_VmlaunchOrigRsp], rsp
    mov QWORD PTR [g_VmxEntryOrigRsp], rsp
    mov rax, OFFSET AppexVmlaunchSafeAfterVmexit
    mov QWORD PTR [g_VmlaunchContRip], rax
    mov QWORD PTR [g_VmxEntryContRip], rax

    mov rax, cr8
    mov QWORD PTR [g_VmlaunchSavedCr8], rax
    pushfq
    pop rax
    mov QWORD PTR [g_VmlaunchSavedRflags], rax
    mov rax, 0B000000Bh
    mov QWORD PTR [g_Stage0Breadcrumb], rax

    vmlaunch

    ; Only VMfail paths return here directly. Encode VMX status similarly to
    ; MSVC intrinsics: 1 for VMfailValid (ZF), 2 for VMfailInvalid (CF).
    setz al
    setc dl
    movzx eax, al
    shl dl, 1
    or al, dl
    jmp AppexVmlaunchSafeReturn

AppexVmlaunchSafeAfterVmexit:
    mov rax, 0B0000008h
    mov QWORD PTR [g_Stage0Breadcrumb], rax
    xor eax, eax

AppexVmlaunchSafeReturn:
    add rsp, 20h
    pop r15
    pop r14
    pop r13
    pop r12
    pop rdi
    pop rsi
    pop rbp
    pop rbx
    ret
AppexVmlaunchSafeEnterAsm ENDP

;==============================================================================
; Appex51vEntry0VmexitStubAsm - Fase 5.1V first controlled VMLAUNCH.
; Captures the first VM-exit and returns to AppexVmlaunchSafeEnterAsm's
; continuation. No VMRESUME, no VMXOFF, no CR4 restore here; C owns cleanup.
;==============================================================================
Appex51vEntry0VmexitStubAsm PROC
    mov rax, 1
    mov QWORD PTR [g_51vVmexitPhase], rax

    ; VM_EXIT_REASON encoding 0x4402.
    mov rcx, 04402h
    vmread rax, rcx
    setz dl
    setc r8b
    movzx edx, dl
    shl r8b, 1
    or dl, r8b
    movzx edx, dl
    mov QWORD PTR [g_51vVmreadStatus], rdx
    mov QWORD PTR [g_51vExitReason], rax

    ; EXIT_QUALIFICATION encoding 0x6400.
    mov rcx, 06400h
    vmread rax, rcx
    mov QWORD PTR [g_51vExitQualification], rax

    ; GUEST_RIP encoding 0x681E.
    mov rcx, 0681Eh
    vmread rax, rcx
    mov QWORD PTR [g_51vGuestRipOnExit], rax

    ; GUEST_RSP encoding 0x681C.
    mov rcx, 0681Ch
    vmread rax, rcx
    mov QWORD PTR [g_51vGuestRspOnExit], rax

    ; GUEST_RFLAGS encoding 0x6820.
    mov rcx, 06820h
    vmread rax, rcx
    mov QWORD PTR [g_51vGuestRflagsOnExit], rax

    mov rax, 2
    mov QWORD PTR [g_51vVmexitPhase], rax

    ; Restore the CPU state saved by AppexVmlaunchSafeEnterAsm before
    ; returning to the normal C cleanup/completion path.
    mov rax, QWORD PTR [g_VmlaunchSavedCr8]
    mov cr8, rax
    mov rax, QWORD PTR [g_VmlaunchSavedRflags]
    push rax
    popfq

    mov rsp, QWORD PTR [g_VmxEntryOrigRsp]
    jmp QWORD PTR [g_VmxEntryContRip]
Appex51vEntry0VmexitStubAsm ENDP

;==============================================================================
; UCHAR Appex51wVmlaunchHardenedEnterAsm(APPEX_VMLAUNCH_RESTORE_CONTEXT *ctx)
;
; 5.1W trampoline. Unlike AppexVmlaunchSafeEnterAsm, all restore state is
; written into the explicit context supplied by C and protected by Active.
;==============================================================================
Appex51wVmlaunchHardenedEnterAsm PROC
    push rbx
    push rbp
    push rsi
    push rdi
    push r12
    push r13
    push r14
    push r15
    sub rsp, 20h

    mov rbx, rcx
    test rbx, rbx
    jz Appex51wVmlaunchHardenedInvalidContext

    mov QWORD PTR [rbx + 000h], rsp
    mov QWORD PTR [rbx + 030h], 1
    mov rax, OFFSET Appex51wVmlaunchHardenedAfterVmexit
    mov QWORD PTR [rbx + 008h], rax
    mov QWORD PTR [rbx + 038h], 1

    mov rax, cr8
    mov QWORD PTR [rbx + 010h], rax
    mov QWORD PTR [rbx + 040h], 1
    pushfq
    pop rax
    mov QWORD PTR [rbx + 018h], rax
    mov QWORD PTR [rbx + 048h], 1

    vmlaunch

    ; Only VMfail paths return here directly.
    setz al
    setc dl
    movzx eax, al
    shl dl, 1
    or al, dl
    jmp Appex51wVmlaunchHardenedReturn

Appex51wVmlaunchHardenedAfterVmexit:
    xor eax, eax
    jmp Appex51wVmlaunchHardenedReturn

Appex51wVmlaunchHardenedInvalidContext:
    mov eax, 3

Appex51wVmlaunchHardenedReturn:
    add rsp, 20h
    pop r15
    pop r14
    pop r13
    pop r12
    pop rdi
    pop rsi
    pop rbp
    pop rbx
    ret
Appex51wVmlaunchHardenedEnterAsm ENDP

;==============================================================================
; Appex51wEntry1VmexitStubAsm - 5.1W hardened context VM-exit stub.
; Captures the first VM-exit and restores through g_51wActiveRestoreContext.
; No C calls, no VMRESUME, no pageable buffers.
;==============================================================================
Appex51wEntry1VmexitStubAsm PROC
    mov r11, QWORD PTR [g_51wActiveRestoreContext]
    test r11, r11
    jz Appex51wEntry1VmexitNoContext

    mov QWORD PTR [r11 + 070h], 1
    mov rax, 1
    mov QWORD PTR [g_51wVmexitPhase], rax

    ; VM_EXIT_REASON encoding 0x4402.
    mov rcx, 04402h
    vmread rax, rcx
    setz dl
    setc r8b
    movzx edx, dl
    shl r8b, 1
    or dl, r8b
    movzx edx, dl
    mov QWORD PTR [g_51wVmreadStatus], rdx
    mov QWORD PTR [g_51wExitReason], rax

    ; EXIT_QUALIFICATION encoding 0x6400.
    mov rcx, 06400h
    vmread rax, rcx
    mov QWORD PTR [g_51wExitQualification], rax

    ; GUEST_RIP encoding 0x681E.
    mov rcx, 0681Eh
    vmread rax, rcx
    mov QWORD PTR [g_51wGuestRipOnExit], rax

    ; GUEST_RSP encoding 0x681C.
    mov rcx, 0681Ch
    vmread rax, rcx
    mov QWORD PTR [g_51wGuestRspOnExit], rax

    ; GUEST_RFLAGS encoding 0x6820.
    mov rcx, 06820h
    vmread rax, rcx
    mov QWORD PTR [g_51wGuestRflagsOnExit], rax

    mov rax, 2
    mov QWORD PTR [g_51wVmexitPhase], rax

    ; Restore CPU state strictly from the hardened context.
    mov rax, QWORD PTR [r11 + 010h]
    mov cr8, rax
    mov QWORD PTR [r11 + 058h], 1

    mov rax, QWORD PTR [r11 + 018h]
    push rax
    popfq
    mov QWORD PTR [r11 + 060h], 1

    mov QWORD PTR [r11 + 050h], 1
    mov QWORD PTR [r11 + 068h], 1
    mov rsp, QWORD PTR [r11 + 000h]
    jmp QWORD PTR [r11 + 008h]

Appex51wEntry1VmexitNoContext:
    cli
    hlt
    jmp Appex51wEntry1VmexitNoContext
Appex51wEntry1VmexitStubAsm ENDP

;==============================================================================
; UCHAR AppexAsmVmxOffStatus(void)
;
; Executes VMXOFF and returns VMX instruction status using the same compact
; convention used by AppexVmlaunchSafeEnterAsm:
;   0 = success
;   1 = VMfailValid
;   2 = VMfailInvalid
;==============================================================================
AppexAsmVmxOffStatus PROC
    vmxoff
    setz al
    setc dl
    movzx eax, al
    shl dl, 1
    or al, dl
    ret
AppexAsmVmxOffStatus ENDP

;==============================================================================
; AppexVmexitSafeStubAsm — safe diagnostic HOST_RIP target after first VMEXIT
;
; On entry: RSP = HOST_RSP (dedicated nonpaged host stack).
; Captures the first VMEXIT, performs one VMXOFF in C, restores the original
; IOCTL stack, then jumps to the continuation. No VMRESUME and no loop.
;==============================================================================
AppexVmexitSafeStubAsm PROC
    ; RSP starts 16-byte aligned because HOST_RSP is stack top. Keep it aligned
    ; before CALL and reserve Windows x64 shadow space.
    sub rsp, 100h

    ; Save volatile + non-volatile GPRs conservatively.
    mov QWORD PTR [rsp+020h], rax
    mov QWORD PTR [rsp+028h], rcx
    mov QWORD PTR [rsp+030h], rdx
    mov QWORD PTR [rsp+038h], r8
    mov QWORD PTR [rsp+040h], r9
    mov QWORD PTR [rsp+048h], r10
    mov QWORD PTR [rsp+050h], r11
    mov QWORD PTR [rsp+058h], rbx
    mov QWORD PTR [rsp+060h], rbp
    mov QWORD PTR [rsp+068h], rsi
    mov QWORD PTR [rsp+070h], rdi
    mov QWORD PTR [rsp+078h], r12
    mov QWORD PTR [rsp+080h], r13
    mov QWORD PTR [rsp+088h], r14
    mov QWORD PTR [rsp+090h], r15

    call AppexVmexitSafeCapture

    mov rax, QWORD PTR [rsp+020h]
    mov rcx, QWORD PTR [rsp+028h]
    mov rdx, QWORD PTR [rsp+030h]
    mov r8,  QWORD PTR [rsp+038h]
    mov r9,  QWORD PTR [rsp+040h]
    mov r10, QWORD PTR [rsp+048h]
    mov r11, QWORD PTR [rsp+050h]
    mov rbx, QWORD PTR [rsp+058h]
    mov rbp, QWORD PTR [rsp+060h]
    mov rsi, QWORD PTR [rsp+068h]
    mov rdi, QWORD PTR [rsp+070h]
    mov r12, QWORD PTR [rsp+078h]
    mov r13, QWORD PTR [rsp+080h]
    mov r14, QWORD PTR [rsp+088h]
    mov r15, QWORD PTR [rsp+090h]

    mov rsp, QWORD PTR [g_VmlaunchOrigRsp]
    jmp QWORD PTR [g_VmlaunchContRip]
AppexVmexitSafeStubAsm ENDP

;==============================================================================
; AppexVmexitStage0StubAsm — Fase 4.5G freeze diagnostic.
; Minimal absolute VMEXIT path: NO C call, NO VMREAD, NO DbgPrint, NO VMRESUME.
;
; On VMEXIT entry: RSP = HOST_RSP (nonpaged host stack).
;
;  1. Write marker g_SafeStageMarker = 0xE1000001
;  2. VMXOFF directly (inline, no call)
;  3. Save VMXOFF status to g_SafeStageVmxoffStatus
;  4. Restore RSP from g_VmlaunchOrigRsp
;  5. jmp g_VmlaunchContRip
;
; Does NOT save/restore GPRs (no call, no stack use).
;==============================================================================
AppexVmexitStage0StubAsm PROC
    ; Breadcrumb first: CPU reached HOST_RIP after VMEXIT.
    mov rax, 0B0000006h
    mov QWORD PTR [g_Stage0Breadcrumb], rax

    ; Step 1: Write marker to global nonpaged memory
    mov rax, 0E1000001h
    mov QWORD PTR [g_SafeStageMarker], rax

    ; Step 2: VMXOFF inline — same encoding as AppexAsmVmxOffStatus
    vmxoff
    setz al
    setc dl
    movzx eax, al
    shl dl, 1
    or al, dl
    movzx eax, al

    ; Step 3: Store VMXOFF status to global
    mov QWORD PTR [g_SafeStageVmxoffStatus], rax
    mov QWORD PTR [g_Stage0VmxoffStatus], rax
    mov rcx, 0B0000007h
    mov QWORD PTR [g_Stage0Breadcrumb], rcx

    ; Step 4: Restore original RSP
    mov rsp, QWORD PTR [g_VmlaunchOrigRsp]

    ; Step 5: Jump to continuation (AppexVmlaunchSafeAfterVmexit)
    jmp QWORD PTR [g_VmlaunchContRip]
AppexVmexitStage0StubAsm ENDP

;==============================================================================
; AppexVmexitStage0ANoVmxoffStubAsm - Fase 4.5K diagnostic stub.
; Minimal VMEXIT path without VMXOFF. The CPU remains in VMX root operation
; until C executes AppexAsmVmxOffStatus after the trampoline returns.
;
; NO VMXOFF, NO VMREAD, NO call C, NO DbgPrint, NO VMRESUME.
;==============================================================================
AppexVmexitStage0ANoVmxoffStubAsm PROC
    ; CPU reached HOST_RIP after VMEXIT.
    mov rax, 0B0000006h
    mov QWORD PTR [g_Stage0Breadcrumb], rax

    ; Preserve the original Stage0 success marker.
    mov rax, 0E1000001h
    mov QWORD PTR [g_SafeStageMarker], rax

    ; Stage0A intentionally skips VMXOFF in the VMEXIT stub.
    mov rax, 0B000000Ah
    mov QWORD PTR [g_Stage0Breadcrumb], rax

    mov rsp, QWORD PTR [g_VmlaunchOrigRsp]
    jmp QWORD PTR [g_VmlaunchContRip]
AppexVmexitStage0ANoVmxoffStubAsm ENDP

;==============================================================================
; AppexVmexitStage0BVmxoffStubAsm - Fase 4.5L diagnostic stub.
; Minimal VMEXIT path with VMXOFF and CR4.VMXE clear entirely in ASM.
; No C code executes while CPU is still in VMX root operation.
;
; Steps:
;   1. Write success marker (g_SafeStageMarker = 0xE1000001)
;   2. VMXOFF inline
;   3. Save VMXOFF status
;   4. Clear CR4.VMXE (bit 13)
;   5. Restore RSP from g_VmlaunchOrigRsp
;   6. Jump to g_VmlaunchContRip
;
; NO VMREAD, NO call C, NO DbgPrint, NO VMRESUME.
;==============================================================================
AppexVmexitStage0BVmxoffStubAsm PROC
    ; CPU reached HOST_RIP after VMEXIT.
    mov rax, 0B0000006h
    mov QWORD PTR [g_Stage0Breadcrumb], rax

    ; Step 1: success marker
    mov rax, 0E1000001h
    mov QWORD PTR [g_SafeStageMarker], rax

    ; Step 2: VMXOFF inline
    vmxoff
    setz al
    setc dl
    movzx eax, al
    shl dl, 1
    or al, dl
    movzx eax, al

    ; Step 3: Save VMXOFF status
    mov QWORD PTR [g_SafeStageVmxoffStatus], rax
    mov QWORD PTR [g_Stage0VmxoffStatus], rax
    mov rcx, 0B0000007h
    mov QWORD PTR [g_Stage0Breadcrumb], rcx

    ; Step 4: Clear CR4.VMXE (bit 13)
    mov rax, cr4
    mov rcx, 0FFFFFFFFFFFFDFFFh
    and rax, rcx
    mov cr4, rax

    ; Step 5: Restore original RSP
    mov rsp, QWORD PTR [g_VmlaunchOrigRsp]

    ; Step 6: Jump to continuation (AppexVmlaunchSafeAfterVmexit)
    jmp QWORD PTR [g_VmlaunchContRip]
AppexVmexitStage0BVmxoffStubAsm ENDP

;==============================================================================
; AppexVmexitStage0CRestoreStateStubAsm - Fase 4.5M diagnostic stub.
; VMXOFF + CR4.VMXE clear + CR8/RFLAGS restore entirely in ASM before C runs.
;
; NO VMREAD, NO call C, NO DbgPrint, NO VMRESUME.
;==============================================================================
AppexVmexitStage0CRestoreStateStubAsm PROC
    ; CPU reached HOST_RIP after VMEXIT.
    mov rax, 0B0000006h
    mov QWORD PTR [g_Stage0Breadcrumb], rax

    ; Stage0 success marker.
    mov rax, 0E1000001h
    mov QWORD PTR [g_SafeStageMarker], rax

    ; VMXOFF inline.
    vmxoff
    setz al
    setc dl
    movzx eax, al
    shl dl, 1
    or al, dl
    movzx eax, al
    mov QWORD PTR [g_SafeStageVmxoffStatus], rax
    mov QWORD PTR [g_Stage0VmxoffStatus], rax

    ; Clear CR4.VMXE (bit 13).
    mov rax, cr4
    mov rcx, 0FFFFFFFFFFFFDFFFh
    and rax, rcx
    mov cr4, rax

    ; Capture and restore CR8 before returning to C.
    mov rax, cr8
    mov QWORD PTR [g_VmlaunchCr8BeforeReturn], rax
    mov rax, QWORD PTR [g_VmlaunchSavedCr8]
    mov cr8, rax
    mov rax, cr8
    mov QWORD PTR [g_VmlaunchCr8AfterRestore], rax
    mov rcx, 0B000000Ch
    mov QWORD PTR [g_Stage0Breadcrumb], rcx

    ; Capture and restore RFLAGS before returning to C.
    pushfq
    pop rax
    mov QWORD PTR [g_VmlaunchRflagsBeforeRestore], rax
    mov rax, QWORD PTR [g_VmlaunchSavedRflags]
    push rax
    popfq
    pushfq
    pop rax
    mov QWORD PTR [g_VmlaunchRflagsAfterRestore], rax
    mov rcx, 0B000000Dh
    mov QWORD PTR [g_Stage0Breadcrumb], rcx

    ; Windows x64 expects DF=0 before returning to compiler-generated C code.
    cld

    mov rcx, 0B0000007h
    mov QWORD PTR [g_Stage0Breadcrumb], rcx

    mov rsp, QWORD PTR [g_VmlaunchOrigRsp]
    jmp QWORD PTR [g_VmlaunchContRip]
AppexVmexitStage0CRestoreStateStubAsm ENDP

;==============================================================================
; AppexVmexitStage1ExitReasonStubAsm - Fase 4.5N minimal VMEXIT capture.
; Reads VM_EXIT_REASON and VM_EXIT_INSTRUCTION_LEN, plus optional diagnostic
; fields, then follows the Stage0C restore path. No C call, no DbgPrint,
; no VMRESUME.
;==============================================================================
AppexVmexitStage1ExitReasonStubAsm PROC
    ; CPU reached HOST_RIP after VMEXIT.
    mov rax, 0B0000006h
    mov QWORD PTR [g_Stage0Breadcrumb], rax

    ; Stage marker for the existing result path.
    mov rax, 0E1000001h
    mov QWORD PTR [g_SafeStageMarker], rax

    ; VM_EXIT_REASON encoding 0x4402.
    mov rcx, 04402h
    vmread rax, rcx
    setz dl
    setc r8b
    movzx edx, dl
    shl r8b, 1
    or dl, r8b
    movzx edx, dl
    mov QWORD PTR [g_Stage1VmreadStatusExitReason], rdx
    mov QWORD PTR [g_Stage1ExitReason], rax

    ; VM_EXIT_INSTRUCTION_LEN encoding 0x440C.
    mov rcx, 0440Ch
    vmread rax, rcx
    setz dl
    setc r8b
    movzx edx, dl
    shl r8b, 1
    or dl, r8b
    movzx edx, dl
    mov QWORD PTR [g_Stage1VmreadStatusInstructionLen], rdx
    mov QWORD PTR [g_Stage1InstructionLen], rax

    ; EXIT_QUALIFICATION encoding 0x6400.
    mov rcx, 06400h
    vmread rax, rcx
    setz dl
    setc r8b
    movzx edx, dl
    shl r8b, 1
    or dl, r8b
    movzx edx, dl
    mov QWORD PTR [g_Stage1VmreadStatusExitQualification], rdx
    mov QWORD PTR [g_Stage1ExitQualification], rax

    ; GUEST_RIP encoding 0x681E.
    mov rcx, 0681Eh
    vmread rax, rcx
    setz dl
    setc r8b
    movzx edx, dl
    shl r8b, 1
    or dl, r8b
    movzx edx, dl
    mov QWORD PTR [g_Stage1VmreadStatusGuestRip], rdx
    mov QWORD PTR [g_Stage1GuestRip], rax

    ; GUEST_RSP encoding 0x681C.
    mov rcx, 0681Ch
    vmread rax, rcx
    setz dl
    setc r8b
    movzx edx, dl
    shl r8b, 1
    or dl, r8b
    movzx edx, dl
    mov QWORD PTR [g_Stage1VmreadStatusGuestRsp], rdx
    mov QWORD PTR [g_Stage1GuestRsp], rax

    ; VMXOFF inline.
    vmxoff
    setz al
    setc dl
    movzx eax, al
    shl dl, 1
    or al, dl
    movzx eax, al
    mov QWORD PTR [g_SafeStageVmxoffStatus], rax
    mov QWORD PTR [g_Stage0VmxoffStatus], rax

    ; Clear CR4.VMXE (bit 13).
    mov rax, cr4
    mov rcx, 0FFFFFFFFFFFFDFFFh
    and rax, rcx
    mov cr4, rax

    ; Restore CR8 before returning to C.
    mov rax, cr8
    mov QWORD PTR [g_VmlaunchCr8BeforeReturn], rax
    mov rax, QWORD PTR [g_VmlaunchSavedCr8]
    mov cr8, rax
    mov rax, cr8
    mov QWORD PTR [g_VmlaunchCr8AfterRestore], rax
    mov rcx, 0B000000Ch
    mov QWORD PTR [g_Stage0Breadcrumb], rcx

    ; Restore RFLAGS before returning to C.
    pushfq
    pop rax
    mov QWORD PTR [g_VmlaunchRflagsBeforeRestore], rax
    mov rax, QWORD PTR [g_VmlaunchSavedRflags]
    push rax
    popfq
    pushfq
    pop rax
    mov QWORD PTR [g_VmlaunchRflagsAfterRestore], rax
    mov rcx, 0B000000Dh
    mov QWORD PTR [g_Stage0Breadcrumb], rcx

    cld

    mov rcx, 0B0000007h
    mov QWORD PTR [g_Stage0Breadcrumb], rcx

    mov rsp, QWORD PTR [g_VmlaunchOrigRsp]
    jmp QWORD PTR [g_VmlaunchContRip]
AppexVmexitStage1ExitReasonStubAsm ENDP

;==============================================================================
; AppexVmexitStage2AdvanceRipStubAsm - Fase 4.5O minimal GUEST_RIP advance.
; Reads CPUID VMEXIT fields, writes GUEST_RIP += VM_EXIT_INSTRUCTION_LEN,
; verifies readback, then follows the Stage0C restore path. No C call,
; no DbgPrint, no VMRESUME.
;==============================================================================
AppexVmexitStage2AdvanceRipStubAsm PROC
    ; CPU reached HOST_RIP after VMEXIT.
    mov rax, 0B0000006h
    mov QWORD PTR [g_Stage0Breadcrumb], rax

    ; Stage marker for the existing result path.
    mov rax, 0E1000001h
    mov QWORD PTR [g_SafeStageMarker], rax

    ; VM_EXIT_REASON encoding 0x4402.
    mov rcx, 04402h
    vmread rax, rcx
    setz dl
    setc r8b
    movzx edx, dl
    shl r8b, 1
    or dl, r8b
    movzx edx, dl
    mov QWORD PTR [g_Stage2VmreadStatusExitReason], rdx
    mov QWORD PTR [g_Stage2ExitReason], rax

    ; VM_EXIT_INSTRUCTION_LEN encoding 0x440C.
    mov rcx, 0440Ch
    vmread rax, rcx
    setz dl
    setc r8b
    movzx edx, dl
    shl r8b, 1
    or dl, r8b
    movzx edx, dl
    mov QWORD PTR [g_Stage2VmreadStatusInstructionLen], rdx
    mov QWORD PTR [g_Stage2InstructionLen], rax

    ; GUEST_RIP before advance, encoding 0x681E.
    mov rcx, 0681Eh
    vmread rax, rcx
    setz dl
    setc r8b
    movzx edx, dl
    shl r8b, 1
    or dl, r8b
    movzx edx, dl
    mov QWORD PTR [g_Stage2VmreadStatusGuestRipBefore], rdx
    mov QWORD PTR [g_Stage2GuestRipBefore], rax

    ; GuestRipExpected = GuestRipBefore + VM_EXIT_INSTRUCTION_LEN.
    mov r9, rax
    add r9, QWORD PTR [g_Stage2InstructionLen]
    mov QWORD PTR [g_Stage2GuestRipExpected], r9

    ; VMWRITE GUEST_RIP, GuestRipExpected. GUEST_RIP encoding 0x681E.
    mov rcx, 0681Eh
    mov rax, r9
    vmwrite rcx, rax
    setz dl
    setc r8b
    movzx edx, dl
    shl r8b, 1
    or dl, r8b
    movzx edx, dl
    mov QWORD PTR [g_Stage2VmwriteStatusGuestRip], rdx

    ; Read GUEST_RIP again to confirm writeback.
    mov rcx, 0681Eh
    vmread rax, rcx
    setz dl
    setc r8b
    movzx edx, dl
    shl r8b, 1
    or dl, r8b
    movzx edx, dl
    mov QWORD PTR [g_Stage2VmreadStatusGuestRipAfter], rdx
    mov QWORD PTR [g_Stage2GuestRipAfterVmwrite], rax

    ; VMXOFF inline.
    vmxoff
    setz al
    setc dl
    movzx eax, al
    shl dl, 1
    or al, dl
    movzx eax, al
    mov QWORD PTR [g_SafeStageVmxoffStatus], rax
    mov QWORD PTR [g_Stage0VmxoffStatus], rax

    ; Clear CR4.VMXE (bit 13).
    mov rax, cr4
    mov rcx, 0FFFFFFFFFFFFDFFFh
    and rax, rcx
    mov cr4, rax

    ; Restore CR8 before returning to C.
    mov rax, cr8
    mov QWORD PTR [g_VmlaunchCr8BeforeReturn], rax
    mov rax, QWORD PTR [g_VmlaunchSavedCr8]
    mov cr8, rax
    mov rax, cr8
    mov QWORD PTR [g_VmlaunchCr8AfterRestore], rax
    mov rcx, 0B000000Ch
    mov QWORD PTR [g_Stage0Breadcrumb], rcx

    ; Restore RFLAGS before returning to C.
    pushfq
    pop rax
    mov QWORD PTR [g_VmlaunchRflagsBeforeRestore], rax
    mov rax, QWORD PTR [g_VmlaunchSavedRflags]
    push rax
    popfq
    pushfq
    pop rax
    mov QWORD PTR [g_VmlaunchRflagsAfterRestore], rax
    mov rcx, 0B000000Dh
    mov QWORD PTR [g_Stage0Breadcrumb], rcx

    cld

    mov rcx, 0B0000007h
    mov QWORD PTR [g_Stage0Breadcrumb], rcx

    mov rsp, QWORD PTR [g_VmlaunchOrigRsp]
    jmp QWORD PTR [g_VmlaunchContRip]
AppexVmexitStage2AdvanceRipStubAsm ENDP

;==============================================================================
; UCHAR AppexAsmInvept(ULONG64 Type, PVOID Descriptor)
;
; Executes INVEPT <type>, <descriptor>.
; RCX = Type (0 = single-context, 1 = all-contexts)
; RDX = Pointer to 16-byte INVEPT descriptor (EPTP + reserved)
;
; Return AL:
;   0 = success (ZF=0, CF=0)
;   1 = VMfailValid (ZF=1)
;   2 = VMfailInvalid (CF=1)
;==============================================================================
AppexAsmInvept PROC
    invept rcx, oword ptr [rdx]
    setz al
    setc dl
    movzx eax, al
    shl dl, 1
    or al, dl
    ret
AppexAsmInvept ENDP

;==============================================================================
; AppexVmlaunchFirstCpuidExitStub - Fase 4.8A first clean VMLAUNCH CPUID exit.
; Captures VM_EXIT_REASON, EXIT_QUALIFICATION, GUEST_RIP, GUEST_RSP,
; GUEST_RFLAGS, VM_EXIT_INSTRUCTION_LEN, then VMXOFF + CR4 restore + return.
; No C call, no DbgPrint, no VMRESUME, no Stage0/Stage1/Stage2 globals used.
;==============================================================================
AppexVmlaunchFirstCpuidExitStub PROC
    ; Set phase marker: in stub.
    mov rax, 1
    mov QWORD PTR [g_FirstLaunchPhase], rax

    ; VM_EXIT_REASON encoding 0x4402.
    mov rcx, 04402h
    vmread rax, rcx
    setz dl
    setc r8b
    movzx edx, dl
    shl r8b, 1
    or dl, r8b
    movzx edx, dl
    mov QWORD PTR [g_FirstLaunchVmreadStatus], rdx
    mov QWORD PTR [g_FirstLaunchExitReason], rax

    ; EXIT_QUALIFICATION encoding 0x6400.
    mov rcx, 06400h
    vmread rax, rcx
    mov QWORD PTR [g_FirstLaunchExitQualification], rax

    ; GUEST_RIP encoding 0x681E.
    mov rcx, 0681Eh
    vmread rax, rcx
    mov QWORD PTR [g_FirstLaunchGuestRip], rax

    ; GUEST_RSP encoding 0x681C.
    mov rcx, 0681Ch
    vmread rax, rcx
    mov QWORD PTR [g_FirstLaunchGuestRsp], rax

    ; GUEST_RFLAGS encoding 0x6820.
    mov rcx, 06820h
    vmread rax, rcx
    mov QWORD PTR [g_FirstLaunchGuestRflags], rax

    ; VM_EXIT_INSTRUCTION_LEN encoding 0x440C.
    mov rcx, 0440Ch
    vmread rax, rcx
    mov QWORD PTR [g_FirstLaunchInstructionLen], rax

    ; VMXOFF inline.
    vmxoff
    setz al
    setc dl
    movzx eax, al
    shl dl, 1
    or al, dl
    movzx eax, al
    mov QWORD PTR [g_FirstLaunchVmxoffStatus], rax

    ; Clear CR4.VMXE (bit 13).
    mov rax, cr4
    mov rcx, 0FFFFFFFFFFFFDFFFh
    and rax, rcx
    mov cr4, rax

    ; Restore CR8.
    mov rax, QWORD PTR [g_VmlaunchSavedCr8]
    mov cr8, rax

    ; Restore RFLAGS.
    mov rax, QWORD PTR [g_VmlaunchSavedRflags]
    push rax
    popfq

    cld

    ; Set phase marker: returning.
    mov rax, 2
    mov QWORD PTR [g_FirstLaunchPhase], rax

    mov rsp, QWORD PTR [g_VmlaunchOrigRsp]
    jmp QWORD PTR [g_VmlaunchContRip]
AppexVmlaunchFirstCpuidExitStub ENDP

;==============================================================================
; Appex48dFirstVmresumeCpuidHltStub - Fase 4.8D.
; First VMEXIT: CPUID -> read RIP/len -> advance RIP -> one VMRESUME.
; Second VMEXIT: expected HLT -> capture -> VMCLEAR/VMXOFF/restore state.
; No C call, no DbgPrint, no loop, no second VMRESUME.
;==============================================================================
Appex48dFirstVmresumeCpuidHltStub PROC
    mov rax, QWORD PTR [g_48dExitCount]
    inc rax
    mov QWORD PTR [g_48dExitCount], rax
    cmp rax, 1
    je Appex48dFirstExit
    cmp rax, 2
    je Appex48dSecondExit
    jmp Appex48dCleanup

Appex48dFirstExit:
    ; VM_EXIT_REASON encoding 0x4402.
    mov rcx, 04402h
    vmread rax, rcx
    mov QWORD PTR [g_48dFirstExitReason], rax

    ; VM_EXIT_INSTRUCTION_LEN encoding 0x440C.
    mov rcx, 0440Ch
    vmread rax, rcx
    mov QWORD PTR [g_48dFirstInstructionLen], rax

    ; GUEST_RIP encoding 0x681E.
    mov rcx, 0681Eh
    vmread rax, rcx
    mov QWORD PTR [g_48dGuestRipBeforeAdvance], rax

    mov r9, rax
    add r9, QWORD PTR [g_48dFirstInstructionLen]
    mov QWORD PTR [g_48dGuestRipAfterAdvance], r9

    ; MASM operand order used by the existing APPEX stubs is field, value.
    ; RCX = GUEST_RIP field encoding, R9 = GuestRipTarget.
    mov rcx, 0681Eh
    vmwrite rcx, r9
    setz al
    setc dl
    movzx eax, al
    shl dl, 1
    or al, dl
    movzx eax, al
    mov QWORD PTR [g_48dVmwriteGuestRipStatus], rax
    test rax, rax
    jne Appex48dCleanup

    ; Read GUEST_RIP back before VMRESUME. If it did not advance to the
    ; target value, skip VMRESUME and return a controlled failure.
    mov rcx, 0681Eh
    vmread rax, rcx
    setz dl
    setc r8b
    movzx edx, dl
    shl r8b, 1
    or dl, r8b
    movzx edx, dl
    mov QWORD PTR [g_48dVmreadGuestRipAfterWriteStatus], rdx
    mov QWORD PTR [g_48dGuestRipReadbackAfterWrite], rax
    xor r10, r10
    cmp rax, QWORD PTR [g_48dGuestRipAfterAdvance]
    sete r10b
    mov QWORD PTR [g_48dGuestRipReadbackMatchesTarget], r10
    test rdx, rdx
    jne Appex48dCleanup
    test r10, r10
    je Appex48dCleanup

    mov rax, QWORD PTR [g_48dVmresumeCount]
    inc rax
    mov QWORD PTR [g_48dVmresumeCount], rax

    vmresume

    ; VMRESUME returns here only on VMfail.
    setz al
    setc dl
    movzx eax, al
    shl dl, 1
    or al, dl
    movzx eax, al
    mov QWORD PTR [g_48dVmresumeStatus], rax
    mov rcx, 04400h
    vmread rax, rcx
    mov QWORD PTR [g_48dVmInstructionErrorAfterResume], rax
    jmp Appex48dCleanup

Appex48dSecondExit:
    ; VM_EXIT_REASON encoding 0x4402.
    mov rcx, 04402h
    vmread rax, rcx
    mov QWORD PTR [g_48dSecondExitReason], rax

    ; VM_EXIT_INSTRUCTION_LEN encoding 0x440C.
    mov rcx, 0440Ch
    vmread rax, rcx
    mov QWORD PTR [g_48dSecondInstructionLen], rax

    ; Final GUEST_RIP/RSP/RFLAGS.
    mov rcx, 0681Eh
    vmread rax, rcx
    mov QWORD PTR [g_48dFinalGuestRip], rax
    mov rcx, 0681Ch
    vmread rax, rcx
    mov QWORD PTR [g_48dFinalGuestRsp], rax
    mov rcx, 06820h
    vmread rax, rcx
    mov QWORD PTR [g_48dFinalGuestRflags], rax

Appex48dCleanup:
    ; Best-effort VMCLEAR before VMXOFF. The C path also handles launch VMfail.
    vmclear QWORD PTR [g_48dVmcsPa]
    setz al
    setc dl
    movzx eax, al
    shl dl, 1
    or al, dl
    movzx eax, al
    mov QWORD PTR [g_48dFinalVmclearStatus], rax

    vmxoff
    setz al
    setc dl
    movzx eax, al
    shl dl, 1
    or al, dl
    movzx eax, al
    mov QWORD PTR [g_48dVmxoffStatus], rax

    ; Clear CR4.VMXE (bit 13).
    mov rax, cr4
    mov rcx, 0FFFFFFFFFFFFDFFFh
    and rax, rcx
    mov cr4, rax

    ; Restore CR8.
    mov rax, QWORD PTR [g_VmlaunchSavedCr8]
    mov cr8, rax

    ; Restore RFLAGS and clear DF before returning to Windows C/IO manager.
    mov rax, QWORD PTR [g_VmlaunchSavedRflags]
    push rax
    popfq
    cld

    mov rsp, QWORD PTR [g_VmlaunchOrigRsp]
    jmp QWORD PTR [g_VmlaunchContRip]
Appex48dFirstVmresumeCpuidHltStub ENDP

;==============================================================================
; Appex48eLimitedVmexitLoopCpuidCpuidHltStub - Fase 4.8E.
; Guest bytes: CPUID; CPUID; HLT. At most two VMRESUMEs.
; No C call, no DbgPrint, no unbounded loop.
;==============================================================================
Appex48eLimitedVmexitLoopCpuidCpuidHltStub PROC
    mov rax, QWORD PTR [g_48eExitCount]
    inc rax
    mov QWORD PTR [g_48eExitCount], rax
    cmp rax, 3
    ja Appex48eCleanup

    mov rbx, rax
    dec rbx

    ; VM_EXIT_REASON encoding 0x4402.
    mov rcx, 04402h
    vmread rax, rcx
    lea r12, g_48eExitReason
    mov QWORD PTR [r12 + rbx * 8], rax
    mov r11, rax
    and r11, 0FFFFh

    ; VM_EXIT_INSTRUCTION_LEN encoding 0x440C.
    mov rcx, 0440Ch
    vmread rax, rcx
    lea r12, g_48eExitInstructionLen
    mov QWORD PTR [r12 + rbx * 8], rax

    ; GUEST_RIP encoding 0x681E.
    mov rcx, 0681Eh
    vmread rax, rcx
    lea r12, g_48eExitRipBeforeAdvance
    mov QWORD PTR [r12 + rbx * 8], rax

    cmp r11, 0Ah
    je Appex48eCpuidExit
    cmp r11, 0Ch
    je Appex48eCleanup
    jmp Appex48eCleanup

Appex48eCpuidExit:
    mov rax, QWORD PTR [g_48eVmresumeCount]
    cmp rax, 2
    jae Appex48eCleanup

    lea r12, g_48eExitRipBeforeAdvance
    mov r9, QWORD PTR [r12 + rbx * 8]
    lea r12, g_48eExitInstructionLen
    add r9, QWORD PTR [r12 + rbx * 8]
    lea r12, g_48eExitRipTarget
    mov QWORD PTR [r12 + rbx * 8], r9

    ; MASM operand order used by APPEX stubs: field, value.
    ; RCX = GUEST_RIP field encoding, R9 = GuestRipTarget.
    mov rcx, 0681Eh
    vmwrite rcx, r9
    setz al
    setc dl
    movzx eax, al
    shl dl, 1
    or al, dl
    movzx eax, al
    lea r12, g_48eVmwriteGuestRipStatus
    mov QWORD PTR [r12 + rbx * 8], rax
    test rax, rax
    jne Appex48eCleanup

    mov rcx, 0681Eh
    vmread rax, rcx
    setz dl
    setc r8b
    movzx edx, dl
    shl r8b, 1
    or dl, r8b
    movzx edx, dl
    lea r12, g_48eVmreadGuestRipAfterWriteStatus
    mov QWORD PTR [r12 + rbx * 8], rdx
    lea r12, g_48eExitRipReadbackAfterWrite
    mov QWORD PTR [r12 + rbx * 8], rax
    xor r10, r10
    lea r12, g_48eExitRipTarget
    cmp rax, QWORD PTR [r12 + rbx * 8]
    sete r10b
    lea r12, g_48eExitRipReadbackMatchesTarget
    mov QWORD PTR [r12 + rbx * 8], r10
    test rdx, rdx
    jne Appex48eCleanup
    test r10, r10
    je Appex48eCleanup

    mov rax, QWORD PTR [g_48eVmresumeCount]
    inc rax
    mov QWORD PTR [g_48eVmresumeCount], rax

    vmresume

    ; VMRESUME returns here only on VMfail.
    setz al
    setc dl
    movzx eax, al
    shl dl, 1
    or al, dl
    movzx eax, al
    mov QWORD PTR [g_48eVmresumeStatus], rax
    mov rcx, 04400h
    vmread rax, rcx
    mov QWORD PTR [g_48eVmInstructionErrorAfterResume], rax

Appex48eCleanup:
    vmclear QWORD PTR [g_48eVmcsPa]
    setz al
    setc dl
    movzx eax, al
    shl dl, 1
    or al, dl
    movzx eax, al
    mov QWORD PTR [g_48eFinalVmclearStatus], rax

    vmxoff
    setz al
    setc dl
    movzx eax, al
    shl dl, 1
    or al, dl
    movzx eax, al
    mov QWORD PTR [g_48eVmxoffStatus], rax

    mov rax, cr4
    mov rcx, 0FFFFFFFFFFFFDFFFh
    and rax, rcx
    mov cr4, rax

    mov rax, QWORD PTR [g_VmlaunchSavedCr8]
    mov cr8, rax

    mov rax, QWORD PTR [g_VmlaunchSavedRflags]
    push rax
    popfq
    cld

    mov rsp, QWORD PTR [g_VmlaunchOrigRsp]
    jmp QWORD PTR [g_VmlaunchContRip]
Appex48eLimitedVmexitLoopCpuidCpuidHltStub ENDP

;==============================================================================
; Appex48fCpuidEmulationBasicStub - Fase 4.8F.
; First VMEXIT: CPUID -> save GPRs -> emul CPUID leaf0 -> set GPRs ->
; advance RIP -> one VMRESUME. Second VMEXIT: HLT -> capture -> VMCLEAR/VMXOFF.
; No C call, no DbgPrint, no second VMRESUME.
;==============================================================================
Appex48fCpuidEmulationBasicStub PROC
    ; Save guest GPRs immediately. VMEXIT enters with guest GPR values, while
    ; the host nonvolatile registers are restored later by AppexVmlaunchSafeEnterAsm.
    mov QWORD PTR [g_48fGuestContext + 000h], rax
    mov QWORD PTR [g_48fGuestContext + 008h], rcx
    mov QWORD PTR [g_48fGuestContext + 010h], rdx
    mov QWORD PTR [g_48fGuestContext + 018h], rbx
    mov QWORD PTR [g_48fGuestContext + 028h], rbp
    mov QWORD PTR [g_48fGuestContext + 030h], rsi
    mov QWORD PTR [g_48fGuestContext + 038h], rdi
    mov QWORD PTR [g_48fGuestContext + 040h], r8
    mov QWORD PTR [g_48fGuestContext + 048h], r9
    mov QWORD PTR [g_48fGuestContext + 050h], r10
    mov QWORD PTR [g_48fGuestContext + 058h], r11
    mov QWORD PTR [g_48fGuestContext + 060h], r12
    mov QWORD PTR [g_48fGuestContext + 068h], r13
    mov QWORD PTR [g_48fGuestContext + 070h], r14
    mov QWORD PTR [g_48fGuestContext + 078h], r15

    ; Check if this is first VMEXIT (g_48fVmresumeCount == 0).
    mov r8, QWORD PTR [g_48fVmresumeCount]
    test r8, r8
    jnz Appex48fSecondExit

    ; === First VMEXIT (CPUID) ===
    ; Save input GPRs (RAX=CPUID leaf, RCX=subleaf)
    mov rax, QWORD PTR [g_48fGuestContext + 000h]
    mov QWORD PTR [g_48fGprRax], rax
    mov rax, QWORD PTR [g_48fGuestContext + 008h]
    mov QWORD PTR [g_48fGprRcx], rax

    ; Emulate CPUID leaf 0: EAX=1, vendor="APPEXHYPERV!"
    ; EBX='APPE'=0x45505041, EDX='XHYP'=0x50594858, ECX='ERV!'=0x21565245
    mov QWORD PTR [g_48fGprResultRax], 1
    mov QWORD PTR [g_48fGprResultRbx], 045505041h
    mov QWORD PTR [g_48fGprResultRdx], 050594858h
    mov QWORD PTR [g_48fGprResultRcx], 021565245h

    ; VM_EXIT_REASON
    mov rcx, 04402h
    vmread r8, rcx
    mov QWORD PTR [g_48fFirstExitReason], r8

    ; VM_EXIT_INSTRUCTION_LEN
    mov rcx, 0440Ch
    vmread r9, rcx
    mov QWORD PTR [g_48fFirstInstLen], r9

    ; GUEST_RIP
    mov rcx, 0681Eh
    vmread r10, rcx
    mov QWORD PTR [g_48fGuestRipBefore], r10

    ; GUEST_RSP
    mov rcx, 0681Ch
    vmread rax, rcx
    mov QWORD PTR [g_48fGuestContext + 020h], rax

    ; GUEST_RFLAGS
    mov rcx, 06820h
    vmread rax, rcx
    mov QWORD PTR [g_48fGuestContext + 080h], rax

    ; GuestRipTarget = RIP + len
    mov r11, r10
    add r11, r9
    mov QWORD PTR [g_48fGuestRipTarget], r11

    ; VMWRITE GUEST_RIP = target
    mov rcx, 0681Eh
    vmwrite rcx, r11
    setz al
    setc dl
    movzx eax, al
    shl dl, 1
    or al, dl
    movzx eax, al
    mov QWORD PTR [g_48fVmwriteStatus], rax
    test rax, rax
    jne Appex48fCleanup

    ; Read back GUEST_RIP
    mov rcx, 0681Eh
    vmread rax, rcx
    setz dl
    setc r8b
    movzx edx, dl
    shl r8b, 1
    or dl, r8b
    movzx edx, dl
    mov QWORD PTR [g_48fVmreadStatus], rdx
    mov QWORD PTR [g_48fGuestRipReadback], rax
    xor r10, r10
    cmp rax, QWORD PTR [g_48fGuestRipTarget]
    sete r10b
    mov QWORD PTR [g_48fGuestRipMatch], r10
    test rdx, rdx
    jne Appex48fCleanup
    test r10, r10
    je Appex48fCleanup

    ; Count the one permitted VMRESUME before restoring guest GPRs.
    mov r8, QWORD PTR [g_48fVmresumeCount]
    inc r8
    mov QWORD PTR [g_48fVmresumeCount], r8

    ; Restore guest GPRs that CPUID must not modify. Do not touch RSP here:
    ; VMRESUME loads guest RSP from the VMCS GUEST_RSP field.
    mov rbp, QWORD PTR [g_48fGuestContext + 028h]
    mov rsi, QWORD PTR [g_48fGuestContext + 030h]
    mov rdi, QWORD PTR [g_48fGuestContext + 038h]
    mov r8,  QWORD PTR [g_48fGuestContext + 040h]
    mov r9,  QWORD PTR [g_48fGuestContext + 048h]
    mov r10, QWORD PTR [g_48fGuestContext + 050h]
    mov r11, QWORD PTR [g_48fGuestContext + 058h]
    mov r12, QWORD PTR [g_48fGuestContext + 060h]
    mov r13, QWORD PTR [g_48fGuestContext + 068h]
    mov r14, QWORD PTR [g_48fGuestContext + 070h]
    mov r15, QWORD PTR [g_48fGuestContext + 078h]

    ; CPUID architectural outputs.
    mov rax, QWORD PTR [g_48fGprResultRax]
    mov rbx, QWORD PTR [g_48fGprResultRbx]
    mov rcx, QWORD PTR [g_48fGprResultRcx]
    mov rdx, QWORD PTR [g_48fGprResultRdx]

    vmresume

    ; VMRESUME returns here only on VMfail
    setz al
    setc dl
    movzx eax, al
    shl dl, 1
    or al, dl
    movzx eax, al
    mov QWORD PTR [g_48fVmxoffStatus], rax
    mov rcx, 04400h
    vmread rax, rcx
    mov QWORD PTR [g_48fVmInstructionErrorAfterResume], rax
    jmp Appex48fCleanup

Appex48fSecondExit:
    ; Second VMEXIT (expected HLT)
    mov rcx, 04402h
    vmread rax, rcx
    mov QWORD PTR [g_48fSecondExitReason], rax

    mov rcx, 0440Ch
    vmread rax, rcx
    mov QWORD PTR [g_48fSecondInstLen], rax

    mov rcx, 0681Eh
    vmread rax, rcx
    mov QWORD PTR [g_48fFinalGuestRip], rax

Appex48fCleanup:
    vmclear QWORD PTR [g_48fVmcsPa]
    setz al
    setc dl
    movzx eax, al
    shl dl, 1
    or al, dl
    movzx eax, al
    mov QWORD PTR [g_48fFinalVmclearStatus], rax

    vmxoff
    setz al
    setc dl
    movzx eax, al
    shl dl, 1
    or al, dl
    movzx eax, al
    mov QWORD PTR [g_48fVmxoffStatus], rax

    ; Clear CR4.VMXE
    mov rax, cr4
    mov rcx, 0FFFFFFFFFFFFDFFFh
    and rax, rcx
    mov cr4, rax

    ; Restore CR8
    mov rax, QWORD PTR [g_VmlaunchSavedCr8]
    mov cr8, rax

    ; Restore RFLAGS
    mov rax, QWORD PTR [g_VmlaunchSavedRflags]
    push rax
    popfq
    cld

    mov rsp, QWORD PTR [g_VmlaunchOrigRsp]
    jmp QWORD PTR [g_VmlaunchContRip]
Appex48fCpuidEmulationBasicStub ENDP

;==============================================================================
; Appex48gCpuidMultiLeafStub - Fase 4.8G.
; Guest bytes: mov eax,0; xor ecx,ecx; cpuid; mov eax,1; xor ecx,ecx; cpuid; hlt.
; At most two VMRESUMEs. CPUID exits call a tiny C handler after saving all guest
; GPRs into g_48fGuestContext; no DbgPrint and no unbounded loop.
;==============================================================================
Appex48gCpuidMultiLeafStub PROC
    ; Save guest GPRs immediately on every VMEXIT.
    mov QWORD PTR [g_48fGuestContext + 000h], rax
    mov QWORD PTR [g_48fGuestContext + 008h], rcx
    mov QWORD PTR [g_48fGuestContext + 010h], rdx
    mov QWORD PTR [g_48fGuestContext + 018h], rbx
    mov QWORD PTR [g_48fGuestContext + 028h], rbp
    mov QWORD PTR [g_48fGuestContext + 030h], rsi
    mov QWORD PTR [g_48fGuestContext + 038h], rdi
    mov QWORD PTR [g_48fGuestContext + 040h], r8
    mov QWORD PTR [g_48fGuestContext + 048h], r9
    mov QWORD PTR [g_48fGuestContext + 050h], r10
    mov QWORD PTR [g_48fGuestContext + 058h], r11
    mov QWORD PTR [g_48fGuestContext + 060h], r12
    mov QWORD PTR [g_48fGuestContext + 068h], r13
    mov QWORD PTR [g_48fGuestContext + 070h], r14
    mov QWORD PTR [g_48fGuestContext + 078h], r15

    mov rax, QWORD PTR [g_48gExitCount]
    inc rax
    mov QWORD PTR [g_48gExitCount], rax
    cmp rax, 3
    ja Appex48gCleanup

    mov rbx, rax
    dec rbx

    ; VM_EXIT_REASON encoding 0x4402.
    mov rcx, 04402h
    vmread rax, rcx
    lea r12, g_48gExitReason
    mov QWORD PTR [r12 + rbx * 8], rax
    mov r11, rax
    and r11, 0FFFFh

    ; VM_EXIT_INSTRUCTION_LEN encoding 0x440C.
    mov rcx, 0440Ch
    vmread rax, rcx
    lea r12, g_48gExitInstructionLen
    mov QWORD PTR [r12 + rbx * 8], rax

    ; GUEST_RIP encoding 0x681E.
    mov rcx, 0681Eh
    vmread rax, rcx
    lea r12, g_48gExitRip
    mov QWORD PTR [r12 + rbx * 8], rax

    ; GUEST_RSP and GUEST_RFLAGS snapshots for context completeness.
    mov rcx, 0681Ch
    vmread rax, rcx
    mov QWORD PTR [g_48fGuestContext + 020h], rax
    mov rcx, 06820h
    vmread rax, rcx
    mov QWORD PTR [g_48fGuestContext + 080h], rax

    cmp r11, 0Ah
    je Appex48gCpuidExit
    cmp r11, 0Ch
    je Appex48gCleanup
    jmp Appex48gCleanup

Appex48gCpuidExit:
    mov rax, QWORD PTR [g_48gCpuidExitCount]
    inc rax
    mov QWORD PTR [g_48gCpuidExitCount], rax

    ; Call Appex48gCpuidHandler(exitIndex, leaf, subleaf) after saving guest GPRs.
    ; RCX/RDX/R8 are Windows x64 args; 32 bytes shadow space, no C debug output.
    sub rsp, 020h
    mov rcx, rbx
    mov rdx, QWORD PTR [g_48fGuestContext + 000h]
    mov r8,  QWORD PTR [g_48fGuestContext + 008h]
    call Appex48gCpuidHandler
    add rsp, 020h

    ; Target RIP = current GUEST_RIP + VM_EXIT_INSTRUCTION_LEN.
    lea r12, g_48gExitRip
    mov r9, QWORD PTR [r12 + rbx * 8]
    lea r12, g_48gExitInstructionLen
    add r9, QWORD PTR [r12 + rbx * 8]
    lea r12, g_48gRipTarget
    mov QWORD PTR [r12 + rbx * 8], r9

    mov rcx, 0681Eh
    vmwrite rcx, r9
    setz al
    setc dl
    movzx eax, al
    shl dl, 1
    or al, dl
    movzx eax, al
    lea r12, g_48gVmwriteGuestRipStatus
    mov QWORD PTR [r12 + rbx * 8], rax
    test rax, rax
    jne Appex48gCleanup

    mov rcx, 0681Eh
    vmread rax, rcx
    setz dl
    setc r8b
    movzx edx, dl
    shl r8b, 1
    or dl, r8b
    movzx edx, dl
    lea r12, g_48gVmreadGuestRipAfterWriteStatus
    mov QWORD PTR [r12 + rbx * 8], rdx
    lea r12, g_48gRipReadback
    mov QWORD PTR [r12 + rbx * 8], rax
    xor r10, r10
    lea r12, g_48gRipTarget
    cmp rax, QWORD PTR [r12 + rbx * 8]
    sete r10b
    lea r12, g_48gRipReadbackMatchesTarget
    mov QWORD PTR [r12 + rbx * 8], r10
    test rdx, rdx
    jne Appex48gCleanup
    test r10, r10
    je Appex48gCleanup

    mov rax, QWORD PTR [g_48gVmresumeCount]
    cmp rax, 2
    jae Appex48gCleanup
    inc rax
    mov QWORD PTR [g_48gVmresumeCount], rax

    ; Restore guest GPRs that CPUID must not modify.
    mov rbp, QWORD PTR [g_48fGuestContext + 028h]
    mov rsi, QWORD PTR [g_48fGuestContext + 030h]
    mov rdi, QWORD PTR [g_48fGuestContext + 038h]
    mov r8,  QWORD PTR [g_48fGuestContext + 040h]
    mov r9,  QWORD PTR [g_48fGuestContext + 048h]
    mov r10, QWORD PTR [g_48fGuestContext + 050h]
    mov r11, QWORD PTR [g_48fGuestContext + 058h]
    mov r12, QWORD PTR [g_48fGuestContext + 060h]
    mov r13, QWORD PTR [g_48fGuestContext + 068h]
    mov r14, QWORD PTR [g_48fGuestContext + 070h]
    mov r15, QWORD PTR [g_48fGuestContext + 078h]

    ; CPUID architectural outputs for this exit index.
    lea r13, g_48gCpuidOutputEax
    mov rax, QWORD PTR [r13 + rbx * 8]
    lea r13, g_48gCpuidOutputEcx
    mov rcx, QWORD PTR [r13 + rbx * 8]
    lea r13, g_48gCpuidOutputEdx
    mov rdx, QWORD PTR [r13 + rbx * 8]
    lea r13, g_48gCpuidOutputEbx
    mov rbx, QWORD PTR [r13 + rbx * 8]
    mov r13, QWORD PTR [g_48fGuestContext + 068h]

    vmresume

    ; VMRESUME returns here only on VMfail.
    setz al
    setc dl
    movzx eax, al
    shl dl, 1
    or al, dl
    movzx eax, al
    mov QWORD PTR [g_48gVmresumeStatus], rax
    mov rcx, 04400h
    vmread rax, rcx
    mov QWORD PTR [g_48gVmInstructionErrorAfterResume], rax

Appex48gCleanup:
    vmclear QWORD PTR [g_48gVmcsPa]
    setz al
    setc dl
    movzx eax, al
    shl dl, 1
    or al, dl
    movzx eax, al
    mov QWORD PTR [g_48gFinalVmclearStatus], rax

    vmxoff
    setz al
    setc dl
    movzx eax, al
    shl dl, 1
    or al, dl
    movzx eax, al
    mov QWORD PTR [g_48gVmxoffStatus], rax

    mov rax, cr4
    mov rcx, 0FFFFFFFFFFFFDFFFh
    and rax, rcx
    mov cr4, rax

    mov rax, QWORD PTR [g_VmlaunchSavedCr8]
    mov cr8, rax

    mov rax, QWORD PTR [g_VmlaunchSavedRflags]
    push rax
    popfq
    cld

    mov rsp, QWORD PTR [g_VmlaunchOrigRsp]
    jmp QWORD PTR [g_VmlaunchContRip]
Appex48gCpuidMultiLeafStub ENDP

;==============================================================================
; Appex48hBasicRdmsrStub - Fase 4.8H.
; Guest bytes: mov ecx, IA32_EFER; rdmsr; hlt. At most one VMRESUME.
; No arbitrary host RDMSR: IA32_EFER is emulated as 0xD01 in EDX:EAX.
;==============================================================================
Appex48hBasicRdmsrStub PROC
    ; Save guest GPRs immediately.
    mov QWORD PTR [g_48fGuestContext + 000h], rax
    mov QWORD PTR [g_48fGuestContext + 008h], rcx
    mov QWORD PTR [g_48fGuestContext + 010h], rdx
    mov QWORD PTR [g_48fGuestContext + 018h], rbx
    mov QWORD PTR [g_48fGuestContext + 028h], rbp
    mov QWORD PTR [g_48fGuestContext + 030h], rsi
    mov QWORD PTR [g_48fGuestContext + 038h], rdi
    mov QWORD PTR [g_48fGuestContext + 040h], r8
    mov QWORD PTR [g_48fGuestContext + 048h], r9
    mov QWORD PTR [g_48fGuestContext + 050h], r10
    mov QWORD PTR [g_48fGuestContext + 058h], r11
    mov QWORD PTR [g_48fGuestContext + 060h], r12
    mov QWORD PTR [g_48fGuestContext + 068h], r13
    mov QWORD PTR [g_48fGuestContext + 070h], r14
    mov QWORD PTR [g_48fGuestContext + 078h], r15

    mov rax, QWORD PTR [g_48hExitCount]
    inc rax
    mov QWORD PTR [g_48hExitCount], rax
    cmp rax, 1
    je Appex48hFirstExit
    cmp rax, 2
    je Appex48hSecondExit
    jmp Appex48hCleanup

Appex48hFirstExit:
    ; VM_EXIT_REASON encoding 0x4402.
    mov rcx, 04402h
    vmread rax, rcx
    mov QWORD PTR [g_48hFirstExitReason], rax
    mov r11, rax
    and r11, 0FFFFh
    cmp r11, 01Fh
    jne Appex48hCleanup

    ; VM_EXIT_INSTRUCTION_LEN encoding 0x440C.
    mov rcx, 0440Ch
    vmread rax, rcx
    mov QWORD PTR [g_48hFirstInstLen], rax

    ; GUEST_RIP encoding 0x681E.
    mov rcx, 0681Eh
    vmread rax, rcx
    mov QWORD PTR [g_48hGuestRipBefore], rax

    ; GUEST_RSP and GUEST_RFLAGS snapshots.
    mov rcx, 0681Ch
    vmread rax, rcx
    mov QWORD PTR [g_48fGuestContext + 020h], rax
    mov rcx, 06820h
    vmread rax, rcx
    mov QWORD PTR [g_48fGuestContext + 080h], rax

    ; RDMSR input: ECX = MSR index. Whitelist only IA32_EFER.
    mov rax, QWORD PTR [g_48fGuestContext + 008h]
    and rax, 0FFFFFFFFh
    mov QWORD PTR [g_48hMsrIndex], rax
    mov r10, 0C0000080h
    cmp rax, r10
    jne Appex48hCleanup

    ; Emulate IA32_EFER = 0xD01. RDMSR returns EDX:EAX.
    mov QWORD PTR [g_48hMsrValue], 0D01h
    mov QWORD PTR [g_48hMsrOutputEax], 0D01h
    mov QWORD PTR [g_48hMsrOutputEdx], 0

    ; GuestRipTarget = RIP + len.
    mov r9, QWORD PTR [g_48hGuestRipBefore]
    add r9, QWORD PTR [g_48hFirstInstLen]
    mov QWORD PTR [g_48hGuestRipTarget], r9

    mov rcx, 0681Eh
    vmwrite rcx, r9
    setz al
    setc dl
    movzx eax, al
    shl dl, 1
    or al, dl
    movzx eax, al
    mov QWORD PTR [g_48hVmwriteStatus], rax
    test rax, rax
    jne Appex48hCleanup

    mov rcx, 0681Eh
    vmread rax, rcx
    setz dl
    setc r8b
    movzx edx, dl
    shl r8b, 1
    or dl, r8b
    movzx edx, dl
    mov QWORD PTR [g_48hVmreadStatus], rdx
    mov QWORD PTR [g_48hGuestRipReadback], rax
    xor r10, r10
    cmp rax, QWORD PTR [g_48hGuestRipTarget]
    sete r10b
    mov QWORD PTR [g_48hGuestRipMatch], r10
    test rdx, rdx
    jne Appex48hCleanup
    test r10, r10
    je Appex48hCleanup

    mov rax, QWORD PTR [g_48hVmresumeCount]
    cmp rax, 1
    jae Appex48hCleanup
    inc rax
    mov QWORD PTR [g_48hVmresumeCount], rax

    ; Restore guest GPRs that RDMSR must not modify.
    mov rcx, QWORD PTR [g_48fGuestContext + 008h]
    mov rbx, QWORD PTR [g_48fGuestContext + 018h]
    mov rbp, QWORD PTR [g_48fGuestContext + 028h]
    mov rsi, QWORD PTR [g_48fGuestContext + 030h]
    mov rdi, QWORD PTR [g_48fGuestContext + 038h]
    mov r8,  QWORD PTR [g_48fGuestContext + 040h]
    mov r9,  QWORD PTR [g_48fGuestContext + 048h]
    mov r10, QWORD PTR [g_48fGuestContext + 050h]
    mov r11, QWORD PTR [g_48fGuestContext + 058h]
    mov r12, QWORD PTR [g_48fGuestContext + 060h]
    mov r13, QWORD PTR [g_48fGuestContext + 068h]
    mov r14, QWORD PTR [g_48fGuestContext + 070h]
    mov r15, QWORD PTR [g_48fGuestContext + 078h]

    ; RDMSR architectural outputs.
    mov rax, QWORD PTR [g_48hMsrOutputEax]
    mov rdx, QWORD PTR [g_48hMsrOutputEdx]

    vmresume

    ; VMRESUME returns here only on VMfail.
    setz al
    setc dl
    movzx eax, al
    shl dl, 1
    or al, dl
    movzx eax, al
    mov QWORD PTR [g_48hVmresumeStatus], rax
    mov rcx, 04400h
    vmread rax, rcx
    mov QWORD PTR [g_48hVmInstructionErrorAfterResume], rax
    jmp Appex48hCleanup

Appex48hSecondExit:
    ; Expected HLT.
    mov rcx, 04402h
    vmread rax, rcx
    mov QWORD PTR [g_48hSecondExitReason], rax

    mov rcx, 0440Ch
    vmread rax, rcx
    mov QWORD PTR [g_48hSecondInstLen], rax

    mov rcx, 0681Eh
    vmread rax, rcx
    mov QWORD PTR [g_48hFinalGuestRip], rax

Appex48hCleanup:
    vmclear QWORD PTR [g_48hVmcsPa]
    setz al
    setc dl
    movzx eax, al
    shl dl, 1
    or al, dl
    movzx eax, al
    mov QWORD PTR [g_48hFinalVmclearStatus], rax

    vmxoff
    setz al
    setc dl
    movzx eax, al
    shl dl, 1
    or al, dl
    movzx eax, al
    mov QWORD PTR [g_48hVmxoffStatus], rax

    mov rax, cr4
    mov rcx, 0FFFFFFFFFFFFDFFFh
    and rax, rcx
    mov cr4, rax

    mov rax, QWORD PTR [g_VmlaunchSavedCr8]
    mov cr8, rax

    mov rax, QWORD PTR [g_VmlaunchSavedRflags]
    push rax
    popfq
    cld

    mov rsp, QWORD PTR [g_VmlaunchOrigRsp]
    jmp QWORD PTR [g_VmlaunchContRip]
Appex48hBasicRdmsrStub ENDP

;==============================================================================
; Appex48iBasicWrmsrStub - Fase 4.8I.
; Guest bytes: mov ecx, IA32_EFER; mov eax, 0xD01; xor edx, edx; wrmsr; hlt.
; At most one VMRESUME. No host WRMSR is executed in this phase.
;==============================================================================
Appex48iBasicWrmsrStub PROC
    ; Save guest GPRs immediately.
    mov QWORD PTR [g_48fGuestContext + 000h], rax
    mov QWORD PTR [g_48fGuestContext + 008h], rcx
    mov QWORD PTR [g_48fGuestContext + 010h], rdx
    mov QWORD PTR [g_48fGuestContext + 018h], rbx
    mov QWORD PTR [g_48fGuestContext + 028h], rbp
    mov QWORD PTR [g_48fGuestContext + 030h], rsi
    mov QWORD PTR [g_48fGuestContext + 038h], rdi
    mov QWORD PTR [g_48fGuestContext + 040h], r8
    mov QWORD PTR [g_48fGuestContext + 048h], r9
    mov QWORD PTR [g_48fGuestContext + 050h], r10
    mov QWORD PTR [g_48fGuestContext + 058h], r11
    mov QWORD PTR [g_48fGuestContext + 060h], r12
    mov QWORD PTR [g_48fGuestContext + 068h], r13
    mov QWORD PTR [g_48fGuestContext + 070h], r14
    mov QWORD PTR [g_48fGuestContext + 078h], r15

    mov rax, QWORD PTR [g_48iExitCount]
    inc rax
    mov QWORD PTR [g_48iExitCount], rax
    cmp rax, 1
    je Appex48iFirstExit
    cmp rax, 2
    je Appex48iSecondExit
    jmp Appex48iCleanup

Appex48iFirstExit:
    ; VM_EXIT_REASON encoding 0x4402.
    mov rcx, 04402h
    vmread rax, rcx
    mov QWORD PTR [g_48iFirstExitReason], rax
    mov r11, rax
    and r11, 0FFFFh
    cmp r11, 020h
    jne Appex48iCleanup

    ; VM_EXIT_INSTRUCTION_LEN encoding 0x440C.
    mov rcx, 0440Ch
    vmread rax, rcx
    mov QWORD PTR [g_48iFirstInstLen], rax

    ; GUEST_RIP encoding 0x681E.
    mov rcx, 0681Eh
    vmread rax, rcx
    mov QWORD PTR [g_48iGuestRipBefore], rax

    ; GUEST_RSP and GUEST_RFLAGS snapshots.
    mov rcx, 0681Ch
    vmread rax, rcx
    mov QWORD PTR [g_48fGuestContext + 020h], rax
    mov rcx, 06820h
    vmread rax, rcx
    mov QWORD PTR [g_48fGuestContext + 080h], rax

    ; WRMSR inputs: ECX=index, EDX:EAX=value. Whitelist IA32_EFER only.
    mov rax, QWORD PTR [g_48fGuestContext + 008h]
    and rax, 0FFFFFFFFh
    mov QWORD PTR [g_48iMsrIndex], rax
    mov r10, 0C0000080h
    cmp rax, r10
    jne Appex48iCleanup

    mov rax, QWORD PTR [g_48fGuestContext + 000h]
    and rax, 0FFFFFFFFh
    mov QWORD PTR [g_48iMsrInputEax], rax
    mov rdx, QWORD PTR [g_48fGuestContext + 010h]
    and rdx, 0FFFFFFFFh
    mov QWORD PTR [g_48iMsrInputEdx], rdx
    shl rdx, 32
    or rdx, rax
    mov QWORD PTR [g_48iMsrWrittenValue], rdx

    ; GuestRipTarget = RIP + len.
    mov r9, QWORD PTR [g_48iGuestRipBefore]
    add r9, QWORD PTR [g_48iFirstInstLen]
    mov QWORD PTR [g_48iGuestRipTarget], r9

    mov rcx, 0681Eh
    vmwrite rcx, r9
    setz al
    setc dl
    movzx eax, al
    shl dl, 1
    or al, dl
    movzx eax, al
    mov QWORD PTR [g_48iVmwriteStatus], rax
    test rax, rax
    jne Appex48iCleanup

    mov rcx, 0681Eh
    vmread rax, rcx
    setz dl
    setc r8b
    movzx edx, dl
    shl r8b, 1
    or dl, r8b
    movzx edx, dl
    mov QWORD PTR [g_48iVmreadStatus], rdx
    mov QWORD PTR [g_48iGuestRipReadback], rax
    xor r10, r10
    cmp rax, QWORD PTR [g_48iGuestRipTarget]
    sete r10b
    mov QWORD PTR [g_48iGuestRipMatch], r10
    test rdx, rdx
    jne Appex48iCleanup
    test r10, r10
    je Appex48iCleanup

    mov rax, QWORD PTR [g_48iVmresumeCount]
    cmp rax, 1
    jae Appex48iCleanup
    inc rax
    mov QWORD PTR [g_48iVmresumeCount], rax

    ; Restore all guest GPRs. WRMSR has no architectural output GPRs.
    mov rax, QWORD PTR [g_48fGuestContext + 000h]
    mov rcx, QWORD PTR [g_48fGuestContext + 008h]
    mov rdx, QWORD PTR [g_48fGuestContext + 010h]
    mov rbx, QWORD PTR [g_48fGuestContext + 018h]
    mov rbp, QWORD PTR [g_48fGuestContext + 028h]
    mov rsi, QWORD PTR [g_48fGuestContext + 030h]
    mov rdi, QWORD PTR [g_48fGuestContext + 038h]
    mov r8,  QWORD PTR [g_48fGuestContext + 040h]
    mov r9,  QWORD PTR [g_48fGuestContext + 048h]
    mov r10, QWORD PTR [g_48fGuestContext + 050h]
    mov r11, QWORD PTR [g_48fGuestContext + 058h]
    mov r12, QWORD PTR [g_48fGuestContext + 060h]
    mov r13, QWORD PTR [g_48fGuestContext + 068h]
    mov r14, QWORD PTR [g_48fGuestContext + 070h]
    mov r15, QWORD PTR [g_48fGuestContext + 078h]

    vmresume

    ; VMRESUME returns here only on VMfail.
    setz al
    setc dl
    movzx eax, al
    shl dl, 1
    or al, dl
    movzx eax, al
    mov QWORD PTR [g_48iVmresumeStatus], rax
    mov rcx, 04400h
    vmread rax, rcx
    mov QWORD PTR [g_48iVmInstructionErrorAfterResume], rax
    jmp Appex48iCleanup

Appex48iSecondExit:
    ; Expected HLT.
    mov rcx, 04402h
    vmread rax, rcx
    mov QWORD PTR [g_48iSecondExitReason], rax

    mov rcx, 0440Ch
    vmread rax, rcx
    mov QWORD PTR [g_48iSecondInstLen], rax

    mov rcx, 0681Eh
    vmread rax, rcx
    mov QWORD PTR [g_48iFinalGuestRip], rax

Appex48iCleanup:
    vmclear QWORD PTR [g_48iVmcsPa]
    setz al
    setc dl
    movzx eax, al
    shl dl, 1
    or al, dl
    movzx eax, al
    mov QWORD PTR [g_48iFinalVmclearStatus], rax

    vmxoff
    setz al
    setc dl
    movzx eax, al
    shl dl, 1
    or al, dl
    movzx eax, al
    mov QWORD PTR [g_48iVmxoffStatus], rax

    mov rax, cr4
    mov rcx, 0FFFFFFFFFFFFDFFFh
    and rax, rcx
    mov cr4, rax

    mov rax, QWORD PTR [g_VmlaunchSavedCr8]
    mov cr8, rax

    mov rax, QWORD PTR [g_VmlaunchSavedRflags]
    push rax
    popfq
    cld

    mov rsp, QWORD PTR [g_VmlaunchOrigRsp]
    jmp QWORD PTR [g_VmlaunchContRip]
Appex48iBasicWrmsrStub ENDP

;==============================================================================
; Appex48jBasicCr3AccessStub - Fase 4.8J.
; Guest bytes: mov rax, 1000h; mov cr3, rax; hlt.
; Emulates MOV CR3,RAX internally only. Host CR3 and VMCS GUEST_CR3 are not
; modified in this phase. At most one VMRESUME.
;==============================================================================
Appex48jBasicCr3AccessStub PROC
    ; Save guest GPRs immediately.
    mov QWORD PTR [g_48fGuestContext + 000h], rax
    mov QWORD PTR [g_48fGuestContext + 008h], rcx
    mov QWORD PTR [g_48fGuestContext + 010h], rdx
    mov QWORD PTR [g_48fGuestContext + 018h], rbx
    mov QWORD PTR [g_48fGuestContext + 028h], rbp
    mov QWORD PTR [g_48fGuestContext + 030h], rsi
    mov QWORD PTR [g_48fGuestContext + 038h], rdi
    mov QWORD PTR [g_48fGuestContext + 040h], r8
    mov QWORD PTR [g_48fGuestContext + 048h], r9
    mov QWORD PTR [g_48fGuestContext + 050h], r10
    mov QWORD PTR [g_48fGuestContext + 058h], r11
    mov QWORD PTR [g_48fGuestContext + 060h], r12
    mov QWORD PTR [g_48fGuestContext + 068h], r13
    mov QWORD PTR [g_48fGuestContext + 070h], r14
    mov QWORD PTR [g_48fGuestContext + 078h], r15

    mov rax, QWORD PTR [g_48jExitCount]
    inc rax
    mov QWORD PTR [g_48jExitCount], rax
    cmp rax, 1
    je Appex48jFirstExit
    cmp rax, 2
    je Appex48jSecondExit
    jmp Appex48jCleanup

Appex48jFirstExit:
    ; VM_EXIT_REASON encoding 0x4402.
    mov rcx, 04402h
    vmread rax, rcx
    mov QWORD PTR [g_48jFirstExitReason], rax
    mov r11, rax
    and r11, 0FFFFh
    cmp r11, 01Ch
    jne Appex48jCleanup

    ; EXIT_QUALIFICATION encoding 0x6400 for CR access decode.
    mov rcx, 06400h
    vmread rax, rcx
    mov QWORD PTR [g_48jFirstExitQualification], rax

    mov r10, rax
    and r10, 0Fh
    mov QWORD PTR [g_48jCrNumber], r10

    mov r10, rax
    shr r10, 4
    and r10, 03h
    mov QWORD PTR [g_48jCrAccessType], r10

    mov r10, rax
    shr r10, 8
    and r10, 0Fh
    mov QWORD PTR [g_48jCrAccessGpr], r10

    cmp QWORD PTR [g_48jCrNumber], 3
    jne Appex48jCleanup
    cmp QWORD PTR [g_48jCrAccessType], 0
    jne Appex48jCleanup
    cmp QWORD PTR [g_48jCrAccessGpr], 0
    jne Appex48jCleanup

    ; VM_EXIT_INSTRUCTION_LEN encoding 0x440C.
    mov rcx, 0440Ch
    vmread rax, rcx
    mov QWORD PTR [g_48jFirstInstLen], rax

    ; GUEST_RIP encoding 0x681E.
    mov rcx, 0681Eh
    vmread rax, rcx
    mov QWORD PTR [g_48jGuestRipBefore], rax

    ; GUEST_RSP and GUEST_RFLAGS snapshots.
    mov rcx, 0681Ch
    vmread rax, rcx
    mov QWORD PTR [g_48fGuestContext + 020h], rax
    mov rcx, 06820h
    vmread rax, rcx
    mov QWORD PTR [g_48fGuestContext + 080h], rax

    ; MOV CR3,RAX input comes from the saved guest RAX. Do not touch host CR3.
    mov rax, QWORD PTR [g_48fGuestContext + 000h]
    mov QWORD PTR [g_48jCr3InputValue], rax
    mov QWORD PTR [g_48jEmulatedGuestCr3], rax
    cmp rax, 01000h
    jne Appex48jCleanup

    ; GuestRipTarget = RIP + len.
    mov r9, QWORD PTR [g_48jGuestRipBefore]
    add r9, QWORD PTR [g_48jFirstInstLen]
    mov QWORD PTR [g_48jGuestRipTarget], r9

    mov rcx, 0681Eh
    vmwrite rcx, r9
    setz al
    setc dl
    movzx eax, al
    shl dl, 1
    or al, dl
    movzx eax, al
    mov QWORD PTR [g_48jVmwriteStatus], rax
    test rax, rax
    jne Appex48jCleanup

    mov rcx, 0681Eh
    vmread rax, rcx
    setz dl
    setc r8b
    movzx edx, dl
    shl r8b, 1
    or dl, r8b
    movzx edx, dl
    mov QWORD PTR [g_48jVmreadStatus], rdx
    mov QWORD PTR [g_48jGuestRipReadback], rax
    xor r10, r10
    cmp rax, QWORD PTR [g_48jGuestRipTarget]
    sete r10b
    mov QWORD PTR [g_48jGuestRipMatch], r10
    test rdx, rdx
    jne Appex48jCleanup
    test r10, r10
    je Appex48jCleanup

    mov rax, QWORD PTR [g_48jVmresumeCount]
    cmp rax, 1
    jae Appex48jCleanup
    inc rax
    mov QWORD PTR [g_48jVmresumeCount], rax

    ; Restore all guest GPRs. MOV CR3 has no output GPRs.
    mov rax, QWORD PTR [g_48fGuestContext + 000h]
    mov rcx, QWORD PTR [g_48fGuestContext + 008h]
    mov rdx, QWORD PTR [g_48fGuestContext + 010h]
    mov rbx, QWORD PTR [g_48fGuestContext + 018h]
    mov rbp, QWORD PTR [g_48fGuestContext + 028h]
    mov rsi, QWORD PTR [g_48fGuestContext + 030h]
    mov rdi, QWORD PTR [g_48fGuestContext + 038h]
    mov r8,  QWORD PTR [g_48fGuestContext + 040h]
    mov r9,  QWORD PTR [g_48fGuestContext + 048h]
    mov r10, QWORD PTR [g_48fGuestContext + 050h]
    mov r11, QWORD PTR [g_48fGuestContext + 058h]
    mov r12, QWORD PTR [g_48fGuestContext + 060h]
    mov r13, QWORD PTR [g_48fGuestContext + 068h]
    mov r14, QWORD PTR [g_48fGuestContext + 070h]
    mov r15, QWORD PTR [g_48fGuestContext + 078h]

    vmresume

    ; VMRESUME returns here only on VMfail.
    setz al
    setc dl
    movzx eax, al
    shl dl, 1
    or al, dl
    movzx eax, al
    mov QWORD PTR [g_48jVmresumeStatus], rax
    mov rcx, 04400h
    vmread rax, rcx
    mov QWORD PTR [g_48jVmInstructionErrorAfterResume], rax
    jmp Appex48jCleanup

Appex48jSecondExit:
    ; Expected HLT.
    mov rcx, 04402h
    vmread rax, rcx
    mov QWORD PTR [g_48jSecondExitReason], rax

    mov rcx, 0440Ch
    vmread rax, rcx
    mov QWORD PTR [g_48jSecondInstLen], rax

    mov rcx, 0681Eh
    vmread rax, rcx
    mov QWORD PTR [g_48jFinalGuestRip], rax

Appex48jCleanup:
    vmclear QWORD PTR [g_48jVmcsPa]
    setz al
    setc dl
    movzx eax, al
    shl dl, 1
    or al, dl
    movzx eax, al
    mov QWORD PTR [g_48jFinalVmclearStatus], rax

    vmxoff
    setz al
    setc dl
    movzx eax, al
    shl dl, 1
    or al, dl
    movzx eax, al
    mov QWORD PTR [g_48jVmxoffStatus], rax

    mov rax, cr4
    mov rcx, 0FFFFFFFFFFFFDFFFh
    and rax, rcx
    mov cr4, rax

    mov rax, QWORD PTR [g_VmlaunchSavedCr8]
    mov cr8, rax

    mov rax, QWORD PTR [g_VmlaunchSavedRflags]
    push rax
    popfq
    cld

    mov rsp, QWORD PTR [g_VmlaunchOrigRsp]
    jmp QWORD PTR [g_VmlaunchContRip]
Appex48jBasicCr3AccessStub ENDP

;==============================================================================
; Appex48kBasicCr0Cr4AccessStub - Fase 4.8K.
; Guest bytes: mov rax, <guest_cr4_value>; mov cr4, rax; hlt.
; Emulates MOV CR4,RAX (or MOV CR0,RAX) internally only.
; Host CR4 and real CR0/CR4 are never modified.
; CR4 guest/host mask (VMCS 0x6002) set to trap bit 0 (VME).
; At most one VMRESUME.
;==============================================================================
Appex48kBasicCr0Cr4AccessStub PROC
    ; Save guest GPRs immediately.
    mov QWORD PTR [g_48fGuestContext + 000h], rax
    mov QWORD PTR [g_48fGuestContext + 008h], rcx
    mov QWORD PTR [g_48fGuestContext + 010h], rdx
    mov QWORD PTR [g_48fGuestContext + 018h], rbx
    mov QWORD PTR [g_48fGuestContext + 028h], rbp
    mov QWORD PTR [g_48fGuestContext + 030h], rsi
    mov QWORD PTR [g_48fGuestContext + 038h], rdi
    mov QWORD PTR [g_48fGuestContext + 040h], r8
    mov QWORD PTR [g_48fGuestContext + 048h], r9
    mov QWORD PTR [g_48fGuestContext + 050h], r10
    mov QWORD PTR [g_48fGuestContext + 058h], r11
    mov QWORD PTR [g_48fGuestContext + 060h], r12
    mov QWORD PTR [g_48fGuestContext + 068h], r13
    mov QWORD PTR [g_48fGuestContext + 070h], r14
    mov QWORD PTR [g_48fGuestContext + 078h], r15

    mov rax, QWORD PTR [g_48kExitCount]
    inc rax
    mov QWORD PTR [g_48kExitCount], rax
    cmp rax, 1
    je Appex48kFirstExit
    cmp rax, 2
    je Appex48kSecondExit
    jmp Appex48kCleanup

Appex48kFirstExit:
    ; VM_EXIT_REASON encoding 0x4402.
    mov rcx, 04402h
    vmread rax, rcx
    mov QWORD PTR [g_48kFirstExitReason], rax
    mov r11, rax
    and r11, 0FFFFh
    cmp r11, 01Ch
    jne Appex48kCleanup

    ; EXIT_QUALIFICATION encoding 0x6400 for CR access decode.
    mov rcx, 06400h
    vmread rax, rcx
    mov QWORD PTR [g_48kFirstExitQualification], rax

    mov r10, rax
    and r10, 0Fh
    mov QWORD PTR [g_48kCrNumber], r10

    mov r10, rax
    shr r10, 4
    and r10, 03h
    mov QWORD PTR [g_48kCrAccessType], r10

    mov r10, rax
    shr r10, 8
    and r10, 0Fh
    mov QWORD PTR [g_48kCrAccessGpr], r10

    ; Accept CR4 or CR0; accessType=0 (MOV to CR); GPR=0 (RAX).
    cmp QWORD PTR [g_48kCrNumber], 4
    je Appex48kCrNumberOk
    cmp QWORD PTR [g_48kCrNumber], 0
    jne Appex48kCleanup
Appex48kCrNumberOk:
    cmp QWORD PTR [g_48kCrAccessType], 0
    jne Appex48kCleanup
    cmp QWORD PTR [g_48kCrAccessGpr], 0
    jne Appex48kCleanup

    ; VM_EXIT_INSTRUCTION_LEN encoding 0x440C.
    mov rcx, 0440Ch
    vmread rax, rcx
    mov QWORD PTR [g_48kFirstInstLen], rax

    ; GUEST_RIP encoding 0x681E.
    mov rcx, 0681Eh
    vmread rax, rcx
    mov QWORD PTR [g_48kGuestRipBefore], rax

    ; GUEST_RSP and GUEST_RFLAGS snapshots.
    mov rcx, 0681Ch
    vmread rax, rcx
    mov QWORD PTR [g_48fGuestContext + 020h], rax
    mov rcx, 06820h
    vmread rax, rcx
    mov QWORD PTR [g_48fGuestContext + 080h], rax

    ; MOV CR4,RAX or MOV CR0,RAX input from saved guest RAX.
    ; Do not touch host CR0/CR4.
    mov rax, QWORD PTR [g_48fGuestContext + 000h]
    mov QWORD PTR [g_48kCrInputValue], rax

    ; Populate emulated CR based on CR number.
    mov r10, QWORD PTR [g_48kCrNumber]
    cmp r10, 4
    jne Appex48kNotCr4
    mov QWORD PTR [g_48kEmulatedGuestCr4], rax
    jmp Appex48kCrCaptureDone
Appex48kNotCr4:
    ; CR number = 0
    mov QWORD PTR [g_48kEmulatedGuestCr0], rax
Appex48kCrCaptureDone:

    ; GuestRipTarget = RIP + len.
    mov r9, QWORD PTR [g_48kGuestRipBefore]
    add r9, QWORD PTR [g_48kFirstInstLen]
    mov QWORD PTR [g_48kGuestRipTarget], r9

    mov rcx, 0681Eh
    vmwrite rcx, r9
    setz al
    setc dl
    movzx eax, al
    shl dl, 1
    or al, dl
    movzx eax, al
    mov QWORD PTR [g_48kVmwriteStatus], rax
    test rax, rax
    jne Appex48kCleanup

    mov rcx, 0681Eh
    vmread rax, rcx
    setz dl
    setc r8b
    movzx edx, dl
    shl r8b, 1
    or dl, r8b
    movzx edx, dl
    mov QWORD PTR [g_48kVmreadStatus], rdx
    mov QWORD PTR [g_48kGuestRipReadback], rax
    xor r10, r10
    cmp rax, QWORD PTR [g_48kGuestRipTarget]
    sete r10b
    mov QWORD PTR [g_48kGuestRipMatch], r10
    test rdx, rdx
    jne Appex48kCleanup
    test r10, r10
    je Appex48kCleanup

    mov rax, QWORD PTR [g_48kVmresumeCount]
    cmp rax, 1
    jae Appex48kCleanup
    inc rax
    mov QWORD PTR [g_48kVmresumeCount], rax

    ; Restore all guest GPRs. MOV CR4/CR0 has no output GPRs.
    mov rax, QWORD PTR [g_48fGuestContext + 000h]
    mov rcx, QWORD PTR [g_48fGuestContext + 008h]
    mov rdx, QWORD PTR [g_48fGuestContext + 010h]
    mov rbx, QWORD PTR [g_48fGuestContext + 018h]
    mov rbp, QWORD PTR [g_48fGuestContext + 028h]
    mov rsi, QWORD PTR [g_48fGuestContext + 030h]
    mov rdi, QWORD PTR [g_48fGuestContext + 038h]
    mov r8,  QWORD PTR [g_48fGuestContext + 040h]
    mov r9,  QWORD PTR [g_48fGuestContext + 048h]
    mov r10, QWORD PTR [g_48fGuestContext + 050h]
    mov r11, QWORD PTR [g_48fGuestContext + 058h]
    mov r12, QWORD PTR [g_48fGuestContext + 060h]
    mov r13, QWORD PTR [g_48fGuestContext + 068h]
    mov r14, QWORD PTR [g_48fGuestContext + 070h]
    mov r15, QWORD PTR [g_48fGuestContext + 078h]

    vmresume

    ; VMRESUME returns here only on VMfail.
    setz al
    setc dl
    movzx eax, al
    shl dl, 1
    or al, dl
    movzx eax, al
    mov QWORD PTR [g_48kVmresumeStatus], rax
    mov rcx, 04400h
    vmread rax, rcx
    mov QWORD PTR [g_48kVmInstructionErrorAfterResume], rax
    jmp Appex48kCleanup

Appex48kSecondExit:
    ; Expected HLT.
    mov rcx, 04402h
    vmread rax, rcx
    mov QWORD PTR [g_48kSecondExitReason], rax

    mov rcx, 0440Ch
    vmread rax, rcx
    mov QWORD PTR [g_48kSecondInstLen], rax

    mov rcx, 0681Eh
    vmread rax, rcx
    mov QWORD PTR [g_48kFinalGuestRip], rax

Appex48kCleanup:
    vmclear QWORD PTR [g_48kVmcsPa]
    setz al
    setc dl
    movzx eax, al
    shl dl, 1
    or al, dl
    movzx eax, al
    mov QWORD PTR [g_48kFinalVmclearStatus], rax

    vmxoff
    setz al
    setc dl
    movzx eax, al
    shl dl, 1
    or al, dl
    movzx eax, al
    mov QWORD PTR [g_48kVmxoffStatus], rax

    mov rax, cr4
    mov rcx, 0FFFFFFFFFFFFDFFFh
    and rax, rcx
    mov cr4, rax

    mov rax, QWORD PTR [g_VmlaunchSavedCr8]
    mov cr8, rax

    mov rax, QWORD PTR [g_VmlaunchSavedRflags]
    push rax
    popfq
    cld

    mov rsp, QWORD PTR [g_VmlaunchOrigRsp]
    jmp QWORD PTR [g_VmlaunchContRip]
Appex48kBasicCr0Cr4AccessStub ENDP

;==============================================================================
; Appex48lBasicEptViolationHandlerStub - Fase 4.8L.
; Guest bytes: mov rax, 6000h; mov rax, [rax]; hlt
; EPT violation expected when reading unmapped GPA 0x6000.
; No VMRESUME - controlled stop on first EPT violation.
;==============================================================================
Appex48lBasicEptViolationHandlerStub PROC
    ; Save guest GPRs immediately.
    mov QWORD PTR [g_48fGuestContext + 000h], rax
    mov QWORD PTR [g_48fGuestContext + 008h], rcx
    mov QWORD PTR [g_48fGuestContext + 010h], rdx
    mov QWORD PTR [g_48fGuestContext + 018h], rbx
    mov QWORD PTR [g_48fGuestContext + 028h], rbp
    mov QWORD PTR [g_48fGuestContext + 030h], rsi
    mov QWORD PTR [g_48fGuestContext + 038h], rdi
    mov QWORD PTR [g_48fGuestContext + 040h], r8
    mov QWORD PTR [g_48fGuestContext + 048h], r9
    mov QWORD PTR [g_48fGuestContext + 050h], r10
    mov QWORD PTR [g_48fGuestContext + 058h], r11
    mov QWORD PTR [g_48fGuestContext + 060h], r12
    mov QWORD PTR [g_48fGuestContext + 068h], r13
    mov QWORD PTR [g_48fGuestContext + 070h], r14
    mov QWORD PTR [g_48fGuestContext + 078h], r15

    inc QWORD PTR [g_48lExitCount]
    cmp QWORD PTR [g_48lExitCount], 1
    jne Appex48lCleanup

    ; VM_EXIT_REASON encoding 0x4402.
    mov rcx, 04402h
    vmread rax, rcx
    mov QWORD PTR [g_48lFirstExitReason], rax
    mov r11, rax
    and r11, 0FFFFh
    cmp r11, 030h
    jne Appex48lCleanup

    ; EXIT_QUALIFICATION encoding 0x6400 for EPT violation decode.
    mov rcx, 06400h
    vmread rax, rcx
    mov QWORD PTR [g_48lFirstExitQualification], rax

    mov r10, rax
    and r10, 1
    mov QWORD PTR [g_48lEptViolationRead], r10

    mov r10, rax
    shr r10, 1
    and r10, 1
    mov QWORD PTR [g_48lEptViolationWrite], r10

    mov r10, rax
    shr r10, 2
    and r10, 1
    mov QWORD PTR [g_48lEptViolationExecute], r10

    mov r10, rax
    shr r10, 3
    and r10, 1
    mov QWORD PTR [g_48lGuestLinearAddressValid], r10

    mov r10, rax
    shr r10, 11
    and r10, 1
    mov QWORD PTR [g_48lEptReadable], r10

    mov r10, rax
    shr r10, 12
    and r10, 1
    mov QWORD PTR [g_48lEptWritable], r10

    mov r10, rax
    shr r10, 13
    and r10, 1
    mov QWORD PTR [g_48lEptExecutable], r10

    ; GUEST_PHYSICAL_ADDRESS encoding 0x2400.
    mov rcx, 02400h
    vmread rax, rcx
    mov QWORD PTR [g_48lGuestPhysicalAddress], rax

    ; GUEST_LINEAR_ADDRESS encoding 0x640A.
    mov rcx, 0640Ah
    vmread rax, rcx
    mov QWORD PTR [g_48lGuestLinearAddress], rax

    ; VM_EXIT_INSTRUCTION_LEN encoding 0x440C.
    mov rcx, 0440Ch
    vmread rax, rcx
    mov QWORD PTR [g_48lFirstInstLen], rax

    ; GUEST_RIP encoding 0x681E.
    mov rcx, 0681Eh
    vmread rax, rcx
    mov QWORD PTR [g_48lGuestRip], rax

    ; Mark controlled stop, no VMRESUME.
    mov QWORD PTR [g_48lExpectedViolation], 1
    mov QWORD PTR [g_48lControlledStop], 1

Appex48lCleanup:
    vmclear QWORD PTR [g_48lVmcsPa]
    setz al
    setc dl
    movzx eax, al
    shl dl, 1
    or al, dl
    movzx eax, al
    mov QWORD PTR [g_48lFinalVmclearStatus], rax

    vmxoff
    setz al
    setc dl
    movzx eax, al
    shl dl, 1
    or al, dl
    movzx eax, al
    mov QWORD PTR [g_48lVmxoffStatus], rax

    mov rax, cr4
    mov rcx, 0FFFFFFFFFFFFDFFFh
    and rax, rcx
    mov cr4, rax

    mov rax, QWORD PTR [g_VmlaunchSavedCr8]
    mov cr8, rax

    mov rax, QWORD PTR [g_VmlaunchSavedRflags]
    push rax
    popfq
    cld

    mov rsp, QWORD PTR [g_VmlaunchOrigRsp]
    jmp QWORD PTR [g_VmlaunchContRip]
Appex48lBasicEptViolationHandlerStub ENDP

;==============================================================================
; Appex48mEptMapOnDemandResumeStub - Fase 4.8M.
; Guest bytes: mov rax, 5000h; mov rax, [rax]; hlt
; EPT violation on GPA 0x5000 -> map EPT PT[5] -> INVEPT (type from g_48mInveptType) -> VMRESUME
; INVEPT type selection: single-context if supported, else all-context (set by C code)
; Second exit on HLT -> capture RAX -> cleanup
;==============================================================================
Appex48mEptMapOnDemandResumeStub PROC
    ; Save guest GPRs immediately.
    mov QWORD PTR [g_48fGuestContext + 000h], rax
    mov QWORD PTR [g_48fGuestContext + 008h], rcx
    mov QWORD PTR [g_48fGuestContext + 010h], rdx
    mov QWORD PTR [g_48fGuestContext + 018h], rbx
    mov QWORD PTR [g_48fGuestContext + 028h], rbp
    mov QWORD PTR [g_48fGuestContext + 030h], rsi
    mov QWORD PTR [g_48fGuestContext + 038h], rdi
    mov QWORD PTR [g_48fGuestContext + 040h], r8
    mov QWORD PTR [g_48fGuestContext + 048h], r9
    mov QWORD PTR [g_48fGuestContext + 050h], r10
    mov QWORD PTR [g_48fGuestContext + 058h], r11
    mov QWORD PTR [g_48fGuestContext + 060h], r12
    mov QWORD PTR [g_48fGuestContext + 068h], r13
    mov QWORD PTR [g_48fGuestContext + 070h], r14
    mov QWORD PTR [g_48fGuestContext + 078h], r15

    mov rax, QWORD PTR [g_48mExitCount]
    inc rax
    mov QWORD PTR [g_48mExitCount], rax
    cmp rax, 1
    je Appex48mFirstExit
    cmp rax, 2
    je Appex48mSecondExit
    jmp Appex48mCleanup

Appex48mFirstExit:
    ; VM_EXIT_REASON encoding 0x4402.
    mov rcx, 04402h
    vmread rax, rcx
    mov QWORD PTR [g_48mFirstExitReason], rax
    mov r11, rax
    and r11, 0FFFFh
    cmp r11, 030h
    jne Appex48mCleanup

    ; EXIT_QUALIFICATION encoding 0x6400 for EPT violation decode.
    mov rcx, 06400h
    vmread rax, rcx
    mov QWORD PTR [g_48mFirstExitQualification], rax

    mov r10, rax
    and r10, 1
    mov QWORD PTR [g_48mEptViolationRead], r10

    mov r10, rax
    shr r10, 1
    and r10, 1
    mov QWORD PTR [g_48mEptViolationWrite], r10

    mov r10, rax
    shr r10, 2
    and r10, 1
    mov QWORD PTR [g_48mEptViolationExecute], r10

    mov r10, rax
    shr r10, 3
    and r10, 1
    mov QWORD PTR [g_48mGuestLinearAddressValid], r10

    ; GUEST_PHYSICAL_ADDRESS encoding 0x2400.
    mov rcx, 02400h
    vmread rax, rcx
    mov QWORD PTR [g_48mGuestPhysicalAddress], rax

    ; GUEST_LINEAR_ADDRESS encoding 0x640A.
    mov rcx, 0640Ah
    vmread rax, rcx
    mov QWORD PTR [g_48mGuestLinearAddress], rax

    ; GUEST_RIP encoding 0x681E.
    mov rcx, 0681Eh
    vmread rax, rcx
    mov QWORD PTR [g_48mGuestRipAtViolation], rax

    ; ExpectedViolation = 1, EptMappedOnDemand = 1.
    mov QWORD PTR [g_48mEptMappedOnDemand], 1

    ; Save EPT entry before (already set to 0 by C code).
    mov rax, QWORD PTR [g_48mEptEntryBefore]
    mov QWORD PTR [g_48mEptEntryBefore], rax

    ; Write new EPT PT[5] entry.
    ; Defensive check: if g_48mEptPtVa is NULL, skip write and cleanup.
    mov rax, QWORD PTR [g_48mNewEptEntry]
    mov rcx, QWORD PTR [g_48mEptPtVa]
    test rcx, rcx
    jz Appex48mCleanup
    mov QWORD PTR [rcx + 028h], rax      ; PT[5] at offset 5*8 = 0x28
    mov QWORD PTR [g_48mEptEntryAfter], rax

    ; INVEPT - type from g_48mInveptType (set by C code based on CPU caps).
    ; Per Intel SDM: write EPT entry -> MFENCE -> INVEPT -> VMRESUME
    mov QWORD PTR [g_48mInveptAttempted], 1
    mfence
    sub rsp, 16
    mov rax, QWORD PTR [g_48mEptp]
    mov QWORD PTR [rsp], rax          ; descriptor.epTP
    mov QWORD PTR [rsp + 8], 0        ; descriptor.reserved (must be 0)
    mov rcx, QWORD PTR [g_48mInveptType]  ; type: 0=single-ctx, 1=all-ctx
    mov rdx, rsp                      ; descriptor pointer
    invept rcx, oword ptr [rdx]
    setz al
    setc dl
    movzx eax, al
    shl dl, 1
    or al, dl
    movzx eax, al
    mov QWORD PTR [g_48mInveptSucceeded], rax
    ; Track VMfail type for INVEPT.
    xor rcx, rcx
    cmp QWORD PTR [g_48mInveptSucceeded], 1
    sete cl
    mov QWORD PTR [g_48mInveptVmfailValid], rcx
    xor rcx, rcx
    cmp QWORD PTR [g_48mInveptSucceeded], 2
    sete cl
    mov QWORD PTR [g_48mInveptVmfailInvalid], rcx
    add rsp, 16
    ; If INVEPT failed (nonzero status), skip VMRESUME -> go to cleanup.
    cmp QWORD PTR [g_48mInveptSucceeded], 0
    jne Appex48mCleanup

    ; Capture VMCS state before VMRESUME for telemetry.
    mov rcx, 0681Eh
    vmread rax, rcx
    mov QWORD PTR [g_48mGuestRipBeforeResume], rax
    mov rcx, 0681Ch
    vmread rax, rcx
    mov QWORD PTR [g_48mGuestRspBeforeResume], rax
    mov rcx, 06800h
    vmread rax, rcx
    mov QWORD PTR [g_48mGuestCr0BeforeResume], rax
    mov rcx, 06802h
    vmread rax, rcx
    mov QWORD PTR [g_48mGuestCr3BeforeResume], rax
    mov rcx, 06804h
    vmread rax, rcx
    mov QWORD PTR [g_48mGuestCr4BeforeResume], rax
    mov rcx, 06820h
    vmread rax, rcx
    mov QWORD PTR [g_48mGuestRflagsBeforeResume], rax
    mov rcx, 04824h
    vmread rax, rcx
    mov QWORD PTR [g_48mGuestInterruptibilityBeforeResume], rax
    mov rcx, 04826h
    vmread rax, rcx
    mov QWORD PTR [g_48mGuestActivityStateBeforeResume], rax
    mov rcx, 0201Ah
    vmread rax, rcx
    mov QWORD PTR [g_48mEptPointerBeforeResume], rax

    ; Restore guest RSP and RFLAGS.
    mov rcx, 0681Ch
    vmread rax, rcx
    mov QWORD PTR [g_48fGuestContext + 020h], rax
    mov rcx, 06820h
    vmread rax, rcx
    mov QWORD PTR [g_48fGuestContext + 080h], rax

    ; VMRESUME (do NOT advance RIP - faulting instruction must be re-executed).
    mov rax, QWORD PTR [g_48mVmresumeCount]
    cmp rax, 1
    jae Appex48mCleanup
    inc rax
    mov QWORD PTR [g_48mVmresumeCount], rax

    mov QWORD PTR [g_48mVmresumeAttempted], 1

    ; Restore all guest GPRs.
    mov rax, QWORD PTR [g_48fGuestContext + 000h]
    mov rcx, QWORD PTR [g_48fGuestContext + 008h]
    mov rdx, QWORD PTR [g_48fGuestContext + 010h]
    mov rbx, QWORD PTR [g_48fGuestContext + 018h]
    mov rbp, QWORD PTR [g_48fGuestContext + 028h]
    mov rsi, QWORD PTR [g_48fGuestContext + 030h]
    mov rdi, QWORD PTR [g_48fGuestContext + 038h]
    mov r8,  QWORD PTR [g_48fGuestContext + 040h]
    mov r9,  QWORD PTR [g_48fGuestContext + 048h]
    mov r10, QWORD PTR [g_48fGuestContext + 050h]
    mov r11, QWORD PTR [g_48fGuestContext + 058h]
    mov r12, QWORD PTR [g_48fGuestContext + 060h]
    mov r13, QWORD PTR [g_48fGuestContext + 068h]
    mov r14, QWORD PTR [g_48fGuestContext + 070h]
    mov r15, QWORD PTR [g_48fGuestContext + 078h]

    vmresume

    ; VMRESUME returns here only on VMfail.
    setz al
    setc dl
    movzx eax, al
    shl dl, 1
    or al, dl
    movzx eax, al
    mov QWORD PTR [g_48mVmresumeStatus], rax
    ; Track VMfail type for VMRESUME.
    xor rcx, rcx
    cmp QWORD PTR [g_48mVmresumeStatus], 1
    sete cl
    mov QWORD PTR [g_48mVmresumeVmfailValid], rcx
    xor rcx, rcx
    cmp QWORD PTR [g_48mVmresumeStatus], 2
    sete cl
    mov QWORD PTR [g_48mVmresumeVmfailInvalid], rcx
    mov rcx, 04400h
    vmread rax, rcx
    mov QWORD PTR [g_48mVmInstructionErrorAfterResume], rax
    jmp Appex48mCleanup

Appex48mSecondExit:
    ; Expected HLT.
    mov rcx, 04402h
    vmread rax, rcx
    mov QWORD PTR [g_48mSecondExitReason], rax

    mov rcx, 0681Eh
    vmread rax, rcx
    mov QWORD PTR [g_48mFinalGuestRip], rax

    ; Capture final RAX from guest context.
    mov rax, QWORD PTR [g_48fGuestContext + 000h]
    mov QWORD PTR [g_48mGuestRaxAfterResume], rax

    ; Verify loaded value matches expected.
    xor r10, r10
    cmp rax, QWORD PTR [g_48mExpectedLoadedValue]
    sete r10b
    mov QWORD PTR [g_48mLoadedValueMatches], r10

Appex48mCleanup:
    vmclear QWORD PTR [g_48mVmcsPa]
    setz al
    setc dl
    movzx eax, al
    shl dl, 1
    or al, dl
    movzx eax, al
    mov QWORD PTR [g_48mFinalVmclearStatus], rax

    vmxoff
    setz al
    setc dl
    movzx eax, al
    shl dl, 1
    or al, dl
    movzx eax, al
    mov QWORD PTR [g_48mVmxoffStatus], rax

    mov rax, cr4
    mov rcx, 0FFFFFFFFFFFFDFFFh
    and rax, rcx
    mov cr4, rax

    mov rax, QWORD PTR [g_VmlaunchSavedCr8]
    mov cr8, rax

    mov rax, QWORD PTR [g_VmlaunchSavedRflags]
    push rax
    popfq
    cld

    mov rsp, QWORD PTR [g_VmlaunchOrigRsp]
    jmp QWORD PTR [g_VmlaunchContRip]
Appex48mEptMapOnDemandResumeStub ENDP

;==============================================================================
; Appex48nBasicIoPortSerialCom1Stub - Fase 4.8N.
; Guest bytes: mov dx, 3F8h; mov al, 'A'; out dx, al; hlt
; I/O instruction (0x3F8) -> capture AL serial byte -> advance RIP -> VMRESUME -> HLT
; I/O EXIT_QUALIFICATION: bits 15:0=port, bit 3=direction (1=OUT, 0=IN),
;   bits 5:4=size (0=1,1=2,3=4), bit 2=string, bit 4=REP
;==============================================================================
Appex48nBasicIoPortSerialCom1Stub PROC
    ; Save guest GPRs immediately.
    mov QWORD PTR [g_48fGuestContext + 000h], rax
    mov QWORD PTR [g_48fGuestContext + 008h], rcx
    mov QWORD PTR [g_48fGuestContext + 010h], rdx
    mov QWORD PTR [g_48fGuestContext + 018h], rbx
    mov QWORD PTR [g_48fGuestContext + 028h], rbp
    mov QWORD PTR [g_48fGuestContext + 030h], rsi
    mov QWORD PTR [g_48fGuestContext + 038h], rdi
    mov QWORD PTR [g_48fGuestContext + 040h], r8
    mov QWORD PTR [g_48fGuestContext + 048h], r9
    mov QWORD PTR [g_48fGuestContext + 050h], r10
    mov QWORD PTR [g_48fGuestContext + 058h], r11
    mov QWORD PTR [g_48fGuestContext + 060h], r12
    mov QWORD PTR [g_48fGuestContext + 068h], r13
    mov QWORD PTR [g_48fGuestContext + 070h], r14
    mov QWORD PTR [g_48fGuestContext + 078h], r15

    mov rax, QWORD PTR [g_48nExitCount]
    inc rax
    mov QWORD PTR [g_48nExitCount], rax
    cmp rax, 1
    je Appex48nFirstExit
    cmp rax, 2
    je Appex48nSecondExit
    jmp Appex48nCleanup

Appex48nFirstExit:
    ; VM_EXIT_REASON encoding 0x4402.
    mov rcx, 04402h
    vmread rax, rcx
    mov QWORD PTR [g_48nFirstExitReason], rax
    mov r11, rax
    and r11, 0FFFFh
    cmp r11, 01Eh
    jne Appex48nCleanup

    ; EXIT_QUALIFICATION encoding 0x6400 for I/O instruction.
    mov rcx, 06400h
    vmread rax, rcx
    mov QWORD PTR [g_48nFirstExitQualification], rax

    ; Decode EXIT_QUALIFICATION for I/O per Intel SDM:
    ; bits 31:16 = port, bit 6 = operand encoding, bit 5 = REP,
    ; bit 4 = string, bit 3 = direction (0=OUT,1=IN), bits 2:0 = size encoding
    mov r10, rax
    shr r10, 16
    and r10, 0FFFFh
    mov QWORD PTR [g_48nIoPort], r10

    mov r10, rax
    shr r10, 3
    and r10, 1
    mov QWORD PTR [g_48nIoDirection], r10

    mov r10, rax
    and r10, 7
    ; size encoding: 0=1, 1=2, 2=4, 3=4 (reserved treat as 4)
    cmp r10, 0
    je Appex48nSize1
    cmp r10, 1
    je Appex48nSize2
    mov r10, 4
    jmp Appex48nSizeDone
Appex48nSize1:
    mov r10, 1
    jmp Appex48nSizeDone
Appex48nSize2:
    mov r10, 2
Appex48nSizeDone:
    mov QWORD PTR [g_48nIoSize], r10

    mov r10, rax
    shr r10, 4
    and r10, 1
    mov QWORD PTR [g_48nIoStringInstruction], r10

    mov r10, rax
    shr r10, 5
    and r10, 1
    mov QWORD PTR [g_48nIoRepPrefixed], r10

    mov r10, rax
    shr r10, 6
    and r10, 1
    mov QWORD PTR [g_48nIoOperandEncoding], r10

    ; Capture serial byte from guest RAX (AL = low byte of RAX).
    mov rax, QWORD PTR [g_48fGuestContext + 000h]
    and rax, 0FFh
    mov QWORD PTR [g_48nSerialByte], rax
    mov QWORD PTR [g_48nSerialBufferLength], 1

    ; VM_EXIT_INSTRUCTION_LEN encoding 0x440C.
    mov rcx, 0440Ch
    vmread rax, rcx
    mov QWORD PTR [g_48nFirstInstLen], rax

    ; GUEST_RIP encoding 0x681E.
    mov rcx, 0681Eh
    vmread rax, rcx
    mov QWORD PTR [g_48nGuestRipBeforeAdvance], rax

    ; Compute and write new GUEST_RIP = rip + instruction_len.
    add rax, QWORD PTR [g_48nFirstInstLen]
    mov QWORD PTR [g_48nGuestRipTarget], rax
    mov rcx, 0681Eh
    vmwrite rcx, rax

    ; Read back GUEST_RIP to verify.
    mov rcx, 0681Eh
    vmread rax, rcx
    mov QWORD PTR [g_48nGuestRipReadback], rax

    ; VMRESUME (max 1).
    mov rax, QWORD PTR [g_48nVmresumeCount]
    cmp rax, 1
    jae Appex48nCleanup
    inc rax
    mov QWORD PTR [g_48nVmresumeCount], rax

    ; Restore guest GPRs (except RAX which holds serial byte we captured).
    mov rax, QWORD PTR [g_48fGuestContext + 000h]
    mov rcx, QWORD PTR [g_48fGuestContext + 008h]
    mov rdx, QWORD PTR [g_48fGuestContext + 010h]
    mov rbx, QWORD PTR [g_48fGuestContext + 018h]
    mov rbp, QWORD PTR [g_48fGuestContext + 028h]
    mov rsi, QWORD PTR [g_48fGuestContext + 030h]
    mov rdi, QWORD PTR [g_48fGuestContext + 038h]
    mov r8,  QWORD PTR [g_48fGuestContext + 040h]
    mov r9,  QWORD PTR [g_48fGuestContext + 048h]
    mov r10, QWORD PTR [g_48fGuestContext + 050h]
    mov r11, QWORD PTR [g_48fGuestContext + 058h]
    mov r12, QWORD PTR [g_48fGuestContext + 060h]
    mov r13, QWORD PTR [g_48fGuestContext + 068h]
    mov r14, QWORD PTR [g_48fGuestContext + 070h]
    mov r15, QWORD PTR [g_48fGuestContext + 078h]

    vmresume

    ; VMRESUME returns here only on VMfail.
    setz al
    setc dl
    movzx eax, al
    shl dl, 1
    or al, dl
    movzx eax, al
    mov QWORD PTR [g_48nVmInstructionErrorAfterResume], rax
    jmp Appex48nCleanup

Appex48nSecondExit:
    ; Expected HLT.
    mov rcx, 04402h
    vmread rax, rcx
    mov QWORD PTR [g_48nSecondExitReason], rax

    mov rcx, 0681Eh
    vmread rax, rcx
    mov QWORD PTR [g_48nFinalGuestRip], rax

Appex48nCleanup:
    vmclear QWORD PTR [g_48nVmcsPa]
    setz al
    setc dl
    movzx eax, al
    shl dl, 1
    or al, dl
    movzx eax, al
    mov QWORD PTR [g_48nFinalVmclearStatus], rax

    vmxoff
    setz al
    setc dl
    movzx eax, al
    shl dl, 1
    or al, dl
    movzx eax, al
    mov QWORD PTR [g_48nVmxoffStatus], rax

    mov rax, cr4
    mov rcx, 0FFFFFFFFFFFFDFFFh
    and rax, rcx
    mov cr4, rax

    mov rax, QWORD PTR [g_VmlaunchSavedCr8]
    mov cr8, rax

    mov rax, QWORD PTR [g_VmlaunchSavedRflags]
    push rax
    popfq
    cld

    mov rsp, QWORD PTR [g_VmlaunchOrigRsp]
    jmp QWORD PTR [g_VmlaunchContRip]
Appex48nBasicIoPortSerialCom1Stub ENDP

;==============================================================================
; Appex48oBasicCom1UartInOutStub - Fase 4.8O.
; Guest: mov dx,3F8h; mov al,'A'; out dx,al; mov dx,3FDh; in al,dx; hlt
; OUT 0x3F8 -> capture AL -> VMRESUME -> IN 0x3FD -> return 0x60 in AL -> VMRESUME -> HLT
; Rebuilt from the known-good 4.8N stub. The only functional delta is the
; second I/O exit: write 0x60 to guest AL in g_48fGuestContext before VMRESUME.
;==============================================================================
Appex48oBasicCom1UartInOutStub PROC
    ; Save guest GPRs immediately.
    mov QWORD PTR [g_48fGuestContext + 000h], rax
    mov QWORD PTR [g_48fGuestContext + 008h], rcx
    mov QWORD PTR [g_48fGuestContext + 010h], rdx
    mov QWORD PTR [g_48fGuestContext + 018h], rbx
    mov QWORD PTR [g_48fGuestContext + 028h], rbp
    mov QWORD PTR [g_48fGuestContext + 030h], rsi
    mov QWORD PTR [g_48fGuestContext + 038h], rdi
    mov QWORD PTR [g_48fGuestContext + 040h], r8
    mov QWORD PTR [g_48fGuestContext + 048h], r9
    mov QWORD PTR [g_48fGuestContext + 050h], r10
    mov QWORD PTR [g_48fGuestContext + 058h], r11
    mov QWORD PTR [g_48fGuestContext + 060h], r12
    mov QWORD PTR [g_48fGuestContext + 068h], r13
    mov QWORD PTR [g_48fGuestContext + 070h], r14
    mov QWORD PTR [g_48fGuestContext + 078h], r15

    mov rax, QWORD PTR [g_48oExitCount]
    inc rax
    mov QWORD PTR [g_48oExitCount], rax
    cmp rax, 1
    je Appex48oFirstExit
    cmp rax, 2
    je Appex48oSecondExit
    cmp rax, 3
    je Appex48oThirdExit
    mov QWORD PTR [g_48oCleanupPathId], 0BAD0h
    jmp Appex48oCleanup

Appex48oFirstExit:
    ; VM_EXIT_REASON encoding 0x4402.
    mov rcx, 04402h
    vmread rax, rcx
    mov QWORD PTR [g_48oExitReason + 000h], rax
    mov r11, rax
    and r11, 0FFFFh
    cmp r11, 01Eh
    jne Appex48oCleanupFirstExit

    ; EXIT_QUALIFICATION encoding 0x6400 for I/O instruction.
    mov rcx, 06400h
    vmread rax, rcx
    mov QWORD PTR [g_48oExitQualification + 000h], rax

    ; Decode EXIT_QUALIFICATION for I/O per Intel SDM:
    ; bits 31:16 = port, bit 6 = operand encoding, bit 5 = REP,
    ; bit 4 = string, bit 3 = direction (0=OUT,1=IN), bits 2:0 = size encoding.
    mov r10, rax
    shr r10, 16
    and r10, 0FFFFh
    mov QWORD PTR [g_48oIoPort + 000h], r10

    mov r10, rax
    shr r10, 3
    and r10, 1
    mov QWORD PTR [g_48oIoDirection + 000h], r10

    mov r10, rax
    and r10, 7
    cmp r10, 0
    je Appex48oFirstSize1
    cmp r10, 1
    je Appex48oFirstSize2
    mov r10, 4
    jmp Appex48oFirstSizeDone
Appex48oFirstSize1:
    mov r10, 1
    jmp Appex48oFirstSizeDone
Appex48oFirstSize2:
    mov r10, 2
Appex48oFirstSizeDone:
    mov QWORD PTR [g_48oIoSizeBytes + 000h], r10

    mov r10, rax
    shr r10, 4
    and r10, 1
    mov QWORD PTR [g_48oIoStringInstruction + 000h], r10

    mov r10, rax
    shr r10, 5
    and r10, 1
    mov QWORD PTR [g_48oIoRepPrefixed + 000h], r10

    mov r10, rax
    shr r10, 6
    and r10, 1
    mov QWORD PTR [g_48oIoOperandEncoding + 000h], r10

    ; OUT 0x3F8: capture AL from guest context.
    mov rax, QWORD PTR [g_48fGuestContext + 000h]
    and rax, 0FFh
    mov QWORD PTR [g_48oOutSerialByte], rax
    mov QWORD PTR [g_48oSerialBufferLength], 1

    ; VM_EXIT_INSTRUCTION_LEN encoding 0x440C.
    mov rcx, 0440Ch
    vmread rax, rcx
    mov QWORD PTR [g_48oInstructionLength + 000h], rax

    ; GUEST_RIP encoding 0x681E.
    mov rcx, 0681Eh
    vmread rax, rcx
    mov QWORD PTR [g_48oRipBefore + 000h], rax

    ; Compute and write new GUEST_RIP = rip + instruction_len.
    add rax, QWORD PTR [g_48oInstructionLength + 000h]
    mov QWORD PTR [g_48oRipTarget + 000h], rax
    mov rcx, 0681Eh
    vmwrite rcx, rax

    ; Read back GUEST_RIP to verify.
    mov rcx, 0681Eh
    vmread rax, rcx
    mov QWORD PTR [g_48oRipReadback + 000h], rax

    ; VMRESUME (first of max 2).
    mov rax, QWORD PTR [g_48oVmresumeCount]
    cmp rax, 2
    jae Appex48oCleanupFirstExit
    inc rax
    mov QWORD PTR [g_48oVmresumeCount], rax
    jmp Appex48oRestoreGuestAndResume

Appex48oSecondExit:
    ; Expected I/O IN from 0x3FD.
    mov rcx, 04402h
    vmread rax, rcx
    mov QWORD PTR [g_48oExitReason + 008h], rax
    mov r11, rax
    and r11, 0FFFFh
    cmp r11, 01Eh
    jne Appex48oCleanupSecondExit

    mov rcx, 06400h
    vmread rax, rcx
    mov QWORD PTR [g_48oExitQualification + 008h], rax

    mov r10, rax
    shr r10, 16
    and r10, 0FFFFh
    mov QWORD PTR [g_48oIoPort + 008h], r10

    mov r10, rax
    shr r10, 3
    and r10, 1
    mov QWORD PTR [g_48oIoDirection + 008h], r10

    mov r10, rax
    and r10, 7
    cmp r10, 0
    je Appex48oSecondSize1
    cmp r10, 1
    je Appex48oSecondSize2
    mov r10, 4
    jmp Appex48oSecondSizeDone
Appex48oSecondSize1:
    mov r10, 1
    jmp Appex48oSecondSizeDone
Appex48oSecondSize2:
    mov r10, 2
Appex48oSecondSizeDone:
    mov QWORD PTR [g_48oIoSizeBytes + 008h], r10

    mov r10, rax
    shr r10, 4
    and r10, 1
    mov QWORD PTR [g_48oIoStringInstruction + 008h], r10

    mov r10, rax
    shr r10, 5
    and r10, 1
    mov QWORD PTR [g_48oIoRepPrefixed + 008h], r10

    mov r10, rax
    shr r10, 6
    and r10, 1
    mov QWORD PTR [g_48oIoOperandEncoding + 008h], r10

    ; IN 0x3FD: write 0x60 only into guest AL in the saved guest context.
    mov QWORD PTR [g_48oInReturnedValue], 60h
    mov rax, QWORD PTR [g_48fGuestContext + 000h]
    mov QWORD PTR [g_48oGuestRaxBeforeIn], rax
    and rax, 0FFFFFFFFFFFFFF00h
    or rax, 60h
    mov QWORD PTR [g_48fGuestContext + 000h], rax
    mov QWORD PTR [g_48oGuestRaxAfterInWrite], rax
    mov QWORD PTR [g_48oGuestAlAfterIn], 60h

    mov rcx, 0440Ch
    vmread rax, rcx
    mov QWORD PTR [g_48oInstructionLength + 008h], rax

    mov rcx, 0681Eh
    vmread rax, rcx
    mov QWORD PTR [g_48oRipBefore + 008h], rax

    add rax, QWORD PTR [g_48oInstructionLength + 008h]
    mov QWORD PTR [g_48oRipTarget + 008h], rax
    mov rcx, 0681Eh
    vmwrite rcx, rax

    mov rcx, 0681Eh
    vmread rax, rcx
    mov QWORD PTR [g_48oRipReadback + 008h], rax

    ; VMRESUME (second of max 2).
    mov rax, QWORD PTR [g_48oVmresumeCount]
    cmp rax, 2
    jae Appex48oCleanupSecondExit
    inc rax
    mov QWORD PTR [g_48oVmresumeCount], rax
    jmp Appex48oRestoreGuestAndResume

Appex48oThirdExit:
    ; Expected HLT.
    mov rcx, 04402h
    vmread rax, rcx
    mov QWORD PTR [g_48oExitReason + 010h], rax
    mov QWORD PTR [g_48oFinalExitReason], rax

    mov rcx, 0681Eh
    vmread rax, rcx
    mov QWORD PTR [g_48oFinalGuestRip], rax

    mov rax, QWORD PTR [g_48fGuestContext + 000h]
    and rax, 0FFh
    mov QWORD PTR [g_48oGuestAlAfterIn], rax

    mov QWORD PTR [g_48oCleanupPathId], 3
    jmp Appex48oCleanup

Appex48oCleanupFirstExit:
    mov QWORD PTR [g_48oCleanupPathId], 1
    jmp Appex48oCleanup

Appex48oCleanupSecondExit:
    mov QWORD PTR [g_48oCleanupPathId], 2
    jmp Appex48oCleanup

Appex48oRestoreGuestAndResume:
    ; Restore guest GPRs exactly as 4.8N does. Do not restore these over host
    ; state on cleanup; VMRESUME is the only consumer of this guest context.
    mov rax, QWORD PTR [g_48fGuestContext + 000h]
    mov rcx, QWORD PTR [g_48fGuestContext + 008h]
    mov rdx, QWORD PTR [g_48fGuestContext + 010h]
    mov rbx, QWORD PTR [g_48fGuestContext + 018h]
    mov rbp, QWORD PTR [g_48fGuestContext + 028h]
    mov rsi, QWORD PTR [g_48fGuestContext + 030h]
    mov rdi, QWORD PTR [g_48fGuestContext + 038h]
    mov r8,  QWORD PTR [g_48fGuestContext + 040h]
    mov r9,  QWORD PTR [g_48fGuestContext + 048h]
    mov r10, QWORD PTR [g_48fGuestContext + 050h]
    mov r11, QWORD PTR [g_48fGuestContext + 058h]
    mov r12, QWORD PTR [g_48fGuestContext + 060h]
    mov r13, QWORD PTR [g_48fGuestContext + 068h]
    mov r14, QWORD PTR [g_48fGuestContext + 070h]
    mov r15, QWORD PTR [g_48fGuestContext + 078h]

    vmresume

    ; VMRESUME returns here only on VMfail.
    mov QWORD PTR [g_48oVmresumeFailPathUsed], 1
    setz al
    setc dl
    movzx eax, al
    shl dl, 1
    or al, dl
    movzx eax, al
    mov QWORD PTR [g_48oVmInstructionErrorAfterResume], rax
    mov QWORD PTR [g_48oCleanupPathId], 0F411h
    jmp Appex48oCleanup
Appex48oCleanup:
    vmclear QWORD PTR [g_48oVmcsPa]
    setz al
    setc dl
    movzx eax, al
    shl dl, 1
    or al, dl
    movzx eax, al
    mov QWORD PTR [g_48oFinalVmclearStatus], rax

    vmxoff
    setz al
    setc dl
    movzx eax, al
    shl dl, 1
    or al, dl
    movzx eax, al
    mov QWORD PTR [g_48oVmxoffStatus], rax

    mov QWORD PTR [g_48oHostContextRestoredMarker], 0480F1A0h

    mov rax, cr4
    mov rcx, 0FFFFFFFFFFFFDFFFh
    and rax, rcx
    mov cr4, rax

    mov rax, QWORD PTR [g_VmlaunchSavedCr8]
    mov cr8, rax

    mov rax, QWORD PTR [g_VmlaunchSavedRflags]
    push rax
    popfq
    cld

    mov rsp, QWORD PTR [g_VmlaunchOrigRsp]
    jmp QWORD PTR [g_VmlaunchContRip]
Appex48oBasicCom1UartInOutStub ENDP

;==============================================================================
; Appex48pBasicExceptionPfDecodeStub - Fase 4.8P.
; Guest bytes: mov rax, 7000h; mov rax, [rax]; hlt
; PT[7] is not-present, page-table pages remain EPT-mapped, so the first exit
; should be exception/NMI with VM_EXIT_INTR_INFO vector 14 (#PF).
; No VMRESUME - controlled stop after decoding the exception.
;==============================================================================
Appex48pBasicExceptionPfDecodeStub PROC
    ; Save guest GPRs immediately.
    mov QWORD PTR [g_48fGuestContext + 000h], rax
    mov QWORD PTR [g_48fGuestContext + 008h], rcx
    mov QWORD PTR [g_48fGuestContext + 010h], rdx
    mov QWORD PTR [g_48fGuestContext + 018h], rbx
    mov QWORD PTR [g_48fGuestContext + 028h], rbp
    mov QWORD PTR [g_48fGuestContext + 030h], rsi
    mov QWORD PTR [g_48fGuestContext + 038h], rdi
    mov QWORD PTR [g_48fGuestContext + 040h], r8
    mov QWORD PTR [g_48fGuestContext + 048h], r9
    mov QWORD PTR [g_48fGuestContext + 050h], r10
    mov QWORD PTR [g_48fGuestContext + 058h], r11
    mov QWORD PTR [g_48fGuestContext + 060h], r12
    mov QWORD PTR [g_48fGuestContext + 068h], r13
    mov QWORD PTR [g_48fGuestContext + 070h], r14
    mov QWORD PTR [g_48fGuestContext + 078h], r15

    mov rax, QWORD PTR [g_48pExitCount]
    inc rax
    mov QWORD PTR [g_48pExitCount], rax
    cmp rax, 1
    jne Appex48pCleanup

    ; VM_EXIT_REASON encoding 0x4402. Exception/NMI basic reason is 0.
    mov rcx, 04402h
    vmread rax, rcx
    mov QWORD PTR [g_48pFirstExitReason], rax

    ; EXIT_QUALIFICATION for page fault exits carries the faulting linear address.
    mov rcx, 06400h
    vmread rax, rcx
    mov QWORD PTR [g_48pExitQualification], rax
    mov QWORD PTR [g_48pGuestLinearAddress], rax
    mov QWORD PTR [g_48pGuestLinearAddressCaptured], 1

    ; VM_EXIT_INTR_INFO encoding 0x4404.
    mov rcx, 04404h
    vmread rax, rcx
    mov QWORD PTR [g_48pVmExitIntrInfo], rax

    ; VM_EXIT_INTR_ERROR_CODE encoding 0x4406.
    mov rcx, 04406h
    vmread rax, rcx
    mov QWORD PTR [g_48pVmExitIntrErrorCode], rax

    ; IDT_VECTORING_INFO_FIELD encoding 0x4408.
    mov rcx, 04408h
    vmread rax, rcx
    mov QWORD PTR [g_48pIdtVectoringInfo], rax

    ; GUEST_RIP encoding 0x681E.
    mov rcx, 0681Eh
    vmread rax, rcx
    mov QWORD PTR [g_48pGuestRip], rax

    ; CR2 is not a VMCS guest-state field; capture current CR2 after VMEXIT.
    mov rax, cr2
    mov QWORD PTR [g_48pGuestCr2Value], rax
    mov QWORD PTR [g_48pGuestCr2Captured], 1

    ; Mark expected exception only for exception/NMI + valid hardware exception #PF.
    mov rax, QWORD PTR [g_48pFirstExitReason]
    and rax, 0FFFFh
    cmp rax, 0
    jne Appex48pMarkStopOnly

    mov rax, QWORD PTR [g_48pVmExitIntrInfo]
    bt rax, 31
    jnc Appex48pMarkStopOnly
    mov rcx, rax
    and rcx, 0FFh
    cmp rcx, 14
    jne Appex48pMarkStopOnly
    mov rcx, rax
    shr rcx, 8
    and rcx, 7
    cmp rcx, 3
    jne Appex48pMarkStopOnly
    mov QWORD PTR [g_48pExpectedException], 1

Appex48pMarkStopOnly:
    mov QWORD PTR [g_48pControlledStop], 1

Appex48pCleanup:
    vmclear QWORD PTR [g_48pVmcsPa]
    setz al
    setc dl
    movzx eax, al
    shl dl, 1
    or al, dl
    movzx eax, al
    mov QWORD PTR [g_48pFinalVmclearStatus], rax

    vmxoff
    setz al
    setc dl
    movzx eax, al
    shl dl, 1
    or al, dl
    movzx eax, al
    mov QWORD PTR [g_48pVmxoffStatus], rax

    mov rax, cr4
    mov rcx, 0FFFFFFFFFFFFDFFFh
    and rax, rcx
    mov cr4, rax

    mov rax, QWORD PTR [g_VmlaunchSavedCr8]
    mov cr8, rax

    mov rax, QWORD PTR [g_VmlaunchSavedRflags]
    push rax
    popfq
    cld

    mov rsp, QWORD PTR [g_VmlaunchOrigRsp]
    jmp QWORD PTR [g_VmlaunchContRip]
Appex48pBasicExceptionPfDecodeStub ENDP

;==============================================================================
; Appex48qBasicPfInjectionStub - Fase 4.8Q.
; First exit: decode #PF, set VM-entry interruption info, VMRESUME once.
; Second exit: expected HLT from the guest #PF handler after it writes magic RAX.
;==============================================================================
Appex48qBasicPfInjectionStub PROC
    ; Save guest GPRs immediately.
    mov QWORD PTR [g_48fGuestContext + 000h], rax
    mov QWORD PTR [g_48fGuestContext + 008h], rcx
    mov QWORD PTR [g_48fGuestContext + 010h], rdx
    mov QWORD PTR [g_48fGuestContext + 018h], rbx
    mov QWORD PTR [g_48fGuestContext + 028h], rbp
    mov QWORD PTR [g_48fGuestContext + 030h], rsi
    mov QWORD PTR [g_48fGuestContext + 038h], rdi
    mov QWORD PTR [g_48fGuestContext + 040h], r8
    mov QWORD PTR [g_48fGuestContext + 048h], r9
    mov QWORD PTR [g_48fGuestContext + 050h], r10
    mov QWORD PTR [g_48fGuestContext + 058h], r11
    mov QWORD PTR [g_48fGuestContext + 060h], r12
    mov QWORD PTR [g_48fGuestContext + 068h], r13
    mov QWORD PTR [g_48fGuestContext + 070h], r14
    mov QWORD PTR [g_48fGuestContext + 078h], r15

    mov rax, QWORD PTR [g_48qExitCount]
    inc rax
    mov QWORD PTR [g_48qExitCount], rax
    cmp rax, 1
    je Appex48qFirstExit
    cmp rax, 2
    je Appex48qSecondExit
    jmp Appex48qCleanup

Appex48qFirstExit:
    ; VM_EXIT_REASON encoding 0x4402.
    mov rcx, 04402h
    vmread rax, rcx
    mov QWORD PTR [g_48qFirstExitReason], rax
    mov r11, rax
    and r11, 0FFFFh
    cmp r11, 0
    jne Appex48qCleanup

    ; EXIT_QUALIFICATION carries the #PF linear address.
    mov rcx, 06400h
    vmread rax, rcx
    mov QWORD PTR [g_48qFirstExitQualification], rax

    ; VM_EXIT_INTR_INFO.
    mov rcx, 04404h
    vmread rax, rcx
    mov QWORD PTR [g_48qFirstVmExitIntrInfo], rax

    ; VM_EXIT_INTR_ERROR_CODE.
    mov rcx, 04406h
    vmread rax, rcx
    mov QWORD PTR [g_48qFirstErrorCode], rax

    ; GUEST_RIP at fault.
    mov rcx, 0681Eh
    vmread rax, rcx
    mov QWORD PTR [g_48qGuestRipAtPf], rax

    ; Validate #PF vector/type before attempting injection.
    mov rax, QWORD PTR [g_48qFirstVmExitIntrInfo]
    bt rax, 31
    jnc Appex48qCleanup
    mov rcx, rax
    and rcx, 0FFh
    cmp rcx, 14
    jne Appex48qCleanup
    mov rcx, rax
    shr rcx, 8
    and rcx, 7
    cmp rcx, 3
    jne Appex48qCleanup
    mov QWORD PTR [g_48qPfExpected], 1

    ; VM-entry interruption-information field: valid + hardware exception + error code + vector 14.
    mov rax, 080000B0Eh
    mov QWORD PTR [g_48qVmEntryIntrInfo], rax
    mov rcx, 04016h
    vmwrite rcx, rax

    ; VM-entry exception error code field.
    mov rax, QWORD PTR [g_48qFirstErrorCode]
    mov QWORD PTR [g_48qVmEntryExceptionErrorCode], rax
    mov rcx, 04018h
    vmwrite rcx, rax

    ; Not architecturally used for hardware exceptions, but keep it non-stale.
    xor rax, rax
    mov rcx, 0401Ah
    vmwrite rcx, rax

    mov QWORD PTR [g_48qInjectionPrepared], 1
    mov QWORD PTR [g_48qVmEntryControlsValid], 1

    ; Allow the injected #PF to be delivered to the guest IDT instead of
    ; immediately causing another exception-bitmap VMEXIT.
    mov rcx, 04004h
    vmread rax, rcx
    mov rdx, 0FFFFFFFFFFFFBFFFh
    and rax, rdx
    mov rcx, 04004h
    vmwrite rcx, rax

    ; VMRESUME exactly once. Do not advance the faulting RIP.
    mov rax, QWORD PTR [g_48qVmresumeCount]
    cmp rax, 1
    jae Appex48qCleanup
    inc rax
    mov QWORD PTR [g_48qVmresumeCount], rax
    mov QWORD PTR [g_48qVmresumeExecuted], 1

    ; Restore guest GPRs.
    mov rax, QWORD PTR [g_48fGuestContext + 000h]
    mov rcx, QWORD PTR [g_48fGuestContext + 008h]
    mov rdx, QWORD PTR [g_48fGuestContext + 010h]
    mov rbx, QWORD PTR [g_48fGuestContext + 018h]
    mov rbp, QWORD PTR [g_48fGuestContext + 028h]
    mov rsi, QWORD PTR [g_48fGuestContext + 030h]
    mov rdi, QWORD PTR [g_48fGuestContext + 038h]
    mov r8,  QWORD PTR [g_48fGuestContext + 040h]
    mov r9,  QWORD PTR [g_48fGuestContext + 048h]
    mov r10, QWORD PTR [g_48fGuestContext + 050h]
    mov r11, QWORD PTR [g_48fGuestContext + 058h]
    mov r12, QWORD PTR [g_48fGuestContext + 060h]
    mov r13, QWORD PTR [g_48fGuestContext + 068h]
    mov r14, QWORD PTR [g_48fGuestContext + 070h]
    mov r15, QWORD PTR [g_48fGuestContext + 078h]

    vmresume

    ; VMRESUME returns here only on VMfail.
    setz al
    setc dl
    movzx eax, al
    shl dl, 1
    or al, dl
    movzx eax, al
    mov QWORD PTR [g_48qVmInstructionErrorAfterResume], rax
    mov rcx, 04400h
    vmread rax, rcx
    mov QWORD PTR [g_48qVmInstructionErrorAfterResume], rax
    jmp Appex48qCleanup

Appex48qSecondExit:
    mov QWORD PTR [g_48qVmresumeSucceeded], 1

    mov rcx, 04402h
    vmread rax, rcx
    mov QWORD PTR [g_48qSecondExitReason], rax

    mov rcx, 04404h
    vmread rax, rcx
    mov QWORD PTR [g_48qSecondVmExitIntrInfo], rax

    mov rcx, 04406h
    vmread rax, rcx
    mov QWORD PTR [g_48qSecondErrorCode], rax

    mov rcx, 06400h
    vmread rax, rcx
    mov QWORD PTR [g_48qSecondExitQualification], rax

    mov rcx, 0681Eh
    vmread rax, rcx
    mov QWORD PTR [g_48qFinalGuestRip], rax

    mov rax, QWORD PTR [g_48fGuestContext + 000h]
    mov QWORD PTR [g_48qHandlerMagicRax], rax

Appex48qCleanup:
    vmclear QWORD PTR [g_48qVmcsPa]
    setz al
    setc dl
    movzx eax, al
    shl dl, 1
    or al, dl
    movzx eax, al
    mov QWORD PTR [g_48qFinalVmclearStatus], rax

    vmxoff
    setz al
    setc dl
    movzx eax, al
    shl dl, 1
    or al, dl
    movzx eax, al
    mov QWORD PTR [g_48qVmxoffStatus], rax

    mov rax, cr4
    mov rcx, 0FFFFFFFFFFFFDFFFh
    and rax, rcx
    mov cr4, rax

    mov rax, QWORD PTR [g_VmlaunchSavedCr8]
    mov cr8, rax

    mov rax, QWORD PTR [g_VmlaunchSavedRflags]
    push rax
    popfq
    cld

    mov rsp, QWORD PTR [g_VmlaunchOrigRsp]
    jmp QWORD PTR [g_VmlaunchContRip]
Appex48qBasicPfInjectionStub ENDP

;==============================================================================
; Appex48rMinimalGuestKernelHarnessStub - Fase 4.8R.
; Expected exits: OUT 'B', CPUID, RDMSR, WRMSR, OUT 'P', #PF inject,
; OUT 'H' from handler, final HLT.
;==============================================================================
Appex48rMinimalGuestKernelHarnessStub PROC
    ; Save guest GPRs immediately.
    mov QWORD PTR [g_48fGuestContext + 000h], rax
    mov QWORD PTR [g_48fGuestContext + 008h], rcx
    mov QWORD PTR [g_48fGuestContext + 010h], rdx
    mov QWORD PTR [g_48fGuestContext + 018h], rbx
    mov QWORD PTR [g_48fGuestContext + 028h], rbp
    mov QWORD PTR [g_48fGuestContext + 030h], rsi
    mov QWORD PTR [g_48fGuestContext + 038h], rdi
    mov QWORD PTR [g_48fGuestContext + 040h], r8
    mov QWORD PTR [g_48fGuestContext + 048h], r9
    mov QWORD PTR [g_48fGuestContext + 050h], r10
    mov QWORD PTR [g_48fGuestContext + 058h], r11
    mov QWORD PTR [g_48fGuestContext + 060h], r12
    mov QWORD PTR [g_48fGuestContext + 068h], r13
    mov QWORD PTR [g_48fGuestContext + 070h], r14
    mov QWORD PTR [g_48fGuestContext + 078h], r15

    mov rax, QWORD PTR [g_48rVmresumeCount]
    cmp rax, 0
    je Appex48rNoPriorResume
    mov QWORD PTR [g_AppexRuntimeFlightRecorder + 112], 4
    mov QWORD PTR [g_AppexRuntimeFlightRecorder + 160], 1
Appex48rNoPriorResume:

    mov rax, QWORD PTR [g_48rExitCount]
    inc rax
    mov QWORD PTR [g_48rExitCount], rax
    mov QWORD PTR [g_AppexRuntimeFlightRecorder + 120], rax
    cmp rax, APPEX_48R_MAX_EXITS
    ja Appex48rCleanup
    dec rax
    shl rax, 3
    mov r12, rax

    ; VM_EXIT_REASON.
    mov rcx, 04402h
    vmread rax, rcx
    lea r13, QWORD PTR [g_48rExitReason]
    mov QWORD PTR [r13 + r12], rax
    mov QWORD PTR [g_AppexRuntimeFlightRecorder + 128], rax

    ; EXIT_QUALIFICATION.
    mov rcx, 06400h
    vmread rax, rcx
    lea r13, QWORD PTR [g_48rExitQualification]
    mov QWORD PTR [r13 + r12], rax

    ; VM_EXIT_INSTRUCTION_LEN.
    mov rcx, 0440Ch
    vmread rax, rcx
    lea r13, QWORD PTR [g_48rExitInstructionLength]
    mov QWORD PTR [r13 + r12], rax

    ; GUEST_RIP.
    mov rcx, 0681Eh
    vmread rax, rcx
    lea r13, QWORD PTR [g_48rGuestRip]
    mov QWORD PTR [r13 + r12], rax
    mov QWORD PTR [g_AppexRuntimeFlightRecorder + 136], rax
    ; 5.0A-FIX9: Capture first exit RIP
    cmp QWORD PTR [g_48rExitCount], 1
    jne exit_not_first
    mov QWORD PTR [g_50aFirstExitRip], rax
exit_not_first:

    ; 5.0A-FIX12: Sequential exit trace capture (bounds-hardened 5.0B-CRASH2)
    mov rdx, QWORD PTR [g_50aExitTraceIndex]
    cmp rdx, APPEX_48R_MAX_EXITS
    jae trace_full
    lea r13, QWORD PTR [g_48rExitReason]
    mov rax, QWORD PTR [r13 + r12]
    lea r13, QWORD PTR [g_50aExitTraceReason]
    mov QWORD PTR [r13 + rdx*8], rax
    lea r13, QWORD PTR [g_48rGuestRip]
    mov rax, QWORD PTR [r13 + r12]
    lea r13, QWORD PTR [g_50aExitTraceRip]
    mov QWORD PTR [r13 + rdx*8], rax
    ; Extract port/value from exit qualification for I/O
    lea r13, QWORD PTR [g_48rExitQualification]
    mov rax, QWORD PTR [r13 + r12]
    mov rcx, rax
    shr rcx, 16
    and rcx, 0FFFFh
    lea r13, QWORD PTR [g_50aExitTracePort]
    mov QWORD PTR [r13 + rdx*8], rcx
    lea r13, QWORD PTR [g_50aExitTraceValue8]
    mov rcx, QWORD PTR [g_48fGuestContext + 000h]
    and rcx, 0FFh
    mov QWORD PTR [r13 + rdx*8], rcx
    inc QWORD PTR [g_50aExitTraceIndex]
trace_full:

    lea r13, QWORD PTR [g_48rExitReason]
    mov rax, QWORD PTR [r13 + r12]
    and rax, 0FFFFh
    cmp rax, 01Eh
    je Appex48rHandleIo
    cmp rax, 00Ah
    je Appex48rHandleCpuid
    cmp rax, 01Fh
    je Appex48rHandleRdmsr
    cmp rax, 020h
    je Appex48rHandleWrmsr
    cmp rax, 000h
    je Appex48rHandleException
    cmp rax, 00Ch
    je Appex48rHandleHlt
    cmp rax, 030h
    je Appex48rHandleEptViolation
    jmp Appex48rCleanup

Appex48rHandleIo:
    mov QWORD PTR [g_AppexRuntimeFlightRecorder + 216], 18
    lea r13, QWORD PTR [g_48rExitQualification]
    mov rax, QWORD PTR [r13 + r12]

    ; Save guest RAX immediately for all sub-handlers (FIX3: isolation)
    push rax
    mov rax, QWORD PTR [g_48fGuestContext + 000h]
    mov QWORD PTR [g_49qLastIoGuestRax], rax
    pop rax

    ; Extract port and save
    mov rcx, rax
    shr rcx, 16
    and rcx, 0FFFFh
    mov QWORD PTR [g_49qLastIoPort], rcx

    ; FIX7: Full I/O trace (port, full RAX, RAX-low)
    push rax
    push rcx
    mov rdx, QWORD PTR [g_49qIoTraceIndex]
    cmp rdx, 64
    jae io_trace_full
    lea r8, QWORD PTR [g_49qIoTracePort]
    mov QWORD PTR [r8 + rdx * 8], rcx
    lea r8, QWORD PTR [g_49qIoTraceValue]
    mov rax, QWORD PTR [g_49qLastIoGuestRax]
    mov QWORD PTR [r8 + rdx * 8], rax
    lea r8, QWORD PTR [g_49qIoTraceRax]
    mov QWORD PTR [r8 + rdx * 8], rax
    inc QWORD PTR [g_49qIoTraceIndex]
    inc QWORD PTR [g_49qIoTraceIndex]
io_trace_full:
    pop rcx
    pop rax

    ; Only 1-byte OUT is expected in this phase.
    mov rcx, rax
    and rcx, 7
    cmp rcx, 0
    jne Appex48rCleanup

    mov rcx, rax
    shr rcx, 3
    and rcx, 1
    cmp rcx, 0
    jne Appex48rCleanup
    mov rcx, rax
    shr rcx, 16
    and rcx, 0FFFFh
    cmp rcx, 03F8h
    jne check_49o_pit_io

    ; Store serial byte from saved guest RAX (FIX3) AND clean serial (FIX5)
    lea r13, QWORD PTR [g_48rSerialByte]
    mov rcx, QWORD PTR [g_49qLastIoGuestRax]
    and rcx, 0FFh
    mov r9, rcx                         ; preserve byte for clean serial (5.0B-FIX2)
    ; Original QWORD store
    mov rax, QWORD PTR [g_48rSerialBufferLength]
    cmp rax, 16
    jae Appex48rAdvanceRipAndResume
    mov QWORD PTR [r13 + rax * 8], rcx
    inc rax
    mov QWORD PTR [g_48rSerialBufferLength], rax
    ; 5.0A-FIX9: Capture first COM1 output
    cmp QWORD PTR [g_50aFirstCom1Set], 0
    jne serial_not_first
    mov QWORD PTR [g_50aFirstCom1Byte], rcx
    lea r13, QWORD PTR [g_48rGuestRip]
    mov rcx, QWORD PTR [r13 + r12]
    mov QWORD PTR [g_50aFirstCom1Rip], rcx
    mov QWORD PTR [g_50aFirstCom1Set], 1
serial_not_first:
    ; FIX5: Also write to clean byte-array serial
    lea r13, QWORD PTR [g_49qCleanSerial]
    mov rax, QWORD PTR [g_49qCleanSerialLen]
    cmp rax, 32
    jae serial_clean_full
    mov QWORD PTR [r13 + rax * 8], r9   ; use preserved byte (5.0B-FIX2)
    inc QWORD PTR [g_49qCleanSerialLen]
serial_clean_full:
    mov QWORD PTR [g_AppexRuntimeFlightRecorder + 216], 19
    jmp Appex48rAdvanceRipAndResume

check_49o_pit_io:
    ; Fase 4.9O: PIT I/O Port Intercept
    cmp rcx, 043h
    jne check_49o_pit_data
    ; PIT command register (0x43) write
    inc QWORD PTR [g_49oPitPort43Count]
    mov QWORD PTR [g_49oPitCommandWritten], 1
    mov rdx, QWORD PTR [g_49qLastIoGuestRax]
    and rdx, 0FFh
    mov QWORD PTR [g_49oPitCommandValue], rdx
    jmp Appex48rAdvanceRipAndResume

check_49o_pit_data:
    cmp rcx, 040h
    jne check_49q_pic_io
    ; PIT channel 0 data (0x40) write
    inc QWORD PTR [g_49oPitPort40Count]
    mov rdx, QWORD PTR [g_49qLastIoGuestRax]
    and rdx, 0FFh
    cmp QWORD PTR [g_49oPitLobyteReceived], 0
    jne save_pit_high
    mov QWORD PTR [g_49oPitCh0LowByte], rdx
    mov QWORD PTR [g_49oPitLobyteReceived], 1
    jmp Appex48rAdvanceRipAndResume
save_pit_high:
    mov QWORD PTR [g_49oPitCh0HighByte], rdx
    mov QWORD PTR [g_49oPitLobyteReceived], 0
    ; Compute reload value
    mov rax, QWORD PTR [g_49oPitCh0LowByte]
    mov rdx, QWORD PTR [g_49oPitCh0HighByte]
    shl rdx, 8
    or  rax, rdx
    mov QWORD PTR [g_49oPitReloadValue], rax
    mov QWORD PTR [g_49oPitProgrammedByGuest], 1
    jmp Appex48rAdvanceRipAndResume

check_49q_pic_io:
    ; Fase 4.9Q: PIC I/O Port Intercept (0x20, 0x21)
    cmp rcx, 020h
    jne check_49q_pic_data_port
    ; PIC command port (0x20)
    inc QWORD PTR [g_49qPicCmdPortCount]
    mov rdx, QWORD PTR [g_49qLastIoGuestRax]
    and rdx, 0FFh
    cmp rdx, 011h
    jne pic_check_eoi
    mov QWORD PTR [g_49qPicIcw1], rdx
    mov QWORD PTR [g_49qPicInitStep], 1
    jmp Appex48rAdvanceRipAndResume
pic_check_eoi:
    cmp rdx, 020h
    jne pic_cmd_other
    inc QWORD PTR [g_49qPicEoiCount]
    jmp Appex48rAdvanceRipAndResume
pic_cmd_other:
    jmp Appex48rAdvanceRipAndResume

check_49q_pic_data_port:
    cmp rcx, 021h
    jne Appex48rCleanup
    ; PIC data port (0x21)
    inc QWORD PTR [g_49qPicDataPortCount]
    mov rdx, QWORD PTR [g_49qLastIoGuestRax]
    and rdx, 0FFh
    cmp QWORD PTR [g_49qPicInitStep], 1
    jne pic_data_step2
    mov QWORD PTR [g_49qPicIcw2BaseVector], rdx
    mov QWORD PTR [g_49qPicInitStep], 2
    and rdx, 0F8h
    mov QWORD PTR [g_49pVpicIrq0Vector], rdx
    jmp Appex48rAdvanceRipAndResume
pic_data_step2:
    cmp QWORD PTR [g_49qPicInitStep], 2
    jne pic_data_step3
    mov QWORD PTR [g_49qPicIcw3], rdx
    mov QWORD PTR [g_49qPicInitStep], 3
    jmp Appex48rAdvanceRipAndResume
pic_data_step3:
    cmp QWORD PTR [g_49qPicInitStep], 3
    jne pic_data_mask
    mov QWORD PTR [g_49qPicIcw4], rdx
    mov QWORD PTR [g_49qPicInitStep], 4
    mov QWORD PTR [g_49qPicInitialized], 1
    jmp Appex48rAdvanceRipAndResume
pic_data_mask:
    mov QWORD PTR [g_49qPicMask], rdx
    jmp Appex48rAdvanceRipAndResume

Appex48rHandleCpuid:
    mov QWORD PTR [g_AppexRuntimeFlightRecorder + 216], 12
    mov QWORD PTR [g_48rCpuidExitSeen], 1
    mov rax, QWORD PTR [g_48fGuestContext + 000h]
    mov rdx, 0FFFFFFFFh
    and rax, rdx
    cmp rax, 0
    jne Appex48rCpuidLeaf1
    mov QWORD PTR [g_48rCpuidLeaf0Seen], 1

Appex48rCpuidLeaf1:
    cmp rax, 1
    jne Appex48rCpuidOutputs
    ; 4.9X: Set APIC bit for leaf 1
    inc QWORD PTR [g_49xCpuidLeaf1Count]
    ; EDX[9] = 1 (APIC)
    mov QWORD PTR [g_48fGuestContext + 010h], 00000200h  ; EDX: APIC bit set
    ; ECX[21] = 0 (x2APIC clear) - default
    ; EAX = 0 (no additional features for leaf 1)
    mov QWORD PTR [g_48fGuestContext + 000h], 0          ; EAX: version info
    mov QWORD PTR [g_48fGuestContext + 018h], 0          ; EBX: clear
    mov QWORD PTR [g_48fGuestContext + 008h], 0          ; ECX: clear (no x2APIC)
    jmp Appex48rAdvanceRipAndResume

Appex48rCpuidOutputs:
    ; Leaf 0 output: max basic leaf 1 and a deterministic APPEX-ish vendor.
    mov QWORD PTR [g_48fGuestContext + 000h], 1
    mov QWORD PTR [g_48fGuestContext + 018h], 045505041h
    mov QWORD PTR [g_48fGuestContext + 010h], 058485850h
    mov QWORD PTR [g_48fGuestContext + 008h], 020202020h
    mov QWORD PTR [g_AppexRuntimeFlightRecorder + 216], 13
    ; Fase 4.9D: Inject timer interrupt after CPUID (single injection)
    ; 5.0A-FIX6: Block ALL legacy CPUID injection when 50A active
    cmp QWORD PTR [g_50aPhaseActive], 0
    jne Appex48rAdvanceRipAndResume
    cmp QWORD PTR [g_49dPendingSingleInject], 0
    je check_49b
    mov QWORD PTR [g_49dPendingSingleInject], 0
    mov QWORD PTR [g_AppexRuntimeFlightRecorder + 216], 49
    mov rcx, 04016h
    mov rax, 080000020h
    vmwrite rcx, rax
    jmp Appex48rAdvanceRipAndResume
check_49b:
    ; Fase 4.9B: Inject timer interrupt after CPUID
    cmp QWORD PTR [g_49bPendingTimerInject], 0
    je check_49f
    mov QWORD PTR [g_49bPendingTimerInject], 0
    mov QWORD PTR [g_AppexRuntimeFlightRecorder + 216], 29
    mov rcx, 04016h
    mov rax, 080000020h
    vmwrite rcx, rax
    jmp Appex48rAdvanceRipAndResume
check_49f:
    ; Fase 4.9F: Safe VM Entry INT20 Injection with safety checks
    cmp QWORD PTR [g_49fPendingSafeInt20Inject], 0
    je check_49g

    ; --- Safety Check 1: Read GUEST_RFLAGS and check IF (bit 9) ---
    mov rcx, 06820h
    vmread rax, rcx
    mov QWORD PTR [g_49fGuestRflagsAtCpuid], rax
    test rax, 200h                  ; test IF bit (bit 9 = 0x200)
    jz inject_49f_skip_if_zero

    ; --- Safety Check 2: Read GUEST_INTERRUPTIBILITY_STATE ---
    mov rcx, 04824h
    vmread rax, rcx
    mov QWORD PTR [g_49fGuestInterruptibilityAtCpuid], rax
    test rax, 3                     ; test MOV-SS (bit 0) or STI blocking (bit 1)
    jnz inject_49f_skip_blocked

    ; --- Safety Check 3: Read GUEST_ACTIVITY_STATE ---
    mov rcx, 04826h
    vmread rax, rcx
    mov QWORD PTR [g_49fGuestActivityStateAtCpuid], rax
    test rax, rax
    jnz inject_49f_skip_not_active

    ; --- All safety checks PASSED ---
    mov QWORD PTR [g_49fSafetyChecksPassed], 1
    mov QWORD PTR [g_49fPendingSafeInt20Inject], 0
    mov QWORD PTR [g_AppexRuntimeFlightRecorder + 216], 59
    mov rcx, 04016h
    mov rax, 080000020h
    vmwrite rcx, rax
    jmp Appex48rAdvanceRipAndResume

inject_49f_skip_if_zero:
    mov QWORD PTR [g_49fInjectSkipReason], 1
    jmp inject_49f_skip
inject_49f_skip_blocked:
    mov QWORD PTR [g_49fInjectSkipReason], 2
    jmp inject_49f_skip
inject_49f_skip_not_active:
    mov QWORD PTR [g_49fInjectSkipReason], 3
inject_49f_skip:
    mov QWORD PTR [g_49fPendingSafeInt20Inject], 0
    mov QWORD PTR [g_49fSafetyChecksPassed], 0
    mov QWORD PTR [g_AppexRuntimeFlightRecorder + 216], 69
    jmp Appex48rAdvanceRipAndResume

check_49g:
    ; Fase 4.9G: STI-enabled Safe VM Entry INT20 Injection
    ; Guest executes STI+NOP before CPUID to ensure IF=1 at exit.
    cmp QWORD PTR [g_49gPendingStiInt20Inject], 0
    je check_49h

    ; Safety Check 1: GUEST_RFLAGS.IF
    mov rcx, 06820h
    vmread rax, rcx
    mov QWORD PTR [g_49gGuestRflagsAtCpuid], rax
    test rax, 200h
    jz inject_49g_skip_if_zero

    ; Safety Check 2: GUEST_INTERRUPTIBILITY_STATE
    mov rcx, 04824h
    vmread rax, rcx
    mov QWORD PTR [g_49gGuestInterruptibilityAtCpuid], rax
    test rax, 3
    jnz inject_49g_skip_blocked

    ; Safety Check 3: GUEST_ACTIVITY_STATE
    mov rcx, 04826h
    vmread rax, rcx
    mov QWORD PTR [g_49gGuestActivityStateAtCpuid], rax
    test rax, rax
    jnz inject_49g_skip_not_active

    ; All checks passed - inject
    mov QWORD PTR [g_49gSafetyChecksPassed], 1
    mov QWORD PTR [g_49gPendingStiInt20Inject], 0
    mov QWORD PTR [g_AppexRuntimeFlightRecorder + 216], 79
    mov rcx, 04016h
    mov rax, 080000020h
    vmwrite rcx, rax
    jmp Appex48rAdvanceRipAndResume

inject_49g_skip_if_zero:
    mov QWORD PTR [g_49gInjectSkipReason], 1
    jmp inject_49g_skip
inject_49g_skip_blocked:
    mov QWORD PTR [g_49gInjectSkipReason], 2
    jmp inject_49g_skip
inject_49g_skip_not_active:
    mov QWORD PTR [g_49gInjectSkipReason], 3
inject_49g_skip:
    mov QWORD PTR [g_49gPendingStiInt20Inject], 0
    mov QWORD PTR [g_49gSafetyChecksPassed], 0
    mov QWORD PTR [g_AppexRuntimeFlightRecorder + 216], 89
    jmp Appex48rAdvanceRipAndResume

check_49h:
    ; Fase 4.9H: Controlled Periodic INT20 Timer Ticks
    ; Delivers up to 3 ticks, one per CPUID exit, with safety checks each time.
    cmp QWORD PTR [g_49hPendingTicks], 0
    je check_49i

    ; Load delivered count as array index
    mov rax, QWORD PTR [g_49hDeliveredTicks]
    cmp rax, 3
    jae Appex48rAdvanceRipAndResume

    ; Safety Check 1: GUEST_RFLAGS.IF
    mov rcx, 06820h
    vmread rdx, rcx
    lea r8, QWORD PTR [g_49hTickGuestRflags]
    mov QWORD PTR [r8 + rax*8], rdx
    test rdx, 200h
    jz inject_49h_skip_if_zero
    lea r8, QWORD PTR [g_49hTickGuestIF]
    mov QWORD PTR [r8 + rax*8], 1

    ; Safety Check 2: GUEST_INTERRUPTIBILITY_STATE
    mov rcx, 04824h
    vmread rdx, rcx
    lea r8, QWORD PTR [g_49hTickInterruptibility]
    mov QWORD PTR [r8 + rax*8], rdx
    test rdx, 3
    jnz inject_49h_skip_blocked

    ; All checks passed for this tick
    lea r8, QWORD PTR [g_49hTickSafetyPassed]
    mov QWORD PTR [r8 + rax*8], 1
    lea r8, QWORD PTR [g_49hTickInterruptibility]
    mov QWORD PTR [r8 + rax*8], rdx

    ; Decrement pending, inject
    dec QWORD PTR [g_49hPendingTicks]
    inc QWORD PTR [g_49hDeliveredTicks]
    mov QWORD PTR [g_AppexRuntimeFlightRecorder + 216], 99
    mov rcx, 04016h
    mov rax, 080000020h
    vmwrite rcx, rax
    jmp Appex48rAdvanceRipAndResume

inject_49h_skip_if_zero:
    lea r8, QWORD PTR [g_49hTickGuestIF]
    mov QWORD PTR [r8 + rax*8], 0
    mov QWORD PTR [g_49hPendingTicks], 0
    mov QWORD PTR [g_AppexRuntimeFlightRecorder + 216], 109
    jmp Appex48rAdvanceRipAndResume

inject_49h_skip_blocked:
    lea r8, QWORD PTR [g_49hTickSafetyPassed]
    mov QWORD PTR [r8 + rax*8], 0
    mov QWORD PTR [g_49hPendingTicks], 0
    mov QWORD PTR [g_AppexRuntimeFlightRecorder + 216], 119
    jmp Appex48rAdvanceRipAndResume

check_49i:
    ; Fase 4.9I: Tick Driven Guest Loop
    ; Guest loops doing CPUID until tick_count >= 3.
    ; Hypervisor injects INT20 when pending > 0, up to 3 ticks.
    cmp QWORD PTR [g_49iPendingTicks], 0
    je Appex48rAdvanceRipAndResume

    mov rax, QWORD PTR [g_49iDeliveredTicks]
    cmp rax, 3
    jae Appex48rAdvanceRipAndResume

    ; Safety Check 1: GUEST_RFLAGS.IF
    mov rcx, 06820h
    vmread rdx, rcx
    lea r8, QWORD PTR [g_49iTickGuestRflags]
    mov QWORD PTR [r8 + rax*8], rdx
    test rdx, 200h
    jz inject_49i_skip_if_zero
    lea r8, QWORD PTR [g_49iTickGuestIF]
    mov QWORD PTR [r8 + rax*8], 1

    ; Safety Check 2: GUEST_INTERRUPTIBILITY_STATE
    mov rcx, 04824h
    vmread rdx, rcx
    lea r8, QWORD PTR [g_49iTickInterruptibility]
    mov QWORD PTR [r8 + rax*8], rdx
    test rdx, 3
    jnz inject_49i_skip_blocked

    ; All checks passed - inject this tick
    lea r8, QWORD PTR [g_49iTickSafetyPassed]
    mov QWORD PTR [r8 + rax*8], 1

    dec QWORD PTR [g_49iPendingTicks]
    inc QWORD PTR [g_49iDeliveredTicks]
    mov QWORD PTR [g_AppexRuntimeFlightRecorder + 216], 129
    mov rcx, 04016h
    mov rax, 080000020h
    vmwrite rcx, rax
    jmp Appex48rAdvanceRipAndResume

inject_49i_skip_if_zero:
    lea r8, QWORD PTR [g_49iTickGuestIF]
    mov QWORD PTR [r8 + rax*8], 0
    mov QWORD PTR [g_49iPendingTicks], 0
    mov QWORD PTR [g_AppexRuntimeFlightRecorder + 216], 139
    jmp Appex48rAdvanceRipAndResume

inject_49i_skip_blocked:
    lea r8, QWORD PTR [g_49iTickSafetyPassed]
    mov QWORD PTR [r8 + rax*8], 0
    mov QWORD PTR [g_49iPendingTicks], 0
    mov QWORD PTR [g_AppexRuntimeFlightRecorder + 216], 149
    jmp Appex48rAdvanceRipAndResume

Appex48rHandleRdmsr:
    mov QWORD PTR [g_AppexRuntimeFlightRecorder + 216], 14
    mov QWORD PTR [g_48rRdmsrExitSeen], 1
    mov rax, QWORD PTR [g_48fGuestContext + 008h]
    mov rdx, 0FFFFFFFFh
    and rax, rdx
    mov QWORD PTR [g_48rRdmsrIndex], rax
    mov rcx, 0C0000080h
    cmp rax, rcx
    jne rdmsr_apic_base
    mov QWORD PTR [g_48rRdmsrValue], 0D01h
    mov QWORD PTR [g_49qDebugRdmsrRax], 0D01h
    ; FIX6: Don't corrupt guest RAX — RDMSR not used in 49Q payload
    ; mov QWORD PTR [g_48fGuestContext + 000h], 0D01h
    mov QWORD PTR [g_48fGuestContext + 010h], 0
    mov QWORD PTR [g_AppexRuntimeFlightRecorder + 216], 15
    jmp Appex48rAdvanceRipAndResume

rdmsr_apic_base:
    ; 4.9X: Handle IA32_APIC_BASE (0x1B)
    cmp rax, 01Bh
    jne Appex48rCleanup
    inc QWORD PTR [g_49xApicBaseRdmsrCount]
    mov rax, QWORD PTR [g_49xIa32ApicBaseMsr]
    mov QWORD PTR [g_48fGuestContext + 000h], rax    ; RAX = low 32 bits
    mov rdx, rax
    shr rdx, 32
    mov QWORD PTR [g_48fGuestContext + 010h], rdx    ; RDX = high 32 bits
    jmp Appex48rAdvanceRipAndResume

Appex48rHandleWrmsr:
    mov QWORD PTR [g_AppexRuntimeFlightRecorder + 216], 16
    mov QWORD PTR [g_48rWrmsrExitSeen], 1
    mov rax, QWORD PTR [g_48fGuestContext + 008h]
    mov rdx, 0FFFFFFFFh
    and rax, rdx
    mov QWORD PTR [g_48rWrmsrIndex], rax
    mov rcx, 0C0000080h
    cmp rax, rcx
    jne wrmsr_apic_base

    mov rax, QWORD PTR [g_48fGuestContext + 010h]
    mov rdx, 0FFFFFFFFh
    and rax, rdx
    shl rax, 32
    mov rcx, QWORD PTR [g_48fGuestContext + 000h]
    and rcx, rdx
    or rax, rcx
    mov QWORD PTR [g_48rWrmsrValue], rax
    mov QWORD PTR [g_AppexRuntimeFlightRecorder + 216], 17
    jmp Appex48rAdvanceRipAndResume

wrmsr_apic_base:
    ; 4.9X: Handle WRMSR IA32_APIC_BASE (0x1B)
    cmp rax, 01Bh
    jne Appex48rCleanup
    inc QWORD PTR [g_49xApicBaseWrmsrCount]
    ; Build 64-bit value from EDX:EAX
    mov rax, QWORD PTR [g_48fGuestContext + 010h]
    and rax, 0FFFFFFFFh
    shl rax, 32
    mov rcx, QWORD PTR [g_48fGuestContext + 000h]
    and rcx, 0FFFFFFFFh
    or  rax, rcx
    mov QWORD PTR [g_49xApicBaseLastWrite], rax
    mov QWORD PTR [g_49xIa32ApicBaseMsr], rax
    ; Extract enabled (bit 11)
    test rax, 800h
    setnz cl
    movzx rcx, cl
    mov QWORD PTR [g_49xApicBaseEnabled], rcx
    jmp Appex48rAdvanceRipAndResume

Appex48rHandleException:
    mov QWORD PTR [g_AppexRuntimeFlightRecorder + 112], 5
    mov QWORD PTR [g_AppexRuntimeFlightRecorder + 216], 22

    mov rcx, 04404h
    vmread rax, rcx
    mov QWORD PTR [g_48rVmExitIntrInfo], rax

    mov rcx, 04406h
    vmread rax, rcx
    mov QWORD PTR [g_48rVmExitIntrErrorCode], rax

    ; 5.0B: Track exception info for all exceptions
    cmp QWORD PTR [g_50bPhaseActive], 0
    je exception_50b_skip
    inc QWORD PTR [g_50bExceptionExitCount]
    mov rax, QWORD PTR [g_48rVmExitIntrInfo]
    and rax, 0FFh
    mov QWORD PTR [g_50bLastExceptionVector], rax
    lea r13, QWORD PTR [g_48rGuestRip]
    mov rax, QWORD PTR [r13 + r12]
    mov QWORD PTR [g_50bLastExceptionRip], rax
    mov rax, QWORD PTR [g_48rVmExitIntrErrorCode]
    mov QWORD PTR [g_50bLastExceptionErrorCode], rax
exception_50b_skip:

    mov rax, QWORD PTR [g_48rVmExitIntrInfo]
    bt rax, 31
    jnc Appex48rCleanup
    mov rcx, rax
    and rcx, 0FFh
    cmp rcx, 14
    jne Appex48rCleanup
    mov rcx, rax
    shr rcx, 8
    and rcx, 7
    cmp rcx, 3
    jne Appex48rCleanup

    mov QWORD PTR [g_48rPageFaultSeen], 1
    mov QWORD PTR [g_AppexRuntimeFlightRecorder + 216], 23
    lea r13, QWORD PTR [g_48rExitQualification]
    mov rax, QWORD PTR [r13 + r12]
    mov QWORD PTR [g_48rPfLinearAddress], rax

    mov QWORD PTR [g_AppexRuntimeFlightRecorder + 216], 24
    mov rax, 080000B0Eh
    mov QWORD PTR [g_48rVmEntryIntrInfo], rax
    mov rcx, 04016h
    vmwrite rcx, rax

    mov rax, QWORD PTR [g_48rVmExitIntrErrorCode]
    mov QWORD PTR [g_48rVmEntryExceptionErrorCode], rax
    mov rcx, 04018h
    vmwrite rcx, rax

    xor rax, rax
    mov rcx, 0401Ah
    vmwrite rcx, rax

    ; Allow delivery to the guest IDT instead of re-exiting on the bitmap.
    mov rcx, 04004h
    vmread rax, rcx
    mov rdx, 0FFFFFFFFFFFFBFFFh
    and rax, rdx
    mov rcx, 04004h
    vmwrite rcx, rax

    mov QWORD PTR [g_48rPageFaultInjected], 1
    mov QWORD PTR [g_AppexRuntimeFlightRecorder + 112], 6
    mov QWORD PTR [g_AppexRuntimeFlightRecorder + 216], 25
    jmp Appex48rResumeGuest

Appex48rHandleHlt:
    lea r13, QWORD PTR [g_48rExitReason]
    mov rax, QWORD PTR [r13 + r12]
    mov QWORD PTR [g_48rFinalExitReason], rax
    lea r13, QWORD PTR [g_48rGuestRip]
    mov rax, QWORD PTR [r13 + r12]
    mov QWORD PTR [g_48rFinalGuestRip], rax
    mov rax, QWORD PTR [g_48fGuestContext + 000h]
    mov QWORD PTR [g_48rHandlerMagicRax], rax

    ; Fase 4.9J: HLT Tick Wake Loop
    ; If pending ticks remain, inject INT20 and resume (wake HLT).
    ; If no pending ticks, treat as final HLT and cleanup.
    cmp QWORD PTR [g_49jPendingTicks], 0
    je check_49k

    ; Safety checks before HLT-wake injection (4.9J)
    mov rcx, 06820h
    vmread rdx, rcx
    mov QWORD PTR [g_49jLastHltGuestRflags], rdx
    test rdx, 200h
    jz Appex48rCleanup                      ; IF=0, skip wake

    mov rcx, 04824h
    vmread rdx, rcx
    mov QWORD PTR [g_49jLastHltInterruptibility], rdx
    test rdx, 3
    jnz Appex48rCleanup                     ; blocked, skip wake

    ; Inject INT20 and resume (wake from HLT)
    inc QWORD PTR [g_50aHitCheck49j]
    dec QWORD PTR [g_49jPendingTicks]
    inc QWORD PTR [g_49jDeliveredTicks]
    mov QWORD PTR [g_49jLastHltInjectPrepared], 1

    ; Advance RIP past HLT so IRETQ returns to HLT+1 (jmp tick_loop)
    lea r13, QWORD PTR [g_48rGuestRip]
    mov rax, QWORD PTR [r13 + r12]
    lea r13, QWORD PTR [g_48rExitInstructionLength]
    add rax, QWORD PTR [r13 + r12]
    mov rcx, 0681Eh
    vmwrite rcx, rax

    ; Inject external interrupt vector 0x20
    mov QWORD PTR [g_AppexRuntimeFlightRecorder + 216], 159
    mov rcx, 04016h
    mov rax, 080000020h
    vmwrite rcx, rax
    mov QWORD PTR [g_AppexRuntimeFlightRecorder + 112], 3
    mov QWORD PTR [g_AppexRuntimeFlightRecorder + 152], 1
    jmp Appex48rResumeGuest

check_49k:
    ; Fase 4.9K: Programmable Virtual Timer
    cmp QWORD PTR [g_49kPendingTicks], 0
    je check_49n

    ; Safety: RFLAGS.IF (4.9K)
    mov rcx, 06820h
    vmread rdx, rcx
    test rdx, 200h
    jz Appex48rCleanup

    ; Safety: Interruptibility
    mov rcx, 04824h
    vmread rdx, rcx
    test rdx, 3
    jnz Appex48rCleanup

    dec QWORD PTR [g_49kPendingTicks]
    inc QWORD PTR [g_50aHitCheck49k]
    inc QWORD PTR [g_49kDeliveredTicks]

    ; Advance RIP past HLT
    lea r13, QWORD PTR [g_48rGuestRip]
    mov rax, QWORD PTR [r13 + r12]
    lea r13, QWORD PTR [g_48rExitInstructionLength]
    add rax, QWORD PTR [r13 + r12]
    mov rcx, 0681Eh
    vmwrite rcx, rax

    mov QWORD PTR [g_AppexRuntimeFlightRecorder + 216], 169
    mov rcx, 04016h
    mov rax, 080000020h
    vmwrite rcx, rax
    mov QWORD PTR [g_AppexRuntimeFlightRecorder + 112], 3
    mov QWORD PTR [g_AppexRuntimeFlightRecorder + 152], 1
    jmp Appex48rResumeGuest

check_49n:
    ; Fase 4.9N: PIT IRQ0 → vLAPIC Bridge
    ; vPIT generates IRQ0, routes to vLAPIC current count.
    cmp QWORD PTR [g_49nVpitEnabled], 0
    je check_49m
    cmp QWORD PTR [g_49nVpitCh0CurrentCount], 0
    je check_49m

    dec QWORD PTR [g_49nVpitCh0CurrentCount]
    inc QWORD PTR [g_50aHitCheck49n]
    inc QWORD PTR [g_49nVpitCh0TicksGenerated]
    inc QWORD PTR [g_49nVpitIrq0RaisedCount]
    ; Route to vIOAPIC pin0 (4.9S modern path)
    inc QWORD PTR [g_49sIoApicPin0RaisedCount]
    inc QWORD PTR [g_49sIoApicPin0PendingCount]
    ; Also route to vPIC (legacy path)
    inc QWORD PTR [g_49pVpicIrq0RaisedCount]
    inc QWORD PTR [g_49pVpicIrq0PendingCount]
    ; Fall through to check_49s

check_49s:
    ; Fase 4.9S: vIOAPIC IRQ0 Redirection
    cmp QWORD PTR [g_49sIoApicEnabled], 0
    je check_49p
    cmp QWORD PTR [g_49sIoApicPin0PendingCount], 0
    je check_49p

    ; Mask check
    cmp QWORD PTR [g_49sIoApicRedirMasked], 0
    jne ioapic_drop
    ; Unmasked: route to vLAPIC
    dec QWORD PTR [g_49sIoApicPin0PendingCount]
    inc QWORD PTR [g_49sIoApicPin0DeliveredCount]
    mov rax, QWORD PTR [g_49sIoApicRedirVector]
    mov QWORD PTR [g_49mVlapicTimerVector], rax
    inc QWORD PTR [g_49mVlapicCurrentCount]
    jmp check_49m
ioapic_drop:
    dec QWORD PTR [g_49sIoApicPin0PendingCount]
    inc QWORD PTR [g_49sIoApicPin0MaskedDropCount]
    ; Fall through to check_49p

check_49p:
    ; Fase 4.9P: vPIC IRQ0 Routing (+4.9R mask check)
    cmp QWORD PTR [g_49pVpicEnabled], 0
    je check_49m
    cmp QWORD PTR [g_49pVpicIrq0PendingCount], 0
    je check_49m

    ; 4.9R: Check PIC mask - skip if IRQ0 is masked
    mov rax, QWORD PTR [g_49qPicMask]
    test rax, 1
    jz route_irq0
    ; IRQ0 masked - drop and skip routing
    dec QWORD PTR [g_49pVpicIrq0PendingCount]
    inc QWORD PTR [g_49rIrq0MaskedDropCount]
    jmp check_49m

route_irq0:
    dec QWORD PTR [g_49pVpicIrq0PendingCount]
    inc QWORD PTR [g_49pVpicIrq0DeliveredCount]
    ; Route IRQ0 to vLAPIC: set vector and increment current count
    mov rax, QWORD PTR [g_49pVpicIrq0Vector]
    mov QWORD PTR [g_49mVlapicTimerVector], rax
    inc QWORD PTR [g_49mVlapicCurrentCount]
    ; Fall through to check_49m

check_49m:
    ; 5.0A-FIX5: vLAPIC timer only
    cmp QWORD PTR [g_49mVlapicEnabled], 0
    je check_49l
    cmp QWORD PTR [g_49mVlapicCurrentCount], 0
    je vlapic_expired

    dec QWORD PTR [g_49mVlapicCurrentCount]
    inc QWORD PTR [g_50aHitCheck49m]
    inc QWORD PTR [g_50aLapicCountDecCount]
    inc QWORD PTR [g_49mVlapicTicksGenerated]
    cmp QWORD PTR [g_49mVlapicCurrentCount], 0
    jne vlapic_virq
    mov QWORD PTR [g_49mVlapicEnabled], 0
    mov QWORD PTR [g_50aLapicTimerExpired], 1
    jmp vlapic_virq
vlapic_expired:
    mov QWORD PTR [g_49mVlapicEnabled], 0
    mov QWORD PTR [g_50aLapicTimerExpired], 1
    jmp check_49l

vlapic_virq:
    ; Route to VIRQ layer: set pending count and vector from vLAPIC
    inc QWORD PTR [g_49lVirqPendingCount]
    mov rax, QWORD PTR [g_49mVlapicTimerVector]
    mov QWORD PTR [g_49lVirqVector], rax
    mov QWORD PTR [g_49lVirqPendingMap], 1

    ; Fall through to check_49l for injection

check_49l:
    ; 5.0A-FIX15: No-injection mode - advance RIP and resume (do NOT cleanup)
    cmp QWORD PTR [g_50aNoInjectionMode], 0
    jne Appex48rAdvanceRipAndResume

    ; Fase 4.9L: Virtual IRQ Controller Abstraction
    ; Uses g_49lVirqPendingCount + g_49lVirqVector instead of hardcoded values.
    cmp QWORD PTR [g_49lVirqPendingCount], 0
    je Appex48rCleanup

    ; Safety: RFLAGS.IF
    mov rcx, 06820h
    vmread rdx, rcx
    test rdx, 200h
    jz Appex48rCleanup

    ; Safety: Interruptibility
    mov rcx, 04824h
    vmread rdx, rcx
    test rdx, 3
    jnz Appex48rCleanup

    ; Build VM_ENTRY_INTR_INFO from virq vector
    mov rax, QWORD PTR [g_49lVirqVector]
    and rax, 0FFh
    or  rax, 080000000h

    ; Decrement pending count, increment injected
    dec QWORD PTR [g_49lVirqPendingCount]
    inc QWORD PTR [g_49lVirqInjectedCount]
    ; Update pending map for diagnostics
    mov QWORD PTR [g_49lVirqPendingMap], 1
    ; After injection, clear pending map (next HLT will check count again)
    ; We leave the pending map set so the C code can read it

    ; Advance RIP past HLT
    lea r13, QWORD PTR [g_48rGuestRip]
    mov rdx, QWORD PTR [r13 + r12]
    lea r13, QWORD PTR [g_48rExitInstructionLength]
    add rdx, QWORD PTR [r13 + r12]
    mov rcx, 0681Eh
    vmwrite rcx, rdx

    ; Inject via VM_ENTRY_INTR_INFO
    mov QWORD PTR [g_AppexRuntimeFlightRecorder + 216], 179
    mov rcx, 04016h
    vmwrite rcx, rax
    mov QWORD PTR [g_AppexRuntimeFlightRecorder + 112], 3
    mov QWORD PTR [g_AppexRuntimeFlightRecorder + 152], 1
    jmp Appex48rResumeGuest

Appex48rHandleEptViolation:
    ; 4.9T: IOAPIC MMIO EPT violation handler
    inc QWORD PTR [g_49tEptViolationCount]
    mov QWORD PTR [g_AppexRuntimeFlightRecorder + 216], 189
    ; Read guest physical address
    mov rcx, 02400h
    vmread rax, rcx
    ; Check IOREGSEL (0xFEC00000)
    mov rcx, 0FEC00000h
    cmp rax, rcx
    jne ept_check_iowin
    mov rdx, QWORD PTR [g_48fGuestContext + 000h]
    and rdx, 0FFFFFFFFh
    mov QWORD PTR [g_49tIoRegSel], rdx
    jmp Appex48rAdvanceRipAndResume
ept_check_iowin:
    mov rcx, 0FEC00010h
    cmp rax, rcx
    jne ept_check_lapic_eoi
    inc QWORD PTR [g_49tIoWinWrites]
    mov rdx, QWORD PTR [g_48fGuestContext + 000h]
    and rdx, 0FFFFFFFFh
    mov rcx, QWORD PTR [g_49tIoRegSel]
    cmp rcx, 010h
    jne ept_is_redir_high
    mov QWORD PTR [g_49tIoApicRedirLow], rdx
    mov rax, rdx
    and rax, 0FFh
    mov QWORD PTR [g_49tIoApicVector], rax
    shr rdx, 16
    and rdx, 1
    mov QWORD PTR [g_49tIoApicMasked], rdx
    mov QWORD PTR [g_49sIoApicRedirVector], rax
    mov QWORD PTR [g_49sIoApicRedirMasked], rdx
    mov QWORD PTR [g_49tGuestProgrammedIoApic], 1
    jmp Appex48rAdvanceRipAndResume
ept_is_redir_high:
    cmp rcx, 011h
    jne Appex48rCleanup
    mov QWORD PTR [g_49tIoApicRedirHigh], rdx
    mov QWORD PTR [g_49tGuestProgrammedIoApic], 1
    jmp Appex48rAdvanceRipAndResume

ept_check_lapic_eoi:
    ; 4.9U/4.9V: LAPIC MMIO range 0xFEE00000-0xFEE00FFF
    mov rcx, 0FEE00000h
    cmp rax, rcx
    jb Appex48rCleanup
    mov rcx, 0FEE01000h
    cmp rax, rcx
    jae Appex48rCleanup

    ; Determine read vs write from exit qualification
    lea r13, QWORD PTR [g_48rExitQualification]
    mov rcx, QWORD PTR [r13 + r12]
    test rcx, 2          ; bit 1: 0=read, 1=write
    jnz lapic_mmio_write

    ; === LAPIC MMIO READ ===
    inc QWORD PTR [g_49vLapicMmioReadCount]
    ; Determine value based on register offset
    mov rcx, rax
    and rcx, 0FFFh       ; offset within 4KB page
    cmp rcx, 020h        ; LAPIC ID
    jne lapic_rd_ver
    mov rdx, QWORD PTR [g_49vLapicId]
    jmp lapic_rd_done
lapic_rd_ver:
    cmp rcx, 030h        ; LAPIC Version
    jne lapic_rd_tpr
    mov rdx, QWORD PTR [g_49vLapicVersion]
    jmp lapic_rd_done
lapic_rd_tpr:
    cmp rcx, 080h        ; TPR
    jne lapic_rd_svr
    mov rdx, QWORD PTR [g_49vLapicTpr]
    jmp lapic_rd_done
lapic_rd_svr:
    cmp rcx, 0F0h        ; SVR
    jne lapic_rd_lvt
    mov rdx, QWORD PTR [g_49vLapicSvr]
    jmp lapic_rd_done
lapic_rd_lvt:
    cmp rcx, 320h        ; LVT Timer
    jne lapic_rd_icr
    mov rdx, QWORD PTR [g_49vLapicLvtTimer]
    jmp lapic_rd_done
lapic_rd_icr:
    cmp rcx, 380h        ; Initial Count
    jne lapic_rd_ccr
    mov rdx, QWORD PTR [g_49vLapicInitialCount]
    jmp lapic_rd_done
lapic_rd_ccr:
    cmp rcx, 390h        ; Current Count
    jne lapic_rd_div
    mov rdx, QWORD PTR [g_49vLapicCurrentCount]
    jmp lapic_rd_done
lapic_rd_div:
    cmp rcx, 3E0h        ; Divide Config
    jne lapic_rd_eoi
    mov rdx, QWORD PTR [g_49vLapicDivideConfig]
    jmp lapic_rd_done
lapic_rd_eoi:
    cmp rcx, 0B0h        ; EOI
    jne lapic_rd_zero
    mov rdx, 0
    jmp lapic_rd_done
lapic_rd_zero:
    mov rdx, 0
lapic_rd_done:
    mov QWORD PTR [g_48fGuestContext + 000h], rdx
    mov QWORD PTR [g_49vGuestProgrammedLapic], 1
    jmp Appex48rAdvanceRipAndResume

    ; === LAPIC MMIO WRITE ===
lapic_mmio_write:
    inc QWORD PTR [g_49uLapicMmioWriteCount]
    mov rdx, QWORD PTR [g_48fGuestContext + 000h]
    and rdx, 0FFFFFFFFh
    mov rcx, rax
    and rcx, 0FFFh
    cmp rcx, 080h        ; TPR
    jne lapic_wr_svr
    mov QWORD PTR [g_49vLapicTpr], rdx
    jmp lapic_wr_done
lapic_wr_svr:
    cmp rcx, 0F0h        ; SVR
    jne lapic_wr_lvt
    mov QWORD PTR [g_49vLapicSvr], rdx
    test rdx, 100h
    setnz al
    movzx rax, al
    mov QWORD PTR [g_49vLapicSvrEnabled], rax
    jmp lapic_wr_done
lapic_wr_lvt:
    cmp rcx, 320h        ; LVT Timer
    jne lapic_wr_icr
    mov QWORD PTR [g_49vLapicLvtTimer], rdx
    mov rax, rdx
    and rax, 0FFh
    mov QWORD PTR [g_49vLapicLvtTimerVector], rax
    shr rdx, 16
    and rdx, 1
    mov QWORD PTR [g_49vLapicLvtTimerMasked], rdx
    jmp lapic_wr_done
lapic_wr_icr:
    cmp rcx, 380h        ; Initial Count
    jne lapic_wr_div
    ; 5.0A-FIX3: Block rearm if timer already started
    cmp QWORD PTR [g_49wLapicTimerStarted], 0
    je lapic_icr_first
    cmp QWORD PTR [g_49mVlapicCurrentCount], 0
    jne lapic_icr_block
lapic_icr_first:
    mov QWORD PTR [g_49vLapicInitialCount], rdx
    mov QWORD PTR [g_49mVlapicCurrentCount], rdx
    inc QWORD PTR [g_50aLapicCountSetCount]
    mov QWORD PTR [g_49mVlapicEnabled], 1
    mov QWORD PTR [g_50aLapicMaxDeliveryCount], rdx
    mov QWORD PTR [g_50aLapicDeliveryLimitReached], 0
    mov QWORD PTR [g_49wLapicTimerStarted], 1
    mov rax, QWORD PTR [g_49vLapicLvtTimerVector]
    mov QWORD PTR [g_49mVlapicTimerVector], rax
    jmp lapic_wr_done
lapic_icr_block:
    inc QWORD PTR [g_50aLapicTimerRearmBlockedCount]
    jmp lapic_wr_done
    mov QWORD PTR [g_49mVlapicTimerVector], rax
    jmp lapic_wr_done
lapic_wr_div:
    cmp rcx, 3E0h        ; Divide Config
    jne lapic_wr_eoi
    mov QWORD PTR [g_49vLapicDivideConfig], rdx
    jmp lapic_wr_done
lapic_wr_eoi:
    cmp rcx, 0B0h        ; EOI
    jne lapic_wr_ccr
    inc QWORD PTR [g_49uLapicEoiWriteCount]
    mov QWORD PTR [g_49uLapicLastEoiValue], rdx
    mov QWORD PTR [g_49uGuestUsedLapicEoi], 1
    ; 5.0B: Track EOI RIP and value
    cmp QWORD PTR [g_50bPhaseActive], 0
    je eoi_50b_skip
    lea r13, QWORD PTR [g_48rGuestRip]
    mov rax, QWORD PTR [r13 + r12]
    mov QWORD PTR [g_50bLastLapicEoiRip], rax
    mov QWORD PTR [g_50bLastLapicEoiValue], rdx
eoi_50b_skip:
    jmp lapic_wr_done
lapic_wr_ccr:
    cmp rcx, 390h        ; Current Count
    jne lapic_wr_done
    mov QWORD PTR [g_49vLapicCurrentCount], rdx
lapic_wr_done:
    mov QWORD PTR [g_49vGuestProgrammedLapic], 1
    jmp Appex48rAdvanceRipAndResume

Appex48rAdvanceRipAndResume:
    lea r13, QWORD PTR [g_48rGuestRip]
    mov rax, QWORD PTR [r13 + r12]
    lea r13, QWORD PTR [g_48rExitInstructionLength]
    add rax, QWORD PTR [r13 + r12]
    mov rcx, 0681Eh
    vmwrite rcx, rax

Appex48rResumeGuest:
    mov QWORD PTR [g_AppexRuntimeFlightRecorder + 216], 26
    mov QWORD PTR [g_AppexRuntimeFlightRecorder + 112], 3
    mov QWORD PTR [g_AppexRuntimeFlightRecorder + 152], 1
    mov rax, QWORD PTR [g_48rVmresumeCount]
    cmp rax, 64
    jae Appex48rCleanup
    inc rax
    mov QWORD PTR [g_48rVmresumeCount], rax
    mov QWORD PTR [g_AppexRuntimeFlightRecorder + 144], rax

    ; Restore guest GPRs only for guest re-entry.
    mov rax, QWORD PTR [g_48fGuestContext + 000h]
    mov rcx, QWORD PTR [g_48fGuestContext + 008h]
    mov rdx, QWORD PTR [g_48fGuestContext + 010h]
    mov rbx, QWORD PTR [g_48fGuestContext + 018h]
    mov rbp, QWORD PTR [g_48fGuestContext + 028h]
    mov rsi, QWORD PTR [g_48fGuestContext + 030h]
    mov rdi, QWORD PTR [g_48fGuestContext + 038h]
    mov r8,  QWORD PTR [g_48fGuestContext + 040h]
    mov r9,  QWORD PTR [g_48fGuestContext + 048h]
    mov r10, QWORD PTR [g_48fGuestContext + 050h]
    mov r11, QWORD PTR [g_48fGuestContext + 058h]
    mov r12, QWORD PTR [g_48fGuestContext + 060h]
    mov r13, QWORD PTR [g_48fGuestContext + 068h]
    mov r14, QWORD PTR [g_48fGuestContext + 070h]
    mov r15, QWORD PTR [g_48fGuestContext + 078h]

    vmresume

    ; VMRESUME returns here only on VMfail.
    setz al
    setc dl
    movzx eax, al
    shl dl, 1
    or al, dl
    movzx eax, al
    mov QWORD PTR [g_48rVmInstructionErrorAfterResume], rax
    mov rcx, 04400h
    vmread rax, rcx
    mov QWORD PTR [g_48rVmInstructionErrorAfterResume], rax
    mov QWORD PTR [g_AppexRuntimeFlightRecorder + 112], 4
    mov QWORD PTR [g_AppexRuntimeFlightRecorder + 160], 0
    mov QWORD PTR [g_AppexRuntimeFlightRecorder + 184], rax
    mov QWORD PTR [g_AppexRuntimeFlightRecorder + 216], 27

Appex48rCleanup:
    mov QWORD PTR [g_AppexRuntimeFlightRecorder + 216], 28
    mov QWORD PTR [g_AppexRuntimeFlightRecorder + 112], 7
    mov QWORD PTR [g_AppexRuntimeFlightRecorder + 192], 1
    vmclear QWORD PTR [g_48rVmcsPa]
    setz al
    setc dl
    movzx eax, al
    shl dl, 1
    or al, dl
    movzx eax, al
    mov QWORD PTR [g_48rFinalVmclearStatus], rax

    mov QWORD PTR [g_AppexRuntimeFlightRecorder + 112], 9
    mov QWORD PTR [g_AppexRuntimeFlightRecorder + 200], 1
    vmxoff
    setz al
    setc dl
    movzx eax, al
    shl dl, 1
    or al, dl
    movzx eax, al
    mov QWORD PTR [g_48rVmxoffStatus], rax
    mov QWORD PTR [g_AppexRuntimeFlightRecorder + 112], 10
    cmp rax, 0
    jne Appex48rVmxoffNotSucceeded
    mov QWORD PTR [g_AppexRuntimeFlightRecorder + 208], 1
Appex48rVmxoffNotSucceeded:

    mov rax, cr4
    mov rcx, 0FFFFFFFFFFFFDFFFh
    and rax, rcx
    mov cr4, rax

    mov rax, QWORD PTR [g_VmlaunchSavedCr8]
    mov cr8, rax

    mov rax, QWORD PTR [g_VmlaunchSavedRflags]
    push rax
    popfq
    cld

    mov rsp, QWORD PTR [g_VmlaunchOrigRsp]
    mov QWORD PTR [g_AppexRuntimeFlightRecorder + 112], 8
    mov QWORD PTR [g_AppexRuntimeFlightRecorder + 216], 29
    jmp QWORD PTR [g_VmlaunchContRip]
Appex48rMinimalGuestKernelHarnessStub ENDP

;==============================================================================
; 5.3-PACK2-FIX1: AppexVmresumeSafeEnterAsm — VMRESUME safe-enter wrapper.
;
; Shares the g_VmxEntryOrigRsp/g_VmxEntryContRip globals with VMLAUNCH.
; AppexVmlaunchSafeEnterAsm already sets these before VMLAUNCH.
; Before VMRESUME, this function sets them again for the second exit.
; The VM-exit stub uses g_VmxEntryOrigRsp/g_VmxEntryContRip regardless
; of whether the entry was VMLAUNCH or VMRESUME.
;==============================================================================
AppexVmresumeSafeEnterAsm PROC
    push rbx
    push rbp
    push rsi
    push rdi
    push r12
    push r13
    push r14
    push r15
    sub rsp, 20h

    ; Save this frame as the return point for the second VM-exit
    mov QWORD PTR [g_VmxEntryOrigRsp], rsp
    mov rax, OFFSET AppexVmresumeSafeAfterVmexit
    mov QWORD PTR [g_VmxEntryContRip], rax

    vmresume

    ; VMfail: encode status
    setz al
    setc dl
    movzx eax, al
    shl dl, 1
    or al, dl
    jmp AppexVmresumeSafeReturn

AppexVmresumeSafeAfterVmexit:
    xor eax, eax

AppexVmresumeSafeReturn:
    add rsp, 20h
    pop r15
    pop r14
    pop r13
    pop r12
    pop rdi
    pop rsi
    pop rbp
    pop rbx
    ret
AppexVmresumeSafeEnterAsm ENDP

END
