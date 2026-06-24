param(
    [string]$Root = "C:\APPEXTest",
    [string]$Phase = "unknown",
    [string]$Ioctl = "unknown"
)

$ErrorActionPreference = "Continue"

$dumpDir = Join-Path $Root "crash_dumps"
$logDir = Join-Path $Root "logs"
$symbolDir = Join-Path $Root "symbols"
$toolDir = Join-Path $Root "tools"
$timestamp = Get-Date -Format "yyyyMMdd_HHmmss"
$runDir = Join-Path $dumpDir "autopilot_$timestamp"

New-Item -ItemType Directory -Force $dumpDir, $logDir, $symbolDir, $toolDir, $runDir | Out-Null

$summaryPath = Join-Path $runDir "appex_crash_autopilot_summary.json"
$analysisPath = Join-Path $runDir "windbg_cdb_analysis.txt"
$eventsPath = Join-Path $runDir "system_events_41_1001_6008.txt"
$serviceQueryPath = Join-Path $runDir "sc_query_APPEXHyper.txt"
$serviceConfigPath = Join-Path $runDir "sc_qc_APPEXHyper.txt"
$statePath = Join-Path $logDir "last_runtime_state.json"
$gatePath = Join-Path $logDir "runtime_gate_blocked.json"
$commandsPath = Join-Path $runDir "windbg_commands.txt"

function Write-TextFile {
    param([string]$Path, [string[]]$Lines)
    [System.IO.File]::WriteAllLines($Path, $Lines, [System.Text.Encoding]::ASCII)
}

function Find-Cdb {
    $cmd = Get-Command cdb.exe -ErrorAction SilentlyContinue
    if ($cmd) { return $cmd.Source }

    $candidates = @(
        "C:\Program Files (x86)\Windows Kits\10\Debuggers\x64\cdb.exe",
        "C:\Program Files\Windows Kits\10\Debuggers\x64\cdb.exe",
        "C:\Program Files (x86)\Windows Kits\11\Debuggers\x64\cdb.exe",
        "C:\Program Files\Windows Kits\11\Debuggers\x64\cdb.exe"
    )
    foreach ($candidate in $candidates) {
        if (Test-Path $candidate) { return $candidate }
    }
    return $null
}

function Get-LatestDump {
    $minidump = Get-ChildItem "C:\Windows\Minidump" -Filter "*.dmp" -ErrorAction SilentlyContinue |
        Sort-Object LastWriteTime -Descending |
        Select-Object -First 1

    $memory = Get-Item "C:\Windows\MEMORY.DMP" -ErrorAction SilentlyContinue

    if ($minidump -and $memory) {
        if ($memory.LastWriteTime -gt $minidump.LastWriteTime) { return $memory }
        return $minidump
    }
    if ($minidump) { return $minidump }
    if ($memory) { return $memory }
    return $null
}

function Convert-FileTimeUtcString {
    param($Value)
    if (-not $Value) { return $null }
    return $Value.ToUniversalTime().ToString("o")
}

sc.exe stop APPEXHyper *> (Join-Path $runDir "sc_stop_APPEXHyper.txt")
Start-Sleep -Seconds 2
sc.exe query APPEXHyper *> $serviceQueryPath
sc.exe qc APPEXHyper *> $serviceConfigPath

wevtutil qe System "/q:*[System[(EventID=41 or EventID=1001 or EventID=6008)]]" /f:text /c:30 > $eventsPath

$copiedDumps = @()
$latestMini = Get-ChildItem "C:\Windows\Minidump" -Filter "*.dmp" -ErrorAction SilentlyContinue |
    Sort-Object LastWriteTime -Descending |
    Select-Object -First 1
if ($latestMini) {
    $target = Join-Path $runDir $latestMini.Name
    Copy-Item $latestMini.FullName $target -Force -ErrorAction SilentlyContinue
    if (Test-Path $target) { $copiedDumps += (Get-Item $target) }
}

$memoryDump = Get-Item "C:\Windows\MEMORY.DMP" -ErrorAction SilentlyContinue
if ($memoryDump) {
    $target = Join-Path $runDir "MEMORY.DMP"
    Copy-Item $memoryDump.FullName $target -Force -ErrorAction SilentlyContinue
    if (Test-Path $target) { $copiedDumps += (Get-Item $target) }
}

$symbols = Get-ChildItem $symbolDir -Include "*.pdb","*.map" -Recurse -ErrorAction SilentlyContinue |
    Sort-Object FullName |
    Select-Object FullName, Length, LastWriteTime
$symbols | Format-Table -AutoSize | Out-File (Join-Path $runDir "symbols_found.txt") -Encoding utf8 -Force

$commands = @(
    ".symfix",
    ".sympath+ C:\APPEXTest\symbols",
    ".reload /f",
    "!analyze -v",
    "lmvm appexhyper",
    "kv",
    "r",
    "!irql",
    "!thread",
    "q"
)
Write-TextFile $commandsPath $commands

$cdb = Find-Cdb
$analysisRan = $false
$analysisError = $null
$dumpForAnalysis = $null

if ($copiedDumps.Count -gt 0) {
    $dumpForAnalysis = $copiedDumps | Sort-Object LastWriteTime -Descending | Select-Object -First 1
}

