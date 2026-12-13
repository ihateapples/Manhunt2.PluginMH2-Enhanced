#requires -Version 5.1
<#
    PluginMH2 build script.

    Builds:
      build\Release\PluginMH2.asi   - the plugin
      build\PluginMH2-Setup.exe     - the GUI installer (self contained, embeds the plugin + ASI loader)
      build\package\                - portable files (asi + ini) if you do not want the installer

    Usage:
      powershell -ExecutionPolicy Bypass -File .\build.ps1
      powershell -ExecutionPolicy Bypass -File .\build.ps1 -Configuration Debug
      powershell -ExecutionPolicy Bypass -File .\build.ps1 -SkipInstaller
#>
param(
    [ValidateSet('Release', 'Debug')]
    [string]$Configuration = 'Release',

    [switch]$SkipInstaller,

    # Do not try to download Ultimate ASI Loader when it is missing.
    [switch]$NoDownload
)

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $MyInvocation.MyCommand.Path
$buildDir = Join-Path $root 'build'
$payloadDir = Join-Path $root 'installer\payload'

function Write-Step([string]$text) {
    Write-Host ''
    Write-Host "==> $text" -ForegroundColor Cyan
}

function Find-MSBuild {
    $vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'

    if (Test-Path $vswhere) {
        $path = & $vswhere -latest -products * -requires Microsoft.Component.MSBuild -find 'MSBuild\**\Bin\MSBuild.exe' | Select-Object -First 1
        if ($path -and (Test-Path $path)) { return $path }
    }

    $fallbacks = @(
        (Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\2022\BuildTools\MSBuild\Current\Bin\MSBuild.exe'),
        (Join-Path ${env:ProgramFiles} 'Microsoft Visual Studio\2022\BuildTools\MSBuild\Current\Bin\MSBuild.exe'),
        (Join-Path ${env:ProgramFiles} 'Microsoft Visual Studio\2022\Community\MSBuild\Current\Bin\MSBuild.exe'),
        (Join-Path ${env:ProgramFiles} 'Microsoft Visual Studio\2022\Professional\MSBuild\Current\Bin\MSBuild.exe'),
        (Join-Path ${env:ProgramFiles} 'Microsoft Visual Studio\2022\Enterprise\MSBuild\Current\Bin\MSBuild.exe')
    )

    foreach ($candidate in $fallbacks) {
        if (Test-Path $candidate) { return $candidate }
    }

    throw 'MSBuild was not found. Install Visual Studio 2022 (or Build Tools) with the C++ workload.'
}

function Find-Csc {
    $candidates = @(
        (Join-Path $env:WINDIR 'Microsoft.NET\Framework64\v4.0.30319\csc.exe'),
        (Join-Path $env:WINDIR 'Microsoft.NET\Framework\v4.0.30319\csc.exe')
    )

    foreach ($candidate in $candidates) {
        if (Test-Path $candidate) { return $candidate }
    }

    throw 'The .NET Framework C# compiler (csc.exe) was not found.'
}

function Get-AsiLoader {
    $loaderPath = Join-Path $payloadDir 'dinput8.dll'

    if (Test-Path $loaderPath) {
        return $loaderPath
    }

    if ($NoDownload) {
        Write-Warning 'Ultimate ASI Loader is missing and -NoDownload was specified. The installer will not bundle an ASI loader.'
        return $null
    }

    Write-Step 'Downloading Ultimate ASI Loader (ThirteenAG)'
    [Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12

    $zipPath = Join-Path $env:TEMP 'Ultimate-ASI-Loader.zip'
    $url = 'https://github.com/ThirteenAG/Ultimate-ASI-Loader/releases/latest/download/Ultimate-ASI-Loader.zip'

    try {
        Invoke-WebRequest -Uri $url -OutFile $zipPath -UseBasicParsing -TimeoutSec 120

        Add-Type -AssemblyName System.IO.Compression.FileSystem
        $archive = [System.IO.Compression.ZipFile]::OpenRead($zipPath)

        try {
            $entry = $archive.Entries | Where-Object { $_.FullName -ieq 'dinput8.dll' } | Select-Object -First 1
            if (-not $entry) {
                throw 'dinput8.dll was not found inside the Ultimate ASI Loader archive.'
            }

            [System.IO.Compression.ZipFileExtensions]::ExtractToFile($entry, $loaderPath, $true)
        }
        finally {
            $archive.Dispose()
        }
    }
    catch {
        Write-Warning "Could not download Ultimate ASI Loader: $($_.Exception.Message)"
        Write-Warning 'Place dinput8.dll (Ultimate ASI Loader) in installer\payload and run the build again.'
        return $null
    }
    finally {
        Remove-Item $zipPath -Force -ErrorAction SilentlyContinue
    }

    return $loaderPath
}

function Get-DebugMenu {
    $asiPath = Join-Path $payloadDir 'Manhunt2.DebugMenu.asi'
    $iniPath = Join-Path $payloadDir 'Manhunt2.DebugMenu.ini'

    if ((Test-Path $asiPath) -and (Test-Path $iniPath)) {
        return $true
    }

    if ($NoDownload) {
        Write-Warning 'Manhunt 2 Debug Menu is missing and -NoDownload was specified. The installer will not offer it.'
        return $false
    }

    Write-Step 'Downloading Manhunt 2 Debug Menu (ermaccer)'
    [Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12

    $zipPath = Join-Path $env:TEMP 'MH2DebugMenu.zip'
    $url = 'https://github.com/ermaccer/Manhunt2.DebugMenu/releases/latest/download/MH2DebugMenu.zip'

    try {
        Invoke-WebRequest -Uri $url -OutFile $zipPath -UseBasicParsing -TimeoutSec 120

        Add-Type -AssemblyName System.IO.Compression.FileSystem
        $archive = [System.IO.Compression.ZipFile]::OpenRead($zipPath)

        try {
            foreach ($fileName in @('Manhunt2.DebugMenu.asi', 'Manhunt2.DebugMenu.ini')) {
                $entry = $archive.Entries | Where-Object { $_.FullName -ieq $fileName } | Select-Object -First 1

                if (-not $entry) {
                    throw "$fileName was not found inside the Debug Menu archive."
                }

                $target = Join-Path $payloadDir $fileName
                [System.IO.Compression.ZipFileExtensions]::ExtractToFile($entry, $target, $true)
            }
        }
        finally {
            $archive.Dispose()
        }
    }
    catch {
        Write-Warning "Could not download the Debug Menu: $($_.Exception.Message)"
        Write-Warning 'Place Manhunt2.DebugMenu.asi and Manhunt2.DebugMenu.ini in installer\payload and run the build again.'
        return $false
    }
    finally {
        Remove-Item $zipPath -Force -ErrorAction SilentlyContinue
    }

    return $true
}

Write-Host 'PluginMH2 build' -ForegroundColor Green
Write-Host "Root: $root"

$msbuild = Find-MSBuild
Write-Step "Building plugin ($Configuration|x86)"
& $msbuild (Join-Path $root 'PluginMH2.sln') /t:Rebuild /p:Configuration=$Configuration /p:Platform=x86 /v:minimal /nologo

if ($LASTEXITCODE -ne 0) {
    throw "Plugin build failed with exit code $LASTEXITCODE."
}

$asiPath = Join-Path $buildDir "$Configuration\PluginMH2.asi"

if (-not (Test-Path $asiPath)) {
    throw "Expected plugin output was not produced: $asiPath"
}

Write-Step 'Preparing portable package'
$packageDir = Join-Path $buildDir 'package'
New-Item -ItemType Directory -Force -Path $packageDir | Out-Null
Copy-Item $asiPath (Join-Path $packageDir 'PluginMH2.asi') -Force

$iniSource = Join-Path $root 'PluginMH2.ini'
if (Test-Path $iniSource) {
    Copy-Item $iniSource (Join-Path $packageDir 'PluginMH2.ini') -Force
}

if ($SkipInstaller) {
    Write-Step "Done (installer skipped). Output: $packageDir"
    return
}

Write-Step 'Preparing installer payload'
New-Item -ItemType Directory -Force -Path $payloadDir | Out-Null
Copy-Item $asiPath (Join-Path $payloadDir 'PluginMH2.asi') -Force
$loader = Get-AsiLoader
$debugMenu = Get-DebugMenu

$csc = Find-Csc
$setupPath = Join-Path $buildDir 'PluginMH2-Setup.exe'
$cscArgs = @(
    '/nologo',
    '/target:winexe',
    '/platform:anycpu',
    '/optimize+',
    "/out:$setupPath",
    "/win32manifest:$(Join-Path $root 'installer\app.manifest')",
    '/reference:System.dll',
    '/reference:System.Drawing.dll',
    '/reference:System.Windows.Forms.dll',
    "/resource:$(Join-Path $payloadDir 'PluginMH2.asi'),Payload.PluginMH2.asi"
)

if ($loader) {
    $cscArgs += "/resource:$loader,Payload.dinput8.dll"
}

if ($debugMenu) {
    $cscArgs += "/resource:$(Join-Path $payloadDir 'Manhunt2.DebugMenu.asi'),Payload.Manhunt2.DebugMenu.asi"
    $cscArgs += "/resource:$(Join-Path $payloadDir 'Manhunt2.DebugMenu.ini'),Payload.Manhunt2.DebugMenu.ini"
}

# A running installer locks its own EXE. Rename it so the new build can still be
# written to the usual path.
if (Test-Path $setupPath) {
    $locked = $false

    try {
        $stream = [System.IO.File]::Open($setupPath, [System.IO.FileMode]::Open,
            [System.IO.FileAccess]::Write, [System.IO.FileShare]::None)
        $stream.Close()
    }
    catch {
        $locked = $true
    }

    if ($locked) {
        $backupSetup = Join-Path $buildDir ("PluginMH2-Setup-old-" + (Get-Date -Format 'yyyyMMdd-HHmmss') + ".exe")
        Move-Item $setupPath $backupSetup -Force
        Write-Warning "The previous installer was running. It was renamed to: $backupSetup"
    }
}

$cscArgs += (Join-Path $root 'installer\Program.cs')
$cscArgs += (Join-Path $root 'installer\AssemblyInfo.cs')

Write-Step 'Building installer'
& $csc $cscArgs

if ($LASTEXITCODE -ne 0) {
    throw "Installer build failed with exit code $LASTEXITCODE."
}

Write-Step 'Done'
Write-Host "Plugin:    $asiPath"
Write-Host "Installer: $setupPath"
Write-Host "Package:   $packageDir"
