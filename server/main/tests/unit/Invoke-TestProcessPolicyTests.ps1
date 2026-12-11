# Pure file/policy tests: no server, socket, or firewall configuration operation.
$ErrorActionPreference='Stop'
. (Join-Path $PSScriptRoot '../shared/TestProcessPolicy.ps1')
function Assert-PolicyTest([bool]$Value,[string]$Message){if(!$Value){throw $Message}}
$testRoot=Join-Path ([IO.Path]::GetTempPath()) ('mainsvrt-image-policy-test-'+[guid]::NewGuid().ToString('N'))
[void][IO.Directory]::CreateDirectory($testRoot)
$one=Join-Path $testRoot 'slot-one.exe';$two=Join-Path $testRoot 'slot-two.exe'
[IO.File]::WriteAllText($one,'old-one');[IO.File]::WriteAllText($two,'old-two')
$rules=@(foreach($path in @($one,$two)){foreach($protocol in @('TCP','UDP')){
    @{Program=$path;Unrestricted=$true;Enabled=$true;Direction='Inbound';Action='Allow';Profiles=@('Public');Protocol=$protocol}
}})
Assert-PolicyTest (Test-TestFirewallCoverage $one @('Public') $rules) 'Covered path was rejected.'
Assert-PolicyTest (!(Test-TestFirewallCoverage $one @('Private') $rules)) 'Uncovered profile was accepted.'
Assert-PolicyTest (!(Test-TestFirewallCoverage $one @() $rules)) 'Unknown profile was accepted.'
Assert-PolicyTest (!(Test-TestFirewallCoverage $one @('Public') @($rules|Where-Object Protocol -eq TCP))) 'Missing UDP coverage was accepted.'
Assert-PolicyTest (!(Test-TestFirewallCoverage (Join-Path $testRoot 'unknown.exe') @('Public') $rules)) 'Unknown executable path was accepted.'
$restricted=@($rules|ForEach-Object{$copy=$_.Clone();$copy.Unrestricted=$false;$copy})
Assert-PolicyTest (!(Test-TestFirewallCoverage $one @('Public') $restricted)) 'Restricted rule scope was accepted.'
$disabled=@($rules|ForEach-Object{$copy=$_.Clone();$copy.Enabled=$false;$copy})
Assert-PolicyTest (!(Test-TestFirewallCoverage $one @('Public') $disabled)) 'Disabled policy was accepted.'
$blocked=@($rules|ForEach-Object{$copy=$_.Clone();$copy.Action='Block';$copy})
Assert-PolicyTest (!(Test-TestFirewallCoverage $one @('Public') $blocked)) 'Block rules were accepted as Allow coverage.'
'PASS firewall coverage rejects unknown paths/profiles, incomplete protocols and restricted/disabled rules'

# Replace the OS readers only inside this offline test process.
function Get-TestFirewallSnapshot([string]$Executable){return [pscustomobject]@{Profiles=@('Public');Rules=$rules}}
function Get-TestImageProcesses([string[]]$Paths){return @()}
$manifest=Join-Path $testRoot 'pool.json'
function Get-TestImagePoolManifest {return $manifest}
@{schema=1;slots=@(@{id=0;roles=@{First=$one;Second=$two}})}|ConvertTo-Json -Depth 6|Set-Content -LiteralPath $manifest
[void][IO.Directory]::CreateDirectory((Join-Path $testRoot 'sources'))
$new=Join-Path $testRoot 'sources/source.exe';[IO.File]::WriteAllText($new,'new-runtime-image')
$dependency=Join-Path $testRoot 'sources/sample.dll';[IO.File]::WriteAllText($dependency,'dependency')
$oneHash=(Get-FileHash $one).Hash;$twoHash=(Get-FileHash $two).Hash
$oneTime=(Get-Item $one).LastWriteTimeUtc
$bundle=Enter-TestImageBundle ([ordered]@{First=@{Executable=$new;Dependencies=@($dependency)};Second=$new}) (Join-Path $testRoot 'trace') $manifest
try{
    Assert-PolicyTest ((Get-FileHash $one).Hash-ceq(Get-FileHash $new).Hash) 'Source image was not installed in its leased slot.'
    Assert-PolicyTest ((Get-FileHash $bundle.Inputs[0].snapshot).Hash-ceq(Get-FileHash $new).Hash) 'Immutable runtime snapshot differs.'
    $busy=$false
    try{$unused=Enter-TestImageBundle @{First=$new} (Join-Path $testRoot 'busy') $manifest}catch{$busy=$_.Exception.Message-like'*No compatible image slot is free*'}
    Assert-PolicyTest $busy 'A concurrent caller obtained the same executable slot.'
}finally{Exit-TestImageBundle $bundle}
Assert-PolicyTest ((Get-FileHash $one).Hash-ceq$oneHash-and(Get-FileHash $two).Hash-ceq$twoHash) 'Evidence image bytes were not restored.'
Assert-PolicyTest ((Get-Item $one).LastWriteTimeUtc-eq$oneTime) 'Evidence image timestamp was not restored.'
Assert-PolicyTest (!(Test-Path (Join-Path (Split-Path $one) 'sample.dll'))) 'A temporary companion was left in the slot.'
'PASS leased paths remain exclusive, runtime snapshots match, and original private-copy bytes are restored'

