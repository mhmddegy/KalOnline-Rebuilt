# Independent361/501/none SQL catalogs. Import defines functions only.
function Get-SessionStatRespecItems([ValidateSet('361','501','none')][string]$Profile){
    if($Profile-ne'none'){"8561|960100|$Profile|0|136|$(if($Profile-eq'361'){2}else{1})|0|0|197|0|0|0|0|0|0|0|0"}
    '8562|960139|361|7|200|19|13|12|222|1|2|3|4|1|6|7|8'
}
function Get-SessionStatRespecPlayer([ValidateSet('361','501','none')][string]$Profile,[switch]$Finished,[switch]$Foreign){
    if($Foreign){return '9481|8562|0|RespecForeign|0|0|2|0|17|0|255|60|1|1|1|5|77|88|0|5|0|0|19488|7168|0|6|8|0|9'}
    if($Finished-and$Profile-ne'none'){return '9480|8561|0|RespecFixture|0|0|2|0|0|0|0|18|16|8|8|10|200|173|10|7|0|0|19456|7168|0|4|7|0|0'}
    '9480|8561|0|RespecFixture|0|0|2|0|0|0|0|60|1|1|1|5|149|157|17|7|0|0|19456|7168|0|4|7|0|0'
}
function Get-SessionStatRespecExpected([ValidateSet('361','501','none')][string]$Profile){
    $baseline=@(Get-SessionStatRespecItems $Profile);$final=[Collections.Generic.List[string]]::new();$mutations=@()
    foreach($row in $baseline){
        $fields=$row.Split('|')
        if($fields[1]-ne'960100'){$final.Add($row);continue}
        if($Profile-eq'361'){$fields[5]='1';$new=$fields-join'|';$final.Add($new);$mutations=@("U|960100|$row|$new")}
        else{$mutations=@("D|960100|$row|<NULL>")}
    }
    $old=Get-SessionStatRespecPlayer $Profile;$new=Get-SessionStatRespecPlayer $Profile -Finished
    $saves=if($Profile-eq'none'){@("8561|1|$old|$old")}else{@("8561|1|$old|$new","8561|1|$new|$new")}
    [pscustomobject]@{Baseline=$baseline;Final=$final.ToArray();Mutations=$mutations;Saves=$saves;FinalOwner=$new;Foreign=(Get-SessionStatRespecPlayer $Profile -Foreign)}
}
function Get-SessionStatRespecLogs([ValidateSet('361','501','none')][string]$Profile,[int]$Passes,[switch]$Sql){
    for($pass=0;$pass-lt$Passes;++$pass){
        $row=if($Profile-eq'361'){'4|16|8561|0|960100|361|-1|0|0'}elseif($Profile-eq'501'){'1|16|8561|0|960100|501|1|50432|0'}else{$null}
        if($null-ne$row){if($Sql){$row}else{'normal LOG_DB('+$row.Replace('|',',')+')'}}
    }
}
function Get-SessionStatRespecRowExpression([string]$Alias,[ValidateSet('Player','Item')][string]$Kind){
    $columns=if($Kind-eq'Player'){@('UID','PID','Admin','Name','Class','Specialty','Level','Contribute','Exp','GID','GRole','Strength','Health','Intelligence','Wisdom','Dexterity','CurHP','CurMP','PUPoint','SUPoint','Killed','Map','X','Y','Z','Face','Hair','RevivalId','Rage')}
        else{@('PID','IID','Index','Prefix','Info','Num','MaxEnd','CurEnd','SetGem','XAttack','XMagic','XDefense','XHit','XDodge','Protect','Special','Scale')}
    'CONCAT('+ (($columns|ForEach-Object{"$Alias.[$_]"})-join",'|',")+')'
}
function Initialize-SessionStatRespec([string]$Database,[ValidateSet('361','501','none')][string]$Profile){
    $items=@(Get-SessionStatRespecItems $Profile|ForEach-Object{'('+ $_.Replace('|',',')+')'})-join','
    Invoke-SessionFixtureSql $Database @('-Q',@"
SET NOCOUNT ON;SET XACT_ABORT ON;BEGIN TRANSACTION;
IF EXISTS(SELECT 1 FROM dbo.Player WHERE UID IN(9480,9481) OR PID IN(8561,8562) OR [Name] IN('RespecFixture','RespecForeign'))
 OR EXISTS(SELECT 1 FROM dbo.Item WHERE IID IN(960100,960139) OR PID IN(8561,8562))
 THROW 51000,'Stat respec fixture identities collide.',1;
SET IDENTITY_INSERT dbo.Player ON;
INSERT dbo.Player(UID,PID,[Name],Class,Specialty,[Level],GRole,Strength,Health,Intelligence,Wisdom,Dexterity,
 CurHP,CurMP,PUPoint,SUPoint,[Map],X,Y,Z,Face,Hair,Exp,Rage)
VALUES(9480,8561,'RespecFixture',0,0,2,0,60,1,1,1,5,149,157,17,7,0,19456,7168,0,4,7,0,0),
 (9481,8562,'RespecForeign',0,0,2,255,60,1,1,1,5,77,88,0,5,0,19488,7168,0,6,8,17,9);
SET IDENTITY_INSERT dbo.Player OFF;
INSERT dbo.Item(PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale) VALUES $items;
SELECT * INTO dbo.StatRespecBaselinePlayer FROM dbo.Player;SELECT * INTO dbo.StatRespecExpectedPlayer FROM dbo.Player;
IF '$Profile'<>'none' UPDATE dbo.StatRespecExpectedPlayer SET Strength=18,Health=16,Intelligence=8,Wisdom=8,Dexterity=10,CurHP=200,CurMP=173,PUPoint=10 WHERE PID=8561;
SELECT * INTO dbo.StatRespecBaselineItem FROM dbo.Item;SELECT * INTO dbo.StatRespecExpectedItem FROM dbo.Item;
IF '$Profile'='361' UPDATE dbo.StatRespecExpectedItem SET Num=1 WHERE IID=960100;
IF '$Profile'='501' DELETE dbo.StatRespecExpectedItem WHERE IID=960100;
CREATE TABLE dbo.StatRespecSettings([Profile] varchar(4));INSERT dbo.StatRespecSettings VALUES('$Profile');
CREATE TABLE dbo.StatRespecSaveAudit(AuditID int IDENTITY PRIMARY KEY,PID int,IsFullSave bit,OldRow varchar(1024),NewRow varchar(1024));
CREATE TABLE dbo.StatRespecItemAudit(AuditID int IDENTITY PRIMARY KEY,Kind char(1),IID int,OldRow varchar(512),NewRow varchar(512));
CREATE TABLE dbo.StatRespecOtherAudit(AuditID int IDENTITY PRIMARY KEY,TableName varchar(16),InsertedRows int,DeletedRows int);
CREATE TABLE dbo.StatRespecLogAudit(AuditID int IDENTITY PRIMARY KEY,MainType int,LogType int,ID1 int,ID2 int,IID int,Val1 int,Val2 int,Val3 int,Val4 int);
COMMIT TRANSACTION;
"@)
    $oldPlayer=Get-SessionStatRespecRowExpression d Player;$newPlayer=Get-SessionStatRespecRowExpression i Player
    Invoke-SessionFixtureSql $Database @('-Q',@"
CREATE TRIGGER dbo.AuditStatRespecPlayer ON dbo.Player AFTER INSERT,UPDATE,DELETE AS
BEGIN SET NOCOUNT ON;DECLARE @full bit=0;IF UPDATE([Level]) SET @full=1;
 INSERT dbo.StatRespecSaveAudit(PID,IsFullSave,OldRow,NewRow)
 SELECT COALESCE(i.PID,d.PID),@full,CASE WHEN d.PID IS NULL THEN NULL ELSE $oldPlayer END,CASE WHEN i.PID IS NULL THEN NULL ELSE $newPlayer END
 FROM inserted i FULL OUTER JOIN deleted d ON i.PID=d.PID WHERE COALESCE(i.PID,d.PID) IN(8561,8562);
END;
"@)
    $oldItem=Get-SessionStatRespecRowExpression d Item;$newItem=Get-SessionStatRespecRowExpression i Item
    # Generic baseline's unrelated three item mutations remain covered by the
    # unchanged harness validator/reset before this catalog's global gate.
    Invoke-SessionFixtureSql $Database @('-Q',@"
CREATE TRIGGER dbo.AuditStatRespecItem ON dbo.Item AFTER INSERT,UPDATE,DELETE AS
BEGIN SET NOCOUNT ON;
 INSERT dbo.StatRespecItemAudit(Kind,IID,OldRow,NewRow)
 SELECT CASE WHEN d.IID IS NULL THEN 'I' WHEN i.IID IS NULL THEN 'D' ELSE 'U' END,COALESCE(i.IID,d.IID),
 CASE WHEN d.IID IS NULL THEN NULL ELSE $oldItem END,CASE WHEN i.IID IS NULL THEN NULL ELSE $newItem END
 FROM inserted i FULL OUTER JOIN deleted d ON i.IID=d.IID
 WHERE COALESCE(i.IID,d.IID) IN(960100,960139) OR i.PID IN(8561,8562) OR d.PID IN(8561,8562);
END;
"@)
    foreach($table in @('Skill','Quest','BuffRemain','MLM')){
        Invoke-SessionFixtureSql $Database @('-Q',"CREATE TRIGGER dbo.AuditStatRespec$table ON dbo.[$table] AFTER INSERT,UPDATE,DELETE AS BEGIN SET NOCOUNT ON;INSERT dbo.StatRespecOtherAudit(TableName,InsertedRows,DeletedRows) SELECT '$table',(SELECT COUNT(*) FROM inserted),(SELECT COUNT(*) FROM deleted) WHERE EXISTS(SELECT 1 FROM inserted WHERE PID IN(8561,8562)) OR EXISTS(SELECT 1 FROM deleted WHERE PID IN(8561,8562));END;")
    }
}
function Initialize-SessionStatRespecAuth([string]$Database){
    Invoke-SessionFixtureSql $Database @('-Q',"SET NOCOUNT ON;IF EXISTS(SELECT 1 FROM dbo.Login WHERE UID IN(9480,9481) OR ID='respecacct') THROW 51000,'Stat respec Auth identity collision.',1;INSERT dbo.Login(UID,ID,PWD,Birth,[Type],ExpTime) VALUES(9480,'respecacct',0xFE1FFCB01F79,'19800101',8,0);")
    Invoke-SessionFixtureSql $Database @('-Q',@'
CREATE TRIGGER dbo.AuditStatRespecLog ON dbo.Log AFTER INSERT AS
BEGIN SET NOCOUNT ON;INSERT dbo.StatRespecLogAudit(MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4)
 SELECT MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4 FROM inserted WHERE MainType<>8 AND (ID1 IN(8561,8562) OR ID2 IN(8561,8562) OR IID IN(960100,960139));END;
'@)
}
function Write-SessionStatRespecFailure([string]$Database,[string]$Directory,[string]$Label){
    $query=@'
SET NOCOUNT ON;
SELECT 'Player',* FROM dbo.Player ORDER BY PID;SELECT 'ExpectedPlayer',* FROM dbo.StatRespecExpectedPlayer ORDER BY PID;
SELECT 'Item',* FROM dbo.Item ORDER BY IID;SELECT 'ExpectedItem',* FROM dbo.StatRespecExpectedItem ORDER BY IID;
SELECT 'SaveAudit',* FROM dbo.StatRespecSaveAudit ORDER BY AuditID;SELECT 'ItemAudit',* FROM dbo.StatRespecItemAudit ORDER BY AuditID;
SELECT 'OtherAudit',* FROM dbo.StatRespecOtherAudit ORDER BY AuditID;SELECT 'LogAudit',* FROM dbo.StatRespecLogAudit ORDER BY AuditID;
SELECT 'Log',MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4 FROM dbo.Log WHERE MainType<>8 AND (ID1 IN(8561,8562) OR ID2 IN(8561,8562) OR IID IN(960100,960139));
SELECT 'Skill',* FROM dbo.Skill WHERE PID IN(8561,8562);SELECT 'Quest',* FROM dbo.Quest WHERE PID IN(8561,8562);
SELECT 'Buff',* FROM dbo.BuffRemain WHERE PID IN(8561,8562);SELECT 'MLM',* FROM dbo.MLM WHERE PID IN(8561,8562);
'@
    [IO.File]::WriteAllText((Join-Path $Directory 'stat-respec-failure-query.sql'),$query,[Text.UTF8Encoding]::new($false))
    try{$rows=@(Invoke-SessionFixtureSql $Database @('-Q',$query));[IO.File]::WriteAllLines((Join-Path $Directory 'stat-respec-failure-sql.txt'),[string[]]$rows,[Text.UTF8Encoding]::new($false))}catch{
        [IO.File]::WriteAllText((Join-Path $Directory 'stat-respec-failure-sql-error.txt'),"$Label : $_",[Text.UTF8Encoding]::new($false))
    }
}
function Assert-SessionStatRespec([string]$Database,[string]$Label,[ValidateSet('361','501','none')][string]$Profile,[string]$Directory){
    # Validate actual catalog first; generic IID4661/4662/4917 and Player4321
    # are checked by their unchanged validators, then by full global equality.
    $expected=Get-SessionStatRespecExpected $Profile
    Invoke-SessionFixtureSql $Database @('-Q',@"
SET NOCOUNT ON;
IF (SELECT [Profile] FROM dbo.StatRespecSettings)<>'$Profile' THROW 51000,'Stat respec profile differs.',1;
IF EXISTS(SELECT * FROM dbo.Player WHERE PID <>4321 EXCEPT SELECT * FROM dbo.StatRespecExpectedPlayer WHERE PID <>4321) OR EXISTS(SELECT * FROM dbo.StatRespecExpectedPlayer WHERE PID <>4321 EXCEPT SELECT * FROM dbo.Player WHERE PID <>4321) THROW 51000,'Stat respec global full29 Player fields differ.',1;
IF EXISTS(SELECT * FROM dbo.Item WHERE IID NOT IN(4661,4662,4917) EXCEPT SELECT * FROM dbo.StatRespecExpectedItem WHERE IID NOT IN(4661,4662,4917)) OR EXISTS(SELECT * FROM dbo.StatRespecExpectedItem WHERE IID NOT IN(4661,4662,4917) EXCEPT SELECT * FROM dbo.Item WHERE IID NOT IN(4661,4662,4917)) THROW 51000,'Stat respec global full17 Item fields differ.',1;
IF EXISTS(SELECT 1 FROM dbo.StatRespecOtherAudit) OR EXISTS(SELECT 1 FROM dbo.Skill WHERE PID IN(8561,8562)) OR EXISTS(SELECT 1 FROM dbo.Quest WHERE PID IN(8561,8562)) OR EXISTS(SELECT 1 FROM dbo.BuffRemain WHERE PID IN(8561,8562)) OR EXISTS(SELECT 1 FROM dbo.MLM WHERE PID IN(8561,8562)) THROW 51000,'Stat respec changed unsupported skills/quests/markers/MLM.',1;
"@)
    $mutations=@(Invoke-SessionFixtureSql $Database @('-Q',"SET NOCOUNT ON;SELECT Kind,IID,COALESCE(OldRow,'<NULL>'),COALESCE(NewRow,'<NULL>') FROM dbo.StatRespecItemAudit ORDER BY IID,AuditID;"))
    $saves=@(Invoke-SessionFixtureSql $Database @('-Q',"SET NOCOUNT ON;SELECT PID,IsFullSave,COALESCE(OldRow,'<NULL>'),COALESCE(NewRow,'<NULL>') FROM dbo.StatRespecSaveAudit ORDER BY PID,AuditID;"))
    [IO.File]::WriteAllLines((Join-Path $Directory "stat-respec-$Profile-$Label-mutations.txt"),[string[]]$mutations,[Text.UTF8Encoding]::new($false))
    [IO.File]::WriteAllLines((Join-Path $Directory "stat-respec-$Profile-$Label-saves.txt"),[string[]]$saves,[Text.UTF8Encoding]::new($false))
    if(($mutations-join"`n")-cne($expected.Mutations-join"`n")){throw "$Label stat respec complete17 old/new mutation chain differs"}
    if(($saves-join"`n")-cne($expected.Saves-join"`n")){throw "$Label stat respec complete29 immediate/retirement save chain differs"}
    Invoke-SessionFixtureSql $Database @('-Q',@'
SET NOCOUNT ON;SET XACT_ABORT ON;BEGIN TRANSACTION;
DELETE dbo.Item WHERE PID=8561 OR IID=960100;
INSERT dbo.Item SELECT * FROM dbo.StatRespecBaselineItem WHERE PID=8561;
UPDATE p SET Strength=b.Strength,Health=b.Health,Intelligence=b.Intelligence,Wisdom=b.Wisdom,Dexterity=b.Dexterity,CurHP=b.CurHP,CurMP=b.CurMP,PUPoint=b.PUPoint FROM dbo.Player p JOIN dbo.StatRespecBaselinePlayer b ON p.PID=b.PID WHERE p.PID=8561;
DELETE dbo.StatRespecSaveAudit;DELETE dbo.StatRespecItemAudit;DELETE dbo.StatRespecOtherAudit;
COMMIT TRANSACTION;
'@)
    "PASS $Label stat respec full29/17 old/new, immediate+retirement saves and foreign/global preservation"
}
function Assert-SessionStatRespecLogs([string]$Directory,[ValidateSet('361','501','none')][string]$Profile,[int]$Passes){
    $rows=@(Get-LogContents $Directory|Where-Object{$_-cmatch'^(normal|error) LOG_DB\('}|Where-Object{
        $parts=$_.Substring($_.IndexOf('(')+1).TrimEnd(')').Split(',');if($parts.Count-ne9){throw 'Malformed stat respec nine-field audit'}
        $parts[0]-ne'8'-and($parts[2]-in@('8561','8562')-or$parts[3]-in@('8561','8562')-or$parts[4]-in@('960100','960139'))
    });$expected=@(Get-SessionStatRespecLogs $Profile $Passes)
    if(($rows-join"`n")-cne($expected-join"`n")){throw 'Stat respec exact nine-field text audits differ'}
    'PASS stat respec exact nine-field text audits'
}
function Assert-SessionStatRespecSqlLogs([string]$Database,[ValidateSet('361','501','none')][string]$Profile,[int]$Passes){
    $expected=@(Get-SessionStatRespecLogs $Profile $Passes -Sql)
    $rows=@(Invoke-SessionFixtureSql $Database @('-Q','SET NOCOUNT ON;SELECT MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4 FROM dbo.Log WHERE MainType<>8 AND (ID1 IN(8561,8562) OR ID2 IN(8561,8562) OR IID IN(960100,960139));'))
    $ordered=@(Invoke-SessionFixtureSql $Database @('-Q','SET NOCOUNT ON;SELECT MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4 FROM dbo.StatRespecLogAudit ORDER BY AuditID;'))
    if(($rows-join"`n")-cne($expected-join"`n")-or($ordered-join"`n")-cne($expected-join"`n")){throw 'Stat respec exact nine-field SQL/observer audits differ'}
    'PASS stat respec exact nine-field SQL audits'
}

function Assert-SessionStatRespecGlobalBaseline([string]$Database,[string]$Label){
    # Runs after own actual-state checks/reset and the unchanged generic full17
    # and position validators/reset. There are no remaining row exclusions.
    Invoke-SessionFixtureSql $Database @('-Q',@'
SET NOCOUNT ON;
IF EXISTS(SELECT * FROM dbo.Item EXCEPT SELECT * FROM dbo.StatRespecBaselineItem) OR EXISTS(SELECT * FROM dbo.StatRespecBaselineItem EXCEPT SELECT * FROM dbo.Item) THROW 51000,'StatRespec final global full17 baseline differs.',1;
IF EXISTS(SELECT * FROM dbo.Player EXCEPT SELECT * FROM dbo.StatRespecBaselinePlayer) OR EXISTS(SELECT * FROM dbo.StatRespecBaselinePlayer EXCEPT SELECT * FROM dbo.Player) THROW 51000,'StatRespec final global full29 baseline differs.',1;
'@)
    "PASS $Label StatRespec final global17/29 baseline after exact generic reset"
}
