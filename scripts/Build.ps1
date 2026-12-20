# Run in an x64 Visual Studio Developer PowerShell with the Windows SDK and WDK installed.
param(
    [string]$KitRoot = "${env:ProgramFiles(x86)}\Windows Kits\10",
    [string]$KitVersion = "10.0.26100.0"
)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$include = Join-Path $KitRoot "Include\$KitVersion"
$lib = Join-Path $KitRoot "Lib\$KitVersion"
$out = Join-Path $root 'out'
New-Item -ItemType Directory -Force $out | Out-Null
$oldInclude = $env:INCLUDE
$oldLib = $env:LIB
try {
    $env:INCLUDE = "$include\um;$include\shared;$include\ucrt;$include\km;$include\km\wdm;$KitRoot\Include\wdf\umdf\2.33;$oldInclude"
    $env:LIB = "$lib\um\x64;$lib\ucrt\x64;$KitRoot\Lib\wdf\umdf\x64\2.33;$oldLib"
    Push-Location $out
    try {
        & cl.exe /nologo /c /MT /wd4005 /D_AMD64_ /DAMD64 /D_WIN64 /D_WIN32_WINNT=0x0A00 /DNTDDI_VERSION=0x0A00000C /DUMDF_VERSION_MAJOR=2 /DUMDF_VERSION_MINOR=33 /DUNICODE /D_UNICODE "$root\driver\AppleF5.c"
        if ($LASTEXITCODE) { throw 'Driver compilation failed' }
        & link.exe /nologo /dll /nodefaultlib:oldnames.lib /out:AppleF5.dll /export:FxDriverEntryUm /export:DriverEntry AppleF5.obj WdfDriverStubUm.lib kernel32.lib advapi32.lib ntdll.lib OneCoreUAP.lib
        if ($LASTEXITCODE) { throw 'Driver linking failed' }
        Copy-Item "$root\driver\AppleF5.inf" .
        $csc = "$env:WINDIR\Microsoft.NET\Framework64\v4.0.30319\csc.exe"
        & $csc /nologo /target:winexe /out:Media.exe /reference:System.Management.dll /reference:System.Windows.Forms.dll /reference:System.Drawing.dll "$root\helper\Media.cs"
        if ($LASTEXITCODE) { throw 'Helper compilation failed' }
    } finally { Pop-Location }
} finally {
    $env:INCLUDE = $oldInclude
    $env:LIB = $oldLib
}