$rollback=$false
try{$unused=Enter-TestImageBundle ([ordered]@{First=$new;Second=(Join-Path $testRoot 'missing-source.exe')}) (Join-Path $testRoot 'rollback') $manifest}catch{$rollback=$true}
Assert-PolicyTest $rollback 'Missing source did not fail before execution.'
Assert-PolicyTest ((Get-FileHash $one).Hash-ceq$oneHash-and(Get-FileHash $two).Hash-ceq$twoHash) 'Partial preparation did not restore prior image bytes.'
$journal=Get-Content (Join-Path $testRoot 'network-test-image-leases/slot-0-journal.json') -Raw|ConvertFrom-Json
Assert-PolicyTest ($journal.state-eq'restored') 'Rollback did not finish its restoration journal.'
'PASS partial preparation failure restores bytes and releases its lease'

$collision=Join-Path $testRoot 'sources/slot-one.exe';[IO.File]::WriteAllText($collision,'collision')
$refused=$false
try{$unused=Enter-TestImageBundle @{First=@{Executable=$new;Dependencies=@($collision)}} (Join-Path $testRoot 'collision') $manifest}catch{$refused=$_.Exception.Message-like'*destinations overlap*'}
Assert-PolicyTest $refused 'An executable/dependency destination collision was accepted.'
Assert-PolicyTest ((Get-FileHash $one).Hash-ceq$oneHash) 'Collision refusal changed prior bytes.'
$otherManifest=Join-Path $testRoot 'other-pool.json';Copy-Item $manifest $otherManifest
$refused=$false
try{$unused=Enter-TestImageBundle @{First=$new} (Join-Path $testRoot 'other-pool') $otherManifest}catch{$refused=$_.Exception.Message-like'*canonical shared*'}
Assert-PolicyTest $refused 'An alternate manifest could independently lease the same image.'
$hardLink=Join-Path $testRoot 'hard-link.exe';[void](New-Item -ItemType HardLink -Path $hardLink -Value $one)
try{
    $refused=$false
    try{Assert-TestImagePrivatePath $one}catch{$refused=$_.Exception.Message-like'*Hard-linked*'}
    Assert-PolicyTest $refused 'A private path hard-linked to another file was accepted.'
}finally{Remove-Item -LiteralPath $hardLink}
'PASS overlapping package destinations, alternate manifests and hard-linked images are refused'

# Inject one failed second replacement, then allow rollback copies to complete.
$script:failSecondCopy=$true
function Copy-Item {
    param([string]$LiteralPath,[string]$Destination,[switch]$Force)
    if($script:failSecondCopy-and$Destination-eq$two){$script:failSecondCopy=$false;throw 'Injected second-copy failure'}
    Microsoft.PowerShell.Management\Copy-Item -LiteralPath $LiteralPath -Destination $Destination -Force:$Force
}
$refused=$false
try{$unused=Enter-TestImageBundle ([ordered]@{First=$new;Second=$new}) (Join-Path $testRoot 'mid-copy-failure') $manifest}catch{$refused=$_.Exception.Message-like'*Injected second-copy*'}
finally{Remove-Item Function:\Copy-Item}
Assert-PolicyTest $refused 'The injected replacement failure did not propagate.'
Assert-PolicyTest ((Get-FileHash $one).Hash-ceq$oneHash-and(Get-FileHash $two).Hash-ceq$twoHash) 'Mid-replacement rollback changed prior bytes.'
Assert-PolicyTest (Test-Path (Join-Path $testRoot 'network-test-image-leases/slot-0-journal.json.previous')) 'Atomic journal replacement did not preserve its previous valid record.'
'PASS a failed second replacement restores both files using a durable complete journal'

$journalPath=Join-Path $testRoot 'network-test-image-leases/slot-0-journal.json'
@{state='active';files=@()}|ConvertTo-Json|Set-Content -LiteralPath $journalPath
$interrupted=$false
try{$unused=Enter-TestImageBundle @{First=$new} (Join-Path $testRoot 'interrupted') $manifest}catch{$interrupted=$_.Exception.Message-like'*explicit restoration*'}
Assert-PolicyTest $interrupted 'An interrupted lease journal was silently reused.'
Assert-PolicyTest ((Get-FileHash $one).Hash-ceq$oneHash) 'Interrupted lease refusal changed image bytes.'
'PASS interrupted leases stop before image replacement'

# Keep legacy/custom observers from silently bypassing the shared preflight.
$guardedLaunches=0
foreach($script in Get-ChildItem (Join-Path $PSScriptRoot '..') -Filter '*.ps1' -Recurse){
    $tokens=$null;$parseErrors=$null
    $ast=[Management.Automation.Language.Parser]::ParseFile($script.FullName,[ref]$tokens,[ref]$parseErrors)
    Assert-PolicyTest (!$parseErrors.Count) "PowerShell parse failure: $($script.FullName)"
    $launches=@($ast.FindAll({param($node)
        ($node-is[Management.Automation.Language.CommandAst]-and$node.GetCommandName()-eq'Start-Process')-or
        ($node-is[Management.Automation.Language.InvokeMemberExpressionAst]-and$node.Expression.Extent.Text-eq'[Diagnostics.Process]'-and$node.Member.Value-eq'Start')-or
        ($node-is[Management.Automation.Language.CommandAst]-and$node.InvocationOperator-eq'Ampersand'-and$node.CommandElements[0].Extent.Text-eq'$tests')
    },$true))
    $lines=[IO.File]::ReadAllLines($script.FullName)
    foreach($launch in $launches){
        $line=$launch.Extent.StartLineNumber
        Assert-PolicyTest ($line-gt1-and$lines[$line-2].Trim()-match'^Assert-TestNetworkLaunch\s') "Launch lacks immediate preflight: $($script.FullName):$line"
        ++$guardedLaunches
    }
}
Assert-PolicyTest ($guardedLaunches-ge10) 'Launch-guard inventory unexpectedly shrank.'
"PASS $guardedLaunches process launch sites have immediate policy preflight; all test scripts parse"
"Offline evidence directory $testRoot"
