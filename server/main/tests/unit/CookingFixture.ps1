# New-file source preparation only. Import performs no SQL or process work.
# Two independent catalogs use the accepted recipes, with additional ignored
# persisted extensions to prove Num-only UPDATE preservation. SQL is rebuilt
# peer interoperability, not an Original Data binary differential.
function Get-SessionCookingBaseline([ValidateSet('mode0-single','mode1-free')][string]$Profile) {
    if($Profile-eq'mode0-single'){'8441|900700|239|0|0|3|13|12|0|1|2|3|4|5|6|7|8'}
    else{
        '8441|900700|443|0|0|6|13|12|0|1|2|3|4|5|6|7|8'
        '8441|900701|444|0|0|3|13|12|0|1|2|3|4|5|6|7|8'
        '8441|900702|445|0|0|3|13|12|0|1|2|3|4|5|6|7|8'
    }
    '8441|900704|31|0|0|5000|13|12|0|1|2|3|4|5|6|7|8'
    '8443|900739|239|99|136|7|41|37|222|5|6|7|8|9|10|11|12'
}
function Get-SessionCookingOtherTables {
    'ReservedName','PlayerDeleted','Skill','Quest','MLM','MLMMsg','BuffRemain','GuildCastle','GuildWar','Mail','Friend','PKBulletin','Teleport','Shortcut'
}
function Initialize-SessionCooking([string]$Database,[ValidateSet('mode0-single','mode1-free')][string]$Profile) {
    $values=@(Get-SessionCookingBaseline $Profile|ForEach-Object{'('+ $_.Replace('|',',')+')'})-join','
    Invoke-SessionFixtureSql $Database @('-Q',@"
SET NOCOUNT ON;SET XACT_ABORT ON;BEGIN TRANSACTION;
IF EXISTS(SELECT 1 FROM dbo.Player WHERE PID IN(8441,8442,8443) OR UID IN(9360,9361,9362))
 OR EXISTS(SELECT 1 FROM dbo.Item WHERE IID BETWEEN 900700 AND 900739 OR PID IN(8441,8442,8443))
 THROW 51000,'Cooking reserved identities collide.',1;
SET IDENTITY_INSERT dbo.Player ON;
INSERT dbo.Player(UID,PID,[Name],Class,Specialty,[Level],Strength,Health,Intelligence,Wisdom,Dexterity,
 CurHP,CurMP,PUPoint,SUPoint,[Map],X,Y,Z,Face,Hair,Exp,Rage,GRole)
VALUES(9360,8441,'CookingOwner',0,0,2,60,1,1,1,5,149,157,0,0,0,18432,7168,0,4,7,0,0,0),
 (9361,8442,'CookingOther',0,0,2,60,1,1,1,5,149,157,0,0,0,18464,7168,0,4,7,0,0,0),
 (9362,8443,'CookingForeign',0,0,2,60,1,1,1,5,77,88,0,5,0,18496,7168,0,4,7,17,9,255);
SET IDENTITY_INSERT dbo.Player OFF;
INSERT dbo.Item(PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale) VALUES $values;
SELECT * INTO dbo.CookingBaselinePlayer FROM dbo.Player;
SELECT * INTO dbo.CookingBaselineItem FROM dbo.Item;
CREATE TABLE dbo.CookingItemAudit(AuditID int IDENTITY PRIMARY KEY,Kind char(1),IID int,OldRow varchar(512),NewRow varchar(512));
CREATE TABLE dbo.CookingPlayerAudit(AuditID int IDENTITY PRIMARY KEY,Kind char(1),PID int,FieldsChanged bit);
CREATE TABLE dbo.CookingOtherAudit(AuditID int IDENTITY PRIMARY KEY,[TableName] varchar(32),InsertedRows int,DeletedRows int);
CREATE TABLE dbo.CookingLogAudit(AuditID int IDENTITY PRIMARY KEY,MainType int,LogType int,ID1 int,ID2 int,IID int,Val1 int,Val2 int,Val3 int,Val4 int);
COMMIT TRANSACTION;
"@)
    foreach($table in Get-SessionCookingOtherTables){
        Invoke-SessionFixtureSql $Database @('-Q',"SET NOCOUNT ON;SELECT * INTO dbo.CookingBaseline_$table FROM dbo.[$table];")
        # Only this catalog's actor-keyed DML belongs to zero-other audit.
        # Tables without actor keys retain full global snapshot equality.
        $columns=@(Invoke-SessionFixtureSql $Database @('-Q',"SET NOCOUNT ON;SELECT name FROM sys.columns WHERE object_id=OBJECT_ID('dbo.$table') AND name IN('PID','FPID','RPID','SPID','UID','RUID');"))
        if($columns.Count){
            $predicate=($columns|ForEach-Object{if($_ -in @('UID','RUID')){"[$_] IN(9360,9361,9362)"}else{"[$_] IN(8441,8442,8443)"}})-join' OR '
            Invoke-SessionFixtureSql $Database @('-Q',@"
CREATE TRIGGER dbo.AuditCooking_$table ON dbo.[$table] AFTER INSERT,UPDATE,DELETE AS
BEGIN SET NOCOUNT ON;INSERT dbo.CookingOtherAudit([TableName],InsertedRows,DeletedRows)
 SELECT '$table',(SELECT COUNT(*) FROM inserted WHERE $predicate),(SELECT COUNT(*) FROM deleted WHERE $predicate)
 WHERE EXISTS(SELECT 1 FROM inserted WHERE $predicate) OR EXISTS(SELECT 1 FROM deleted WHERE $predicate);END;
"@)
        }
    }
    Invoke-SessionFixtureSql $Database @('-Q',@'
CREATE TRIGGER dbo.AuditCookingItem ON dbo.Item AFTER INSERT,UPDATE,DELETE AS
BEGIN SET NOCOUNT ON;
INSERT dbo.CookingItemAudit(Kind,IID,OldRow,NewRow)
SELECT CASE WHEN d.IID IS NULL THEN 'I' WHEN i.IID IS NULL THEN 'D' ELSE 'U' END,COALESCE(i.IID,d.IID),
 CASE WHEN d.IID IS NULL THEN NULL ELSE CONCAT(d.PID,'|',d.IID,'|',d.[Index],'|',d.Prefix,'|',d.Info,'|',d.Num,'|',d.MaxEnd,'|',d.CurEnd,'|',d.SetGem,'|',d.XAttack,'|',d.XMagic,'|',d.XDefense,'|',d.XHit,'|',d.XDodge,'|',d.Protect,'|',d.Special,'|',d.Scale) END,
 CASE WHEN i.IID IS NULL THEN NULL ELSE CONCAT(i.PID,'|',i.IID,'|',i.[Index],'|',i.Prefix,'|',i.Info,'|',i.Num,'|',i.MaxEnd,'|',i.CurEnd,'|',i.SetGem,'|',i.XAttack,'|',i.XMagic,'|',i.XDefense,'|',i.XHit,'|',i.XDodge,'|',i.Protect,'|',i.Special,'|',i.Scale) END
FROM inserted i FULL OUTER JOIN deleted d ON i.IID=d.IID
WHERE i.PID IN(8441,8442,8443) OR d.PID IN(8441,8442,8443) OR COALESCE(i.IID,d.IID) BETWEEN 900700 AND 900739;
END;
'@)
    Invoke-SessionFixtureSql $Database @('-Q',@'
CREATE TRIGGER dbo.AuditCookingPlayer ON dbo.Player AFTER INSERT,UPDATE,DELETE AS
BEGIN SET NOCOUNT ON;
INSERT dbo.CookingPlayerAudit(Kind,PID,FieldsChanged)
SELECT CASE WHEN d.PID IS NULL THEN 'I' WHEN i.PID IS NULL THEN 'D' ELSE 'U' END,COALESCE(i.PID,d.PID),
 CASE WHEN EXISTS(SELECT i.* EXCEPT SELECT d.*) THEN 1 ELSE 0 END
 FROM inserted i FULL OUTER JOIN deleted d ON i.PID=d.PID WHERE COALESCE(i.PID,d.PID) IN(8441,8442,8443);
END;
'@)
}
function Initialize-SessionCookingAuth([string]$Database) {
    Invoke-SessionFixtureSql $Database @('-Q',@'
SET NOCOUNT ON;
IF EXISTS(SELECT 1 FROM dbo.Login WHERE UID IN(9360,9361,9362) OR ID IN('cookacct','cookpeer'))
 THROW 51000,'Cooking Auth identity collision.',1;
INSERT dbo.Login(UID,ID,PWD,Birth,[Type],ExpTime)
VALUES(9360,'cookacct',0xFE1FFCB01F79,'19800101',8,0),(9361,'cookpeer',0xFE1FFCB01F79,'19800101',8,0);
'@)
    Invoke-SessionFixtureSql $Database @('-Q',@'
CREATE TRIGGER dbo.AuditCookingLog ON dbo.Log AFTER INSERT AS
BEGIN SET NOCOUNT ON;
INSERT dbo.CookingLogAudit(MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4)
 SELECT MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4 FROM inserted WHERE MainType<>8 AND (ID1 IN(8441,8442,8443) OR ID2 IN(8441,8442,8443) OR IID BETWEEN 900700 AND 900739 OR ID1 IN(9360,9361,9362));
END;
'@)
}
function Get-SessionCookingRewardRow([int]$RewardId,[ValidateSet('mode0-single','mode1-free')][string]$Profile) {
    if($RewardId-le900739){throw 'Cooking fresh IID must exceed the reserved loaded rows.'}
    if($Profile-eq'mode0-single'){"8441|$RewardId|266|0|0|5|0|0|0|0|0|0|0|0|0|0|0"}
    else{"8441|$RewardId|446|0|0|1|0|0|0|0|0|0|0|0|0|0|0"}
}
function Write-SessionCookingFailure([string]$Database,[string]$Directory,[string]$Label) {
    $query=@'
SET NOCOUNT ON;
SELECT 'Player',* FROM dbo.Player ORDER BY PID;
SELECT 'BaselinePlayer',* FROM dbo.CookingBaselinePlayer ORDER BY PID;
SELECT 'Item',* FROM dbo.Item ORDER BY IID;
SELECT 'BaselineItem',* FROM dbo.CookingBaselineItem ORDER BY IID;
SELECT 'ItemAudit',* FROM dbo.CookingItemAudit ORDER BY IID,AuditID;
SELECT 'PlayerAudit',* FROM dbo.CookingPlayerAudit ORDER BY AuditID;
SELECT 'OtherAudit',* FROM dbo.CookingOtherAudit ORDER BY AuditID;
SELECT 'LogAudit',* FROM dbo.CookingLogAudit ORDER BY IID,AuditID;
SELECT 'Log',MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4 FROM dbo.Log WHERE MainType<>8 AND (ID1 IN(8441,8442,8443) OR ID2 IN(8441,8442,8443) OR IID BETWEEN 900700 AND 900739 OR ID1 IN(9360,9361,9362));
'@
    foreach($table in Get-SessionCookingOtherTables){$query+="`nSELECT '$table',* FROM dbo.[$table];"}
    [IO.File]::WriteAllText((Join-Path $Directory ("cooking-$Label-full-query.sql")),$query,[Text.UTF8Encoding]::new($false))
    try{$rows=@(Invoke-SessionFixtureSql $Database @('-Q',$query));[IO.File]::WriteAllLines((Join-Path $Directory ("cooking-$Label-full-sql.txt")),[string[]]$rows,[Text.UTF8Encoding]::new($false))}catch{}
}
function Assert-SessionCooking([string]$Database,[string]$Label,[ValidateSet('mode0-single','mode1-free')][string]$Profile,[string]$Directory) {
    Write-SessionCookingFailure $Database $Directory $Label
    $index=if($Profile-eq'mode0-single'){266}else{446}
    $freshRows=@(Invoke-SessionFixtureSql $Database @('-Q',"SET NOCOUNT ON;SELECT IID FROM dbo.Item WHERE PID=8441 AND [Index]=$index AND IID>900739;"))
    $rewardId=0
    if($freshRows.Count-ne1-or![int]::TryParse($freshRows[0],[ref]$rewardId)-or$rewardId-le900739){throw 'Cooking must leave exactly one bound newly allocated reward.'}
    $reward=Get-SessionCookingRewardRow $rewardId $Profile
    $base=@(Get-SessionCookingBaseline $Profile)
    $mutations=[Collections.Generic.List[string]]::new()
    foreach($old in $base){
        $parts=$old.Split('|');if($parts[0]-ne'8441'){continue}
        $parts[5]=if($parts[1]-eq'900704'){if($Profile-eq'mode0-single'){'4990'}else{'5000'}}else{'2'}
        $mutations.Add('U|'+$old+'|'+($parts-join'|'))
    }
    $mutations.Add('I||'+$reward)
    $expected=@($mutations.ToArray())+@('U|8441|0','U|8442|0','0')
    $rewardValues=$reward.Replace('|',',')
    $query=@"
SET NOCOUNT ON;
SELECT * INTO #ExpectedItem FROM dbo.CookingBaselineItem;
UPDATE #ExpectedItem SET Num=2 WHERE PID=8441 AND IID IN(900700,900701,900702);
UPDATE #ExpectedItem SET Num=$(if($Profile-eq'mode0-single'){4990}else{5000}) WHERE PID=8441 AND IID=900704;
INSERT #ExpectedItem(PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale) VALUES($rewardValues);
IF EXISTS(SELECT * FROM dbo.Item WHERE IID NOT IN(4661,4662,4917) EXCEPT SELECT * FROM #ExpectedItem WHERE IID NOT IN(4661,4662,4917))
 OR EXISTS(SELECT * FROM #ExpectedItem WHERE IID NOT IN(4661,4662,4917) EXCEPT SELECT * FROM dbo.Item WHERE IID NOT IN(4661,4662,4917)) THROW 51000,'Cooking global full17 Item rows differ.',1;
IF EXISTS(SELECT * FROM dbo.Player WHERE PID<>4321 EXCEPT SELECT * FROM dbo.CookingBaselinePlayer WHERE PID<>4321)
 OR EXISTS(SELECT * FROM dbo.CookingBaselinePlayer WHERE PID<>4321 EXCEPT SELECT * FROM dbo.Player WHERE PID<>4321) THROW 51000,'Cooking global full29 Player rows differ.',1;
"@
    foreach($table in Get-SessionCookingOtherTables){$query+="`nIF EXISTS(SELECT * FROM dbo.[$table] EXCEPT SELECT * FROM dbo.CookingBaseline_$table) OR EXISTS(SELECT * FROM dbo.CookingBaseline_$table EXCEPT SELECT * FROM dbo.[$table]) THROW 51000,'Cooking changed unrelated $table state.',1;"}
    $query+=@'

SELECT Kind,COALESCE(OldRow,''),COALESCE(NewRow,'') FROM dbo.CookingItemAudit ORDER BY IID,AuditID;
SELECT Kind,PID,FieldsChanged FROM dbo.CookingPlayerAudit ORDER BY PID,AuditID;
SELECT COUNT(*) FROM dbo.CookingOtherAudit;
'@
    $rows=@(Invoke-SessionFixtureSql $Database @('-Q',$query))
    [IO.File]::WriteAllText((Join-Path $Directory ("cooking-$Profile-$Label-assert.sql")),$query,[Text.UTF8Encoding]::new($false))
    [IO.File]::WriteAllLines((Join-Path $Directory ("cooking-$Profile-$Label-assert.txt")),[string[]]$rows,[Text.UTF8Encoding]::new($false))
    if(($rows-join"`n")-cne($expected-join"`n")){throw "$Label cooking full17 ordered-per-IID mutations/full29 two saves/zero-other assertions differ: $($rows-join', ')"}
    # Audit and current rows are preserved above before resetting this disposable
    # owner's items for the other Main configuration. Foreign/global rows stay.
    Invoke-SessionFixtureSql $Database @('-Q',@'
SET NOCOUNT ON;SET XACT_ABORT ON;BEGIN TRANSACTION;
DELETE dbo.Item WHERE PID=8441;
INSERT dbo.Item(PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale)
 SELECT PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale FROM dbo.CookingBaselineItem WHERE PID=8441;
DELETE dbo.CookingItemAudit;DELETE dbo.CookingPlayerAudit;DELETE dbo.CookingOtherAudit;
COMMIT TRANSACTION;
'@)
    return $rewardId
}
function Get-SessionCookingLogs([int[]]$RewardIds,[ValidateSet('mode0-single','mode1-free')][string]$Profile,[switch]$Sql) {
    foreach($fresh in $RewardIds){
        $rows=if($Profile-eq'mode0-single'){@('4|16|8441|0|900700|239|-1|0|0','4|16|8441|0|900704|31|-10|0|0',"2|2|8441|0|$fresh|266|5|0|0")}
        else{@('4|16|8441|0|900700|443|-4|0|0','4|16|8441|0|900701|444|-1|0|0','4|16|8441|0|900702|445|-1|0|0','4|16|8441|0|900704|31|0|0|0',"2|2|8441|0|$fresh|446|1|0|0")}
        foreach($row in $rows){if($Sql){$row}else{'normal LOG_DB('+$row.Replace('|',',')+')'}}
    }
}
function Assert-SessionCookingLogs([string]$Directory,[int[]]$RewardIds,[ValidateSet('mode0-single','mode1-free')][string]$Profile) {
    $rows=@(Get-LogContents $Directory|Where-Object{$_-cmatch'^(normal|error) LOG_DB\('}|Where-Object{
        $fields=$_.Substring($_.IndexOf('(')+1).TrimEnd(')').Split(',');if($fields.Count-ne9){throw 'Malformed cooking nine-field audit'}
        $fields[2]-in@('8441','8442','8443','9360','9361','9362')-or$fields[3]-in@('8441','8442','8443')-or$fields[4]-in@('900700','900701','900702','900704','900739')
    })
    $expected=@(Get-SessionCookingLogs $RewardIds $Profile)
    if((($rows|Sort-Object)-join"`n")-cne(($expected|Sort-Object)-join"`n")){throw 'Cooking exact all-nine-field global text audits differ.'}
    "PASS cooking $Profile exact quantity/reward text audits including zero-fee wallet"
}
function Assert-SessionCookingSqlLogs([string]$Database,[int[]]$RewardIds,[ValidateSet('mode0-single','mode1-free')][string]$Profile) {
    $rows=@(Invoke-SessionFixtureSql $Database @('-Q','SET NOCOUNT ON;SELECT MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4 FROM dbo.Log WHERE MainType<>8 AND (ID1 IN(8441,8442,8443) OR ID2 IN(8441,8442,8443) OR IID BETWEEN 900700 AND 900739 OR ID1 IN(9360,9361,9362));'))
    $expected=@(Get-SessionCookingLogs $RewardIds $Profile -Sql)
    if((($rows|Sort-Object)-join"`n")-cne(($expected|Sort-Object)-join"`n")){throw 'Cooking exact all-nine-field global SQL audits differ.'}
    $ordered=@(Invoke-SessionFixtureSql $Database @('-Q','SET NOCOUNT ON;SELECT MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4 FROM dbo.CookingLogAudit ORDER BY IID,AuditID;'))
    $index=0;$indexed=@(foreach($row in $expected){[pscustomobject]@{iid=[int]$row.Split('|')[4];order=$index++;row=$row}})
    $sort=@($indexed|Sort-Object iid,order|Select-Object -ExpandProperty row)
    if(($ordered-join"`n")-cne($sort-join"`n")){throw 'Cooking exact per-IID SQL audit order differs.'}
    "PASS cooking $Profile exact SQL audits and per-IID order including zero delta"
}

function Assert-SessionCookingGlobalBaseline([string]$Database,[string]$Label){
    # Runs after own actual-state checks/reset and the unchanged generic full17
    # and position validators/reset. There are no remaining row exclusions.
    Invoke-SessionFixtureSql $Database @('-Q',@'
SET NOCOUNT ON;
IF EXISTS(SELECT * FROM dbo.Item EXCEPT SELECT * FROM dbo.CookingBaselineItem) OR EXISTS(SELECT * FROM dbo.CookingBaselineItem EXCEPT SELECT * FROM dbo.Item) THROW 51000,'Cooking final global full17 baseline differs.',1;
IF EXISTS(SELECT * FROM dbo.Player EXCEPT SELECT * FROM dbo.CookingBaselinePlayer) OR EXISTS(SELECT * FROM dbo.CookingBaselinePlayer EXCEPT SELECT * FROM dbo.Player) THROW 51000,'Cooking final global full29 baseline differs.',1;
'@)
    "PASS $Label Cooking final global17/29 baseline after exact generic reset"
}
