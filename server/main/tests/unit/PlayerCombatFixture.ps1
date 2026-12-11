function Initialize-SessionPlayerCombat([string]$Database){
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
VALUES(8144,5490,60065,0,1,1,100,100,197,0,0,0,0,0,0,0,0),
      (8146,5499,60065,0,136,1,13,12,145,1,2,3,4,1,6,7,8);
CREATE TABLE dbo.PlayerCombatSaveAudit(AuditID int IDENTITY PRIMARY KEY,PID int,OldRole tinyint,NewRole tinyint,
 OldHP smallint,NewHP smallint,OtherFieldsChanged bit);
CREATE TABLE dbo.PlayerCombatItemAudit(AuditID int IDENTITY PRIMARY KEY,IID int);
'@)
    Invoke-SessionFixtureSql $Database @('-Q',@'
CREATE TRIGGER dbo.AuditFixturePlayerCombatSaves ON dbo.Player AFTER UPDATE AS
BEGIN
 SET NOCOUNT ON;
 IF NOT UPDATE([Level]) RETURN;
 INSERT dbo.PlayerCombatSaveAudit(PID,OldRole,NewRole,OldHP,NewHP,OtherFieldsChanged)
 SELECT i.PID,d.GRole,i.GRole,d.CurHP,i.CurHP,
 CASE WHEN EXISTS(
  SELECT i.UID,i.PID,i.Admin,i.[Name],i.Class,i.Specialty,i.[Level],i.Contribute,i.Exp,i.GID,
   i.Strength,i.Health,i.Intelligence,i.Wisdom,i.Dexterity,i.CurMP,i.PUPoint,i.SUPoint,i.Killed,i.[Map],i.X,i.Y,i.Z,i.Face,i.Hair,i.RevivalId,i.Rage
  EXCEPT
  SELECT d.UID,d.PID,d.Admin,d.[Name],d.Class,d.Specialty,d.[Level],d.Contribute,d.Exp,d.GID,
   d.Strength,d.Health,d.Intelligence,d.Wisdom,d.Dexterity,d.CurMP,d.PUPoint,d.SUPoint,d.Killed,d.[Map],d.X,d.Y,d.Z,d.Face,d.Hair,d.RevivalId,d.Rage
 ) THEN 1 ELSE 0 END
 FROM inserted i JOIN deleted d ON i.PID=d.PID WHERE i.PID IN(8144,8145,8146);
END;
'@)
    Invoke-SessionFixtureSql $Database @('-Q',@'
CREATE TRIGGER dbo.AuditFixturePlayerCombatItems ON dbo.Item AFTER INSERT,UPDATE,DELETE AS
BEGIN
 SET NOCOUNT ON;
 INSERT dbo.PlayerCombatItemAudit(IID)
 SELECT IID FROM inserted WHERE IID IN(5490,5499)
 UNION
 SELECT IID FROM deleted WHERE IID IN(5490,5499);
END;
'@)
}
function Initialize-SessionPlayerCombatAuth([string]$Database){
    Invoke-SessionFixtureSql $Database @('-Q',@'
SET NOCOUNT ON;
INSERT dbo.Login(UID,ID,PWD,Birth,[Type],ExpTime)
VALUES(9063,'combataccta',0xFE1FFCB01F79,'19800101',8,0),(9064,'combatacctb',0xFE1FFCB01F79,'19800101',8,0);
'@)
}
function Assert-SessionPlayerCombat([string]$Database,[string]$Label){
    $rows=@(Invoke-SessionFixtureSql $Database @('-Q',@'
SET NOCOUNT ON;
SELECT UID,PID,Admin,[Name],Class,Specialty,[Level],Contribute,Exp,GID,GRole,Strength,Health,Intelligence,Wisdom,Dexterity,
 CurHP,CurMP,PUPoint,SUPoint,Killed,[Map],X,Y,Z,Face,Hair,RevivalId,Rage FROM dbo.Player WHERE PID IN(8144,8145,8146) ORDER BY PID;
SELECT PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale
 FROM dbo.Item WHERE PID IN(8144,8145,8146) OR IID IN(5490,5499) ORDER BY IID;
SELECT PID,OldRole,NewRole,OldHP,NewHP,OtherFieldsChanged FROM dbo.PlayerCombatSaveAudit ORDER BY PID,AuditID;
SELECT (SELECT COUNT(*) FROM dbo.PlayerCombatItemAudit)+
 (SELECT COUNT(*) FROM dbo.Skill WHERE PID IN(8144,8145,8146))+
 (SELECT COUNT(*) FROM dbo.Quest WHERE PID IN(8144,8145,8146))+
 (SELECT COUNT(*) FROM dbo.BuffRemain WHERE PID IN(8144,8145,8146));
'@))
    $expected=@(
      '9063|8144|0|CombatFixtureA|0|0|2|0|0|0|3|60|1|1|1|5|149|157|0|0|0|0|19456|7168|0|0|0|0|0',
      '9064|8145|0|CombatFixtureB|0|0|2|0|0|0|0|60|1|1|1|5|127|157|0|0|0|0|19488|7168|0|0|0|0|0',
      '9065|8146|0|CombatOther|0|0|2|0|17|0|255|60|1|1|1|5|77|88|0|5|0|0|19456|7168|0|0|0|0|9',
      '8144|5490|60065|0|1|1|100|100|197|0|0|0|0|0|0|0|0',
      '8146|5499|60065|0|136|1|13|12|145|1|2|3|4|1|6|7|8',
      '8144|0|3|149|149|0','8144|3|3|149|149|0','8145|0|0|149|127|0','0')
    if(($rows-join"`n")-cne($expected-join"`n")){throw "$Label player combat SQL rows/audits/foreign metadata differed: $($rows-join', ')"}
    Invoke-SessionFixtureSql $Database @('-Q',@'
SET NOCOUNT ON;SET XACT_ABORT ON;BEGIN TRANSACTION;
UPDATE dbo.Player SET GRole=0 WHERE PID=8144 AND UID=9063 AND GRole=3;
IF @@ROWCOUNT<>1 THROW 51000,'Could not reset combat attacker.',1;
UPDATE dbo.Player SET CurHP=149 WHERE PID=8145 AND UID=9064 AND CurHP=127;
IF @@ROWCOUNT<>1 THROW 51000,'Could not reset combat target.',1;
DELETE dbo.PlayerCombatSaveAudit;
COMMIT TRANSACTION;
'@)
    "PASS $Label DataSvrT persisted exact player combat GRole3 and HP127 through three saves and reload, unchanged equipment and foreign rows"
}
function Assert-SessionPlayerCombatLogs([string]$Directory){
    $rows=@(Get-LogContents $Directory|Where-Object{$_-cmatch'^(normal|error) LOG_DB\([^,]+,[^,]+,81(?:44|45|46),'})
    if($rows.Count){throw 'Neutral player combat added an unexpected text SQL audit'}
    'PASS neutral player combat added no DataSvrT text audit'
}
function Assert-SessionPlayerCombatSqlLogs([string]$Database){
    $rows=@(Invoke-SessionFixtureSql $Database @('-Q',@'
SET NOCOUNT ON;SELECT COUNT(*) FROM dbo.Log WHERE ID1 IN(8144,8145,8146) OR ID2 IN(8144,8145,8146);
'@))
    if(($rows-join'')-cne'0'){throw 'Neutral player combat added unexpected SQL Log rows'}
    'PASS neutral player combat added no SQL Log rows'
}
