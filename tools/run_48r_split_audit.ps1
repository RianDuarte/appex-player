param([string]$Action = "audit")

$script = @'
using System;
using System.Runtime.InteropServices;

[StructLayout(LayoutKind.Sequential, Pack=8)]
public struct APPEX_48R_SPLIT_AUDIT_RESULT {
    public uint Size; public uint Version;
    public ulong Runtime; public ulong Vmxon; public ulong Vmlaunch; public ulong Vmresume;
    public ulong Gate0x857Blocked;
    public ulong Part1Available; public ulong Part2Available; public ulong Part3Available;
    public ulong FlightRecorderEnabled; public ulong PersistentStateEnabled; public ulong AutopilotScriptExists;
    public ulong FailureMask; public ulong Flags;
}

[StructLayout(LayoutKind.Sequential, Pack=8)]
public struct APPEX_48R_PART1_RESULT {
    public uint Size; public uint Version;
    public ulong TargetCpu; public ulong VmlaunchExecuted; public ulong VmlaunchSucceeded;
    public ulong ExitCount; public ulong VmresumeCount; public ulong MaxVmresumeLimit;
    public ulong SerialBufferLength;
    [MarshalAs(UnmanagedType.ByValArray, SizeConst=16)]
    public byte[] SerialBuffer;
    public ulong CpuidExitSeen; public ulong CpuidLeaf0Seen;
    public ulong FinalExitReason; public ulong FinalExitReasonBasic; public ulong FinalGuestRip;
    public ulong VmInstructionErrorAfterLaunch; public ulong VmInstructionErrorAfterResume;
    public ulong VmxoffSucceeded; public ulong Cr4Original; public ulong Cr4Restored;
    public ulong FailureMask; public ulong Flags;
}

[StructLayout(LayoutKind.Sequential, Pack=8)]
public struct APPEX_RUNTIME_FLIGHT_RECORDER {
    public uint Size; public uint Version;
    public ulong LastIoctl;
    [MarshalAs(UnmanagedType.ByValArray, SizeConst=32)] public byte[] LastPhase;
    [MarshalAs(UnmanagedType.ByValArray, SizeConst=64)] public byte[] LastRuntimeName;
    public ulong LastStep; public ulong LastExitCount; public ulong LastExitReason;
    public ulong LastGuestRip; public ulong LastVmresumeCount; public ulong LastVmresumeAttempted;
    public ulong LastVmresumeSucceeded; public ulong LastFailurePoint; public ulong LastFailureMask;
    public ulong LastVmInstructionError; public ulong LastCleanupPath;
    public ulong LastVmxoffAttempted; public ulong LastVmxoffSucceeded;
    public ulong CurrentSubPhase;
    [MarshalAs(UnmanagedType.ByValArray, SizeConst=32)] public byte[] LastHandlerName;
    public ulong LastHandlerId; public ulong LastExitIndex; public ulong LastExitQualification;
    public ulong LastGuestRipBefore; public ulong LastGuestRipAfter;
    public ulong LastRipAdvanceAttempted; public ulong LastRipAdvanceSucceeded;
    public ulong LastVmEntryInjectionPrepared; public ulong LastVmEntryIntrInfo; public ulong LastVmEntryErrorCode;
    public ulong LastSerialBufferLength; public ulong LastSerialByte;
    public ulong LastCpuidLeaf; public ulong LastMsrIndex; public ulong LastMsrValue;
    public ulong LastPfLinearAddress; public ulong LastHandlerMagic;
    public ulong LastHostCleanupStarted; public ulong LastHostCleanupFinished;
}

