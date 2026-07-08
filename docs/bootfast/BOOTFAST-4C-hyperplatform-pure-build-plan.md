# BOOTFAST-4C: HyperPlatform Pure Build Plan

## Objective
Compile HyperPlatform upstream standalone to verify build integrity. No APPEX adapter, no driver load, no service start.

## Safety Rules
- NO driver signing
- NO copying .sys to C:\APPEXTest or any loadable directory
- NO service creation (`sc.exe create`)
- NO service start (`sc.exe start`)
- NO VMXON, VMLAUNCH, VMRESUME, VMREAD execution
- NO runtime enablement
- Build only for discovery/validation

## Prerequisites
- Visual Studio 2022 Community or later (VS 2026 available on this machine)
- WDK 10.0.22621 or later
- Windows SDK 10.0.22621 or later
- MASM (included with VS)

## Location
```
cd third_party/hyperplatform/upstream
```

## Build Commands

### Option 1: MSBuild CLI
```powershell
# From VS2022 x64 Native Tools Command Prompt
msbuild HyperPlatform.sln /p:Configuration=Release /p:Platform=x64 /t:Clean,Build
```

### Option 2: Visual Studio IDE
1. Open `HyperPlatform.sln`
2. Select `Release|x64`
3. Build → Build Solution

## Expected Output
- `HyperPlatform\x64\Release\HyperPlatform.sys`

## Verification (No Load)
- Confirm `.sys` file exists and has reasonable size (~50KB-200KB)
- Check build log for errors (warnings are OK)
- Do NOT sign or copy to loadable location

## Known Risks
| Risk | Mitigation |
|---|---|
| WDK version mismatch | Use WDK 10.0.22621+ |
| Spectre libraries warning | Already disabled in Directory.build.props |
| MASM not found | Install VS with MASM component |
| Platform toolset missing | Specify `/p:PlatformToolset=WindowsKernelModeDriver10.0` |
| Windows target version | Uses `$(LatestTargetPlatformVersion)` by default |

## Post-Build
- Record build result (PASS/FAIL)
- If FAIL, identify root cause (WDK version, missing SDK, etc.)
- Do NOT force compilation
- Report findings for next phase (integration planning)

## What NOT to do
- Do NOT adapt HyperPlatform code
- Do NOT integrate with APPEX adapter yet
- Do NOT load driver
- Do NOT create service
- Do NOT enable runtime
