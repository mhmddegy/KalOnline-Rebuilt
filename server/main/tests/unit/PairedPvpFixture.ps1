# Independent lifecycle/defeat catalogs. Import defines functions only.
function Get-SessionPairedPvpItems([ValidateSet('lifecycle','defeat')][string]$Profile){
    $iid=if($Profile-eq'lifecycle'){5490}else{5491};$index=if($Profile-eq'lifecycle'){60065}else{60066}
    "8144|$iid|$index|0|1|1|100|100|0|0|0|0|0|0|0|0|0"
    '8553|960039|60065|7|200|1|13|12|222|1|2|3|4|1|6|7|8'
}
function Get-SessionPairedPvpSaveRows([ValidateSet('lifecycle','defeat')][string]$Profile){
    if($Profile-eq'lifecycle'){@('8144|149|149|0|0|0|1','8144|149|149|0|0|0|1','8145|149|149|0|0|0|1')}
    else{@('8144|149|149|0|0|0|1','8145|149|0|0|0|0|1')}
}
function Initialize-SessionPairedPvp([string]$Database,[ValidateSet('lifecycle','defeat')][string]$Profile){
    $rows=@(Get-SessionPairedPvpItems $Profile|ForEach-Object{'('+ $_.Replace('|',',')+')'})-join','
    Invoke-SessionFixtureSql $Database @('-Q',@"
SET NOCOUNT ON;SET XACT_ABORT ON;BEGIN TRANSACTION;
IF EXISTS(SELECT 1 FROM dbo.Player WHERE UID IN(9063,9064,9472) OR PID IN(8144,8145,8553) OR [Name] IN('CombatFixtureA','CombatFixtureB','PairForeign'))
 OR EXISTS(SELECT 1 FROM dbo.Item WHERE IID IN(5490,5491,960039) OR PID IN(8144,8145,8553))
 THROW 51000,'Paired PvP reserved fixture identities collide.',1;
SET IDENTITY_INSERT dbo.Player ON;
INSERT dbo.Player(UID,PID,[Name],Class,Specialty,[Level],GRole,Strength,Health,Intelligence,Wisdom,Dexterity,
 CurHP,CurMP,PUPoint,SUPoint,[Map],X,Y,Z,Face,Hair,Exp,Rage)
VALUES(9063,8144,'CombatFixtureA',0,0,2,0,60,1,1,1,5,149,157,0,0,0,19456,7168,0,4,7,0,0),
 (9064,8145,'CombatFixtureB',0,0,2,0,60,1,1,1,5,149,157,0,0,0,19488,7168,0,4,7,0,0),
 (9472,8553,'PairForeign',0,0,2,255,60,1,1,1,5,77,88,0,5,0,19520,7168,0,6,8,17,9);
SET IDENTITY_INSERT dbo.Player OFF;
INSERT dbo.Item(PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale) VALUES $rows;
SELECT * INTO dbo.PairedPvpBaselinePlayer FROM dbo.Player;
SELECT * INTO dbo.PairedPvpExpectedPlayer FROM dbo.Player;
IF '$Profile'='defeat' UPDATE dbo.PairedPvpExpectedPlayer SET CurHP=0 WHERE PID=8145;
SELECT * INTO dbo.PairedPvpBaselineItem FROM dbo.Item;
CREATE TABLE dbo.PairedPvpSettings([Profile] varchar(12));INSERT dbo.PairedPvpSettings VALUES('$Profile');
CREATE TABLE dbo.PairedPvpSaveAudit(AuditID int IDENTITY PRIMARY KEY,PID int,OldHP int,NewHP int,OldRole int,NewRole int,OtherFieldsChanged bit,IsFullSave bit);
CREATE TABLE dbo.PairedPvpMutationAudit(AuditID int IDENTITY PRIMARY KEY,[TableName] varchar(16),InsertedRows int,DeletedRows int);
CREATE TABLE dbo.PairedPvpLogAudit(AuditID int IDENTITY PRIMARY KEY,MainType int,LogType int,ID1 int,ID2 int,IID int,Val1 int,Val2 int,Val3 int,Val4 int);
COMMIT TRANSACTION;
"@)
    Invoke-SessionFixtureSql $Database @('-Q',@'
CREATE TRIGGER dbo.AuditPairedPvpPlayer ON dbo.Player AFTER INSERT,UPDATE,DELETE AS
BEGIN SET NOCOUNT ON;
 DECLARE @fullSave bit=0;IF UPDATE([Level]) SET @fullSave=1;
 INSERT dbo.PairedPvpSaveAudit(PID,OldHP,NewHP,OldRole,NewRole,OtherFieldsChanged,IsFullSave)
 SELECT COALESCE(i.PID,d.PID),d.CurHP,i.CurHP,d.GRole,i.GRole,
 CASE WHEN i.PID IS NULL OR d.PID IS NULL OR EXISTS(
  SELECT i.UID,i.PID,i.Admin,i.[Name],i.Class,i.Specialty,i.[Level],i.Contribute,i.Exp,i.GID,
  i.Strength,i.Health,i.Intelligence,i.Wisdom,i.Dexterity,i.CurMP,i.PUPoint,i.SUPoint,i.Killed,i.[Map],i.X,i.Y,i.Z,i.Face,i.Hair,i.RevivalId,i.Rage
  EXCEPT SELECT d.UID,d.PID,d.Admin,d.[Name],d.Class,d.Specialty,d.[Level],d.Contribute,d.Exp,d.GID,
  d.Strength,d.Health,d.Intelligence,d.Wisdom,d.Dexterity,d.CurMP,d.PUPoint,d.SUPoint,d.Killed,d.[Map],d.X,d.Y,d.Z,d.Face,d.Hair,d.RevivalId,d.Rage
 ) THEN 1 ELSE 0 END,@fullSave
 FROM inserted i FULL OUTER JOIN deleted d ON i.PID=d.PID WHERE COALESCE(i.PID,d.PID) IN(8144,8145,8553);
END;
'@)
    # The generic harness owns its three unrelated item changes. Its unchanged
    # full-table check restores them before this catalog's global equality gate.
    foreach($table in @('Item','Skill','Quest','BuffRemain','MLM')){
        Invoke-SessionFixtureSql $Database @('-Q',"CREATE TRIGGER dbo.AuditPairedPvp$table ON dbo.[$table] AFTER INSERT,UPDATE,DELETE AS BEGIN SET NOCOUNT ON;INSERT dbo.PairedPvpMutationAudit([TableName],InsertedRows,DeletedRows) SELECT '$table',(SELECT COUNT(*) FROM inserted),(SELECT COUNT(*) FROM deleted) WHERE EXISTS(SELECT 1 FROM inserted WHERE PID IN(8144,8145,8553)) OR EXISTS(SELECT 1 FROM deleted WHERE PID IN(8144,8145,8553));END;")
    }
}
function Initialize-SessionPairedPvpAuth([string]$Database){
    Invoke-SessionFixtureSql $Database @('-Q',@'
SET NOCOUNT ON;
IF EXISTS(SELECT 1 FROM dbo.Login WHERE UID IN(9063,9064,9472) OR ID IN('combataccta','combatacctb'))
 THROW 51000,'Paired PvP Auth identities collide.',1;
INSERT dbo.Login(UID,ID,PWD,Birth,[Type],ExpTime)
VALUES(9063,'combataccta',0xFE1FFCB01F79,'19800101',8,0),(9064,'combatacctb',0xFE1FFCB01F79,'19800101',8,0);
'@)
    Invoke-SessionFixtureSql $Database @('-Q',@'
CREATE TRIGGER dbo.AuditPairedPvpLog ON dbo.Log AFTER INSERT AS
BEGIN SET NOCOUNT ON;
 INSERT dbo.PairedPvpLogAudit(MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4)
 SELECT MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4 FROM inserted
 WHERE MainType<>8 AND (ID1 IN(8144,8145,8553) OR ID2 IN(8144,8145,8553));
END;
'@)
}
function Write-SessionPairedPvpFailure([string]$Database,[string]$Directory,[string]$Label){
    $query=@'
SET NOCOUNT ON;
SELECT 'Player',* FROM dbo.Player ORDER BY PID;
SELECT 'ExpectedPlayer',* FROM dbo.PairedPvpExpectedPlayer ORDER BY PID;
SELECT 'Item',* FROM dbo.Item ORDER BY IID;
SELECT 'SaveAudit',* FROM dbo.PairedPvpSaveAudit ORDER BY AuditID;
SELECT 'MutationAudit',* FROM dbo.PairedPvpMutationAudit ORDER BY AuditID;
SELECT 'LogAudit',* FROM dbo.PairedPvpLogAudit ORDER BY AuditID;
SELECT 'Log',MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4 FROM dbo.Log WHERE MainType<>8 AND (ID1 IN(8144,8145,8553) OR ID2 IN(8144,8145,8553));
SELECT 'Buff',* FROM dbo.BuffRemain WHERE PID IN(8144,8145,8553);
SELECT 'Skill',* FROM dbo.Skill WHERE PID IN(8144,8145,8553);
SELECT 'Quest',* FROM dbo.Quest WHERE PID IN(8144,8145,8553);
SELECT 'MLM',* FROM dbo.MLM WHERE PID IN(8144,8145,8553);
'@
    [IO.File]::WriteAllText((Join-Path $Directory 'paired-pvp-failure-query.sql'),$query,[Text.UTF8Encoding]::new($false))
    try{$rows=@(Invoke-SessionFixtureSql $Database @('-Q',$query));[IO.File]::WriteAllLines((Join-Path $Directory 'paired-pvp-failure-sql.txt'),[string[]]$rows,[Text.UTF8Encoding]::new($false))}catch{
        [IO.File]::WriteAllText((Join-Path $Directory 'paired-pvp-failure-sql-error.txt'),"$Label : $_",[Text.UTF8Encoding]::new($false))
    }
}
function Assert-SessionPairedPvp([string]$Database,[string]$Label,[ValidateSet('lifecycle','defeat')][string]$Profile,[string]$Directory){
    $query=@"
SET NOCOUNT ON;
IF (SELECT [Profile] FROM dbo.PairedPvpSettings)<>'$Profile' THROW 51000,'Paired PvP profile differs.',1;
IF EXISTS(SELECT * FROM dbo.Player EXCEPT SELECT * FROM dbo.PairedPvpExpectedPlayer)
 OR EXISTS(SELECT * FROM dbo.PairedPvpExpectedPlayer EXCEPT SELECT * FROM dbo.Player)
 THROW 51000,'Paired PvP global full29 Player fields differ.',1;
IF EXISTS(SELECT * FROM dbo.Item EXCEPT SELECT * FROM dbo.PairedPvpBaselineItem)
 OR EXISTS(SELECT * FROM dbo.PairedPvpBaselineItem EXCEPT SELECT * FROM dbo.Item)
 THROW 51000,'Paired PvP global full17 Item fields differ.',1;
SELECT PID,OldHP,NewHP,OldRole,NewRole,OtherFieldsChanged,IsFullSave FROM dbo.PairedPvpSaveAudit ORDER BY PID,AuditID;
SELECT COUNT(*) FROM dbo.PairedPvpMutationAudit;
SELECT (SELECT COUNT(*) FROM dbo.Skill WHERE PID IN(8144,8145,8553))+(SELECT COUNT(*) FROM dbo.Quest WHERE PID IN(8144,8145,8553))+
 (SELECT COUNT(*) FROM dbo.BuffRemain WHERE PID IN(8144,8145,8553))+(SELECT COUNT(*) FROM dbo.MLM WHERE PID IN(8144,8145,8553));
"@
    $rows=@(Invoke-SessionFixtureSql $Database @('-Q',$query));$expected=@(Get-SessionPairedPvpSaveRows $Profile)+@('0','0')
    [IO.File]::WriteAllLines((Join-Path $Directory "paired-pvp-$Profile-$Label-sql.txt"),[string[]]$rows,[Text.UTF8Encoding]::new($false))
    $global=@(Invoke-SessionFixtureSql $Database @('-Q','SET NOCOUNT ON;SELECT * FROM dbo.PairedPvpSaveAudit ORDER BY AuditID;'))
    [IO.File]::WriteAllLines((Join-Path $Directory "paired-pvp-$Profile-$Label-global-save-order.txt"),[string[]]$global,[Text.UTF8Encoding]::new($false))
    if(($rows-join"`n")-cne($expected-join"`n")){throw "$Label paired PvP full save/zero mutation/marker fields differ: $($rows-join', ')"}
    # Cross-PID worker completion order is retained above, while each PID's
    # complete old/new save chain is strict. Restore only the authored HP delta.
    $reset=if($Profile-eq'defeat'){"UPDATE dbo.Player SET CurHP=149 WHERE PID=8145 AND UID=9064 AND CurHP=0;IF @@ROWCOUNT<>1 THROW 51000,'Paired PvP HP reset failed.',1;"}else{''}
    Invoke-SessionFixtureSql $Database @('-Q',"SET NOCOUNT ON;SET XACT_ABORT ON;BEGIN TRANSACTION;$reset DELETE dbo.PairedPvpSaveAudit;DELETE dbo.PairedPvpMutationAudit;COMMIT TRANSACTION;")
}
function Assert-SessionPairedPvpLogs([string]$Directory){
    $rows=@(Get-LogContents $Directory|Where-Object{$_-cmatch'^(normal|error) LOG_DB\('}|Where-Object{
        $parts=$_.Substring($_.IndexOf('(')+1).TrimEnd(')').Split(',');if($parts.Count-ne9){throw 'Malformed paired PvP nine-field audit'}
        $parts[0]-ne'8'-and($parts[2]-in@('8144','8145','8553')-or$parts[3]-in@('8144','8145','8553'))
    })
    if($rows.Count){throw 'Paired PvP emitted an unexpected eligible nine-field text audit'}
    'PASS paired PvP zero eligible nine-field text audits'
}
function Assert-SessionPairedPvpSqlLogs([string]$Database){
    $rows=@(Invoke-SessionFixtureSql $Database @('-Q','SET NOCOUNT ON;SELECT (SELECT COUNT(*) FROM dbo.Log WHERE MainType<>8 AND (ID1 IN(8144,8145,8553) OR ID2 IN(8144,8145,8553)))+(SELECT COUNT(*) FROM dbo.PairedPvpLogAudit);'))
    if(($rows-join'')-cne'0'){throw 'Paired PvP emitted an unexpected eligible SQL nine-field audit'}
    'PASS paired PvP zero eligible nine-field SQL audits'
}
