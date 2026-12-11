# Source-only fixture definitions. Three positive catalogs compose verified
# Main transitions with fresh F5 Data15 OR semantics; negative SQL is not claimed.
function Get-SessionSpecialtyChangeOperations([ValidateSet('archer-even','archer-odd','archer-repeat')][string]$Profile){if($Profile-eq'archer-repeat'){2}else{1}}
function Get-SessionSpecialtyChangeMask([ValidateSet('archer-even','archer-odd','archer-repeat')][string]$Profile,[int]$Completed){if($Profile-eq'archer-odd'-or($Profile-eq'archer-repeat'-and$Completed-eq2)){16}else{8}}
function Get-SessionSpecialtyChangeItems {
    '8571|970100|657|0|136|2|0|0|197|0|0|0|0|0|0|0|0'
    '8572|970139|657|7|200|19|13|12|222|1|2|3|4|1|6|7|8'
}
function Get-SessionSpecialtyChangePlayer([int]$Specialty=7,[switch]$Foreign){
    if($Foreign){return '9491|8572|0|OccupationOther|2|11|50|0|17|0|255|60|1|1|1|5|77|88|0|5|0|0|19488|7168|0|6|8|0|9'}
    "9490|8571|0|OccupationA|2|$Specialty|50|0|0|0|0|60|1|1|1|5|149|157|17|7|0|0|19456|7168|0|4|7|0|0"
}
function Get-SessionSpecialtyChangeRowExpression([string]$Alias,[ValidateSet('Player','Item','Skill')][string]$Kind){
    $columns=switch($Kind){
        Player{@('UID','PID','Admin','Name','Class','Specialty','Level','Contribute','Exp','GID','GRole','Strength','Health','Intelligence','Wisdom','Dexterity','CurHP','CurMP','PUPoint','SUPoint','Killed','Map','X','Y','Z','Face','Hair','RevivalId','Rage')}
        Item{@('PID','IID','Index','Prefix','Info','Num','MaxEnd','CurEnd','SetGem','XAttack','XMagic','XDefense','XHit','XDodge','Protect','Special','Scale')}
        Skill{@('PID','Index','Level')}
    }
    'CONCAT('+ (($columns|ForEach-Object{"$Alias.[$_]"})-join",'|',")+')'
}
function Get-SessionSpecialtyChangeOtherTables {'ReservedName','PlayerDeleted','Quest','MLM','MLMMsg','BuffRemain','GuildCastle','GuildWar','Mail','Friend','PKBulletin','Teleport','Shortcut'}
function Get-SessionSpecialtyChangeExpected([ValidateSet('archer-even','archer-odd','archer-repeat')][string]$Profile){
    $count=Get-SessionSpecialtyChangeOperations $Profile;$itemRows=@(Get-SessionSpecialtyChangeItems)
    $oldItem=$itemRows[0];$oldPlayer=Get-SessionSpecialtyChangePlayer;$saved=7
    $items=[Collections.Generic.List[string]]::new();$players=[Collections.Generic.List[string]]::new();$logs=[Collections.Generic.List[string]]::new();$phases=[Collections.Generic.List[object]]::new()
    for($completed=1;$completed-le$count;++$completed){
        $mask=Get-SessionSpecialtyChangeMask $Profile $completed;$saved=$saved-bor$mask;$live=if($mask-eq16){11}else{7}
        $newPlayer=Get-SessionSpecialtyChangePlayer $saved;$players.Add("U|8571|0|$oldPlayer|$newPlayer")
        $phases.Add([pscustomobject]@{Completed=$completed;Mask=$mask;Live=$live;Saved=$saved;FullPlayer=$newPlayer;OldPlayer=$oldPlayer;Quantity=(2-$completed)})
        $oldPlayer=$newPlayer
        if($completed-eq2){$items.Add("D|970100|$oldItem|<NULL>");$logs.Add('1|9|8571|0|970100|657|1|50432|0');$oldItem=$null}
        else{$parts=$oldItem.Split('|');$parts[5]='1';$newItem=$parts-join'|';$items.Add("U|970100|$oldItem|$newItem");$oldItem=$newItem}
        # F5 Data8 reason9 quantity updates are audit-silent (414246..41424A); DB3 deletion retains its audit.
        $logs.Add("0|17|8571|0|0|$mask|0|0|0")
    }
    $finalPlayer=Get-SessionSpecialtyChangePlayer $live;$players.Add("U|8571|1|$oldPlayer|$finalPlayer")
    [pscustomobject]@{Operations=$count;BaselineItems=$itemRows;FinalItems=@($oldItem|Where-Object{$null-ne$_})+@($itemRows[1]);ItemHistory=$items.ToArray();PlayerHistory=$players.ToArray();Phases=$phases.ToArray();FinalOwner=$finalPlayer;FinalSpecialty=$live;Logs=$logs.ToArray();Foreign=(Get-SessionSpecialtyChangePlayer -Foreign)}
}
function Initialize-SessionSpecialtyChange([string]$Database,[ValidateSet('archer-even','archer-odd','archer-repeat')][string]$Profile){
    $values=@(Get-SessionSpecialtyChangeItems|ForEach-Object{'('+ $_.Replace('|',',')+')'})-join','
    Invoke-SessionFixtureSql $Database @('-Q',@"
SET NOCOUNT ON;SET XACT_ABORT ON;BEGIN TRANSACTION;
IF EXISTS(SELECT 1 FROM dbo.Player WHERE UID IN(9490,9491) OR PID IN(8571,8572) OR [Name] IN('OccupationA','OccupationOther')) OR EXISTS(SELECT 1 FROM dbo.Item WHERE IID IN(970100,970139) OR PID IN(8571,8572)) OR EXISTS(SELECT 1 FROM dbo.Skill WHERE PID IN(8571,8572)) THROW 51000,'Specialty reserved identities collide.',1;
SET IDENTITY_INSERT dbo.Player ON;
INSERT dbo.Player(UID,PID,[Name],Class,Specialty,[Level],GRole,Strength,Health,Intelligence,Wisdom,Dexterity,CurHP,CurMP,PUPoint,SUPoint,[Map],X,Y,Z,Face,Hair,Exp,Rage)
VALUES(9490,8571,'OccupationA',2,7,50,0,60,1,1,1,5,149,157,17,7,0,19456,7168,0,4,7,0,0),
 (9491,8572,'OccupationOther',2,11,50,255,60,1,1,1,5,77,88,0,5,0,19488,7168,0,6,8,17,9);
SET IDENTITY_INSERT dbo.Player OFF;
INSERT dbo.Item(PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale) VALUES $values;
INSERT dbo.Skill(PID,[Index],[Level]) VALUES(8571,30,1),(8572,30,2);
SELECT * INTO dbo.SpecBaselinePlayer FROM dbo.Player;SELECT * INTO dbo.SpecBaselineItem FROM dbo.Item;SELECT * INTO dbo.SpecBaselineSkill FROM dbo.Skill;
CREATE TABLE dbo.SpecSettings([Profile] varchar(16));INSERT dbo.SpecSettings VALUES('$Profile');
CREATE TABLE dbo.SpecPlayerAudit(AuditID int IDENTITY PRIMARY KEY,Kind char(1),PID int,FullSave bit,OldRow varchar(1024),NewRow varchar(1024));
CREATE TABLE dbo.SpecItemAudit(AuditID int IDENTITY PRIMARY KEY,Kind char(1),IID int,OldRow varchar(512),NewRow varchar(512));
CREATE TABLE dbo.SpecSkillAudit(AuditID int IDENTITY PRIMARY KEY,Kind char(1),PID int,OldRow varchar(128),NewRow varchar(128));
CREATE TABLE dbo.SpecOtherAudit(AuditID int IDENTITY PRIMARY KEY,TableName varchar(32),InsertedRows int,DeletedRows int);
CREATE TABLE dbo.SpecLogAudit(AuditID int IDENTITY PRIMARY KEY,MainType int,LogType int,ID1 int,ID2 int,IID int,Val1 int,Val2 int,Val3 int,Val4 int);
COMMIT TRANSACTION;
"@)
    $old=Get-SessionSpecialtyChangeRowExpression d Player;$new=Get-SessionSpecialtyChangeRowExpression i Player
    Invoke-SessionFixtureSql $Database @('-Q',@"
CREATE TRIGGER dbo.AuditSpecPlayer ON dbo.Player AFTER INSERT,UPDATE,DELETE AS BEGIN SET NOCOUNT ON;DECLARE @full bit=0;IF UPDATE([Level]) SET @full=1;
INSERT dbo.SpecPlayerAudit(Kind,PID,FullSave,OldRow,NewRow) SELECT CASE WHEN d.PID IS NULL THEN 'I' WHEN i.PID IS NULL THEN 'D' ELSE 'U' END,COALESCE(i.PID,d.PID),@full,CASE WHEN d.PID IS NULL THEN NULL ELSE $old END,CASE WHEN i.PID IS NULL THEN NULL ELSE $new END
FROM inserted i FULL OUTER JOIN deleted d ON i.PID=d.PID WHERE COALESCE(i.PID,d.PID) IN(8571,8572);END;
"@)
    $old=Get-SessionSpecialtyChangeRowExpression d Item;$new=Get-SessionSpecialtyChangeRowExpression i Item
    Invoke-SessionFixtureSql $Database @('-Q',@"
CREATE TRIGGER dbo.AuditSpecItem ON dbo.Item AFTER INSERT,UPDATE,DELETE AS BEGIN SET NOCOUNT ON;
INSERT dbo.SpecItemAudit(Kind,IID,OldRow,NewRow) SELECT CASE WHEN d.IID IS NULL THEN 'I' WHEN i.IID IS NULL THEN 'D' ELSE 'U' END,COALESCE(i.IID,d.IID),CASE WHEN d.IID IS NULL THEN NULL ELSE $old END,CASE WHEN i.IID IS NULL THEN NULL ELSE $new END
FROM inserted i FULL OUTER JOIN deleted d ON i.IID=d.IID WHERE i.PID IN(8571,8572) OR d.PID IN(8571,8572) OR COALESCE(i.IID,d.IID) IN(970100,970139);END;
"@)
    $old=Get-SessionSpecialtyChangeRowExpression d Skill;$new=Get-SessionSpecialtyChangeRowExpression i Skill
    Invoke-SessionFixtureSql $Database @('-Q',@"
CREATE TRIGGER dbo.AuditSpecSkill ON dbo.Skill AFTER INSERT,UPDATE,DELETE AS BEGIN SET NOCOUNT ON;
INSERT dbo.SpecSkillAudit(Kind,PID,OldRow,NewRow) SELECT CASE WHEN d.PID IS NULL THEN 'I' WHEN i.PID IS NULL THEN 'D' ELSE 'U' END,COALESCE(i.PID,d.PID),CASE WHEN d.PID IS NULL THEN NULL ELSE $old END,CASE WHEN i.PID IS NULL THEN NULL ELSE $new END
FROM inserted i FULL OUTER JOIN deleted d ON i.PID=d.PID AND i.[Index]=d.[Index] WHERE COALESCE(i.PID,d.PID) IN(8571,8572);END;
"@)
    foreach($table in Get-SessionSpecialtyChangeOtherTables){
        Invoke-SessionFixtureSql $Database @('-Q',"SET NOCOUNT ON;SELECT * INTO dbo.SpecBaseline_$table FROM dbo.[$table];")
        $columns=@(Invoke-SessionFixtureSql $Database @('-Q',"SET NOCOUNT ON;SELECT name FROM sys.columns WHERE object_id=OBJECT_ID('dbo.$table') AND name IN('PID','FPID','RPID','SPID','UID','RUID');"))
        if($columns.Count){
            $where=($columns|ForEach-Object{if($_-in@('UID','RUID')){"[$_] IN(9490,9491)"}else{"[$_] IN(8571,8572)"}})-join' OR '
            Invoke-SessionFixtureSql $Database @('-Q',"CREATE TRIGGER dbo.AuditSpec_$table ON dbo.[$table] AFTER INSERT,UPDATE,DELETE AS BEGIN SET NOCOUNT ON;INSERT dbo.SpecOtherAudit(TableName,InsertedRows,DeletedRows) SELECT '$table',(SELECT COUNT(*) FROM inserted WHERE $where),(SELECT COUNT(*) FROM deleted WHERE $where) WHERE EXISTS(SELECT 1 FROM inserted WHERE $where) OR EXISTS(SELECT 1 FROM deleted WHERE $where);END;")
        }
    }
}
function Initialize-SessionSpecialtyChangeAuth([string]$Database){
    Invoke-SessionFixtureSql $Database @('-Q',"SET NOCOUNT ON;IF EXISTS(SELECT 1 FROM dbo.Login WHERE UID IN(9490,9491) OR ID='occupationa') THROW 51000,'SpecialtyAuth identity collision.',1;INSERT dbo.Login(UID,ID,PWD,Birth,[Type],ExpTime) VALUES(9490,'occupationa',0xFE1FFCB01F79,'19800101',8,0);")
    Invoke-SessionFixtureSql $Database @('-Q',@'
CREATE TRIGGER dbo.AuditSpecLog ON dbo.Log AFTER INSERT AS BEGIN SET NOCOUNT ON;
INSERT dbo.SpecLogAudit(MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4) SELECT MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4 FROM inserted WHERE MainType<>8 AND (ID1 IN(8571,8572) OR ID2 IN(8571,8572) OR IID IN(970100,970139));END;
'@)
}
function Write-SessionSpecialtyChangeFailure([string]$Database,[string]$Directory,[string]$Label){
    $query=@'
SET NOCOUNT ON;SELECT 'Player',* FROM dbo.Player ORDER BY PID;SELECT 'BaselinePlayer',* FROM dbo.SpecBaselinePlayer ORDER BY PID;
SELECT 'Item17',* FROM dbo.Item ORDER BY IID;SELECT 'BaselineItem17',* FROM dbo.SpecBaselineItem ORDER BY IID;SELECT 'Skill',* FROM dbo.Skill ORDER BY PID,[Index];
SELECT 'PlayerHistory29',* FROM dbo.SpecPlayerAudit ORDER BY AuditID;SELECT 'ItemHistory17',* FROM dbo.SpecItemAudit ORDER BY AuditID;SELECT 'SkillHistory',* FROM dbo.SpecSkillAudit ORDER BY AuditID;
SELECT 'OtherHistory',* FROM dbo.SpecOtherAudit ORDER BY AuditID;SELECT 'LogHistory9',* FROM dbo.SpecLogAudit ORDER BY AuditID;
SELECT 'Log9',MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4 FROM dbo.Log WHERE MainType<>8 AND (ID1 IN(8571,8572) OR ID2 IN(8571,8572) OR IID IN(970100,970139));
'@
    [IO.File]::WriteAllText((Join-Path $Directory 'specialty-change-failure-query.sql'),$query,[Text.UTF8Encoding]::new($false))
    try{$rows=@(Invoke-SessionFixtureSql $Database @('-Q',$query));[IO.File]::WriteAllLines((Join-Path $Directory 'specialty-change-failure-sql.txt'),[string[]]$rows,[Text.UTF8Encoding]::new($false))}catch{[IO.File]::WriteAllText((Join-Path $Directory 'specialty-change-failure-sql-error.txt'),"$Label : $_",[Text.UTF8Encoding]::new($false))}
}
function Assert-SessionSpecialtyChange([string]$Database,[string]$Label,[ValidateSet('archer-even','archer-odd','archer-repeat')][string]$Profile,[string]$Directory){
    Write-SessionSpecialtyChangeFailure $Database $Directory $Label
    $expected=Get-SessionSpecialtyChangeExpected $Profile;$final=$expected.FinalSpecialty
    $query=@"
SET NOCOUNT ON;
IF (SELECT [Profile] FROM dbo.SpecSettings)<>'$Profile' THROW 51000,'Specialty profile differs.',1;
SELECT * INTO #ExpectedPlayer FROM dbo.SpecBaselinePlayer;UPDATE #ExpectedPlayer SET Specialty=$final WHERE PID=8571;
SELECT * INTO #ExpectedItem FROM dbo.SpecBaselineItem;
$(if($Profile-eq'archer-repeat'){'DELETE #ExpectedItem WHERE IID=970100;'}else{'UPDATE #ExpectedItem SET Num=1 WHERE IID=970100;'})
-- Only unchanged generic validators' exact pending keys are deferred here.
-- Actual own/foreign/global fields are checked before any catalog reset.
IF EXISTS(SELECT * FROM dbo.Player WHERE PID<>4321 EXCEPT SELECT * FROM #ExpectedPlayer WHERE PID<>4321) OR EXISTS(SELECT * FROM #ExpectedPlayer WHERE PID<>4321 EXCEPT SELECT * FROM dbo.Player WHERE PID<>4321) THROW 51000,'Specialty final full29 Player rows differ.',1;
IF EXISTS(SELECT * FROM dbo.Item WHERE IID NOT IN(4661,4662,4917) EXCEPT SELECT * FROM #ExpectedItem WHERE IID NOT IN(4661,4662,4917)) OR EXISTS(SELECT * FROM #ExpectedItem WHERE IID NOT IN(4661,4662,4917) EXCEPT SELECT * FROM dbo.Item WHERE IID NOT IN(4661,4662,4917)) THROW 51000,'Specialty final full17 Item rows differ.',1;
IF EXISTS(SELECT * FROM dbo.Skill EXCEPT SELECT * FROM dbo.SpecBaselineSkill) OR EXISTS(SELECT * FROM dbo.SpecBaselineSkill EXCEPT SELECT * FROM dbo.Skill) OR EXISTS(SELECT 1 FROM dbo.SpecSkillAudit) THROW 51000,'Specialty changed Skill rows or seeded62.',1;
IF EXISTS(SELECT 1 FROM dbo.SpecOtherAudit) THROW 51000,'Specialty changed unrelated actor rows.',1;
"@
    foreach($table in Get-SessionSpecialtyChangeOtherTables){$query+="`nIF EXISTS(SELECT * FROM dbo.[$table] EXCEPT SELECT * FROM dbo.SpecBaseline_$table) OR EXISTS(SELECT * FROM dbo.SpecBaseline_$table EXCEPT SELECT * FROM dbo.[$table]) THROW 51000,'Specialty changed unrelated $table rows.',1;"}
    [IO.File]::WriteAllText((Join-Path $Directory "specialty-change-$Profile-$Label-assert.sql"),$query,[Text.UTF8Encoding]::new($false));$null=Invoke-SessionFixtureSql $Database @('-Q',$query)
    $players=@(Invoke-SessionFixtureSql $Database @('-Q',"SET NOCOUNT ON;SELECT Kind,PID,FullSave,COALESCE(OldRow,'<NULL>'),COALESCE(NewRow,'<NULL>') FROM dbo.SpecPlayerAudit ORDER BY PID,AuditID;"))
    $items=@(Invoke-SessionFixtureSql $Database @('-Q',"SET NOCOUNT ON;SELECT Kind,IID,COALESCE(OldRow,'<NULL>'),COALESCE(NewRow,'<NULL>') FROM dbo.SpecItemAudit ORDER BY IID,AuditID;"))
    [IO.File]::WriteAllLines((Join-Path $Directory "specialty-change-$Profile-$Label-player-history29.txt"),[string[]]$players,[Text.UTF8Encoding]::new($false));[IO.File]::WriteAllLines((Join-Path $Directory "specialty-change-$Profile-$Label-item-history17.txt"),[string[]]$items,[Text.UTF8Encoding]::new($false))
    if(($players-join"`n")-cne($expected.PlayerHistory-join"`n")){throw "$Label specialty each full29 OR stage before fullsave differs: $($players-join', ')"}
    if(($items-join"`n")-cne($expected.ItemHistory-join"`n")){throw "$Label specialty perIID complete17 consumption differs: $($items-join', ')"}
    # No cross-bucket global order is asserted between these two histories.
    # Reset only this catalog AFTER its actual raw phases/final rows were proved.
    $null=Invoke-SessionFixtureSql $Database @('-Q',@'
SET NOCOUNT ON;SET XACT_ABORT ON;BEGIN TRANSACTION;
DELETE dbo.Item WHERE PID=8571 OR IID=970100;INSERT dbo.Item SELECT * FROM dbo.SpecBaselineItem WHERE PID=8571;
UPDATE p SET Specialty=b.Specialty FROM dbo.Player p JOIN dbo.SpecBaselinePlayer b ON p.PID=b.PID WHERE p.PID=8571;
DELETE dbo.SpecPlayerAudit;DELETE dbo.SpecItemAudit;DELETE dbo.SpecSkillAudit;DELETE dbo.SpecOtherAudit;COMMIT TRANSACTION;
'@)
    "PASS $Label specialty each full29 OR history→one fullsave, perIID full17 debit/delete, Skill/foreign/global preservation"
}
function Assert-SessionSpecialtyChangeGlobalBaseline([string]$Database,[string]$Label){
    $null=Invoke-SessionFixtureSql $Database @('-Q',@'
SET NOCOUNT ON;
IF EXISTS(SELECT * FROM dbo.Player EXCEPT SELECT * FROM dbo.SpecBaselinePlayer) OR EXISTS(SELECT * FROM dbo.SpecBaselinePlayer EXCEPT SELECT * FROM dbo.Player) THROW 51000,'Specialty final global29 baseline differs.',1;
IF EXISTS(SELECT * FROM dbo.Item EXCEPT SELECT * FROM dbo.SpecBaselineItem) OR EXISTS(SELECT * FROM dbo.SpecBaselineItem EXCEPT SELECT * FROM dbo.Item) THROW 51000,'Specialty final global17 baseline differs.',1;
IF EXISTS(SELECT * FROM dbo.Skill EXCEPT SELECT * FROM dbo.SpecBaselineSkill) OR EXISTS(SELECT * FROM dbo.SpecBaselineSkill EXCEPT SELECT * FROM dbo.Skill) THROW 51000,'Specialty final global Skill baseline differs.',1;
'@)
    "PASS $Label specialty unrestricted final global29/17/Skill baseline after unchanged generic validators"
}
function Get-SessionSpecialtyChangeLogs([ValidateSet('archer-even','archer-odd','archer-repeat')][string]$Profile,[int]$Passes,[switch]$Sql){
    $expected=Get-SessionSpecialtyChangeExpected $Profile
    for($pass=0;$pass-lt$Passes;++$pass){foreach($row in $expected.Logs){if($Sql){$row}else{'normal LOG_DB('+$row.Replace('|',',')+')'}}}
}
function Assert-SessionSpecialtyChangeLogs([string]$Directory,[ValidateSet('archer-even','archer-odd','archer-repeat')][string]$Profile,[int]$Passes){
    $rows=@(Get-LogContents $Directory|Where-Object{$_-cmatch'^(normal|error) LOG_DB\('}|Where-Object{$p=$_.Substring($_.IndexOf('(')+1).TrimEnd(')').Split(',');if($p.Count-ne9){throw 'Malformed specialty9-field textaudit'};$p[0]-ne'8'-and($p[2]-in@('8571','8572')-or$p[3]-in@('8571','8572')-or$p[4]-in@('970100','970139'))})
    $expected=@(Get-SessionSpecialtyChangeLogs $Profile $Passes)
    if((($rows|Sort-Object)-join"`n")-cne(($expected|Sort-Object)-join"`n")){throw 'Specialty exact scoped9-field text audits differ'}
    "PASS specialty exact reason9 and0/17mask text audits; no crossbucket globalorder inference"
}
function Assert-SessionSpecialtyChangeSqlLogs([string]$Database,[ValidateSet('archer-even','archer-odd','archer-repeat')][string]$Profile,[int]$Passes){
    $expected=@(Get-SessionSpecialtyChangeLogs $Profile $Passes -Sql)
    $rows=@(Invoke-SessionFixtureSql $Database @('-Q','SET NOCOUNT ON;SELECT MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4 FROM dbo.Log WHERE MainType<>8 AND (ID1 IN(8571,8572) OR ID2 IN(8571,8572) OR IID IN(970100,970139));'))
    $ordered=@(Invoke-SessionFixtureSql $Database @('-Q','SET NOCOUNT ON;SELECT MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4 FROM dbo.SpecLogAudit ORDER BY AuditID;'))
    if((($rows|Sort-Object)-join"`n")-cne(($expected|Sort-Object)-join"`n")-or(($ordered|Sort-Object)-join"`n")-cne(($expected|Sort-Object)-join"`n")){throw 'Specialty exact scoped9-field SQL audits differ'}
    foreach($kind in @('pidOR','item')){
        $actual=@($ordered|Where-Object{if($kind-eq'pidOR'){$_-like'0|17|*'}else{$_-notlike'0|17|*'}})
        $wanted=@($expected|Where-Object{if($kind-eq'pidOR'){$_-like'0|17|*'}else{$_-notlike'0|17|*'}})
        if(($actual-join"`n")-cne($wanted-join"`n")){throw "Specialty per-$kind exact audit chain differs"}
    }
    'PASS specialty all9 SQL audit fields, ordered PID OR masks and separate IID debit/delete chain'
}
