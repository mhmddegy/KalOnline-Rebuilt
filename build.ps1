[CmdletBinding()]
param(
    [ValidateSet('All', 'Auth', 'Data', 'Main', 'Engine')]
    [string]$Component = 'All',

    [ValidateSet('Release', 'Debug', 'Both')]
    [string]$Configuration = 'Release',

    [switch]$RunTests,

    [string]$EngineConfigMd5
)

$ErrorActionPreference = 'Stop'

function Resolve-MSBuild {
    $vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
    if (Test-Path -LiteralPath $vswhere) {
        $found = & $vswhere -latest -products * -requires Microsoft.Component.MSBuild -find 'MSBuild\**\Bin\MSBuild.exe' | Select-Object -First 1
        if ($found -and (Test-Path -LiteralPath $found)) {
            return $found
        }
    }

    $cmd = Get-Command msbuild -ErrorAction SilentlyContinue
    if ($cmd) {
        return $cmd.Source
    }

    throw 'MSBuild.exe not found. Install Visual Studio 2026 (v145 C++ toolset and Windows SDK) or run from a Developer PowerShell.'
}

$msbuild = Resolve-MSBuild
$configs = if ($Configuration -eq 'Both') { @('Debug', 'Release') } else { @($Configuration) }

$solutions = [ordered]@{
    Auth   = Join-Path $PSScriptRoot 'server\auth\AuthSvrT.sln'
    Data   = Join-Path $PSScriptRoot 'server\data\DBSvrT.sln'
    Main   = Join-Path $PSScriptRoot 'server\main\MainSvrT.sln'
    Engine = Join-Path $PSScriptRoot 'client\engine\MainGame\ROAM.sln'
}

$selected = if ($Component -eq 'All') { @('Auth', 'Data', 'Main', 'Engine') } else { @($Component) }

Write-Host "Using MSBuild: $msbuild"
foreach ($name in $selected) {
    $sln = $solutions[$name]
    foreach ($cfg in $configs) {
        Write-Host "`n=== Building $name ($cfg|Win32) ===" -ForegroundColor Cyan
        $args = @($sln, '/m', '/t:Build', "/p:Configuration=$cfg", '/p:Platform=Win32', '/v:minimal', '/nologo')
        if ($name -eq 'Engine' -and $EngineConfigMd5) {
            $args += "/p:EngineConfigMd5=$EngineConfigMd5"
        }
        & $msbuild @args
        if ($LASTEXITCODE -ne 0) {
            throw "Build failed for $name ($cfg|Win32) with exit code $LASTEXITCODE."
        }
    }
}

if ($RunTests) {
    $tempRoot = Join-Path ([IO.Path]::GetTempPath()) ('kalonline-rebuilt-tests-' + [guid]::NewGuid().ToString('N'))
    New-Item -ItemType Directory -Path $tempRoot | Out-Null
    try {
        foreach ($cfg in $configs) {
            if ($Component -in @('All', 'Auth')) {
                $authTest = Join-Path $PSScriptRoot "server\auth\bin\Win32\$cfg\AuthSvrT.ConfigTests.exe"
                if (Test-Path -LiteralPath $authTest) {
                    Write-Host "`n=== Running AuthSvrT.ConfigTests ($cfg) ===" -ForegroundColor Cyan
                    $workDir = Join-Path $tempRoot "auth-$cfg"
                    New-Item -ItemType Directory -Path $workDir | Out-Null
                    Push-Location -LiteralPath $workDir
                    try {
                        & $authTest
                        if ($LASTEXITCODE -ne 0) {
                            throw "AuthSvrT.ConfigTests ($cfg) failed with exit code $LASTEXITCODE."
                        }
                    } finally {
                        Pop-Location
                    }
                }
            }

            if ($Component -in @('All', 'Main')) {
                $mainTest = Join-Path $PSScriptRoot "server\main\bin\Win32\$cfg\MainSvrT.ConfigTests.exe"
                if (Test-Path -LiteralPath $mainTest) {
                    Write-Host "`n=== Running MainSvrT.ConfigTests ($cfg) ===" -ForegroundColor Cyan
                    $workDir = Join-Path $tempRoot "main-$cfg"
                    New-Item -ItemType Directory -Path (Join-Path $workDir 'Log') -Force | Out-Null
                    Push-Location -LiteralPath $workDir
                    try {
                        & $mainTest
                        if ($LASTEXITCODE -ne 0) {
                            throw "MainSvrT.ConfigTests ($cfg) failed with exit code $LASTEXITCODE."
                        }
                    } finally {
                        Pop-Location
                    }
                }
            }
        }
    } finally {
        Remove-Item -LiteralPath $tempRoot -Recurse -Force -ErrorAction SilentlyContinue
    }
}

Write-Host "`nBuild completed successfully." -ForegroundColor Green
