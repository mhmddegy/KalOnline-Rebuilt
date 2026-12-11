# Offline fixture contract validation: no database, executable, listener or firewall operation.
$ErrorActionPreference='Stop'
. (Join-Path $PSScriptRoot 'ItemOperation57Fixture.ps1')
function Assert-Item57Fixture([bool]$Value,[string]$Message){if(!$Value){throw $Message}}
$baseline=@(Get-SessionItemOperation57Baseline)
Assert-Item57Fixture ($baseline.Count-eq18) 'Expected17 owned item rows and one foreign row.'
Assert-Item57Fixture (@($baseline|ForEach-Object {$_.Split('|')[1]}|Sort-Object -Unique).Count-eq18) 'Repeated baseline IID.'
Assert-Item57Fixture (@($baseline|Where-Object {$_.Split('|').Count-ne17}).Count-eq0) 'Item row is not full17 fields.'
$state=Get-SessionItemOperation57ExpectedState
Assert-Item57Fixture ($state.Items.Count-eq15-and$state.Audit.Count-eq24) 'Final rows or audit count differs.'
$finalIds=@($state.Items.Keys|Sort-Object)-join','
Assert-Item57Fixture ($finalIds-ceq'6401,6402,6404,6406,6407,6408,6410,6411,6412,6413,6414,6415,6416,6417,6429') 'Final ownership differs.'
Assert-Item57Fixture (($state.Items[6407]-join'|')-ceq'8261|6407|60281|0|0|1|5|0|145|1|2|3|4|1|6|7|8') 'Runtime unlink was projected as a SQL deletion.'
Assert-Item57Fixture (($state.Items[6429]-join'|')-ceq'8262|6429|60281|0|136|1|5|1|145|1|2|3|4|1|6|7|8') 'Foreign rich metadata changed.'
$literal=@(
 '9|23|8261|0|6401|4|0|0|0','4|21|8261|0|6400|60280|-1|0|0',
 '9|23|8261|0|6401|5|0|0|0','1|21|8261|0|6400|60280|1|50432|0',
 '9|23|8261|0|6408|1|0|0|0','4|21|8261|0|6403|60283|-1|0|0',
 '9|23|8261|0|6408|2|0|0|0','1|21|8261|0|6403|60283|1|50432|0',
 '9|23|8261|0|6410|5|0|0|0','4|21|8261|0|6409|60280|-1|0|0',
 '9|23|8261|0|6411|5|0|0|0','4|21|8261|0|6409|60280|-1|0|0',
 '9|23|8261|0|6412|5|0|0|0','4|21|8261|0|6409|60280|-1|0|0',
 '9|23|8261|0|6413|5|0|0|0','4|21|8261|0|6409|60280|-1|0|0',
 '9|23|8261|0|6414|5|0|0|0','4|21|8261|0|6409|60280|-1|0|0',
 '9|23|8261|0|6415|5|0|0|0','4|21|8261|0|6409|60280|-1|0|0',
 '9|23|8261|0|6416|5|0|0|0','4|21|8261|0|6409|60280|-1|0|0',
 '9|23|8261|0|6417|5|0|0|0','1|21|8261|0|6409|60280|1|50688|0')
$logs=@(Get-SessionItemOperation57Logs 1 -Sql)
Assert-Item57Fixture (($logs-join"`n")-ceq($literal-join"`n")) 'Literal24 nine-field repair/debit/deletion records differ.'
'PASS offline authored rows and literal24 repair audit records'

# Supply readback rows directly; every SQL call is captured, never executed.
$script:capturedSql=[Collections.Generic.List[string]]::new()
$script:readback=[Collections.Generic.List[string]]::new()
foreach($iid in @($state.Items.Keys|Sort-Object)){$script:readback.Add($state.Items[$iid]-join'|')}
$script:readback.AddRange([string[]]@($state.Audit|Sort-Object Iid,Ordinal|Select-Object -ExpandProperty Row))
$script:readback.Add('8261|0');$script:readback.Add('0')
function Invoke-SessionFixtureSql([string]$Database,[string[]]$Operation){
    Assert-Item57Fixture ($Database-ceq'OfflineOnly') 'Offline mock received unexpected database.'
    $script:capturedSql.Add($Operation[1])
    if($Operation[1].Contains("SELECT Kind,COALESCE(OldRow,''),COALESCE(NewRow,'')")){$script:readback.ToArray()}
}
Initialize-SessionItemOperation57 'OfflineOnly'
Initialize-SessionItemOperation57Auth 'OfflineOnly'
Assert-Item57Fixture ($script:capturedSql.Count-eq4) 'Seed or trigger batch is missing.'
$script:capturedSql.Clear()
$null=Assert-SessionItemOperation57 'OfflineOnly' 'offline'
Assert-Item57Fixture ($script:capturedSql.Count-eq2-and$script:capturedSql[1].Contains('BEGIN TRANSACTION')) 'Successful readback did not request transactional reset.'
$savedForeign=$script:readback[14]
$script:readback[14]=$savedForeign.Replace('|145|','|146|')
$script:capturedSql.Clear();$rejected=$false
try{$null=Assert-SessionItemOperation57 'OfflineOnly' 'corrupt-foreign'}catch{$rejected=$_.Exception.Message-like'*foreign preservation differ*'}
Assert-Item57Fixture ($rejected-and$script:capturedSql.Count-eq1) 'Corrupted foreign metadata was accepted or reset before rejection.'
'PASS offline readback rejects foreign corruption before reset; SQL was mocked'

$tokens=$null;$errors=$null
$runner=[Management.Automation.Language.Parser]::ParseFile((Join-Path $PSScriptRoot 'Invoke-DataSessionTests.ps1'),[ref]$tokens,[ref]$errors)
Assert-Item57Fixture (!$errors.Count) 'Data runner parser error.'
foreach($name in @('Run-SessionHarness','Assert-SessionAuthAudit')){
    $definition=$runner.Find({param($node) $node-is[Management.Automation.Language.FunctionDefinitionAst]-and$node.Name-eq$name},$true)
    $calls=@($runner.FindAll({param($node) $node-is[Management.Automation.Language.CommandAst]-and$node.GetCommandName()-eq$name},$true))
    Assert-Item57Fixture ($calls.Count-eq1) "Unexpected $name call inventory."
    Assert-Item57Fixture ($definition.Parameters.Count-eq$calls[0].CommandElements.Count-1) "$name positional argument mismatch."
}
'PASS item57 runner parameter/call inventories parse and match'
