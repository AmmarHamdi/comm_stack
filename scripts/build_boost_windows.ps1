param(
    [string]$Toolset      = "msvc",
    [string]$AddressModel = "64",
    [string]$CxxStd       = "17",
    [int]   $NumJobs      = $env:NUMBER_OF_PROCESSORS
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

$ScriptDir       = Split-Path -Parent $MyInvocation.MyCommand.Path
$ProjectRoot     = Split-Path -Parent $ScriptDir
$BoostSrcDir     = Join-Path $ProjectRoot "external_lib\boost"
$BoostInstallDir = Join-Path $ProjectRoot "external_lib\boost\install\windows"
$LogFile         = Join-Path $ProjectRoot "boost_build_windows.log"

Write-Host "=== Boost Build (Windows) ===" -ForegroundColor Cyan
Write-Host "Source  : $BoostSrcDir"
Write-Host "Install : $BoostInstallDir"

Push-Location $BoostSrcDir
try {
    if (-not (Test-Path "bootstrap.bat")) {
        throw "Boost sources not found in $BoostSrcDir.`nPlace the extracted Boost source archive there first."
    }

    Write-Host "`n--- Running bootstrap ---" -ForegroundColor Yellow
    & ".\bootstrap.bat" $Toolset
    if ($LASTEXITCODE -ne 0) { throw "bootstrap.bat failed (exit $LASTEXITCODE)" }

    Write-Host "`n--- Building and installing Boost ---" -ForegroundColor Yellow

    $b2Args = @(
        "--prefix=$BoostInstallDir",
        "--with-system",
        "--with-thread",
        "--with-filesystem",
        "--with-date_time",
        "--with-regex",
        "--with-chrono",
        "--with-atomic",
        "install",
        "link=static",
        "threading=multi",
        "variant=release",
        "address-model=$AddressModel",
        "cxxstd=$CxxStd",
        "toolset=$Toolset",
        "-j$NumJobs"
    )

    & ".\b2.exe" @b2Args | Tee-Object -FilePath $LogFile
    if ($LASTEXITCODE -ne 0) { throw "b2 build failed (exit $LASTEXITCODE)" }

    Write-Host "`n=== Boost installed to: $BoostInstallDir ===" -ForegroundColor Green
    Write-Host "    Log: $LogFile"
}
finally {
    Pop-Location
}
