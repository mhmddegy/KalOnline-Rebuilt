function Initialize-SessionPartyExperience([string]$Database){
    Invoke-SessionFixtureSql $Database @('-Q',@'
SET NOCOUNT ON;
SET IDENTITY_INSERT dbo.Player ON;
INSERT dbo.Player(UID,PID,[Name],Class,Specialty,[Level],GRole,Strength,Health,Intelligence,Wisdom,Dexterity,
 CurHP,CurMP,PUPoint,SUPoint,[Map],X,Y,Z,Face,Hair,Exp,Rage)
VALUES(9080,8161,'PartyExpA',0,0,2,0,60,1,1,1,5,149,157,0,0,0,25600,7168,0,0,0,0,0),
      (9081,8162,'PartyExpB',0,0,2,0,60,1,1,1,5,149,157,0,0,0,25632,7168,0,0,0,0,0),
      (9083,8164,'PartyExpOther',0,0,2,255,60,1,1,1,5,77,88,0,5,0,25600,7168,0,0,0,17,9);
SET IDENTITY_INSERT dbo.Player OFF;
INSERT dbo.Item(PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale)
VALUES(8161,5580,60080,0,1,1,100,100,0,0,0,0,0,0,0,0,0),
      (8164,5589,60080,0,136,1,13,12,145,1,2,3,4,1,6,7,8);
CREATE TABLE dbo.PartyExperienceSaveAudit(AuditID int IDENTITY PRIMARY KEY,PID int,OldLevel int,NewLevel int,
 OldExp bigint,NewExp bigint,PU int,SU int,HP int,MP int,Rage int,OtherFieldsChanged bit);
CREATE TABLE dbo.PartyExperienceItemAudit(AuditID int IDENTITY PRIMARY KEY,IID int);
'@)
    Invoke-SessionFixtureSql $Database @('-Q',@'
CREATE TRIGGER dbo.AuditFixturePartyExperienceSave ON dbo.Player AFTER UPDATE AS
BEGIN
 SET NOCOUNT ON;
 IF NOT UPDATE([Level]) RETURN;
 INSERT dbo.PartyExperienceSaveAudit(PID,OldLevel,NewLevel,OldExp,NewExp,PU,SU,HP,MP,Rage,OtherFieldsChanged)
 SELECT i.PID,d.[Level],i.[Level],d.Exp,i.Exp,i.PUPoint,i.SUPoint,i.CurHP,i.CurMP,i.Rage,
 CASE WHEN EXISTS(
  SELECT i.UID,i.PID,i.Admin,i.[Name],i.Class,i.Specialty,i.Contribute,i.GID,i.GRole,
   i.Strength,i.Health,i.Intelligence,i.Wisdom,i.Dexterity,i.Killed,i.[Map],i.X,i.Y,i.Z,i.Face,i.Hair,i.RevivalId,i.Rage
  EXCEPT
  SELECT d.UID,d.PID,d.Admin,d.[Name],d.Class,d.Specialty,d.Contribute,d.GID,d.GRole,
   d.Strength,d.Health,d.Intelligence,d.Wisdom,d.Dexterity,d.Killed,d.[Map],d.X,d.Y,d.Z,d.Face,d.Hair,d.RevivalId,d.Rage
 ) THEN 1 ELSE 0 END
 FROM inserted i JOIN deleted d ON i.PID=d.PID WHERE i.PID IN(8161,8162,8164);
END;
'@)
    Invoke-SessionFixtureSql $Database @('-Q',@'
CREATE TRIGGER dbo.AuditFixturePartyExperienceItem ON dbo.Item AFTER INSERT,UPDATE,DELETE AS
BEGIN
 SET NOCOUNT ON;
 INSERT dbo.PartyExperienceItemAudit(IID)
 SELECT COALESCE(i.IID,d.IID) FROM inserted i FULL JOIN deleted d ON i.IID=d.IID
 WHERE i.IID IN(5580,5589) OR d.IID IN(5580,5589);
END;
'@)
}
function Initialize-SessionPartyExperienceAuth([string]$Database){
    Invoke-SessionFixtureSql $Database @('-Q',@'
SET NOCOUNT ON;
INSERT dbo.Login(UID,ID,PWD,Birth,[Type],ExpTime)
VALUES(9080,'pexpaccta',0xFE1FFCB01F79,'19800101',8,0),(9081,'pexpacctb',0xFE1FFCB01F79,'19800101',8,0);
'@)
}
function Assert-SessionPartyExperience([string]$Database,[string]$Label){
    $rows=@(Invoke-SessionFixtureSql $Database @('-Q',@'
SET NOCOUNT ON;
SELECT PID,UID,Admin,[Name],Class,Specialty,[Level],Contribute,Exp,GID,GRole,Strength,Health,Intelligence,Wisdom,Dexterity,
 CurHP,CurMP,PUPoint,SUPoint,Killed,[Map],X,Y,Z,Face,Hair,RevivalId,Rage FROM dbo.Player WHERE PID IN(8161,8162,8164) ORDER BY PID;
SELECT PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale
 FROM dbo.Item WHERE IID IN(5580,5589) ORDER BY IID;
SELECT PID,OldLevel,NewLevel,OldExp,NewExp,PU,SU,HP,MP,Rage,OtherFieldsChanged
 FROM dbo.PartyExperienceSaveAudit ORDER BY PID,AuditID;
SELECT COUNT(*) FROM dbo.PartyExperienceItemAudit;
SELECT COUNT(*) FROM dbo.Skill WHERE PID IN(8161,8162,8164);
SELECT COUNT(*) FROM dbo.Quest WHERE PID IN(8161,8162,8164);
'@))
    $expected=@(
        '8161|9080|0|PartyExpA|0|0|3|0|3|0|0|60|1|1|1|5|167|165|5|1|0|0|25600|7168|0|0|0|0|0'
        '8162|9081|0|PartyExpB|0|0|3|0|3|0|0|60|1|1|1|5|167|165|5|1|0|0|25632|7168|0|0|0|0|0'
        '8164|9083|0|PartyExpOther|0|0|2|0|17|0|255|60|1|1|1|5|77|88|0|5|0|0|25600|7168|0|0|0|0|9'
        '8161|5580|60080|0|1|1|100|100|0|0|0|0|0|0|0|0|0'
        '8164|5589|60080|0|136|1|13|12|145|1|2|3|4|1|6|7|8'
        '8161|2|3|0|3|5|1|167|165|0|0'
        '8161|3|3|3|3|5|1|167|165|0|0'
        '8162|2|3|0|3|5|1|167|165|0|0'
        '8162|3|3|3|3|5|1|167|165|0|0'
        '0'
        '0'
        '0'
    )
    if(($rows-join"`n")-cne($expected-join"`n")){throw "$Label party EXP saves, points or foreign rows differed: '$($rows-join', ')'."}
    Invoke-SessionFixtureSql $Database @('-Q',@'
SET NOCOUNT ON;SET XACT_ABORT ON;
BEGIN TRANSACTION;
UPDATE dbo.Player SET [Level]=2,Exp=0,PUPoint=0,SUPoint=0,CurHP=149,CurMP=157
WHERE PID IN(8161,8162) AND [Level]=3 AND Exp=3 AND PUPoint=5 AND SUPoint=1 AND CurHP=167 AND CurMP=165 AND Rage=0 AND GRole=0;
IF @@ROWCOUNT<>2 THROW 51000,'Party EXP reset did not match both promoted owners.',1;
DELETE dbo.PartyExperienceSaveAudit;DELETE dbo.PartyExperienceItemAudit;
COMMIT TRANSACTION;
'@)
    "PASS $Label party EXP27 each, LV3 EXP3 HP167 MP165 PU5 SU1, four saves, reload and untouched foreign metadata"
}
function Get-SessionPartyExperienceLogs([int]$Passes,[switch]$Sql){
    for($pass=0;$pass-lt$Passes;++$pass){
        foreach($playerId in @(8161,8162)){
            foreach($property in @(@(26,3),@(23,5),@(24,1))){
                $row="0|18|$playerId|0|0|$($property[0])|$($property[1])|0|0"
                if($Sql){$row}else{'normal LOG_DB('+$row.Replace('|',',')+')'}
            }
        }
    }
}
function Assert-SessionPartyExperienceLogs([string]$Directory,[int]$Passes){
    $rows=@(Get-LogContents $Directory|Where-Object{$_-cmatch'^(normal|error) LOG_DB\([^,]+,[^,]+,816[124],'})
    $expected=@(Get-SessionPartyExperienceLogs $Passes)
    if((($rows|Sort-Object)-join"`n")-cne(($expected|Sort-Object)-join"`n")){throw "Party EXP text audits differed: '$($rows-join', ')'."}
    'PASS six exact party EXP level/PU/SU text audits per harness'
}
function Assert-SessionPartyExperienceSqlLogs([string]$Database,[int]$Passes){
    $rows=@(Invoke-SessionFixtureSql $Database @('-Q','SET NOCOUNT ON;SELECT MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4 FROM dbo.Log WHERE MainType<>8 AND ID1 IN(8161,8162,8164);'))
    $expected=@(Get-SessionPartyExperienceLogs $Passes -Sql)
    if((($rows|Sort-Object)-join"`n")-cne(($expected|Sort-Object)-join"`n")){throw "Party EXP nine-field SQL audits differed: '$($rows-join', ')'."}
    'PASS all nine fields of six party EXP promotion SQL audits per harness'
}
