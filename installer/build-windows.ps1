<#
.SYNOPSIS
    Builds Hopper in Release mode, deploys Qt/QML dependencies, and creates a Windows QtIFW installer.

.DESCRIPTION
    Auto-detects Qt 6, CMake, Ninja, MinGW/MSVC, and Qt Installer Framework (binarycreator.exe),
    or accepts explicit overrides via parameters or environment variables (QT_DIR, QTIFW_DIR, MINGW_DIR).
    Produces installer/output/Hopper-Setup-<version>-windows-x64.exe.

.EXAMPLE
    .\installer\build-windows.ps1
    .\installer\build-windows.ps1 -QtDir "C:\Qt\6.9.1\mingw_64" -QtIfwDir "C:\Qt\Tools\QtInstallerFramework\4.10\bin" -Version "0.1.0"
#>
[CmdletBinding()]
param(
    [string]$QtDir = $env:QT_DIR,
    [string]$QtIfwDir = $env:QTIFW_DIR,
    [string]$CompilerDir = $env:MINGW_DIR,
    [string]$CMakeExe = "",
    [string]$NinjaExe = "",
    [string]$BuildDir = "",
    [string]$Version = "",
    [string]$UpdateRepoUrl = $env:HOPPER_UPDATE_REPO_URL,
    [switch]$SkipBuild
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

$ScriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$RepoRoot = (Resolve-Path (Join-Path $ScriptDir "..")).Path
$InstallerDir = Join-Path $RepoRoot "installer"
$ConfigDir = Join-Path $InstallerDir "config"
$PackagesDir = Join-Path $InstallerDir "packages"
$PackageRoot = Join-Path $PackagesDir "com.hopper.servermanager"
$PackageMetaDir = Join-Path $PackageRoot "meta"
$PackageDataDir = Join-Path $PackageRoot "data"
$OutputDir = Join-Path $InstallerDir "output"

if ([string]::IsNullOrWhiteSpace($BuildDir)) {
    $BuildDir = Join-Path $RepoRoot "build-release"
}

function Invoke-Checked {
    param(
        [Parameter(Mandatory)][string]$FilePath,
        [string[]]$Arguments = @()
    )
    Write-Host ">> $FilePath $($Arguments -join ' ')" -ForegroundColor DarkGray
    & $FilePath @Arguments
    if ($LASTEXITCODE -ne 0) {
        throw "Command failed with exit code ${LASTEXITCODE}: $FilePath"
    }
}

function Get-ProjectVersion {
    param([string]$CMakeListsPath)
    $content = Get-Content -Path $CMakeListsPath -Raw
    if ($content -match 'project\s*\(\s*Hopper\s+VERSION\s+([0-9]+\.[0-9]+\.[0-9]+)') {
        return $Matches[1]
    }
    throw "Could not parse project(Hopper VERSION ...) from $CMakeListsPath. Pass -Version explicitly."
}

function Get-QtSearchRoots {
    $roots = New-Object System.Collections.Generic.List[string]
    if (-not [string]::IsNullOrWhiteSpace($env:QT_ROOT_DIR)) {
        $roots.Add($env:QT_ROOT_DIR)
    }
    if (-not [string]::IsNullOrWhiteSpace($QtDir)) {
        # e.g. C:\Qt\6.9.1\mingw_64 -> C:\Qt
        $parent1 = Split-Path -Parent $QtDir
        if ($parent1) {
            $parent2 = Split-Path -Parent $parent1
            if ($parent2 -and (Test-Path $parent2)) {
                $roots.Add($parent2)
            }
        }
    }
    foreach ($drive in [System.IO.DriveInfo]::GetDrives()) {
        if ($drive.DriveType -eq 'Fixed' -and $drive.IsReady) {
            $candidate = Join-Path $drive.RootDirectory.FullName "Qt"
            if (Test-Path $candidate) {
                $roots.Add($candidate)
            }
        }
    }
    return @($roots | Select-Object -Unique)
}

function Resolve-QtDir {
    param([string]$Explicit)
    if ([string]::IsNullOrWhiteSpace($Explicit) -and -not [string]::IsNullOrWhiteSpace($env:Qt6_DIR)) {
        $Explicit = $env:Qt6_DIR
    }
    if (-not [string]::IsNullOrWhiteSpace($Explicit)) {
        $resolved = (Resolve-Path $Explicit).Path
        # Normalize if user passed .../lib/cmake/Qt6 or .../bin
        if (Test-Path (Join-Path $resolved "Qt6Config.cmake")) {
            $resolved = (Resolve-Path (Join-Path $resolved "..\..\..")).Path
        } elseif ((Split-Path -Leaf $resolved) -ieq "bin" -and (Test-Path (Join-Path $resolved "windeployqt.exe"))) {
            $resolved = Split-Path -Parent $resolved
        }
        if (-not (Test-Path (Join-Path $resolved "bin\windeployqt.exe"))) {
            throw "windeployqt.exe not found under QtDir '$resolved'."
        }
        return $resolved
    }

    $windeploy = Get-Command "windeployqt.exe" -ErrorAction SilentlyContinue
    if ($windeploy) {
        return (Split-Path -Parent (Split-Path -Parent $windeploy.Source))
    }

    foreach ($root in (Get-QtSearchRoots)) {
        $verDirs = Get-ChildItem -Path $root -Directory -ErrorAction SilentlyContinue |
            Where-Object { $_.Name -match '^6\.\d+\.\d+$' } |
            Sort-Object { [version]$_.Name } -Descending
        foreach ($verDir in $verDirs) {
            foreach ($kit in @("mingw_64", "msvc2022_64", "msvc2019_64", "llvm-mingw_64")) {
                $candidate = Join-Path $verDir.FullName $kit
                if (Test-Path (Join-Path $candidate "bin\windeployqt.exe")) {
                    return $candidate
                }
            }
        }
    }

    throw "Could not auto-detect Qt 6 kit. Pass -QtDir or set QT_DIR."
}

function Resolve-QtIfwBinDir {
    param([string]$Explicit, [string[]]$QtRoots)
    if (-not [string]::IsNullOrWhiteSpace($Explicit)) {
        $resolved = (Resolve-Path $Explicit).Path
        if (Test-Path (Join-Path $resolved "binarycreator.exe")) {
            return $resolved
        }
        if (Test-Path (Join-Path $resolved "bin\binarycreator.exe")) {
            return (Join-Path $resolved "bin")
        }
        throw "binarycreator.exe not found under QtIfwDir '$resolved'."
    }

    $bc = Get-Command "binarycreator.exe" -ErrorAction SilentlyContinue
    if ($bc) {
        return (Split-Path -Parent $bc.Source)
    }

    foreach ($root in $QtRoots) {
        $ifwRoot = Join-Path $root "Tools\QtInstallerFramework"
        if (Test-Path $ifwRoot) {
            $ifwVers = Get-ChildItem -Path $ifwRoot -Directory -ErrorAction SilentlyContinue |
                Where-Object { $_.Name -match '^\d+\.\d+' } |
                Sort-Object { [version]($_.Name -replace '[^0-9.]', '') } -Descending
            foreach ($v in $ifwVers) {
                $bin = Join-Path $v.FullName "bin"
                if (Test-Path (Join-Path $bin "binarycreator.exe")) {
                    return $bin
                }
            }
        }
    }

    throw "Could not auto-detect Qt Installer Framework (binarycreator.exe). Pass -QtIfwDir or set QTIFW_DIR."
}

function Resolve-ToolExe {
    param([string]$Explicit, [string]$ExeName, [string[]]$FallbackRelPaths, [string[]]$QtRoots)
    if (-not [string]::IsNullOrWhiteSpace($Explicit)) {
        if (-not (Test-Path $Explicit)) {
            throw "$ExeName not found at '$Explicit'."
        }
        return (Resolve-Path $Explicit).Path
    }
    $cmd = Get-Command $ExeName -ErrorAction SilentlyContinue
    if ($cmd) {
        return $cmd.Source
    }
    foreach ($root in $QtRoots) {
        foreach ($rel in $FallbackRelPaths) {
            $candidate = Join-Path $root $rel
            if (Test-Path $candidate) {
                return (Resolve-Path $candidate).Path
            }
        }
    }
    return ""
}

function Resolve-MinGwBinDir {
    param([string]$Explicit, [string]$KitName, [string[]]$QtRoots)
    if (-not [string]::IsNullOrWhiteSpace($Explicit)) {
        $resolved = (Resolve-Path $Explicit).Path
        if (Test-Path (Join-Path $resolved "g++.exe")) { return $resolved }
        if (Test-Path (Join-Path $resolved "bin\g++.exe")) { return (Join-Path $resolved "bin") }
        if (Test-Path (Join-Path $resolved "clang++.exe")) { return $resolved }
        if (Test-Path (Join-Path $resolved "bin\clang++.exe")) { return (Join-Path $resolved "bin") }
        throw "Compiler not found under CompilerDir '$resolved'."
    }

    $isLlvm = $KitName -match 'llvm-mingw'
    $pattern = if ($isLlvm) { 'llvm-mingw*_64' } else { 'mingw*_64' }
    $exeName = if ($isLlvm) { 'clang++.exe' } else { 'g++.exe' }

    foreach ($root in $QtRoots) {
        $toolsDir = Join-Path $root "Tools"
        if (Test-Path $toolsDir) {
            $dirs = Get-ChildItem -Path $toolsDir -Directory -Filter $pattern -ErrorAction SilentlyContinue |
                Sort-Object Name -Descending
            foreach ($d in $dirs) {
                $bin = Join-Path $d.FullName "bin"
                if (Test-Path (Join-Path $bin $exeName)) {
                    return $bin
                }
            }
        }
    }

    $cmd = Get-Command $exeName -ErrorAction SilentlyContinue
    if ($cmd) {
        return (Split-Path -Parent $cmd.Source)
    }

    throw "Could not locate MinGW compiler ($exeName) for kit '$KitName'. Pass -CompilerDir or add it to PATH."
}

# --- Resolve version and toolchain ---
if ([string]::IsNullOrWhiteSpace($Version)) {
    $Version = Get-ProjectVersion -CMakeListsPath (Join-Path $RepoRoot "CMakeLists.txt")
}
$Version = $Version.TrimStart('v')

$QtDir = Resolve-QtDir -Explicit $QtDir
$QtRoots = Get-QtSearchRoots
$QtBinDir = Join-Path $QtDir "bin"
$KitName = Split-Path -Leaf $QtDir
$IsMinGw = $KitName -match 'mingw'

$QtIfwBinDir = Resolve-QtIfwBinDir -Explicit $QtIfwDir -QtRoots $QtRoots
$BinaryCreatorExe = Join-Path $QtIfwBinDir "binarycreator.exe"
$RepogenExe = Join-Path $QtIfwBinDir "repogen.exe"
$WinDeployQtExe = Join-Path $QtBinDir "windeployqt.exe"

Write-Host "=== Hopper Windows Installer Build ===" -ForegroundColor Cyan
Write-Host "Version    : $Version"
Write-Host "QtDir      : $QtDir ($KitName)"
Write-Host "QtIFW      : $QtIfwBinDir"
Write-Host "BuildDir   : $BuildDir"

$pathEntries = New-Object System.Collections.Generic.List[string]
$pathEntries.Add($QtBinDir)

if ($IsMinGw) {
    $CompilerDir = Resolve-MinGwBinDir -Explicit $CompilerDir -KitName $KitName -QtRoots $QtRoots
    Write-Host "Compiler   : $CompilerDir"
    $pathEntries.Add($CompilerDir)
}

if (-not $SkipBuild) {
    $CMakeExe = Resolve-ToolExe -Explicit $CMakeExe -ExeName "cmake.exe" `
        -FallbackRelPaths @("Tools\CMake_64\bin\cmake.exe", "Tools\CMake\bin\cmake.exe") `
        -QtRoots $QtRoots
    if ([string]::IsNullOrWhiteSpace($CMakeExe)) {
        throw "cmake.exe not found. Pass -CMakeExe or add CMake to PATH."
    }

    $NinjaExe = Resolve-ToolExe -Explicit $NinjaExe -ExeName "ninja.exe" `
        -FallbackRelPaths @("Tools\Ninja\ninja.exe") `
        -QtRoots $QtRoots
    if (-not [string]::IsNullOrWhiteSpace($NinjaExe)) {
        $pathEntries.Add((Split-Path -Parent $NinjaExe))
    }
    $pathEntries.Add((Split-Path -Parent $CMakeExe))
}

$env:PATH = ($pathEntries -join ";") + ";" + $env:PATH

# --- Step 1: Configure & Build Release binary ---
if (-not $SkipBuild) {
    Write-Host "`n[1/4] Configuring and building Hopper (Release)..." -ForegroundColor Cyan
    $cmakeArgs = @(
        "-S", $RepoRoot,
        "-B", $BuildDir,
        "-DCMAKE_BUILD_TYPE=Release",
        "-DHOPPER_BUILD_TESTS=OFF",
        "-DCMAKE_PREFIX_PATH=$($QtDir -replace '\\', '/')"
    )

    if (-not [string]::IsNullOrWhiteSpace($NinjaExe)) {
        $cmakeArgs += @("-G", "Ninja", "-DCMAKE_MAKE_PROGRAM=$($NinjaExe -replace '\\', '/')")
    }

    if ($IsMinGw) {
        if ($KitName -match 'llvm-mingw') {
            $cComp = Join-Path $CompilerDir "clang.exe"
            $cxxComp = Join-Path $CompilerDir "clang++.exe"
        } else {
            $cComp = Join-Path $CompilerDir "gcc.exe"
            $cxxComp = Join-Path $CompilerDir "g++.exe"
        }
        $cmakeArgs += @(
            "-DCMAKE_C_COMPILER=$($cComp -replace '\\', '/')",
            "-DCMAKE_CXX_COMPILER=$($cxxComp -replace '\\', '/')"
        )
    }

    Invoke-Checked -FilePath $CMakeExe -Arguments $cmakeArgs
    Invoke-Checked -FilePath $CMakeExe -Arguments @("--build", $BuildDir, "--target", "appHopper", "--config", "Release")
} else {
    Write-Host "`n[1/4] Skipping CMake build (-SkipBuild specified)." -ForegroundColor Yellow
}

$BuiltExe = @(
    (Join-Path $BuildDir "appHopper.exe"),
    (Join-Path $BuildDir "Release\appHopper.exe")
) | Where-Object { Test-Path $_ } | Select-Object -First 1

if (-not $BuiltExe) {
    throw "Built executable appHopper.exe not found in '$BuildDir'."
}

# --- Step 2: Stage binary & deploy Qt/QML dependencies ---
Write-Host "`n[2/4] Staging executable and running windeployqt..." -ForegroundColor Cyan
if (Test-Path $PackageDataDir) {
    Remove-Item -Path $PackageDataDir -Recurse -Force
}
New-Item -ItemType Directory -Path $PackageDataDir -Force | Out-Null

$StagedExe = Join-Path $PackageDataDir "appHopper.exe"
Copy-Item -Path $BuiltExe -Destination $StagedExe -Force

$windeployArgs = @(
    "--release",
    "--qmldir", (Join-Path $RepoRoot "qml"),
    "--compiler-runtime",
    $StagedExe
)
Invoke-Checked -FilePath $WinDeployQtExe -Arguments $windeployArgs

# Ensure MinGW runtime DLLs are present alongside appHopper.exe if windeployqt skipped any
if ($IsMinGw) {
    foreach ($dll in @("libgcc_s_seh-1.dll", "libstdc++-6.dll", "libwinpthread-1.dll", "libc++.dll", "libunwind.dll")) {
        $srcDll = Join-Path $CompilerDir $dll
        $dstDll = Join-Path $PackageDataDir $dll
        if ((Test-Path $srcDll) -and -not (Test-Path $dstDll)) {
            Copy-Item -Path $srcDll -Destination $dstDll -Force
        }
    }
} else {
    # Prefer app-local MSVC CRT DLLs over an unexecuted vc_redist installer so Hopper runs on fresh Windows machines
    $crtDir = ""
    if (-not [string]::IsNullOrWhiteSpace($env:VCToolsRedistDir) -and (Test-Path $env:VCToolsRedistDir)) {
        $crtDir = Get-ChildItem -Path (Join-Path $env:VCToolsRedistDir "x64") -Directory -Filter "Microsoft.VC*.CRT" -ErrorAction SilentlyContinue |
            Sort-Object Name -Descending |
            Select-Object -First 1 -ExpandProperty FullName
    }
    if ($crtDir -and (Test-Path $crtDir)) {
        $copiedCrt = 0
        foreach ($dllFile in (Get-ChildItem -Path $crtDir -File -Filter "*.dll" -ErrorAction SilentlyContinue)) {
            Copy-Item -Path $dllFile.FullName -Destination (Join-Path $PackageDataDir $dllFile.Name) -Force
            $copiedCrt++
        }
        if ($copiedCrt -gt 0) {
            Write-Host "Bundled $copiedCrt app-local MSVC CRT DLL(s) from $crtDir" -ForegroundColor DarkGray
            Get-ChildItem -Path $PackageDataDir -File -Filter "vc_redist*.exe" -ErrorAction SilentlyContinue |
                Remove-Item -Force -ErrorAction SilentlyContinue
        }
    }
}

# --- Verify deployed Qt plugins and every imported QML module ---
$requiredPlugins = @(
    "platforms\qwindows.dll",
    "sqldrivers\qsqlite.dll",
    "imageformats\qsvg.dll",
    "tls\qschannelbackend.dll"
)
foreach ($relPlugin in $requiredPlugins) {
    $pluginPath = Join-Path $PackageDataDir $relPlugin
    if (-not (Test-Path $pluginPath)) {
        throw "Deployment verification failed: required Qt plugin missing: '$relPlugin'"
    }
}

$deployedQmlRoot = Join-Path $PackageDataDir "qml"
$importedModules = New-Object System.Collections.Generic.HashSet[string]
foreach ($qmlFile in (Get-ChildItem -Path (Join-Path $RepoRoot "qml") -Recurse -File -Filter "*.qml")) {
    foreach ($line in (Get-Content -Path $qmlFile.FullName)) {
        if ($line -match '^\s*import\s+([A-Za-z][A-Za-z0-9_.]*)') {
            $mod = $Matches[1]
            if ($mod -ne "Hopper" -and $mod -ne "QML") {
                [void]$importedModules.Add($mod)
            }
        }
    }
}
$missingQmlModules = New-Object System.Collections.Generic.List[string]
foreach ($mod in ($importedModules | Sort-Object)) {
    $modDir = Join-Path $deployedQmlRoot ($mod -replace '\.', '\')
    $qmldirFile = Join-Path $modDir "qmldir"
    if (-not (Test-Path $qmldirFile)) {
        $missingQmlModules.Add($mod)
    }
}
if ($missingQmlModules.Count -gt 0) {
    throw "Deployment verification failed: missing QML module(s) in '$deployedQmlRoot': $($missingQmlModules -join ', ')"
}
Write-Host "Verified $($importedModules.Count) QML module(s) and $($requiredPlugins.Count) core Qt plugin(s)." -ForegroundColor Green

# --- Step 3: Render QtIFW config & sync package metadata ---
Write-Host "`n[3/4] Rendering QtIFW configuration..." -ForegroundColor Cyan
$ConfigTemplate = Join-Path $ConfigDir "config.xml.in"
$GeneratedConfig = Join-Path $ConfigDir "config.generated.xml"

$remoteRepoBlock = ""
if (-not [string]::IsNullOrWhiteSpace($UpdateRepoUrl)) {
    $remoteRepoBlock = @"

    <RemoteRepositories>
        <Repository>
            <Url>$UpdateRepoUrl</Url>
        </Repository>
    </RemoteRepositories>
"@
}

$configText = Get-Content -Path $ConfigTemplate -Raw
$configText = $configText.Replace("@VERSION@", $Version)
$configText = $configText.Replace("@TARGET_DIR@", "@ApplicationsDir@/Hopper")
$configText = $configText.Replace("@ADMIN_TARGET_DIR@`r`n", "")
$configText = $configText.Replace("@ADMIN_TARGET_DIR@`n", "")
$configText = $configText.Replace("@ADMIN_TARGET_DIR@", "")
$configText = $configText.Replace("@RUN_PROGRAM@", "@TargetDir@/appHopper.exe")
$configText = $configText.Replace("@REMOTE_REPOSITORIES@", $remoteRepoBlock)
[System.IO.File]::WriteAllText($GeneratedConfig, $configText, (New-Object System.Text.UTF8Encoding($false)))

$PackageXmlPath = Join-Path $PackageMetaDir "package.xml"
$OriginalPackageXml = Get-Content -Path $PackageXmlPath -Raw
$TodayDate = (Get-Date).ToString("yyyy-MM-dd")
$UpdatedPackageXml = [regex]::Replace($OriginalPackageXml, '<Version>[^<]+</Version>', "<Version>$Version</Version>")
$UpdatedPackageXml = [regex]::Replace($UpdatedPackageXml, '<ReleaseDate>[^<]+</ReleaseDate>', "<ReleaseDate>$TodayDate</ReleaseDate>")
$PackageXmlModified = ($UpdatedPackageXml -ne $OriginalPackageXml)

# --- Step 4: Build installer with binarycreator ---
Write-Host "`n[4/4] Building offline installer with binarycreator..." -ForegroundColor Cyan
New-Item -ItemType Directory -Path $OutputDir -Force | Out-Null
$InstallerExe = Join-Path $OutputDir "Hopper-Setup-$Version-windows-x64.exe"
if (Test-Path $InstallerExe) {
    Remove-Item -Path $InstallerExe -Force
}

try {
    if ($PackageXmlModified) {
        [System.IO.File]::WriteAllText($PackageXmlPath, $UpdatedPackageXml, (New-Object System.Text.UTF8Encoding($false)))
    }

    if (-not [string]::IsNullOrWhiteSpace($UpdateRepoUrl)) {
        $RepoDir = Join-Path $InstallerDir "repository"
        if (Test-Path $RepoDir) {
            Remove-Item -Path $RepoDir -Recurse -Force
        }
        Invoke-Checked -FilePath $RepogenExe -Arguments @("-p", $PackagesDir, $RepoDir)
        $bcArgs = @(
            "--hybrid",
            "-c", $GeneratedConfig,
            "-p", $PackagesDir,
            $InstallerExe
        )
    } else {
        $bcArgs = @(
            "--offline-only",
            "-c", $GeneratedConfig,
            "-p", $PackagesDir,
            $InstallerExe
        )
    }

    Invoke-Checked -FilePath $BinaryCreatorExe -Arguments $bcArgs
} finally {
    if ($PackageXmlModified) {
        [System.IO.File]::WriteAllText($PackageXmlPath, $OriginalPackageXml, (New-Object System.Text.UTF8Encoding($false)))
    }
}

if (-not (Test-Path $InstallerExe)) {
    throw "Expected installer was not created at '$InstallerExe'."
}

$fileInfo = Get-Item $InstallerExe
if ($fileInfo.Length -le 0) {
    throw "Generated installer is empty: '$InstallerExe'."
}

$sizeMB = [math]::Round($fileInfo.Length / 1MB, 2)
Write-Host "`nSUCCESS: Built Windows installer:" -ForegroundColor Green
Write-Host "  Path : $($fileInfo.FullName)"
Write-Host "  Size : $sizeMB MB ($($fileInfo.Length) bytes)"
