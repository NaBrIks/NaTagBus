# SPDX-License-Identifier: MIT
# Copyright (c) 2026 Oleg Kozhevnikov
param(
    [string]$OutputDir,
    [ValidateSet('Debug', 'Release')][string]$Configuration = 'Release',
    [switch]$SkipTests
)

$ErrorActionPreference = 'Stop'
if ([string]::IsNullOrWhiteSpace($OutputDir)) {
    if (-not [string]::IsNullOrWhiteSpace($env:NATAGBUS_NUGET_FEED)) {
        $OutputDir = $env:NATAGBUS_NUGET_FEED
    } else {
        $workspaceNuget = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..\..\local\nuget'))
        if (Test-Path -LiteralPath $workspaceNuget -PathType Container) {
            $OutputDir = $workspaceNuget
        } else {
            $OutputDir = Join-Path $PSScriptRoot '.artifacts\nuget'
        }
    }
}

Push-Location $PSScriptRoot
try {
    $workspaceLocal = Join-Path $PSScriptRoot '..\local'
    if (Test-Path -LiteralPath $workspaceLocal -PathType Container) {
        $artifacts = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..\local\builds\NaTagBus\dotnet'))
    } else {
        $artifacts = Join-Path $PSScriptRoot '.artifacts\dotnet'
    }
    New-Item -ItemType Directory -Force -Path $OutputDir, $artifacts | Out-Null

    if (-not $SkipTests) {
        & dotnet run --project 'dotnet\NaTagBus.Tests\NaTagBus.Tests.csproj' -c $Configuration --artifacts-path $artifacts --nologo
        if ($LASTEXITCODE -ne 0) { throw "NaTagBus.Tests failed ($LASTEXITCODE)" }
    }

    & dotnet pack 'dotnet\NaTagBus\NaTagBus.csproj' -c $Configuration --artifacts-path $artifacts -o $OutputDir --nologo
    if ($LASTEXITCODE -ne 0) { throw "dotnet pack failed ($LASTEXITCODE)" }

    Write-Host "Packed NaTagBus NuGet into $OutputDir" -ForegroundColor Green
}
finally {
    Pop-Location
}
