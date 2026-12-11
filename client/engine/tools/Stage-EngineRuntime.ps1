#Requires -Version 7.0
[CmdletBinding()]
param(
    [Parameter(Mandatory)]
    [string] $BuildDirectory,

    [Parameter(Mandatory)]
    [string] $RuntimeRoot,

    [Parameter(Mandatory)]
    [string] $StageParent,

    [Parameter(Mandatory)]
    [string[]] $RuntimeEntry,

    [ValidateSet('Release', 'Debug')]
    [string] $Configuration = 'Release'
)

$ErrorActionPreference = 'Stop'

function Get-OrdinaryDirectory([string] $Path) {
    $directory = Get-Item -LiteralPath $Path -Force
    if ($directory -isnot [IO.DirectoryInfo]) {
        throw "Expected a filesystem directory at '$Path'."
    }
    for ($ancestor = $directory; $null -ne $ancestor; $ancestor = $ancestor.Parent) {
        if ($ancestor.Attributes -band [IO.FileAttributes]::ReparsePoint) {
            throw "Reparse point in the directory path '$($ancestor.FullName)'."
        }
    }
    return $directory
}

function Test-PathWithin([string] $Path, [string] $Root) {
    $prefix = $Root.TrimEnd('\', '/') + [IO.Path]::DirectorySeparatorChar
    return $Path.Equals($Root, [StringComparison]::OrdinalIgnoreCase) -or
        $Path.StartsWith($prefix, [StringComparison]::OrdinalIgnoreCase)
}

$sourceRoot = (Get-OrdinaryDirectory (Join-Path $PSScriptRoot '..')).FullName
$build = Get-OrdinaryDirectory $BuildDirectory
$runtime = Get-OrdinaryDirectory $RuntimeRoot
$parent = Get-OrdinaryDirectory $StageParent

foreach ($directory in @($build, $runtime, $parent)) {
    if (Test-PathWithin $directory.FullName $sourceRoot) {
        throw "Use a directory outside the source checkout for '$($directory.FullName)'."
    }
}
foreach ($inputDirectory in @($build, $runtime)) {
    if (Test-PathWithin $parent.FullName $inputDirectory.FullName) {
        throw "The staging parent must be outside '$($inputDirectory.FullName)'."
    }
}

$buildNames = if ($Configuration -eq 'Debug') {
    'engined.exe', 'ChinaD.dll'
} else {
    'engine.exe', 'China.dll'
}
$items = foreach ($name in $buildNames) {
    $item = Get-Item -LiteralPath (Join-Path $build.FullName $name) -Force
    if ($item -isnot [IO.FileInfo] -or ($item.Attributes -band [IO.FileAttributes]::ReparsePoint)) {
        throw "Expected a regular build artifact at '$($item.FullName)'."
    }
    $item
}

$reservedNames = @('engine.exe', 'engined.exe', 'China.dll', 'ChinaD.dll')
$seen = [Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
foreach ($name in $RuntimeEntry) {
    if ([string]::IsNullOrEmpty($name) -or $name -in @('.', '..') -or
        $name.EndsWith('.') -or $name.EndsWith(' ') -or
        $name.IndexOfAny([IO.Path]::GetInvalidFileNameChars()) -ge 0) {
        throw "Expected a single top-level runtime entry name, got '$name'."
    }
    if ($name -in $reservedNames -or !$seen.Add($name)) {
        throw "Runtime entry '$name' duplicates another staged entry or a build artifact."
    }
    $item = Get-Item -LiteralPath (Join-Path $runtime.FullName $name) -Force
    if ($item.Attributes -band [IO.FileAttributes]::ReparsePoint) {
        throw "Reparse point in the runtime input '$($item.FullName)'."
    }
    if ($item -is [IO.DirectoryInfo]) {
        $link = Get-ChildItem -LiteralPath $item.FullName -Recurse -Force -Attributes ReparsePoint |
            Select-Object -First 1
        if ($null -ne $link) {
            throw "Reparse point in the runtime input '$($link.FullName)'."
        }
    }
    $items += $item
}

$stageName = 'engine-{0}-{1}' -f $Configuration.ToLowerInvariant(), [guid]::NewGuid().ToString('N')
$stage = Join-Path $parent.FullName $stageName
[void] [IO.Directory]::CreateDirectory($stage)

foreach ($item in $items) {
    Copy-Item -LiteralPath $item.FullName -Destination $stage -Recurse -Force
}

return $stage
