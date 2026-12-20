# Offline regression for the SQL fixture gates. No executable or SQL connection is
# supplied. Valid cases must reach the missing Debug input, before any image lease.
$ErrorActionPreference = 'Stop'
$runner = Join-Path $PSScriptRoot 'Invoke-DataSessionTests.ps1'
$missing = Join-Path $PSScriptRoot ('missing-harness-' + [Guid]::NewGuid().ToString('N'))

function Test-SessionGate([string]$Mode, [string]$Expected, [hashtable]$Overrides = @{}) {
    $options = @{
        DataExecutable = $runner
        AuthFixtureExecutable = $runner
        DebugExecutable = $missing
        ReleaseExecutable = $missing
        VerifyDataSqlAudit = $true
    }
    if ($Mode) { $options[$Mode] = $true }
    foreach ($key in $Overrides.Keys) { $options[$key] = $Overrides[$key] }
    try { & $runner @options }
    catch {
        if ($Expected -ceq $missing) {
            if ($_.TargetObject -cne $missing -or $_.Exception -isnot [Management.Automation.ItemNotFoundException]) { throw }
        } elseif (!$_.Exception.Message.Contains($Expected)) { throw }
        return
    }
    throw "Expected a validation stop for '$Mode'."
}

foreach ($mode in 'VerifyMora', 'VerifyRewardBoxes', 'VerifyAuthReward', 'VerifyGuildRename',
    'VerifyGuildAppointment', 'VerifyGuildMemberRemoval', 'VerifyPlayerRename', 'VerifyEventExchange',
    'VerifyPaidDeathBuff', 'VerifyDiceEvent', 'VerifyAppearanceEvent', 'VerifySponsorEvent') {
    Test-SessionGate $mode $missing
}
Test-SessionGate '' 'SQL audit verification requires'
Test-SessionGate 'VerifyMora' 'requires -AuthFixtureExecutable' @{ AuthFixtureExecutable = '' }
Test-SessionGate 'VerifyMora' 'independent catalog' @{ VerifyRewardBoxes = $true }
foreach ($mode in 'VerifyAuthReward', 'VerifyRewardBoxes', 'VerifyMora') {
    Test-SessionGate $mode 'requires -VerifyDataSqlAudit' @{ VerifyDataSqlAudit = $false }
}
'PASS 12 supported SQL mode gates and 6 invalid combinations'

. (Join-Path $PSScriptRoot 'MoraFixture.ps1')
foreach ($profile in 'lowlevel-query', 'query-created', 'play-invalid', 'win-loss', 'five-wins') {
    $expected = Get-SessionMoraExpected $profile -RewardId 981121
    $changes = if ($profile -eq 'win-loss') { 1 } elseif ($profile -eq 'five-wins') { 2 } else { 0 }
    $eventCount = [int]($profile -ne 'lowlevel-query')
    if ($expected.EventMutationCount -ne $eventCount -or $expected.FinalEvents.Count -ne 2 + $eventCount -or
        $expected.ItemMutations.Count -ne $changes -or $expected.AuditRows.Count -ne $changes -or
        $expected.Owner.Split('|').Count -ne 29 -or $expected.Foreign.Split('|').Count -ne 29 -or
        @($expected.FinalItems | Where-Object { $_.Split('|').Count -ne 17 }).Count -or
        @($expected.AuditRows | Where-Object { $_.Split('|').Count -ne 9 }).Count) {
        throw "Mora fixture shape or audit count differs for $profile"
    }
}
'PASS five Mora fixture profiles'