public class AppexIoctl {
    [DllImport("kernel32.dll", SetLastError=true)]
    public static extern IntPtr CreateFile(string lpFileName, uint dwDesiredAccess, uint dwShareMode, IntPtr lpSecurityAttributes, uint dwCreationDisposition, uint dwFlagsAndAttributes, IntPtr hTemplateFile);
    [DllImport("kernel32.dll", SetLastError=true)]
    public static extern bool DeviceIoControl(IntPtr hDevice, uint dwIoControlCode, byte[] lpInBuffer, uint nInBufferSize, byte[] lpOutBuffer, uint nOutBufferSize, out uint lpBytesReturned, IntPtr lpOverlapped);
    [DllImport("kernel32.dll", SetLastError=true)]
    public static extern bool CloseHandle(IntPtr hObject);
    public const uint GENERIC_READ = 0x80000000;
    public const uint GENERIC_WRITE = 0x40000000;
    public const uint OPEN_EXISTING = 3;
    public const uint FILE_ATTRIBUTE_NORMAL = 0x80;
    public static IntPtr OpenDriver() {
        return CreateFile("\\\\.\\AppexHyper", GENERIC_READ | GENERIC_WRITE, 0, IntPtr.Zero, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, IntPtr.Zero);
    }
    public static int RunAudit(IntPtr h, uint code) {
        byte[] buf = new byte[120];
        uint returned = 0;
        if (!DeviceIoControl(h, code, null, 0, buf, (uint)buf.Length, out returned, IntPtr.Zero)) return -1;
        GCHandle gch = GCHandle.Alloc(buf, GCHandleType.Pinned);
        APPEX_48R_SPLIT_AUDIT_RESULT s = (APPEX_48R_SPLIT_AUDIT_RESULT)Marshal.PtrToStructure(gch.AddrOfPinnedObject(), typeof(APPEX_48R_SPLIT_AUDIT_RESULT));
        gch.Free();
        if (s.Size == 0) return -2;
        Console.WriteLine("Size={0} Version={1}", s.Size, s.Version);
        Console.WriteLine("Runtime={0} VMXON={1} VMLAUNCH={2} VMRESUME={3}", s.Runtime, s.Vmxon, s.Vmlaunch, s.Vmresume);
        Console.WriteLine("Gate0x857Blocked={0}", s.Gate0x857Blocked);
        Console.WriteLine("Part1={0} Part2={1} Part3={2}", s.Part1Available, s.Part2Available, s.Part3Available);
        Console.WriteLine("FlightRecorder={0} PersistentState={1} Autopilot={2}", s.FlightRecorderEnabled, s.PersistentStateEnabled, s.AutopilotScriptExists);
        Console.WriteLine("FailureMask=0x{0:X} Flags=0x{1:X}", s.FailureMask, s.Flags);
        return (int)s.FailureMask;
    }
    public static int RunPart1(IntPtr h, uint code) {
        byte[] buf = new byte[200];
        uint returned = 0;
        if (!DeviceIoControl(h, code, null, 0, buf, (uint)buf.Length, out returned, IntPtr.Zero)) return -1;
        GCHandle gch = GCHandle.Alloc(buf, GCHandleType.Pinned);
        APPEX_48R_PART1_RESULT s = (APPEX_48R_PART1_RESULT)Marshal.PtrToStructure(gch.AddrOfPinnedObject(), typeof(APPEX_48R_PART1_RESULT));
        gch.Free();
        if (s.Size == 0) return -2;
        Console.WriteLine("Size={0} Version={1}", s.Size, s.Version);
        Console.WriteLine("TargetCpu={0}", s.TargetCpu);
        Console.WriteLine("VmlaunchExec={0} VmlaunchOk={1}", s.VmlaunchExecuted, s.VmlaunchSucceeded);
        Console.WriteLine("ExitCount={0} VmresumeCount={1} MaxResume={2}", s.ExitCount, s.VmresumeCount, s.MaxVmresumeLimit);
        Console.WriteLine("SerialBufferLen={0}", s.SerialBufferLength);
        string sb = "";
        for (int i = 0; i < (int)s.SerialBufferLength && i < 16; i++) sb += (char)s.SerialBuffer[i];
        Console.WriteLine("SerialBuffer='{0}'", sb);
        Console.WriteLine("CpuidExitSeen={0} CpuidLeaf0Seen={1}", s.CpuidExitSeen, s.CpuidLeaf0Seen);
        Console.WriteLine("FinalExitReason=0x{0:X} basic={1}", s.FinalExitReason, s.FinalExitReasonBasic);
        Console.WriteLine("FinalGuestRip=0x{0:X}", s.FinalGuestRip);
        Console.WriteLine("VmInstErrLaunch={0} VmInstErrResume={1}", s.VmInstructionErrorAfterLaunch, s.VmInstructionErrorAfterResume);
        Console.WriteLine("VmxoffOk={0}", s.VmxoffSucceeded);
        Console.WriteLine("Cr4Orig=0x{0:X} Cr4Rest=0x{1:X}", s.Cr4Original, s.Cr4Restored);
        Console.WriteLine("FailureMask=0x{0:X} Flags=0x{1:X}", s.FailureMask, s.Flags);
        return (int)s.FailureMask;
    }
    public static int RunFR(IntPtr h, uint code) {
        byte[] buf = new byte[416];
        uint returned = 0;
        if (!DeviceIoControl(h, code, null, 0, buf, (uint)buf.Length, out returned, IntPtr.Zero)) return -1;
        GCHandle gch = GCHandle.Alloc(buf, GCHandleType.Pinned);
        APPEX_RUNTIME_FLIGHT_RECORDER s = (APPEX_RUNTIME_FLIGHT_RECORDER)Marshal.PtrToStructure(gch.AddrOfPinnedObject(), typeof(APPEX_RUNTIME_FLIGHT_RECORDER));
        gch.Free();
        if (s.Size == 0) return -2;
        Console.WriteLine("Size={0} Version={1}", s.Size, s.Version);
        string phase = System.Text.Encoding.ASCII.GetString(s.LastPhase).Replace("\0","");
        string rname = System.Text.Encoding.ASCII.GetString(s.LastRuntimeName).Replace("\0","");
        Console.WriteLine("LastIoctl=0x{0:X} Phase='{1}' Runtime='{2}'", s.LastIoctl, phase, rname);
        Console.WriteLine("LastStep={0} ExitCount={1} LastExitReason=0x{2:X}", s.LastStep, s.LastExitCount, s.LastExitReason);
        Console.WriteLine("LastGuestRip=0x{0:X} VmresumeCount={1}", s.LastGuestRip, s.LastVmresumeCount);
        Console.WriteLine("LastFailureMask=0x{0:X} VmInstErr={1}", s.LastFailureMask, s.LastVmInstructionError);
        Console.WriteLine("SubPhase={0} LastExitIndex={1}", s.CurrentSubPhase, s.LastExitIndex);
        Console.WriteLine("LastExitQual=0x{0:X}", s.LastExitQualification);
        Console.WriteLine("RipBefore=0x{0:X} RipAfter=0x{1:X}", s.LastGuestRipBefore, s.LastGuestRipAfter);
        Console.WriteLine("RipAdvAtt={0} RipAdvOk={1}", s.LastRipAdvanceAttempted, s.LastRipAdvanceSucceeded);
        Console.WriteLine("SerialBufLen={0} SerialByte={1}", s.LastSerialBufferLength, s.LastSerialByte);
        Console.WriteLine("LastCpuidLeaf={0} LastMsrIdx={1} LastMsrVal=0x{2:X}", s.LastCpuidLeaf, s.LastMsrIndex, s.LastMsrValue);
        Console.WriteLine("LastPfAddr=0x{0:X} HandlerMagic=0x{1:X}", s.LastPfLinearAddress, s.LastHandlerMagic);
        Console.WriteLine("LastCleanupPath={0} ClnupStarted={1} ClnupFinished={2}", s.LastCleanupPath, s.LastHostCleanupStarted, s.LastHostCleanupFinished);
        Console.WriteLine("VmxoffAtt={0} VmxoffOk={1}", s.LastVmxoffAttempted, s.LastVmxoffSucceeded);
        return 0;
    }
}
'@

