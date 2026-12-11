function Initialize-SessionPlayerLethal([string]$Database){
    Invoke-SessionFixtureSql $Database @('-Q',@'
SET NOCOUNT ON;
SET IDENTITY_INSERT dbo.Player ON;
INSERT dbo.Player(UID,PID,[Name],Class,Specialty,[Level],GRole,Strength,Health,Intelligence,Wisdom,Dexterity,
 CurHP,CurMP,PUPoint,SUPoint,[Map],X,Y,Z,Face,Hair,Exp,Rage)
VALUES(9063,8144,'CombatFixtureA',0,0,2,0,60,1,1,1,5,149,157,0,0,0,19456,7168,0,0,0,0,0),
      (9064,8145,'CombatFixtureB',0,0,2,0,60,1,1,1,5,149,157,0,0,0,19488,7168,0,0,0,0,0),
      (9065,8146,'CombatOther',0,0,2,255,60,1,1,1,5,77,88,0,5,0,19456,7168,0,0,0,17,9);
SET IDENTITY_INSERT dbo.Player OFF;
INSERT dbo.Item(PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale)
VALUES(8144,5490,60066,0,1,1,100,100,197,0,0,0,0,0,0,0,0),
      (8145,5492,60070,0,0,3,0,0,197,0,0,0,0,0,0,0,0),
      (8146,5499,60065,0,136,1,13,12,145,1,2,3,4,1,6,7,8);
CREATE TABLE dbo.PlayerLethalAudit(AuditID int IDENTITY PRIMARY KEY,Kind char(1),PID int,[Type] int,
 OldRemain int,NewRemain int,OldHP smallint,NewHP smallint,OldRole tinyint,NewRole tinyint,
 X int,Y int,Z int,OtherFieldsChanged bit);
CREATE TABLE dbo.PlayerLethalItemAudit(AuditID int IDENTITY PRIMARY KEY,IID int);
'@)
    Invoke-SessionFixtureSql $Database @('-Q',@'
CREATE TRIGGER dbo.AuditFixturePlayerLethalSaves ON dbo.Player AFTER UPDATE AS
BEGIN
 SET NOCOUNT ON;
 IF NOT UPDATE([Level]) RETURN;
 INSERT dbo.PlayerLethalAudit(Kind,PID,OldHP,NewHP,OldRole,NewRole,X,Y,Z,OtherFieldsChanged)
 SELECT 'S',i.PID,d.CurHP,i.CurHP,d.GRole,i.GRole,i.X,i.Y,i.Z,
 CASE WHEN EXISTS(
 SELECT i.UID,i.PID,i.Admin,i.[Name],i.Class,i.Specialty,i.[Level],i.Contribute,i.Exp,i.GID,
 i.Strength,i.Health,i.Intelligence,i.Wisdom,i.Dexterity,i.CurMP,i.PUPoint,i.SUPoint,i.Killed,i.[Map],i.Face,i.Hair,i.RevivalId,i.Rage
 EXCEPT
 SELECT d.UID,d.PID,d.Admin,d.[Name],d.Class,d.Specialty,d.[Level],d.Contribute,d.Exp,d.GID,
 d.Strength,d.Health,d.Intelligence,d.Wisdom,d.Dexterity,d.CurMP,d.PUPoint,d.SUPoint,d.Killed,d.[Map],d.Face,d.Hair,d.RevivalId,d.Rage
 ) THEN 1 ELSE 0 END
 FROM inserted i JOIN deleted d ON i.PID=d.PID WHERE i.PID IN(8144,8145,8146);
END;
'@)
    Invoke-SessionFixtureSql $Database @('-Q',@'
CREATE TRIGGER dbo.AuditFixturePlayerLethalMarkers ON dbo.BuffRemain AFTER INSERT,UPDATE,DELETE AS
BEGIN
 SET NOCOUNT ON;
 INSERT dbo.PlayerLethalAudit(Kind,PID,[Type],OldRemain,NewRemain)
 SELECT CASE WHEN d.PID IS NULL THEN 'I' WHEN i.PID IS NULL THEN 'D' ELSE 'U' END,
 COALESCE(i.PID,d.PID),COALESCE(i.[Type],d.[Type]),d.Remain,i.Remain
 FROM inserted i FULL JOIN deleted d ON i.PID=d.PID AND i.[Type]=d.[Type]
 WHERE COALESCE(i.PID,d.PID) IN(8144,8145,8146);
END;
'@)
    Invoke-SessionFixtureSql $Database @('-Q',@'
CREATE TRIGGER dbo.AuditFixturePlayerLethalItems ON dbo.Item AFTER INSERT,UPDATE,DELETE AS
BEGIN
 SET NOCOUNT ON;
 INSERT dbo.PlayerLethalItemAudit(IID)
 SELECT IID FROM inserted WHERE IID IN(5490,5492,5499)
 UNION SELECT IID FROM deleted WHERE IID IN(5490,5492,5499);
END;
'@)
}
function Initialize-SessionPlayerLethalAuth([string]$Database){
    Invoke-SessionFixtureSql $Database @('-Q',@'
SET NOCOUNT ON;
INSERT dbo.Login(UID,ID,PWD,Birth,[Type],ExpTime)
VALUES(9063,'combataccta',0xFE1FFCB01F79,'19800101',8,0),(9064,'combatacctb',0xFE1FFCB01F79,'19800101',8,0);
'@)
}
function Assert-SessionPlayerLethal([string]$Database,[string]$Label){
    $destination=@(Invoke-SessionFixtureSql $Database @('-Q','SET NOCOUNT ON;SELECT X,Y,Z FROM dbo.Player WHERE PID=8145 AND UID=9064;'))
    if($destination.Count-ne1-or$destination[0]-notmatch'^(\d+)\|(\d+)\|23$'){throw "$Label lethal revival destination is missing"}
    $x=[uint32]$Matches[1];$y=[uint32]$Matches[2]
    if($x-lt257298-or$x-gt257362-or$y-lt259358-or$y-gt259422){throw "$Label lethal SQL destination is outside validated revival bounds"}
    $rows=@(Invoke-SessionFixtureSql $Database @('-Q',@'
SET NOCOUNT ON;
SELECT UID,PID,Admin,[Name],Class,Specialty,[Level],Contribute,Exp,GID,GRole,Strength,Health,Intelligence,Wisdom,Dexterity,
 CurHP,CurMP,PUPoint,SUPoint,Killed,[Map],X,Y,Z,Face,Hair,RevivalId,Rage FROM dbo.Player WHERE PID IN(8144,8145,8146) ORDER BY PID;
SELECT PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale
 FROM dbo.Item WHERE PID IN(8144,8145,8146) OR IID IN(5490,5492,5499) ORDER BY IID;
SELECT Kind,PID,COALESCE([Type],0),COALESCE(OldRemain,0),COALESCE(NewRemain,0),
 COALESCE(OldHP,0),COALESCE(NewHP,0),COALESCE(OldRole,0),COALESCE(NewRole,0),
 COALESCE(X,0),COALESCE(Y,0),COALESCE(Z,0),COALESCE(OtherFieldsChanged,0)
 FROM dbo.PlayerLethalAudit WHERE PID=8145 ORDER BY AuditID;
SELECT Kind,PID,OldHP,NewHP,OldRole,NewRole,X,Y,Z,OtherFieldsChanged FROM dbo.PlayerLethalAudit WHERE PID<>8145 ORDER BY AuditID;
SELECT (SELECT COUNT(*) FROM dbo.PlayerLethalItemAudit)+
 (SELECT COUNT(*) FROM dbo.Skill WHERE PID IN(8144,8145,8146))+
 (SELECT COUNT(*) FROM dbo.Quest WHERE PID IN(8144,8145,8146))+
 (SELECT COUNT(*) FROM dbo.BuffRemain WHERE PID IN(8144,8145,8146));
'@))
    $expected=@(
      '9063|8144|0|CombatFixtureA|0|0|2|0|0|0|3|60|1|1|1|5|149|157|0|0|0|0|19456|7168|0|0|0|0|0',
      "9064|8145|0|CombatFixtureB|0|0|2|0|0|0|0|60|1|1|1|5|149|157|0|0|0|0|$x|$y|23|0|0|0|0",
      '9065|8146|0|CombatOther|0|0|2|0|17|0|255|60|1|1|1|5|77|88|0|5|0|0|19456|7168|0|0|0|0|9',
      '8144|5490|60066|0|1|1|100|100|197|0|0|0|0|0|0|0|0',
      '8145|5492|60070|0|0|3|0|0|197|0|0|0|0|0|0|0|0',
      '8146|5499|60065|0|136|1|13|12|145|1|2|3|4|1|6|7|8',
      'I|8145|65|0|600|0|0|0|0|0|0|0|0',
      'I|8145|67|0|600|0|0|0|0|0|0|0|0',
      'S|8145|0|0|0|149|0|0|0|19488|7168|0|0',
      'U|8145|67|600|600|0|0|0|0|0|0|0|0',
      'U|8145|65|600|600|0|0|0|0|0|0|0|0',
      'D|8145|67|600|0|0|0|0|0|0|0|0|0',
      'D|8145|65|600|0|0|0|0|0|0|0|0|0',
      "S|8145|0|0|0|0|149|0|0|$x|$y|23|0",
      'S|8144|149|149|0|3|19456|7168|0|0','0')
    if(($rows-join"`n")-cne($expected-join"`n")){throw "$Label lethal SQL rows/ordered marker-save audits/foreign metadata differed: $($rows-join', ')"}
    Invoke-SessionFixtureSql $Database @('-Q',@'
SET NOCOUNT ON;SET XACT_ABORT ON;BEGIN TRANSACTION;
UPDATE dbo.Player SET GRole=0 WHERE PID=8144 AND UID=9063 AND GRole=3;
IF @@ROWCOUNT<>1 THROW 51000,'Could not reset lethal attacker.',1;
UPDATE dbo.Player SET X=19488,Y=7168,Z=0 WHERE PID=8145 AND UID=9064 AND CurHP=149 AND Killed=0;
IF @@ROWCOUNT<>1 THROW 51000,'Could not reset lethal target.',1;
DELETE dbo.PlayerLethalAudit;
COMMIT TRANSACTION;
'@)
    "PASS $Label DataSvrT persisted lethal KO Killed0, ordered65/67 insert-save-update-delete, three full saves, real revival destination and foreign metadata"
}
function Assert-SessionPlayerLethalLogs([string]$Directory){
    $rows=@(Get-LogContents $Directory|Where-Object{$_-cmatch'^(normal|error) LOG_DB\([^,]+,[^,]+,81(?:44|45|46),'})
    if($rows.Count){throw 'Neutral lethal combat added an unexpected text SQL audit'}
    'PASS neutral lethal combat added no DataSvrT text audit'
}
function Assert-SessionPlayerLethalSqlLogs([string]$Database){
    $rows=@(Invoke-SessionFixtureSql $Database @('-Q',@'
SET NOCOUNT ON;SELECT COUNT(*) FROM dbo.Log WHERE ID1 IN(8144,8145,8146) OR ID2 IN(8144,8145,8146);
'@))
    if(($rows-join'')-cne'0'){throw 'Neutral lethal combat added unexpected SQL Log rows'}
    'PASS neutral lethal combat added no SQL Log rows'
}

# Test-only schema: the matching Data binary executes an INSERT with three values;
# the shared synthetic PKBulletin table has a non-identity key and cannot accept it.
# This identity fixture supports that SQL contract, but does not assert live schema parity.
function Initialize-SessionPkVictim([string]$Database, [bool]$DropItem=$false) {
    if (!$DropItem) { Invoke-SessionFixtureSql $Database @('-Q','DELETE dbo.Item WHERE IID=5492 AND PID=8145;') }
    Invoke-SessionFixtureSql $Database @('-Q',@'
SET NOCOUNT ON;

DROP TABLE dbo.PKBulletin;
CREATE TABLE dbo.PKBulletin ([Index] int IDENTITY(1,1) NOT NULL PRIMARY KEY, NameGuild varchar(16) NOT NULL, NameCatch varchar(16) NOT NULL, NameAssassin varchar(16) NOT NULL);
SET IDENTITY_INSERT dbo.PKBulletin ON;
INSERT dbo.PKBulletin([Index],NameGuild,NameCatch,NameAssassin) VALUES (12,'Q','Dog','Z'),(37,'GuildLong','CatchWide','ActorLong');
SET IDENTITY_INSERT dbo.PKBulletin OFF;
'@)
}
function Assert-SessionPkVictim([string]$Database,[string]$Label) {
    $rows=@(Invoke-SessionFixtureSql $Database @('-Q',@'
SET NOCOUNT ON;
SELECT NameGuild,NameCatch,NameAssassin FROM dbo.PKBulletin WHERE NameCatch='CombatFixtureA' ORDER BY [Index];
SELECT [Type],Remain FROM dbo.BuffRemain WHERE PID=8145 ORDER BY [Type];
SELECT PID,CurHP,GRole FROM dbo.Player WHERE PID IN(8144,8145) ORDER BY PID;
'@))
    $expected=@('|CombatFixtureA|CombatFixtureB','65|600','66|600','8144|149|0','8145|0|0')
    if (($rows -join "`n") -cne ($expected -join "`n")) { throw "$Label PK bulletin, markers or player rows differed: $($rows -join ', ')" }
    Invoke-SessionFixtureSql $Database @('-Q',@'
SET NOCOUNT ON; SET XACT_ABORT ON; BEGIN TRANSACTION;
DELETE dbo.PKBulletin WHERE NameCatch='CombatFixtureA' AND NameAssassin='CombatFixtureB';
DELETE dbo.BuffRemain WHERE PID=8145 AND [Type] IN(65,66);
UPDATE dbo.Player SET CurHP=149 WHERE PID=8145 AND UID=9064 AND CurHP=0;
IF @@ROWCOUNT<>1 THROW 51000,'Could not reset PK victim.',1;
DELETE dbo.PlayerLethalAudit;
COMMIT TRANSACTION;
'@)
    "PASS $Label actual Data PK bulletin insert and marker66 cold reload"
}

function Assert-SessionPkVictimDrop([string]$Database,[string]$Label) {
    $item=@(Invoke-SessionFixtureSql $Database @('-Q','SET NOCOUNT ON; SELECT PID,IID,[Index],Num,Info FROM dbo.Item WHERE IID=5492; SELECT COUNT(*) FROM dbo.PlayerLethalItemAudit WHERE IID=5492;'))
    if (($item -join "`n") -cne "0|5492|60070|3|0`n1") { throw "$Label PK drop ownership/audit mismatch: $($item -join ', ')" }
    Assert-SessionPkVictim $Database $Label
    Invoke-SessionFixtureSql $Database @('-Q',"SET XACT_ABORT ON; UPDATE dbo.Item SET PID=8145 WHERE IID=5492 AND PID=0; IF @@ROWCOUNT<>1 THROW 51000,'Could not restore disposable PK item.',1; DELETE dbo.PlayerLethalItemAudit;")
    "PASS $Label PK drop persisted ground ownership and victim cold reload"
}
