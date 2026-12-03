# Garud installer for Windows (PowerShell 5.1+).
#   irm https://raw.githubusercontent.com/garud-lang/garud/main/scripts/install.ps1 | iex
#
# Environment:
#   GARUD_VERSION      release tag to install (default: latest), e.g. v0.1.0
#   GARUD_INSTALL      install root (default: %LOCALAPPDATA%\Garud)
#   GARUD_RELEASE_URL  override the download base URL (testing, mirrors)
$ErrorActionPreference = 'Stop'

$Repo = 'garud-lang/garud'
$InstallRoot = if ($env:GARUD_INSTALL) { $env:GARUD_INSTALL } else { Join-Path $env:LOCALAPPDATA 'Garud' }
$BinDir = Join-Path $InstallRoot 'bin'

if (-not [Environment]::Is64BitOperatingSystem) { throw 'Garud requires a 64-bit version of Windows.' }

$Asset = 'garud-windows-x86_64.zip'
if ($env:GARUD_RELEASE_URL) { $Base = $env:GARUD_RELEASE_URL }
elseif ($env:GARUD_VERSION) { $Base = "https://github.com/$Repo/releases/download/$($env:GARUD_VERSION)" }
else { $Base = "https://github.com/$Repo/releases/latest/download" }

$Tmp = Join-Path ([IO.Path]::GetTempPath()) ("garud-" + [Guid]::NewGuid())
New-Item -ItemType Directory -Path $Tmp | Out-Null
try {
Write-Host "Downloading $Asset ..."
$Zip = Join-Path $Tmp $Asset
Invoke-WebRequest -Uri "$Base/$Asset" -OutFile $Zip -UseBasicParsing

try {
$Sums = Join-Path $Tmp 'SHA256SUMS'
Invoke-WebRequest -Uri "$Base/SHA256SUMS" -OutFile $Sums -UseBasicParsing
$Line = Get-Content $Sums | Where-Object { $_ -match [regex]::Escape($Asset) + '$' } | Select-Object -First 1
if ($Line) {
$Want = ($Line -split '\s+')[0].ToLower()
$Got = (Get-FileHash $Zip -Algorithm SHA256).Hash.ToLower()
if ($Want -ne $Got) { throw "Checksum mismatch for $Asset" }
}
} catch [System.Net.WebException] { }

New-Item -ItemType Directory -Force -Path $BinDir | Out-Null
Expand-Archive -Path $Zip -DestinationPath $Tmp -Force
Copy-Item (Join-Path $Tmp 'garud.exe') (Join-Path $BinDir 'garud.exe') -Force
}
finally {
Remove-Item -Recurse -Force $Tmp -ErrorAction SilentlyContinue
}

$UserPath = [Environment]::GetEnvironmentVariable('Path', 'User')
if (($UserPath -split ';') -notcontains $BinDir) {
[Environment]::SetEnvironmentVariable('Path', "$UserPath;$BinDir", 'User')
Write-Host "Added $BinDir to your user PATH. Open a new terminal to use 'garud'."
}
Write-Host "Installed: $(Join-Path $BinDir 'garud.exe')"
& (Join-Path $BinDir 'garud.exe') --version