Add-Type $script

$h = [AppexIoctl]::OpenDriver()
if ($h -eq -1) { Write-Error "Cannot open driver"; exit 1 }

function GetIoctl($f) { [UInt32](0x22 -shl 16 -bor $f -shl 2 -bor 0) }

if ($Action -eq "audit" -or $Action -eq "all") {
    Write-Output "`n=== 0x85D SPLIT AUDIT ==="
    $result = [AppexIoctl]::RunAudit($h, (GetIoctl 0x85D))
    if ($result -eq -1) { Write-Error "IOCTL failed"; exit 1 }
    elseif ($result -eq -2) { Write-Error "Empty result"; exit 1 }
    elseif ($result -eq 0) { Write-Output ">>> AUDIT PASS <<<" }
    else { Write-Error "AUDIT FAILED (mask=0x$($result.ToString('X')))"; exit 1 }
}

if ($Action -eq "part1" -or $Action -eq "all") {
    Write-Output "`n=== 0x85A PART1 SERIAL CPUID ==="
    $result = [AppexIoctl]::RunPart1($h, (GetIoctl 0x85A))
    if ($result -eq -1) { Write-Error "IOCTL failed"; exit 1 }
    elseif ($result -eq -2) { Write-Error "Empty result"; exit 1 }
    elseif ($result -eq 0) { Write-Output ">>> PART1 PASS <<<" }
    else { Write-Output "<<< PART1 FAILED (mask=0x$($result.ToString('X'))) >>>" }
}

if ($Action -eq "fr" -or $Action -eq "all") {
    Write-Output "`n=== 0x859 FLIGHT RECORDER ==="
    [AppexIoctl]::RunFR($h, (GetIoctl 0x859))
}

[AppexIoctl]::CloseHandle($h)
Write-Output "`nDone."
