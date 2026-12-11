function Initialize-SessionMageFire([string]$Database) {
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SET IDENTITY_INSERT dbo.Player ON;
INSERT dbo.Player (UID,PID,[Name],Class,Specialty,[Level],Strength,Health,Intelligence,Wisdom,Dexterity,
 CurHP,CurMP,PUPoint,SUPoint,Exp,Rage,[Map],X,Y,Z,Face,Hair)
VALUES (9084,8165,'MageFixture',1,1,9,1,1,60,1,5,271,213,0,3,0,0,0,28672,7168,0,0,0),
       (9085,8166,'MageOther',1,1,9,1,1,60,1,5,77,88,0,5,17,9,0,28672,7168,0,0,0);
SET IDENTITY_INSERT dbo.Player OFF;
INSERT dbo.Item (PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale)
VALUES (8165,5590,60085,0,1,1,100,100,197,0,0,0,0,0,0,0,0),
       (8166,5599,60085,0,136,1,13,12,145,1,2,3,4,1,6,7,8);
INSERT dbo.Skill (PID,[Index],[Level]) VALUES (8166,2,4);
UPDATE dbo.Player SET GRole=255 WHERE PID=8166;
CREATE TABLE dbo.MagePlayerAudit (AuditID int IDENTITY PRIMARY KEY,PID int,OldHP int,NewHP int,OldMP int,NewMP int,
 OldSU int,NewSU int,OldRage int,NewRage int,OldExp bigint,NewExp bigint,[Level] int,[Map] int,X int,Y int,Z int);
CREATE TABLE dbo.MageSkillAudit (AuditID int IDENTITY PRIMARY KEY,PID int,FieldName varchar(8),SkillIndex int,OldValue int,NewValue int);
CREATE TABLE dbo.MageItemAudit (AuditID int IDENTITY PRIMARY KEY,IID int);
'@)
    Invoke-SessionFixtureSql $Database @('-Q', @'
CREATE TRIGGER dbo.AuditFixtureMagePlayer ON dbo.Player AFTER UPDATE AS
BEGIN
 SET NOCOUNT ON;
 IF UPDATE([Level])
  INSERT dbo.MagePlayerAudit(PID,OldHP,NewHP,OldMP,NewMP,OldSU,NewSU,OldRage,NewRage,OldExp,NewExp,[Level],[Map],X,Y,Z)
  SELECT i.PID,d.CurHP,i.CurHP,d.CurMP,i.CurMP,d.SUPoint,i.SUPoint,d.Rage,i.Rage,d.Exp,i.Exp,i.[Level],i.[Map],i.X,i.Y,i.Z
  FROM inserted i JOIN deleted d ON i.PID=d.PID WHERE i.PID IN (8165,8166);
 ELSE IF UPDATE(SUPoint)
  INSERT dbo.MageSkillAudit(PID,FieldName,SkillIndex,OldValue,NewValue)
  SELECT i.PID,'SU',-1,d.SUPoint,i.SUPoint FROM inserted i JOIN deleted d ON i.PID=d.PID WHERE i.PID IN (8165,8166);
END;
'@)
    Invoke-SessionFixtureSql $Database @('-Q', @'
CREATE TRIGGER dbo.AuditFixtureMageSkill ON dbo.Skill AFTER INSERT,UPDATE,DELETE AS
BEGIN
 SET NOCOUNT ON;
 INSERT dbo.MageSkillAudit(PID,FieldName,SkillIndex,OldValue,NewValue)
 SELECT COALESCE(i.PID,d.PID),'Skill',COALESCE(i.[Index],d.[Index]),ISNULL(d.[Level],-1),ISNULL(i.[Level],-1)
 FROM inserted i FULL JOIN deleted d ON i.PID=d.PID AND i.[Index]=d.[Index]
 WHERE COALESCE(i.PID,d.PID) IN (8165,8166);
END;
'@)
    Invoke-SessionFixtureSql $Database @('-Q', @'
CREATE TRIGGER dbo.AuditFixtureMageItem ON dbo.Item AFTER INSERT,UPDATE,DELETE AS
BEGIN
 SET NOCOUNT ON;
 INSERT dbo.MageItemAudit(IID)
 SELECT COALESCE(i.IID,d.IID) FROM inserted i FULL JOIN deleted d ON i.IID=d.IID
 WHERE i.IID IN (5590,5599) OR d.IID IN (5590,5599);
END;
'@)
}

function Initialize-SessionMageFireAuth([string]$Database) {
    Invoke-SessionFixtureSql $Database @('-Q', "SET NOCOUNT ON; INSERT dbo.Login (UID,ID,PWD,Birth,[Type],ExpTime) VALUES (9084,'fireacct',0xFE1FFCB01F79,'19800101',8,0);")
}

function Assert-SessionMageFire([string]$Database,[string]$Label) {
    $rows=@(Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SELECT PID,UID,[Name],Class,Specialty,[Level],Contribute,GRole,Exp,Strength,Health,Intelligence,Wisdom,Dexterity,
 CurHP,CurMP,PUPoint,SUPoint,Killed,Rage,[Map],X,Y,Z,Face,Hair FROM dbo.Player WHERE PID IN (8165,8166) ORDER BY PID;
SELECT PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale
 FROM dbo.Item WHERE IID IN (5590,5599) ORDER BY IID;
SELECT PID,[Index],[Level] FROM dbo.Skill WHERE PID IN (8165,8166) ORDER BY PID,[Index];
SELECT PID,FieldName,SkillIndex,OldValue,NewValue FROM dbo.MageSkillAudit ORDER BY AuditID;
SELECT PID,OldHP,NewHP,OldMP,NewMP,OldSU,NewSU,OldRage,NewRage,OldExp,NewExp,[Level],[Map],X,Y,Z
 FROM dbo.MagePlayerAudit ORDER BY AuditID;
SELECT COUNT(*) FROM dbo.MageItemAudit;
SELECT COUNT(*) FROM dbo.Quest WHERE PID IN (8165,8166);
'@))
    $expected=@(
        '8165|9084|MageFixture|1|1|9|0|0|15|1|1|60|1|5|271|192|0|1|0|25|0|28672|7168|0|0|0'
        '8166|9085|MageOther|1|1|9|0|255|17|1|1|60|1|5|77|88|0|5|0|9|0|28672|7168|0|0|0'
        '8165|5590|60085|0|1|1|100|100|197|0|0|0|0|0|0|0|0'
        '8166|5599|60085|0|136|1|13|12|145|1|2|3|4|1|6|7|8'
        '8165|2|2'
        '8166|2|4'
        '8165|Skill|2|-1|1'
        '8165|SU|-1|3|2'
        '8165|Skill|2|1|2'
        '8165|SU|-1|2|1'
        '8165|271|271|213|192|1|1|0|25|0|15|9|0|28672|7168|0'
        '8165|271|271|192|192|1|1|25|25|15|15|9|0|28672|7168|0'
        '0'
        '0'
    )
    if(($rows -join "`n") -cne ($expected -join "`n")){throw "$Label MageFire SQL skill/points/saves/foreign rows differed: '$($rows -join ', ')'."}
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SET XACT_ABORT ON;
BEGIN TRANSACTION;
UPDATE dbo.Player SET CurMP=213,SUPoint=3,Exp=0,Rage=0
WHERE PID=8165 AND UID=9084 AND CurHP=271 AND CurMP=192 AND SUPoint=1 AND Exp=15 AND Rage=25;
IF @@ROWCOUNT<>1 THROW 51000,'MageFire player reset failed.',1;
DELETE dbo.Skill WHERE PID=8165 AND [Index]=2 AND [Level]=2;
IF @@ROWCOUNT<>1 THROW 51000,'MageFire learned skill reset failed.',1;
DELETE dbo.MagePlayerAudit;DELETE dbo.MageSkillAudit;DELETE dbo.MageItemAudit;
COMMIT TRANSACTION;
'@)
    "PASS $Label MageFire rank2/SU1, MP192 EXP15 Rage25, two exact full saves and unchanged foreign metadata"
}

function Get-SessionMageFireLogs([int]$Passes,[switch]$Sql) {
    for($pass=0;$pass -lt $Passes;++$pass){
        foreach($row in @('0|14|8165|0|0|2|1|0|0','0|18|8165|0|0|24|2|0|0','0|14|8165|0|0|2|2|0|0','0|18|8165|0|0|24|1|0|0')){
            if($Sql){$row}else{'normal LOG_DB('+$row.Replace('|',',')+')'}
        }
    }
}

function Assert-SessionMageFireLogs([string]$Directory,[int]$Passes) {
    $rows=@(Get-LogContents $Directory | Where-Object {$_ -cmatch '^(normal|error) LOG_DB\([^,]+,[^,]+,816[56],'})
    $expected=@(Get-SessionMageFireLogs $Passes)
    if((($rows|Sort-Object)-join "`n") -cne (($expected|Sort-Object)-join "`n")){throw "MageFire text audits differed: '$($rows -join ', ')'."}
    'PASS exact MageFire learned rank and paid SU text audits'
}

function Assert-SessionMageFireSqlLogs([string]$Database,[int]$Passes) {
    $rows=@(Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SELECT MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4 FROM dbo.Log WHERE MainType<>8 AND ID1 IN (8165,8166);
'@))
    $expected=@(Get-SessionMageFireLogs $Passes -Sql)
    if((($rows|Sort-Object)-join "`n") -cne (($expected|Sort-Object)-join "`n")){throw "MageFire nine-field SQL audits differed: '$($rows -join ', ')'."}
    'PASS all nine fields of four MageFire skill/point SQL audits per harness'
}
