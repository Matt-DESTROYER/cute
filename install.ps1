$ErrorActionPreference = "Stop"

$Repo = "Matt-DESTROYER/cute"
$ReleaseUrl = "https://github.com/$Repo/releases/latest/download"

function Get-CuteAsset {
    $Architecture = [System.Runtime.InteropServices.RuntimeInformation]::OSArchitecture

    switch ($Architecture) {
        "X64" {
            return "cute-windows-x64.zip"
        }
        default {
            throw "Unsupported Windows architecture: $Architecture. The published Windows release currently supports x86-64 only."
        }
    }
}

$TempDir = Join-Path $env:TEMP ("cute-install-" + [Guid]::NewGuid())
$InstallBinDir = Join-Path $env:LOCALAPPDATA "cute\bin"
$InstallPath = Join-Path $InstallBinDir "cute.exe"
$StagedPath = Join-Path $InstallBinDir "cute.new.exe"

try {
    # -----------------------------------------------------------------------
    # Select release asset
    # -----------------------------------------------------------------------

    $Asset = Get-CuteAsset
    $ArchivePath = Join-Path $TempDir $Asset
    $DownloadUrl = "$ReleaseUrl/$Asset"

    New-Item -ItemType Directory -Force -Path $TempDir | Out-Null

    # -----------------------------------------------------------------------
    # Download and extract
    # -----------------------------------------------------------------------

    Write-Host "Downloading the latest Cute release ($Asset)..."

    Invoke-WebRequest `
        -Uri $DownloadUrl `
        -OutFile $ArchivePath

    Write-Host "Extracting Cute..."

    Expand-Archive `
        -LiteralPath $ArchivePath `
        -DestinationPath $TempDir `
        -Force

    $ExtractedPath = Join-Path $TempDir "cute.exe"

    if (-not (Test-Path -LiteralPath $ExtractedPath -PathType Leaf)) {
        throw "The release archive did not contain the expected cute.exe executable."
    }

    # -----------------------------------------------------------------------
    # Install
    # -----------------------------------------------------------------------

    New-Item -ItemType Directory -Force -Path $InstallBinDir | Out-Null

    Copy-Item -LiteralPath $ExtractedPath -Destination $StagedPath -Force
    Move-Item -LiteralPath $StagedPath -Destination $InstallPath -Force

    # -----------------------------------------------------------------------
    # Configure PATH
    # -----------------------------------------------------------------------

    $UserPath = [Environment]::GetEnvironmentVariable("Path", "User")

    if ([string]::IsNullOrWhiteSpace($UserPath)) {
        $PathEntries = @()
    }
    else {
        $PathEntries = @($UserPath -split ';' | Where-Object { $_ -ne "" })
    }

    $PathAlreadyExists = $false

    foreach ($Entry in $PathEntries) {
        if ([string]::Equals(
            $Entry.TrimEnd('\'),
            $InstallBinDir.TrimEnd('\'),
            [StringComparison]::OrdinalIgnoreCase
        )) {
            $PathAlreadyExists = $true
            break
        }
    }

    if (-not $PathAlreadyExists) {
        $PathEntries += $InstallBinDir

        [Environment]::SetEnvironmentVariable(
            "Path",
            ($PathEntries -join ';'),
            "User"
        )

        Write-Host "Added $InstallBinDir to your user PATH."
    }
    else {
        Write-Host "$InstallBinDir is already in your user PATH."
    }

    # Update PATH for this PowerShell process.
    if (($env:Path -split ';') -notcontains $InstallBinDir) {
        $env:Path = "$InstallBinDir;$env:Path"
    }

    # -----------------------------------------------------------------------
    # Success
    # -----------------------------------------------------------------------

    Write-Host ""
    Write-Host "Cute has been installed successfully."
    Write-Host "Location: $InstallPath"
    Write-Host ""
    Write-Host "Open a new terminal for the PATH change to take effect."
}
finally {
    if (Test-Path -LiteralPath $TempDir) {
        Remove-Item -LiteralPath $TempDir -Recurse -Force -ErrorAction SilentlyContinue
    }

    if (Test-Path -LiteralPath $StagedPath) {
        Remove-Item -LiteralPath $StagedPath -Force -ErrorAction SilentlyContinue
    }
}
