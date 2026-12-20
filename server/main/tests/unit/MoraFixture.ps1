# Mora SQL fixture. Dot-sourcing declares functions; initialization uses the caller-owned disposable catalog.
# Main ddc4f1e, F5 Data37611a56b: rawtick copies, command worker, no audit/reply.
function Get-SessionMoraRawTick([ValidateSet('query-created','lowlevel-query','play-invalid','win-loss','five-wins')][string]$Profile){
    if($Profile-eq'lowlevel-query'){return [uint32]0}
    if($Profile-in@('win-loss','five-wins')){return [uint32]2415919532} #900001AC
    return [uint32]2412319232 #90000080 -3600000 =8FC91200
}
function Convert-SessionMoraSqlTick([uint32]$RawTick){return [BitConverter]::ToInt32([BitConverter]::GetBytes($RawTick),0)}
function Get-SessionMoraPlayer([ValidateSet('query-created','lowlevel-query','play-invalid','win-loss','five-wins')][string]$Profile,[switch]$Foreign){
    if($Foreign){return '9561|8642|0|MoraForeign|0|0|2|0|17|0|255|60|1|1|1|5|77|88|0|5|0|0|19488|7168|0|6|8|0|9'}
    $level=if($Profile-eq'lowlevel-query'){2}else{5};$hp=if($level-eq2){149}else{201};$mp=if($level-eq2){157}else{181}
    "9560|8641|0|MoraFixture|0|0|$level|0|0|0|0|60|1|1|1|5|$hp|$mp|17|7|0|0|19456|7168|0|4|7|0|0"
}
function Get-SessionMoraItems([ValidateSet('query-created','lowlevel-query','play-invalid','win-loss','five-wins')][string]$Profile,[switch]$Finished,[uint32]$RewardId=0){
    $amount=100;if($Finished){if($Profile-eq'win-loss'){$amount=300}elseif($Profile-eq'five-wins'){$amount=5100}}
    "8641|981000|31|0|136|$amount|0|0|197|0|0|0|0|0|0|0|0"
    '8642|981039|273|7|200|19|13|12|222|1|2|3|4|1|6|7|8'
    if($Finished-and$Profile-eq'five-wins'){
        if(!$RewardId-or$RewardId-in@(981000,981039)){throw 'Mora requires actual bound fresh reward IID'}
        "8641|$RewardId|274|0|0|1|0|0|0|0|0|0|0|0|0|0|0"
    }
}
function Get-SessionMoraEvents([ValidateSet('query-created','lowlevel-query','play-invalid','win-loss','five-wins')][string]$Profile,[switch]$Saved){
    '8642|0|-1';'8642|7|-2147483648'
    if($Saved-and$Profile-ne'lowlevel-query'){"8641|0|$(Convert-SessionMoraSqlTick (Get-SessionMoraRawTick $Profile))"}
}
function Get-SessionMoraSkills {'8642|17|4';'8642|62|7'}
function Get-SessionMoraFresh([string]$Database,[ValidateSet('query-created','lowlevel-query','play-invalid','win-loss','five-wins')][string]$Profile){
    if($Profile-ne'five-wins'){return [uint32]0}
    $rows=@(Invoke-SessionFixtureSql $Database @('-Q','SET NOCOUNT ON;SELECT IID FROM dbo.Item WHERE PID=8641 AND [Index]=274;'))
    if($rows.Count-ne1){throw 'Mora fresh reward query did not return exactly one row'}
    $value=[uint32]0
    if(![uint32]::TryParse($rows[0].Trim(),[ref]$value)-or!$value-or$value-in@(981000,981039)){throw 'Mora fresh reward query IID invalid'}
    return $value
}
function Get-SessionMoraLogs([ValidateSet('query-created','lowlevel-query','play-invalid','win-loss','five-wins')][string]$Profile,[uint32]$RewardId=0,[switch]$Sql){
    $rows=@()
    if($Profile-eq'win-loss'){$rows+='4|24|8641|0|981000|31|200|0|0'}
    if($Profile-eq'five-wins'){
        if(!$RewardId-or$RewardId-in@(981000,981039)){throw 'Missing bound Mora reward IID for audit'}
        $rows+='4|24|8641|0|981000|31|5000|0|0';$rows+="2|2|8641|0|$RewardId|274|1|0|0"
    }
    foreach($row in $rows){if($Sql){$row}else{'normal LOG_DB('+$row.Replace('|',',')+')'}}
}
function Get-SessionMoraExpected([ValidateSet('query-created','lowlevel-query','play-invalid','win-loss','five-wins')][string]$Profile,[uint32]$RewardId=0){
    $old=@(Get-SessionMoraItems $Profile);$final=@(Get-SessionMoraItems $Profile -Finished -RewardId $RewardId)
    $mutations=@()
    if($Profile-in@('win-loss','five-wins')){$mutations+="U|981000|$($old[0])|$($final[0])"}
    if($Profile-eq'five-wins'){$mutations+="I|$RewardId|<NULL>|$($final[2])"}
    [pscustomobject]@{Owner=(Get-SessionMoraPlayer $Profile);Foreign=(Get-SessionMoraPlayer $Profile -Foreign);InitialItems=$old;FinalItems=$final;
        Skills=@(Get-SessionMoraSkills);InitialEvents=@(Get-SessionMoraEvents $Profile);FinalEvents=@(Get-SessionMoraEvents $Profile -Saved);
        ItemMutations=$mutations;EventMutationCount=[int]($Profile-ne'lowlevel-query');RawTick=(Get-SessionMoraRawTick $Profile);
        SaveCount=1;AuthPairs=2;AuditRows=@(Get-SessionMoraLogs $Profile -RewardId $RewardId -Sql)}
}
function Get-SessionMoraRowExpression([string]$Alias,[ValidateSet('Player','Item','Event')][string]$Kind){
    $columns=if($Kind-eq'Player'){@('UID','PID','Admin','Name','Class','Specialty','Level','Contribute','Exp','GID','GRole','Strength','Health','Intelligence','Wisdom','Dexterity','CurHP','CurMP','PUPoint','SUPoint','Killed','Map','X','Y','Z','Face','Hair','RevivalId','Rage')}
        elseif($Kind-eq'Item'){@('PID','IID','Index','Prefix','Info','Num','MaxEnd','CurEnd','SetGem','XAttack','XMagic','XDefense','XHit','XDodge','Protect','Special','Scale')}else{@('PID','Type','nF1')}
    'CONCAT('+ (($columns|ForEach-Object{"$Alias.[$_]"})-join",'|',")+')'
}
function Initialize-SessionMora([string]$Database,[ValidateSet('query-created','lowlevel-query','play-invalid','win-loss','five-wins')][string]$Profile){
    $items=@(Get-SessionMoraItems $Profile|ForEach-Object{'('+ $_.Replace('|',',')+')'})-join','
    $level=if($Profile-eq'lowlevel-query'){2}else{5};$hp=if($level-eq2){149}else{201};$mp=if($level-eq2){157}else{181}
    Invoke-SessionFixtureSql $Database @('-Q',@"
SET NOCOUNT ON;SET XACT_ABORT ON;BEGIN TRANSACTION;
IF OBJECT_ID('dbo.Event','U') IS NULL
 CREATE TABLE dbo.Event(PID int NOT NULL,[Type] int NOT NULL,nF1 int NULL);
IF EXISTS(SELECT 1 FROM dbo.Player WHERE UID IN(9560,9561) OR PID IN(8641,8642) OR [Name] IN('MoraFixture','MoraForeign'))
 OR EXISTS(SELECT 1 FROM dbo.Item WHERE IID IN(981000,981039) OR PID IN(8641,8642))
 OR EXISTS(SELECT 1 FROM dbo.Skill WHERE PID IN(8641,8642)) OR EXISTS(SELECT 1 FROM dbo.Event WHERE PID IN(8641,8642))
 THROW 51000,'Mora identities collide.',1;
SET IDENTITY_INSERT dbo.Player ON;
INSERT dbo.Player(UID,PID,[Name],Class,Specialty,[Level],GRole,Strength,Health,Intelligence,Wisdom,Dexterity,CurHP,CurMP,PUPoint,SUPoint,[Map],X,Y,Z,Face,Hair,Exp,Rage)
VALUES(9560,8641,'MoraFixture',0,0,$level,0,60,1,1,1,5,$hp,$mp,17,7,0,19456,7168,0,4,7,0,0),
 (9561,8642,'MoraForeign',0,0,2,255,60,1,1,1,5,77,88,0,5,0,19488,7168,0,6,8,17,9);
SET IDENTITY_INSERT dbo.Player OFF;
INSERT dbo.Item(PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale) VALUES $items;
INSERT dbo.Skill(PID,[Index],[Level]) VALUES(8642,17,4),(8642,62,7);
INSERT dbo.Event(PID,[Type],nF1) VALUES(8642,0,-1),(8642,7,-2147483648);
SELECT * INTO dbo.MoraBaselinePlayer FROM dbo.Player;SELECT * INTO dbo.MoraBaselineItem FROM dbo.Item;
SELECT * INTO dbo.MoraBaselineSkill FROM dbo.Skill;SELECT * INTO dbo.MoraBaselineEvent FROM dbo.Event;
SELECT * INTO dbo.MoraBaselineQuest FROM dbo.Quest;SELECT * INTO dbo.MoraBaselineBuffRemain FROM dbo.BuffRemain;SELECT * INTO dbo.MoraBaselineMLM FROM dbo.MLM;
CREATE TABLE dbo.MoraSettings([Profile] varchar(20));INSERT dbo.MoraSettings VALUES('$Profile');
CREATE TABLE dbo.MoraPlayerAudit(AuditID int IDENTITY PRIMARY KEY,Kind char(1),PID int,FullSave bit,OldRow varchar(1024),NewRow varchar(1024));
CREATE TABLE dbo.MoraItemAudit(AuditID int IDENTITY PRIMARY KEY,Kind char(1),IID int,OldRow varchar(512),NewRow varchar(512));
CREATE TABLE dbo.MoraEventAudit(AuditID int IDENTITY PRIMARY KEY,Kind char(1),PID int,[Type] int,OldRow varchar(128),NewRow varchar(128));
CREATE TABLE dbo.MoraOtherAudit(AuditID int IDENTITY PRIMARY KEY,TableName varchar(16),InsertedRows int,DeletedRows int);
CREATE TABLE dbo.MoraLogAudit(AuditID int IDENTITY PRIMARY KEY,MainType int,LogType int,ID1 int,ID2 int,IID int,Val1 int,Val2 int,Val3 int,Val4 int);
COMMIT TRANSACTION;
"@)
    foreach($kind in @('Player','Item','Event')){
        $key=if($kind-eq'Item'){'IID'}else{'PID'}
        $old=Get-SessionMoraRowExpression d $kind;$new=Get-SessionMoraRowExpression i $kind
        $join=if($kind-eq'Event'){'i.PID=d.PID AND i.[Type]=d.[Type]'}else{"i.$key=d.$key"}
        $extraColumns=if($kind-eq'Player'){',FullSave'}elseif($kind-eq'Event'){',[Type]'}else{''}
        $extraValues=if($kind-eq'Player'){',@full'}elseif($kind-eq'Event'){',COALESCE(i.[Type],d.[Type])'}else{''}
        $declaration=if($kind-eq'Player'){'DECLARE @full bit=0;IF UPDATE([Level]) SET @full=1;'}else{''}
        Invoke-SessionFixtureSql $Database @('-Q',@"
CREATE TRIGGER dbo.AuditMora$kind ON dbo.[$kind] AFTER INSERT,UPDATE,DELETE AS
BEGIN SET NOCOUNT ON;$declaration
INSERT dbo.Mora${kind}Audit(Kind,$key$extraColumns,OldRow,NewRow)
SELECT CASE WHEN d.$key IS NULL THEN 'I' WHEN i.$key IS NULL THEN 'D' ELSE 'U' END,COALESCE(i.$key,d.$key)$extraValues,
 CASE WHEN d.$key IS NULL THEN NULL ELSE $old END,CASE WHEN i.$key IS NULL THEN NULL ELSE $new END
FROM inserted i FULL OUTER JOIN deleted d ON $join WHERE COALESCE(i.PID,d.PID) IN(8641,8642);END;
"@)
    }
    foreach($table in @('Skill','Quest','BuffRemain','MLM')){
        Invoke-SessionFixtureSql $Database @('-Q',"CREATE TRIGGER dbo.AuditMora$table ON dbo.[$table] AFTER INSERT,UPDATE,DELETE AS BEGIN SET NOCOUNT ON;INSERT dbo.MoraOtherAudit SELECT '$table',(SELECT COUNT(*) FROM inserted),(SELECT COUNT(*) FROM deleted) WHERE EXISTS(SELECT 1 FROM inserted WHERE PID IN(8641,8642)) OR EXISTS(SELECT 1 FROM deleted WHERE PID IN(8641,8642));END;")
    }
}
function Initialize-SessionMoraAuth([string]$Database){
    Invoke-SessionFixtureSql $Database @('-Q',"SET NOCOUNT ON;IF EXISTS(SELECT 1 FROM dbo.Login WHERE UID IN(9560,9561) OR ID IN('moraacct','moraforeign')) THROW 51000,'Mora Auth collision.',1;INSERT dbo.Login(UID,ID,PWD,Birth,[Type],ExpTime) VALUES(9560,'moraacct',0xFE1FFCB01F79,'19800101',8,0),(9561,'moraforeign',0xFE1FFCB01F79,'19800101',8,0);")
    Invoke-SessionFixtureSql $Database @('-Q',@'
CREATE TRIGGER dbo.AuditMoraLog ON dbo.Log AFTER INSERT AS
BEGIN SET NOCOUNT ON;INSERT dbo.MoraLogAudit(MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4)
SELECT MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4 FROM inserted
WHERE MainType<>8 AND(ID1 IN(8641,8642) OR ID2 IN(8641,8642) OR IID IN(981000,981039));END;
'@)
}
function Wait-SessionMoraEventCompletion([string]$Database,[ValidateSet('query-created','lowlevel-query','play-invalid','win-loss','five-wins')][string]$Profile,[int]$TimeoutMilliseconds=15000){
    if($Profile-eq'lowlevel-query'){
        # There is no producer command for an empty list. This check is NOT a
        # generic command completion fence; PID queues are drained separately.
        Invoke-SessionFixtureSql $Database @('-Q',"SET NOCOUNT ON;IF EXISTS(SELECT 1 FROM dbo.Event WHERE PID=8641) OR EXISTS(SELECT 1 FROM dbo.MoraEventAudit) THROW 51000,'Lowlevel query created/persisted an event.',1;")
        return
    }
    $tick=Convert-SessionMoraSqlTick (Get-SessionMoraRawTick $Profile)
    $watch=[Diagnostics.Stopwatch]::StartNew()
    do {
        # READ COMMITTED: visibility of this trigger row and Event value proves
        # this actual mutation committed. No NOLOCK or guessed sleep/fence.
        $rows=@(Invoke-SessionFixtureSql $Database @('-Q',"SET NOCOUNT ON;SELECT CASE WHEN (SELECT COUNT(*) FROM dbo.Event WHERE PID=8641 AND [Type]=0 AND nF1=$tick)=1 AND (SELECT COUNT(*) FROM dbo.Event WHERE PID=8641)=1 AND (SELECT COUNT(*) FROM dbo.MoraEventAudit)=1 AND EXISTS(SELECT 1 FROM dbo.MoraEventAudit WHERE Kind='I' AND PID=8641 AND [Type]=0 AND OldRow IS NULL AND NewRow='8641|0|$tick') THEN 1 ELSE 0 END;"))
        if(($rows-join'').Trim()-eq'1'){"PASS Mora Event-specific committed command mutation; rawtick $tick";return}
    }while($watch.ElapsedMilliseconds-lt$TimeoutMilliseconds)
    throw "Mora Data37 command completion not observed within bound; PID/Data1 fences cannot replace this Event observation"
}
function Assert-SessionMoraPhase([string]$Database,[ValidateSet('query-created','lowlevel-query','play-invalid','win-loss','five-wins')][string]$Profile,[ValidateSet('before-retirement','after-retirement')][string]$Phase,[uint32]$RewardId=0){
    $expected=Get-SessionMoraExpected $Profile -RewardId $RewardId
    $eventSaved=$Phase-eq'after-retirement';$saves=[int]$eventSaved
    $eventRows=if($eventSaved){$expected.FinalEvents}else{$expected.InitialEvents}
    $actualEvents=@(Invoke-SessionFixtureSql $Database @('-Q','SET NOCOUNT ON;SELECT PID,[Type],nF1 FROM dbo.Event WHERE PID IN(8641,8642);'))
    if((@($actualEvents|Sort-Object)-join[char]10)-cne(@($eventRows|Sort-Object)-join[char]10)){throw 'Mora full scoped Event multiset/rawtick differs'}
    $actualItems=@(Invoke-SessionFixtureSql $Database @('-Q','SET NOCOUNT ON;SELECT PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale FROM dbo.Item WHERE PID IN(8641,8642);'))
    if((@($actualItems|Sort-Object)-join[char]10)-cne(@($expected.FinalItems|Sort-Object)-join[char]10)){throw 'Mora full17 owned/foreign Item differs'}
    $player=Get-SessionMoraPlayer $Profile;$foreign=Get-SessionMoraPlayer $Profile -Foreign
    $actualPlayer=@(Invoke-SessionFixtureSql $Database @('-Q',('SET NOCOUNT ON;SELECT '+(Get-SessionMoraRowExpression p Player)+' FROM dbo.Player p WHERE PID IN(8641,8642);')))
    if((@($actualPlayer|Sort-Object)-join[char]10)-cne(@($player,$foreign|Sort-Object)-join[char]10)){throw 'Mora full29 unchanged Player differs'}
    $actualSkills=@(Invoke-SessionFixtureSql $Database @('-Q','SET NOCOUNT ON;SELECT PID,[Index],[Level] FROM dbo.Skill WHERE PID IN(8641,8642);'))
    if((@($actualSkills|Sort-Object)-join[char]10)-cne(@($expected.Skills|Sort-Object)-join[char]10)){throw 'Mora unchanged Skill multiset differs'}
    Invoke-SessionFixtureSql $Database @('-Q',"SET NOCOUNT ON;IF EXISTS(SELECT 1 FROM dbo.MoraOtherAudit) THROW 51000,'Mora modified Skill/Quest/Buff/MLM.',1;IF (SELECT COUNT(*) FROM dbo.MoraPlayerAudit)<>$saves OR EXISTS(SELECT 1 FROM dbo.MoraPlayerAudit WHERE Kind<>'U' OR PID<>8641 OR FullSave<>1 OR OldRow<>'$player' OR NewRow<>'$player') THROW 51000,'Mora fullsave count/fields differs.',1;")
    $eventCount=if($eventSaved){$expected.EventMutationCount}else{0}
    Invoke-SessionFixtureSql $Database @('-Q',"SET NOCOUNT ON;IF (SELECT COUNT(*) FROM dbo.MoraEventAudit)<>$eventCount THROW 51000,'Mora Event mutation count differs.',1;")
    $audit=@(Invoke-SessionFixtureSql $Database @('-Q',"SET NOCOUNT ON;SELECT Kind,IID,COALESCE(OldRow,'<NULL>'),COALESCE(NewRow,'<NULL>') FROM dbo.MoraItemAudit ORDER BY IID,AuditID;"))
    $ordered=@($expected.ItemMutations|Sort-Object{[uint32]$_.Split('|')[1]})
    if(($audit-join[char]10)-cne($ordered-join[char]10)){throw 'Mora exact per-IID mutations differ; no invented cross-IID order'}
    "PASS Mora $Phase full29/17/Event, exact mutations/save count, no Skill/buff/foreign effects"
}
function Assert-SessionMora([string]$Database,[string]$Label,[ValidateSet('query-created','lowlevel-query','play-invalid','win-loss','five-wins')][string]$Profile,[string]$Directory,[uint32]$RewardId=0){
    Wait-SessionMoraEventCompletion $Database $Profile
    Assert-SessionMoraPhase $Database $Profile 'after-retirement' -RewardId $RewardId
    foreach($table in @('Player','Item','Event','Skill','Quest','BuffRemain','MLM')){
        $rows=@(Invoke-SessionFixtureSql $Database @('-Q',"SET NOCOUNT ON;SELECT * FROM dbo.[$table] WHERE PID IN(8641,8642);"))
        [IO.File]::WriteAllLines((Join-Path $Directory "mora-$Profile-$Label-$table.txt"),[string[]]$rows,[Text.UTF8Encoding]::new($false))
    }
    foreach($table in @('Player','Item','Event')){
        $rows=@(Invoke-SessionFixtureSql $Database @('-Q',"SET NOCOUNT ON;SELECT * FROM dbo.Mora${table}Audit ORDER BY AuditID;"))
        [IO.File]::WriteAllLines((Join-Path $Directory "mora-$Profile-$Label-$table-audit.txt"),[string[]]$rows,[Text.UTF8Encoding]::new($false))
    }
    # Only own dedicated rows reset after strict acceptance; cumulative Log is
    # retained. No global or foreign table is rewritten by this reset.
    Invoke-SessionFixtureSql $Database @('-Q',@'
SET NOCOUNT ON;SET XACT_ABORT ON;BEGIN TRANSACTION;
DELETE dbo.Event WHERE PID=8641;DELETE dbo.Item WHERE PID=8641;
INSERT dbo.Item SELECT * FROM dbo.MoraBaselineItem WHERE PID=8641;
DELETE dbo.MoraPlayerAudit;DELETE dbo.MoraItemAudit;DELETE dbo.MoraEventAudit;DELETE dbo.MoraOtherAudit;
COMMIT TRANSACTION;
'@)
    "PASS $Label Mora one entered fullsave/Auth2, raw event command, actual reload; dedicated rows reset"
}
function Assert-SessionMoraSqlLogs([string]$Database,[ValidateSet('query-created','lowlevel-query','play-invalid','win-loss','five-wins')][string]$Profile,[uint32[]]$RewardIds){
    $expected=@();foreach($reward in $RewardIds){$expected+=@(Get-SessionMoraLogs $Profile -RewardId $reward -Sql)}
    $audit=@(Invoke-SessionFixtureSql $Database @('-Q','SET NOCOUNT ON;SELECT MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4 FROM dbo.MoraLogAudit;'))
    $all=@(Invoke-SessionFixtureSql $Database @('-Q','SET NOCOUNT ON;SELECT MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4 FROM dbo.Log WHERE MainType<>8 AND(ID1 IN(8641,8642) OR ID2 IN(8641,8642) OR IID IN(981000,981039));'))
    if((@($audit|Sort-Object)-join[char]10)-cne(@($expected|Sort-Object)-join[char]10)-or
        (@($all|Sort-Object)-join[char]10)-cne(@($expected|Sort-Object)-join[char]10)){throw 'Mora full cumulative nine-field SQL audits differ'}
    'PASS Mora cumulative24 money/2 item audits, no Event37 audit invented'
}
function Assert-SessionMoraGlobalBaseline([string]$Database,[string]$Label){
    # Call after the unchanged generic session reset: zero row exclusions.
    foreach($table in @('Player','Item','Quest','BuffRemain','MLM')){
        Invoke-SessionFixtureSql $Database @('-Q',"SET NOCOUNT ON;IF EXISTS(SELECT * FROM dbo.[$table] EXCEPT SELECT * FROM dbo.MoraBaseline$table) OR EXISTS(SELECT * FROM dbo.MoraBaseline$table EXCEPT SELECT * FROM dbo.[$table]) OR (SELECT COUNT_BIG(*) FROM dbo.[$table])<>(SELECT COUNT_BIG(*) FROM dbo.MoraBaseline$table) THROW 51000,'Mora global $table differs.',1;")
    }
    foreach($table in @('Skill','Event')){
        $columns=if($table-eq'Skill'){'PID,[Index],[Level]'}else{'PID,[Type],nF1'}
        Invoke-SessionFixtureSql $Database @('-Q',"SET NOCOUNT ON;IF EXISTS(SELECT $columns,COUNT_BIG(*) FROM dbo.[$table] GROUP BY $columns EXCEPT SELECT $columns,COUNT_BIG(*) FROM dbo.MoraBaseline$table GROUP BY $columns) OR EXISTS(SELECT $columns,COUNT_BIG(*) FROM dbo.MoraBaseline$table GROUP BY $columns EXCEPT SELECT $columns,COUNT_BIG(*) FROM dbo.[$table] GROUP BY $columns) THROW 51000,'Mora global $table multiset differs.',1;")
    }
    "PASS $Label Mora complete global Player29/Item17/Skill/Event/Quest/Buff/MLM baseline"
}
function Assert-SessionMoraLogs([string]$Directory,[ValidateSet('query-created','lowlevel-query','play-invalid','win-loss','five-wins')][string]$Profile,[uint32[]]$RewardIds){
    $expected=@();foreach($reward in $RewardIds){$expected+=@(Get-SessionMoraLogs $Profile -RewardId $reward)}
    $actual=@(Get-LogContents $Directory|Where-Object{$_-cmatch'^(normal|error) LOG_DB\('}|Where-Object{
        $_-match'LOG_DB\([^,]+,[^,]+,(8641|8642),' -or $_-match'LOG_DB\([^,]+,[^,]+,[^,]+,(8641|8642),' -or $_-match',(981000|981039),'
    })
    if((@($actual|Sort-Object)-join[char]10)-cne(@($expected|Sort-Object)-join[char]10)){throw 'Mora exact scoped text audits differ'}
    'PASS Mora text money/item audits and no invented Event37 audit'
}
function Write-SessionMoraFailure([string]$Database,[string]$Directory,[string]$Label){
    foreach($table in @('Player','Item','Skill','Event','Quest','BuffRemain','MLM','MoraPlayerAudit','MoraItemAudit','MoraEventAudit','MoraOtherAudit','MoraLogAudit')){
        $rows=@(Invoke-SessionFixtureSql $Database @('-Q',"SET NOCOUNT ON;IF OBJECT_ID('dbo.$table') IS NOT NULL SELECT * FROM dbo.[$table];"))
        [IO.File]::WriteAllLines((Join-Path $Directory "mora-failure-$Label-$table.txt"),[string[]]$rows,[Text.UTF8Encoding]::new($false))
    }
}