if ($cdb -and $dumpForAnalysis) {
    try {
        & $cdb -z $dumpForAnalysis.FullName -cf $commandsPath *> $analysisPath
        $analysisRan = $true
    } catch {
        $analysisError = $_.Exception.Message
        "cdb failed: $analysisError" | Out-File $analysisPath -Encoding utf8 -Force
    }
} elseif (-not $cdb) {
    "cdb.exe not found. Install Windows Debugging Tools to enable automatic !analyze." | Out-File $analysisPath -Encoding utf8 -Force
} elseif (-not $dumpForAnalysis) {
    "No dump found to analyze." | Out-File $analysisPath -Encoding utf8 -Force
}

$lastRuntime = $null
if (Test-Path $statePath) {
    try {
        $lastRuntime = Get-Content $statePath -Raw | ConvertFrom-Json
    } catch {
        $lastRuntime = $null
    }
}

$newDumpAfterRuntime = $false
if ($dumpForAnalysis -and $lastRuntime -and $lastRuntime.timestamp) {
    try {
        $runtimeTime = [DateTime]::Parse($lastRuntime.timestamp).ToUniversalTime()
        $dumpTime = $dumpForAnalysis.LastWriteTimeUtc
        $newDumpAfterRuntime = ($dumpTime -gt $runtimeTime)
    } catch {
        $newDumpAfterRuntime = $false
    }
}

$blocked = $newDumpAfterRuntime
if ($blocked) {
    $gate = [ordered]@{
        blocked = $true
        reason = "New dump detected after last APPEX runtime"
        phase = if ($lastRuntime.phase) { $lastRuntime.phase } else { $Phase }
        ioctl = if ($lastRuntime.IOCTL) { $lastRuntime.IOCTL } else { $Ioctl }
        dump = $dumpForAnalysis.FullName
        dumpLastWriteTimeUtc = Convert-FileTimeUtcString $dumpForAnalysis.LastWriteTimeUtc
        lastRuntimeTimestampUtc = $runtimeTime.ToString("o")
        requiredAudit = "IOCTL_APPEX_48R_AUTOFORENSICS_AUDIT_NO_RUNTIME"
        updatedAtUtc = (Get-Date).ToUniversalTime().ToString("o")
    }
    $gate | ConvertTo-Json -Depth 5 | Out-File $gatePath -Encoding utf8 -Force
}

$analysisText = ""
if (Test-Path $analysisPath) {
    $analysisText = Get-Content $analysisPath -Raw -ErrorAction SilentlyContinue
}

$appexInStack = $false
$bugcheck = $null
$bugcheckArgs = $null
if ($analysisText) {
    $appexInStack = ($analysisText -match "appexhyper!")
    $bugcheckMatch = [regex]::Match($analysisText, "BUGCHECK_CODE:\s+\(([^)]+)\)|BugCheck\s+([0-9A-Fa-f]+)")
    if ($bugcheckMatch.Success) {
        $bugcheck = if ($bugcheckMatch.Groups[1].Value) { $bugcheckMatch.Groups[1].Value } else { $bugcheckMatch.Groups[2].Value }
    }
    $argMatch = [regex]::Match($analysisText, "BUGCHECK_P[1-4]:[\s\S]{0,300}")
    if ($argMatch.Success) { $bugcheckArgs = $argMatch.Value.Trim() }
}

$summary = [ordered]@{
    timestampUtc = (Get-Date).ToUniversalTime().ToString("o")
    root = $Root
    phaseArgument = $Phase
    ioctlArgument = $Ioctl
    runDirectory = $runDir
    serviceQuery = $serviceQueryPath
    serviceConfig = $serviceConfigPath
    events = $eventsPath
    cdbPath = $cdb
    cdbAnalysisRan = $analysisRan
    cdbAnalysisError = $analysisError
    analysisPath = $analysisPath
    dumpAnalyzed = if ($dumpForAnalysis) { $dumpForAnalysis.FullName } else { $null }
    copiedDumps = @($copiedDumps | ForEach-Object {
        [ordered]@{
            path = $_.FullName
            length = $_.Length
            lastWriteTimeUtc = Convert-FileTimeUtcString $_.LastWriteTimeUtc
        }
    })
    symbolsFound = @($symbols | ForEach-Object {
        [ordered]@{
            path = $_.FullName
            length = $_.Length
            lastWriteTimeUtc = Convert-FileTimeUtcString $_.LastWriteTime
        }
    })
    lastRuntimeStatePath = $statePath
    lastRuntimeState = $lastRuntime
    bugcheck = $bugcheck
    bugcheckArgs = $bugcheckArgs
    appexhyperAppearsInAnalysis = $appexInStack
    newDumpAfterLastRuntime = $newDumpAfterRuntime
    runtimeBlocked = $blocked
    gatePath = if ($blocked) { $gatePath } else { $null }
}

$summary | ConvertTo-Json -Depth 8 | Out-File $summaryPath -Encoding utf8 -Force
Copy-Item $summaryPath (Join-Path $dumpDir "appex_crash_autopilot_latest_summary.json") -Force
Copy-Item $analysisPath (Join-Path $dumpDir "appex_crash_autopilot_latest_analysis.txt") -Force

Write-Host "APPEX crash autopilot complete"
Write-Host "Summary: $summaryPath"
Write-Host "Analysis: $analysisPath"
if ($blocked) {
    Write-Host "Runtime gate: BLOCKED ($gatePath)"
} else {
    Write-Host "Runtime gate: no new post-runtime dump detected"
}
