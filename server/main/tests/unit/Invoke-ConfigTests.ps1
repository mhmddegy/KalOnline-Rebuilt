[CmdletBinding()]
param([Parameter(Mandatory)][string]$Executable)

$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot '../shared/TestProcessPolicy.ps1')
$tests = (Get-Item -LiteralPath $Executable).FullName
$configuration = Split-Path (Split-Path $tests) -Leaf
if ($configuration -notin @('Debug', 'Release')) {
    throw 'The configuration harness source must be selected from a Debug or Release build directory.'
}
$configuration = if ($configuration -ieq 'Debug') { 'Debug' } else { 'Release' }
$role = 'MainConfig' + $configuration
$fixture = New-Item -ItemType Directory -Path (Join-Path ([IO.Path]::GetTempPath()) ('mainsvrt-unit-' + [Guid]::NewGuid().ToString('N')))
$imageBundle = $null
Push-Location -LiteralPath $fixture.FullName
try {
    $imageBundle = Enter-TestImageBundle -Sources ([ordered]@{$role = $tests}) -SnapshotDirectory $fixture.FullName
    $tests = $imageBundle.Images[$role]
    [IO.File]::WriteAllText((Join-Path $fixture.FullName 'fixture-images.json'),
        (@{immutableInputs = @($imageBundle.Inputs.ToArray()); configuration = $configuration} | ConvertTo-Json -Depth 8),
        [Text.UTF8Encoding]::new($false))
    [void](New-Item -ItemType Directory -Path 'Log')
    Assert-TestNetworkLaunch $tests
    & $tests
    if ($LASTEXITCODE -ne 0) {
        throw "Configuration tests failed in $($fixture.FullName)"
    }
    $prefix = 'CPlayer::OnSetMyTelPt() save myteleport point error.'
    $errors = @(Get-ChildItem -LiteralPath 'Log' -File -Filter '*.err.log' |
        Select-String -SimpleMatch $prefix)
    if ($errors.Count -ne 1 -or !$errors[0].Line.EndsWith("$prefix(PID:4321, Lod:FixtureFailed)", [StringComparison]::Ordinal)) {
        throw "Saved destination creation did not write the single expected error in $($fixture.FullName)"
    }
    'PASS saved-destination creation failure log'
    $questPrefix = 'CPlayer::OnLoadPlayer() Duplicate Quest.'
    $questErrors = @(Get-ChildItem -LiteralPath 'Log' -File -Filter '*.err.log' |
        Select-String -SimpleMatch $questPrefix)
    $questRecord = "$questPrefix (PID:4321, Quest:61731)"
    if ($questErrors.Count -ne 3 -or @($questErrors | Where-Object {
        !$_.Line.EndsWith($questRecord, [StringComparison]::Ordinal)
    }).Count -ne 0) {
        throw "Quest loading did not record the expected duplicate error on all three loads in $($fixture.FullName)"
    }
    'PASS quest snapshot duplicate log'
    if ($env:MAINSVRT_TEST_QUEST_INTERACTION -eq '1') {
        $questMutationErrors = @(Get-ChildItem -LiteralPath 'Log' -File -Filter '*.err.log' |
            Select-String -SimpleMatch 'CPlayer::SaveQuestFlag() Already saved quest flag.')
        $expectedQuestMutation = @(
            'CPlayer::SaveQuestFlag() Already saved quest flag. (pid:8117, quest:15020, flag:3)'
            'CPlayer::SaveQuestFlag() Already saved quest flag. (pid:8117, quest:15020, flag:3)'
            'CPlayer::SaveQuestFlag() Already saved quest flag. (pid:8117, quest:15020, flag:2)'
        )
        if ($questMutationErrors.Count -ne 3) { throw 'Quest equal/lower flag rejection count differed.' }
        for ($i = 0; $i -lt 3; ++$i) {
            if (!$questMutationErrors[$i].Line.EndsWith($expectedQuestMutation[$i], [StringComparison]::Ordinal)) {
                throw 'Quest equal/lower flag diagnostic fields or order differed.'
            }
        }
        foreach ($expectedQuestError in @(
            'CQuest::Proceed() No Meet Condition. (Quest:3aac0007, PID:8117)'
            "CActionItem::Action() Can't remove Quest Item. (pid:8117, index:60999, num:1)"
        )) {
            $questErrors = @(Get-ChildItem -LiteralPath 'Log' -File -Filter '*.err.log' |
                Select-String -SimpleMatch $expectedQuestError)
            if ($questErrors.Count -ne 1 -or !$questErrors[0].Line.EndsWith($expectedQuestError, [StringComparison]::Ordinal)) {
                throw 'Quest no-case or unavailable-debit diagnostic differed.'
            }
        }
        'PASS quest ordered failure diagnostics'
    }
    if ($env:MAINSVRT_TEST_QUEST_TELEPORT -eq '1') {
        $expected='Map# Is -1. (PID:8131  UID :9050)'
        $errors=@(Get-ChildItem -LiteralPath 'Log' -File -Filter '*.err.log' | Select-String -SimpleMatch 'Map# Is -1.')
        if($errors.Count -ne 1 -or !$errors[0].Line.EndsWith($expected,[StringComparison]::Ordinal)){throw 'Quest teleport error owner fields or route differed.'}
        'PASS quest teleport rejected-map diagnostic'
    }
    $movementPrefix = 'move hack PID('
    $movementRecords = @(Get-ChildItem -LiteralPath 'Log' -File -Filter '*.log' |
        Select-String -SimpleMatch $movementPrefix)
    if ($movementRecords.Count -ne 1 -or
        !$movementRecords[0].Line.EndsWith('move hack PID(5432) Delta(65,0)', [StringComparison]::Ordinal)) {
        throw "Surface movement did not write the single expected correction log in $($fixture.FullName)"
    }
    'PASS movement correction log'
} finally {
    try { Pop-Location } finally { Exit-TestImageBundle $imageBundle }
}
