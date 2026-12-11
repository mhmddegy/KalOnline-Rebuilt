# Four independent neutral SQL catalogs. Import defines functions only.
# Primary: docs/reverse/skill-reset-data-prerequisites/CONTRACT.md.
function Get-SessionSkillResetSteps([ValidateSet('bulk','fallback','cascade','baseline4')][string]$Profile){
    if($Profile-eq'cascade'){@('13|4|0|9','7|3|0|12','3|2|0|14')}
    elseif($Profile-eq'baseline4'){'4|3|1|7'}else{'0|3|0|8'}
}
function Get-SessionSkillResetPlayer([ValidateSet('bulk','fallback','cascade','baseline4')][string]$Profile,[switch]$Finished,[switch]$Foreign){
    if($Foreign){return '9501|8582|0|SkillForeign|0|0|2|0|17|0|255|60|1|1|1|5|77|88|0|5|0|0|19488|7168|0|6|8|0|9'}
    $points=if(!$Finished){5}elseif($Profile-eq'cascade'){14}elseif($Profile-eq'baseline4'){7}else{8}
    "9500|8581|0|SkillResetA|0|0|2|0|0|0|0|60|1|1|1|5|149|157|17|$points|0|0|19456|7168|0|4|7|0|0"
}
function Get-SessionSkillResetItems([ValidateSet('bulk','fallback','cascade','baseline4')][string]$Profile,[switch]$Finished){
    $index=if($Profile-eq'bulk'){661}elseif($Profile-eq'fallback'){502}else{362}
    $quantity=if($Profile-eq'fallback'){1}else{2};if($Finished){--$quantity}
    if($quantity){"8581|970200|$index|0|136|$quantity|0|0|197|0|0|0|0|0|0|0|0"}
    '8582|970239|362|7|200|19|13|12|222|1|2|3|4|1|6|7|8'
}
function Get-SessionSkillResetSkills([ValidateSet('bulk','fallback','cascade','baseline4')][string]$Profile,[switch]$Finished){
    if($Profile-eq'cascade'){if(!$Finished){'8581|3|2';'8581|7|3';'8581|13|4'}}
    elseif($Profile-eq'baseline4'){"8581|4|$(if($Finished){1}else{3})"}
    else{if(!$Finished){'8581|0|3'};'8581|1|2'}
    '8582|17|4';'8582|62|7'
}
function Get-SessionSkillResetExpected([ValidateSet('bulk','fallback','cascade','baseline4')][string]$Profile){
    $initialPlayer=Get-SessionSkillResetPlayer $Profile;$finalPlayer=Get-SessionSkillResetPlayer $Profile -Finished
    $items=@(Get-SessionSkillResetItems $Profile);$finalItems=@(Get-SessionSkillResetItems $Profile -Finished)
    $oldItem=$items|Where-Object{$_.StartsWith('8581|')};$newItem=$finalItems|Where-Object{$_.StartsWith('8581|')}
    $itemMutation=if($newItem){"U|970200|$oldItem|$newItem"}else{"D|970200|$oldItem|<NULL>"}
    $events=[Collections.Generic.List[string]]::new();$oldPlayer=$initialPlayer
    foreach($step in @(Get-SessionSkillResetSteps $Profile)){
        $parts=$step.Split('|');$index=$parts[0];$oldRank=$parts[1];$newRank=$parts[2];$points=$parts[3]
        $kind=if($newRank-eq'0'){'D'}else{'U'};$newSkill=if($newRank-eq'0'){'<NULL>'}else{"8581|$index|$newRank"}
        $events.Add("K|8581|$kind|8581|$index|$oldRank|$newSkill")
        $events.Add("L|8581|0|30|8581|0|0|$index|$newRank|0|0")
        $fields=$oldPlayer.Split('|');$fields[19]=$points;$newPlayer=$fields-join'|'
        $events.Add("P|8581|0|$oldPlayer|$newPlayer")
        $events.Add("L|8581|0|18|8581|0|0|24|$points|0|0")
        $oldPlayer=$newPlayer
    }
    # IID/PID workers differ: source is exact, without an invented global
    # position relative to the owner22 Skill/audit/SU/audit chain.
    [pscustomobject]@{BaselineItems=$items;FinalItems=$finalItems;BaselineSkills=@(Get-SessionSkillResetSkills $Profile);FinalSkills=@(Get-SessionSkillResetSkills $Profile -Finished);
        ItemMutations=@($itemMutation);EventsBefore=$events.ToArray();EventsFinal=@($events.ToArray())+@("P|8581|1|$finalPlayer|$finalPlayer");
        FinalOwner=$finalPlayer;Foreign=(Get-SessionSkillResetPlayer $Profile -Foreign);ResetCount=@(Get-SessionSkillResetSteps $Profile).Count;SaveCount=1;AuthPairs=2}
}
function Get-SessionSkillResetLogs([ValidateSet('bulk','fallback','cascade','baseline4')][string]$Profile,[int]$Passes=1,[switch]$Sql,[switch]$SourceOnly,[switch]$ResetOnly){
    for($pass=0;$pass-lt$Passes;++$pass){
        # F5 UpdateItemNum 414246..41424A skips reason9 audits; full DB3 deletion still logs.
        if(!$ResetOnly-and$Profile-eq'fallback'){
            $row='1|9|8581|0|970200|502|1|50432|0'
            if($Sql){$row}else{'normal LOG_DB('+$row.Replace('|',',')+')'}
        }
        if(!$SourceOnly){foreach($step in @(Get-SessionSkillResetSteps $Profile)){
            $parts=$step.Split('|');foreach($row in @("0|30|8581|0|0|$($parts[0])|$($parts[2])|0|0","0|18|8581|0|0|24|$($parts[3])|0|0")){
                if($Sql){$row}else{'normal LOG_DB('+$row.Replace('|',',')+')'}
            }
        }}
    }
}
function Get-SessionSkillResetRowExpression([string]$Alias,[ValidateSet('Player','Item','Skill')][string]$Kind){
    $columns=if($Kind-eq'Player'){@('UID','PID','Admin','Name','Class','Specialty','Level','Contribute','Exp','GID','GRole','Strength','Health','Intelligence','Wisdom','Dexterity','CurHP','CurMP','PUPoint','SUPoint','Killed','Map','X','Y','Z','Face','Hair','RevivalId','Rage')}
        elseif($Kind-eq'Item'){@('PID','IID','Index','Prefix','Info','Num','MaxEnd','CurEnd','SetGem','XAttack','XMagic','XDefense','XHit','XDodge','Protect','Special','Scale')}else{@('PID','Index','Level')}
    'CONCAT('+ (($columns|ForEach-Object{"$Alias.[$_]"})-join",'|',")+')'
}
function Initialize-SessionSkillReset([string]$Database,[ValidateSet('bulk','fallback','cascade','baseline4')][string]$Profile){
    $items=@(Get-SessionSkillResetItems $Profile|ForEach-Object{'('+ $_.Replace('|',',')+')'})-join','
    $skills=@(Get-SessionSkillResetSkills $Profile|ForEach-Object{'('+ $_.Replace('|',',')+')'})-join','
    $finalPoints=(Get-SessionSkillResetPlayer $Profile -Finished).Split('|')[19]
    Invoke-SessionFixtureSql $Database @('-Q',@"
SET NOCOUNT ON;SET XACT_ABORT ON;BEGIN TRANSACTION;
IF EXISTS(SELECT 1 FROM dbo.Player WHERE UID IN(9500,9501) OR PID IN(8581,8582) OR [Name] IN('SkillResetA','SkillForeign'))
 OR EXISTS(SELECT 1 FROM dbo.Item WHERE IID IN(970200,970239) OR PID IN(8581,8582))
 OR EXISTS(SELECT 1 FROM dbo.Skill WHERE PID IN(8581,8582))
 THROW 51000,'Skill reset fixture identities collide.',1;
SET IDENTITY_INSERT dbo.Player ON;
INSERT dbo.Player(UID,PID,[Name],Class,Specialty,[Level],GRole,Strength,Health,Intelligence,Wisdom,Dexterity,CurHP,CurMP,PUPoint,SUPoint,[Map],X,Y,Z,Face,Hair,Exp,Rage)
VALUES(9500,8581,'SkillResetA',0,0,2,0,60,1,1,1,5,149,157,17,5,0,19456,7168,0,4,7,0,0),
 (9501,8582,'SkillForeign',0,0,2,255,60,1,1,1,5,77,88,0,5,0,19488,7168,0,6,8,17,9);
SET IDENTITY_INSERT dbo.Player OFF;
INSERT dbo.Item(PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale) VALUES $items;
INSERT dbo.Skill(PID,[Index],[Level]) VALUES $skills;
SELECT * INTO dbo.SkillResetBaselinePlayer FROM dbo.Player;SELECT * INTO dbo.SkillResetExpectedPlayer FROM dbo.Player;
UPDATE dbo.SkillResetExpectedPlayer SET SUPoint=$finalPoints WHERE PID=8581;
SELECT * INTO dbo.SkillResetBaselineItem FROM dbo.Item;SELECT * INTO dbo.SkillResetExpectedItem FROM dbo.Item;
IF '$Profile'='fallback' DELETE dbo.SkillResetExpectedItem WHERE IID=970200;
ELSE UPDATE dbo.SkillResetExpectedItem SET Num=1 WHERE IID=970200;
SELECT * INTO dbo.SkillResetBaselineSkill FROM dbo.Skill;SELECT * INTO dbo.SkillResetExpectedSkill FROM dbo.Skill;
IF '$Profile' IN('bulk','fallback') DELETE dbo.SkillResetExpectedSkill WHERE PID=8581 AND [Index]=0;
IF '$Profile'='cascade' DELETE dbo.SkillResetExpectedSkill WHERE PID=8581 AND [Index] IN(3,7,13);
IF '$Profile'='baseline4' UPDATE dbo.SkillResetExpectedSkill SET [Level]=1 WHERE PID=8581 AND [Index]=4;
SELECT * INTO dbo.SkillResetBaselineQuest FROM dbo.Quest;SELECT * INTO dbo.SkillResetBaselineBuffRemain FROM dbo.BuffRemain;SELECT * INTO dbo.SkillResetBaselineMLM FROM dbo.MLM;
CREATE TABLE dbo.SkillResetSettings([Profile] varchar(16));INSERT dbo.SkillResetSettings VALUES('$Profile');
CREATE TABLE dbo.SkillResetEvents(AuditID int IDENTITY PRIMARY KEY,Kind char(1),PID int,Detail varchar(4096));
CREATE TABLE dbo.SkillResetItemAudit(AuditID int IDENTITY PRIMARY KEY,Kind char(1),IID int,OldRow varchar(512),NewRow varchar(512));
CREATE TABLE dbo.SkillResetOtherAudit(AuditID int IDENTITY PRIMARY KEY,TableName varchar(16),InsertedRows int,DeletedRows int);
CREATE TABLE dbo.SkillResetLogAudit(AuditID int IDENTITY PRIMARY KEY,MainType int,LogType int,ID1 int,ID2 int,IID int,Val1 int,Val2 int,Val3 int,Val4 int);
COMMIT TRANSACTION;
"@)
    $oldPlayer=Get-SessionSkillResetRowExpression d Player;$newPlayer=Get-SessionSkillResetRowExpression i Player
    Invoke-SessionFixtureSql $Database @('-Q',@"
CREATE TRIGGER dbo.AuditSkillResetPlayer ON dbo.Player AFTER INSERT,UPDATE,DELETE AS
BEGIN SET NOCOUNT ON;DECLARE @full bit=0;IF UPDATE([Level]) SET @full=1;
 INSERT dbo.SkillResetEvents(Kind,PID,Detail) SELECT 'P',COALESCE(i.PID,d.PID),CONCAT(@full,'|',CASE WHEN d.PID IS NULL THEN '<NULL>' ELSE $oldPlayer END,'|',CASE WHEN i.PID IS NULL THEN '<NULL>' ELSE $newPlayer END)
 FROM inserted i FULL OUTER JOIN deleted d ON i.PID=d.PID WHERE COALESCE(i.PID,d.PID) IN(8581,8582);END;
"@)
    $oldSkill=Get-SessionSkillResetRowExpression d Skill;$newSkill=Get-SessionSkillResetRowExpression i Skill
    Invoke-SessionFixtureSql $Database @('-Q',@"
CREATE TRIGGER dbo.AuditSkillResetSkill ON dbo.Skill AFTER INSERT,UPDATE,DELETE AS
BEGIN SET NOCOUNT ON;INSERT dbo.SkillResetEvents(Kind,PID,Detail)
 SELECT 'K',COALESCE(i.PID,d.PID),CONCAT(CASE WHEN d.PID IS NULL THEN 'I' WHEN i.PID IS NULL THEN 'D' ELSE 'U' END,'|',CASE WHEN d.PID IS NULL THEN '<NULL>' ELSE $oldSkill END,'|',CASE WHEN i.PID IS NULL THEN '<NULL>' ELSE $newSkill END)
 FROM inserted i FULL OUTER JOIN deleted d ON i.PID=d.PID AND i.[Index]=d.[Index] WHERE COALESCE(i.PID,d.PID) IN(8581,8582);END;
"@)
    $oldItem=Get-SessionSkillResetRowExpression d Item;$newItem=Get-SessionSkillResetRowExpression i Item
    Invoke-SessionFixtureSql $Database @('-Q',@"
CREATE TRIGGER dbo.AuditSkillResetItem ON dbo.Item AFTER INSERT,UPDATE,DELETE AS
BEGIN SET NOCOUNT ON;INSERT dbo.SkillResetItemAudit(Kind,IID,OldRow,NewRow)
 SELECT CASE WHEN d.IID IS NULL THEN 'I' WHEN i.IID IS NULL THEN 'D' ELSE 'U' END,COALESCE(i.IID,d.IID),
 CASE WHEN d.IID IS NULL THEN NULL ELSE $oldItem END,CASE WHEN i.IID IS NULL THEN NULL ELSE $newItem END
 FROM inserted i FULL OUTER JOIN deleted d ON i.IID=d.IID WHERE COALESCE(i.IID,d.IID) IN(970200,970239) OR i.PID IN(8581,8582) OR d.PID IN(8581,8582);END;
"@)
    foreach($table in @('Quest','BuffRemain','MLM')){
        Invoke-SessionFixtureSql $Database @('-Q',"CREATE TRIGGER dbo.AuditSkillReset$table ON dbo.[$table] AFTER INSERT,UPDATE,DELETE AS BEGIN SET NOCOUNT ON;INSERT dbo.SkillResetOtherAudit SELECT '$table',(SELECT COUNT(*) FROM inserted),(SELECT COUNT(*) FROM deleted) WHERE EXISTS(SELECT 1 FROM inserted WHERE PID IN(8581,8582)) OR EXISTS(SELECT 1 FROM deleted WHERE PID IN(8581,8582));END;")
    }
}
function Initialize-SessionSkillResetAuth([string]$Database){
    Invoke-SessionFixtureSql $Database @('-Q',"SET NOCOUNT ON;IF EXISTS(SELECT 1 FROM dbo.Login WHERE UID IN(9500,9501) OR ID='skillreset') THROW 51000,'Skill reset Auth identity collision.',1;INSERT dbo.Login(UID,ID,PWD,Birth,[Type],ExpTime) VALUES(9500,'skillreset',0xFE1FFCB01F79,'19800101',8,0);")
    Invoke-SessionFixtureSql $Database @('-Q',@'
CREATE TRIGGER dbo.AuditSkillResetLog ON dbo.Log AFTER INSERT AS
BEGIN SET NOCOUNT ON;
 INSERT dbo.SkillResetLogAudit(MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4)
 SELECT MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4 FROM inserted WHERE MainType<>8 AND(ID1 IN(8581,8582) OR ID2 IN(8581,8582) OR IID IN(970200,970239));
 INSERT dbo.SkillResetEvents(Kind,PID,Detail)
 SELECT 'L',ID1,CONCAT(MainType,'|',LogType,'|',ID1,'|',ID2,'|',IID,'|',Val1,'|',Val2,'|',Val3,'|',Val4)
 FROM inserted WHERE MainType=0 AND LogType IN(18,30) AND ID1 IN(8581,8582);END;
'@)
}
function Write-SessionSkillResetFailure([string]$Database,[string]$Directory,[string]$Label){
    $query=@'
SET NOCOUNT ON;
SELECT 'Player',* FROM dbo.Player ORDER BY PID;SELECT 'ExpectedPlayer',* FROM dbo.SkillResetExpectedPlayer ORDER BY PID;
SELECT 'Item',* FROM dbo.Item ORDER BY IID;SELECT 'ExpectedItem',* FROM dbo.SkillResetExpectedItem ORDER BY IID;
SELECT 'Skill',* FROM dbo.Skill ORDER BY PID,[Index];SELECT 'ExpectedSkill',* FROM dbo.SkillResetExpectedSkill ORDER BY PID,[Index];
SELECT 'Events',* FROM dbo.SkillResetEvents ORDER BY AuditID;SELECT 'ItemAudit',* FROM dbo.SkillResetItemAudit ORDER BY AuditID;
SELECT 'OtherAudit',* FROM dbo.SkillResetOtherAudit ORDER BY AuditID;SELECT 'LogAudit',* FROM dbo.SkillResetLogAudit ORDER BY AuditID;
SELECT 'Log',MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4 FROM dbo.Log WHERE MainType<>8 AND(ID1 IN(8581,8582) OR ID2 IN(8581,8582) OR IID IN(970200,970239));
SELECT 'Quest',* FROM dbo.Quest WHERE PID IN(8581,8582);SELECT 'Buff',* FROM dbo.BuffRemain WHERE PID IN(8581,8582);SELECT 'MLM',* FROM dbo.MLM WHERE PID IN(8581,8582);
'@
    [IO.File]::WriteAllText((Join-Path $Directory 'skill-reset-failure-query.sql'),$query,[Text.UTF8Encoding]::new($false))
    try{$rows=@(Invoke-SessionFixtureSql $Database @('-Q',$query));[IO.File]::WriteAllLines((Join-Path $Directory "skill-reset-$Label-failure-sql.txt"),[string[]]$rows,[Text.UTF8Encoding]::new($false))}
    catch{[IO.File]::WriteAllText((Join-Path $Directory "skill-reset-$Label-failure-sql-error.txt"),"$Label : $_",[Text.UTF8Encoding]::new($false))}
}
function Assert-SessionSkillReset([string]$Database,[string]$Label,[ValidateSet('bulk','fallback','cascade','baseline4')][string]$Profile,[string]$Directory){
    $expected=Get-SessionSkillResetExpected $Profile
    Invoke-SessionFixtureSql $Database @('-Q',@"
SET NOCOUNT ON;
IF (SELECT [Profile] FROM dbo.SkillResetSettings)<>'$Profile' THROW 51000,'Skill reset profile differs.',1;
IF EXISTS(SELECT * FROM dbo.Player WHERE PID<>4321 EXCEPT SELECT * FROM dbo.SkillResetExpectedPlayer WHERE PID<>4321) OR EXISTS(SELECT * FROM dbo.SkillResetExpectedPlayer WHERE PID<>4321 EXCEPT SELECT * FROM dbo.Player WHERE PID<>4321) THROW 51000,'Skill reset full29/global Player differs.',1;
IF EXISTS(SELECT * FROM dbo.Item WHERE IID NOT IN(4661,4662,4917) EXCEPT SELECT * FROM dbo.SkillResetExpectedItem WHERE IID NOT IN(4661,4662,4917)) OR EXISTS(SELECT * FROM dbo.SkillResetExpectedItem WHERE IID NOT IN(4661,4662,4917) EXCEPT SELECT * FROM dbo.Item WHERE IID NOT IN(4661,4662,4917)) THROW 51000,'Skill reset full17/global Item differs.',1;
IF EXISTS(SELECT PID,[Index],[Level],COUNT_BIG(*) n FROM dbo.Skill GROUP BY PID,[Index],[Level] EXCEPT SELECT PID,[Index],[Level],COUNT_BIG(*) FROM dbo.SkillResetExpectedSkill GROUP BY PID,[Index],[Level]) OR EXISTS(SELECT PID,[Index],[Level],COUNT_BIG(*) FROM dbo.SkillResetExpectedSkill GROUP BY PID,[Index],[Level] EXCEPT SELECT PID,[Index],[Level],COUNT_BIG(*) FROM dbo.Skill GROUP BY PID,[Index],[Level]) THROW 51000,'Skill reset exact Skill multiset differs; zero must delete, baseline1 must update.',1;
IF EXISTS(SELECT 1 FROM dbo.SkillResetOtherAudit) THROW 51000,'Skill reset changed Quest/Buff/MLM.',1;
"@)
    $events=@(Invoke-SessionFixtureSql $Database @('-Q',"SET NOCOUNT ON;SELECT Kind,PID,Detail FROM dbo.SkillResetEvents ORDER BY AuditID;"))
    $items=@(Invoke-SessionFixtureSql $Database @('-Q',"SET NOCOUNT ON;SELECT Kind,IID,COALESCE(OldRow,'<NULL>'),COALESCE(NewRow,'<NULL>') FROM dbo.SkillResetItemAudit ORDER BY IID,AuditID;"))
    [IO.File]::WriteAllLines((Join-Path $Directory "skill-reset-$Profile-$Label-events.txt"),[string[]]$events,[Text.UTF8Encoding]::new($false))
    [IO.File]::WriteAllLines((Join-Path $Directory "skill-reset-$Profile-$Label-items.txt"),[string[]]$items,[Text.UTF8Encoding]::new($false))
    if(($events-join[char]10)-cne($expected.EventsFinal-join[char]10)){throw "$Label exact owner Skill/audit30/SU/audit18 and one full29 save differs"}
    if(($items-join[char]10)-cne($expected.ItemMutations-join[char]10)){throw "$Label exact full17 source old/new or foreign mutation differs"}
    # Reset dedicated actor only after acceptance. LogAudit remains cumulative.
    Invoke-SessionFixtureSql $Database @('-Q',@'
SET NOCOUNT ON;SET XACT_ABORT ON;BEGIN TRANSACTION;
DELETE dbo.Item WHERE PID=8581 OR IID=970200;INSERT dbo.Item SELECT * FROM dbo.SkillResetBaselineItem WHERE PID=8581;
DELETE dbo.Skill WHERE PID=8581;INSERT dbo.Skill SELECT * FROM dbo.SkillResetBaselineSkill WHERE PID=8581;
UPDATE p SET SUPoint=b.SUPoint FROM dbo.Player p JOIN dbo.SkillResetBaselinePlayer b ON p.PID=b.PID WHERE p.PID=8581;
DELETE dbo.SkillResetEvents;DELETE dbo.SkillResetItemAudit;DELETE dbo.SkillResetOtherAudit;COMMIT TRANSACTION;
'@)
    "PASS $Label skill reset exact Skill/SU chain, one29 save, full17 source and foreign/global preservation"
}
function Assert-SessionSkillResetLogs([string]$Directory,[ValidateSet('bulk','fallback','cascade','baseline4')][string]$Profile,[int]$Passes){
    $rows=@(Get-LogContents $Directory|Where-Object{$_-cmatch'^(normal|error) LOG_DB\('}|Where-Object{
        $parts=$_.Substring($_.IndexOf('(')+1).TrimEnd(')').Split(',');if($parts.Count-ne9){throw 'Malformed skill reset nine-field audit'}
        $parts[0]-ne'8'-and($parts[2]-in@('8581','8582')-or$parts[3]-in@('8581','8582')-or$parts[4]-in@('970200','970239'))
    })
    $source=@($rows|Where-Object{$_.Contains(',970200,')});$reset=@($rows|Where-Object{!$_.Contains(',970200,')})
    if(($source-join[char]10)-cne(@(Get-SessionSkillResetLogs $Profile $Passes -SourceOnly)-join[char]10)-or($reset-join[char]10)-cne(@(Get-SessionSkillResetLogs $Profile $Passes -ResetOnly)-join[char]10)){throw 'Exact reason9 deletion/quiet partial quantity and ordered30/18 text audit chains differ'}
    'PASS skill reset exact reason9 deletion or silent partial quantity plus ordered30/18 nine-field text audits'
}
function Assert-SessionSkillResetSqlLogs([string]$Database,[ValidateSet('bulk','fallback','cascade','baseline4')][string]$Profile,[int]$Passes){
    $ordered=@(Invoke-SessionFixtureSql $Database @('-Q','SET NOCOUNT ON;SELECT MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4 FROM dbo.SkillResetLogAudit ORDER BY AuditID;'))
    $source=@($ordered|Where-Object{$_.Split('|')[4]-eq'970200'});$reset=@($ordered|Where-Object{$_.Split('|')[4]-ne'970200'})
    if(($source-join[char]10)-cne(@(Get-SessionSkillResetLogs $Profile $Passes -Sql -SourceOnly)-join[char]10)-or($reset-join[char]10)-cne(@(Get-SessionSkillResetLogs $Profile $Passes -Sql -ResetOnly)-join[char]10)){throw 'Exact source/ordered30/18 SQL audit chains differ'}
    $actual=@(Invoke-SessionFixtureSql $Database @('-Q','SET NOCOUNT ON;SELECT MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4 FROM dbo.Log WHERE MainType<>8 AND(ID1 IN(8581,8582) OR ID2 IN(8581,8582) OR IID IN(970200,970239));'))
    $a=@($actual|Sort-Object);$b=@(Get-SessionSkillResetLogs $Profile $Passes -Sql|Sort-Object)
    if(($a-join[char]10)-cne($b-join[char]10)){throw 'Complete SQL audit multiset differs'}
    'PASS skill reset exact source and ordered Skill30/SU18 SQL audits'
}
function Assert-SessionSkillResetGlobalBaseline([string]$Database,[string]$Label){
    # After own and unchanged generic reset: zero row exclusions.
    foreach($table in @('Player','Item','Quest','BuffRemain','MLM')){
        Invoke-SessionFixtureSql $Database @('-Q',"SET NOCOUNT ON;IF EXISTS(SELECT * FROM dbo.[$table] EXCEPT SELECT * FROM dbo.[SkillResetBaseline$table]) OR EXISTS(SELECT * FROM dbo.[SkillResetBaseline$table] EXCEPT SELECT * FROM dbo.[$table]) OR (SELECT COUNT_BIG(*) FROM dbo.[$table])<>(SELECT COUNT_BIG(*) FROM dbo.[SkillResetBaseline$table]) THROW 51000,'Skill reset global $table baseline differs.',1;")
    }
    Invoke-SessionFixtureSql $Database @('-Q','SET NOCOUNT ON;IF EXISTS(SELECT PID,[Index],[Level],COUNT_BIG(*) n FROM dbo.Skill GROUP BY PID,[Index],[Level] EXCEPT SELECT PID,[Index],[Level],COUNT_BIG(*) FROM dbo.SkillResetBaselineSkill GROUP BY PID,[Index],[Level]) OR EXISTS(SELECT PID,[Index],[Level],COUNT_BIG(*) FROM dbo.SkillResetBaselineSkill GROUP BY PID,[Index],[Level] EXCEPT SELECT PID,[Index],[Level],COUNT_BIG(*) FROM dbo.Skill GROUP BY PID,[Index],[Level]) THROW 51000,''Skill reset final global Skill multiset baseline differs.'',1;')
    "PASS $Label skill reset final global Player29/Item17/Skill/Quest/Buff/MLM baseline"
}
