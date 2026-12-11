function Initialize-SessionUpperSlash([string]$Database) {
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SET IDENTITY_INSERT dbo.Player ON;
INSERT dbo.Player (UID,PID,[Name],Class,Specialty,[Level],Strength,Health,Intelligence,Wisdom,Dexterity,
 CurHP,CurMP,PUPoint,SUPoint,Exp,Rage,[Map],X,Y,Z,Face,Hair)
VALUES (9052,8133,'UpperFixture',0,1,25,60,1,1,1,5,548,341,0,3,0,0,0,15360,7168,0,0,0),
       (9053,8134,'UpperOther',0,1,25,60,1,1,1,5,500,300,0,5,17,9,0,15360,7168,0,0,0);
SET IDENTITY_INSERT dbo.Player OFF;
INSERT dbo.Item (PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale)
VALUES (8133,5464,60050,0,1,1,100,100,0,0,0,0,0,0,0,0,0),
       (8134,5465,60050,0,136,1,13,12,145,1,2,3,4,1,6,7,8);
INSERT dbo.Skill (PID,[Index],[Level]) VALUES (8133,3,5),(8134,3,4);
CREATE TABLE dbo.UpperPlayerAudit (AuditID int IDENTITY PRIMARY KEY,PID int,OldHP int,NewHP int,OldMP int,NewMP int,
 OldSU int,NewSU int,OldRage int,NewRage int,OldExp bigint,NewExp bigint,[Level] int,[Map] int,X int,Y int,Z int);
CREATE TABLE dbo.UpperSkillAudit (AuditID int IDENTITY PRIMARY KEY,PID int,FieldName varchar(8),SkillIndex int,OldValue int,NewValue int);
CREATE TABLE dbo.UpperItemAudit (AuditID int IDENTITY PRIMARY KEY,IID int);
'@)
    Invoke-SessionFixtureSql $Database @('-Q', @'
CREATE TRIGGER dbo.AuditFixtureUpperPlayer ON dbo.Player AFTER UPDATE AS
BEGIN
 SET NOCOUNT ON;
 IF UPDATE([Level])
  INSERT dbo.UpperPlayerAudit(PID,OldHP,NewHP,OldMP,NewMP,OldSU,NewSU,OldRage,NewRage,OldExp,NewExp,[Level],[Map],X,Y,Z)
  SELECT i.PID,d.CurHP,i.CurHP,d.CurMP,i.CurMP,d.SUPoint,i.SUPoint,d.Rage,i.Rage,d.Exp,i.Exp,i.[Level],i.[Map],i.X,i.Y,i.Z
  FROM inserted i JOIN deleted d ON i.PID=d.PID WHERE i.PID IN (8133,8134);
 ELSE IF UPDATE(SUPoint)
  INSERT dbo.UpperSkillAudit(PID,FieldName,SkillIndex,OldValue,NewValue)
  SELECT i.PID,'SU',-1,d.SUPoint,i.SUPoint FROM inserted i JOIN deleted d ON i.PID=d.PID WHERE i.PID IN (8133,8134);
END;
'@)
    Invoke-SessionFixtureSql $Database @('-Q', @'
CREATE TRIGGER dbo.AuditFixtureUpperSkill ON dbo.Skill AFTER INSERT,UPDATE,DELETE AS
BEGIN
 SET NOCOUNT ON;
 INSERT dbo.UpperSkillAudit(PID,FieldName,SkillIndex,OldValue,NewValue)
 SELECT COALESCE(i.PID,d.PID),'Skill',COALESCE(i.[Index],d.[Index]),ISNULL(d.[Level],-1),ISNULL(i.[Level],-1)
 FROM inserted i FULL JOIN deleted d ON i.PID=d.PID AND i.[Index]=d.[Index]
 WHERE COALESCE(i.PID,d.PID) IN (8133,8134);
END;
'@)
    Invoke-SessionFixtureSql $Database @('-Q', @'
CREATE TRIGGER dbo.AuditFixtureUpperItem ON dbo.Item AFTER INSERT,UPDATE,DELETE AS
BEGIN
 SET NOCOUNT ON;
 INSERT dbo.UpperItemAudit(IID)
 SELECT COALESCE(i.IID,d.IID) FROM inserted i FULL JOIN deleted d ON i.IID=d.IID
 WHERE i.IID IN (5464,5465) OR d.IID IN (5464,5465);
END;
'@)
}

function Initialize-SessionUpperSlashAuth([string]$Database) {
    Invoke-SessionFixtureSql $Database @('-Q', "SET NOCOUNT ON; INSERT dbo.Login (UID,ID,PWD,Birth,[Type],ExpTime) VALUES (9052,'upperacct',0xFE1FFCB01F79,'19800101',8,0);")
}

function Assert-SessionUpperSlash([string]$Database,[string]$Label) {
    $rows=@(Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SELECT PID,UID,[Name],Class,Specialty,[Level],Contribute,Exp,Strength,Health,Intelligence,Wisdom,Dexterity,
 CurHP,CurMP,PUPoint,SUPoint,Killed,Rage,[Map],X,Y,Z,Face,Hair FROM dbo.Player WHERE PID IN (8133,8134) ORDER BY PID;
SELECT PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale
 FROM dbo.Item WHERE IID IN (5464,5465) ORDER BY IID;
SELECT PID,[Index],[Level] FROM dbo.Skill WHERE PID IN (8133,8134) ORDER BY PID,[Index];
SELECT PID,FieldName,SkillIndex,OldValue,NewValue FROM dbo.UpperSkillAudit ORDER BY AuditID;
SELECT PID,OldHP,NewHP,OldMP,NewMP,OldSU,NewSU,OldRage,NewRage,OldExp,NewExp,[Level],[Map],X,Y,Z
 FROM dbo.UpperPlayerAudit ORDER BY AuditID;
SELECT COUNT(*) FROM dbo.UpperItemAudit;
SELECT COUNT(*) FROM dbo.Quest WHERE PID IN (8133,8134);
'@))
    $expected=@(
        '8133|9052|UpperFixture|0|1|25|0|15|60|1|1|1|5|548|290|0|1|0|54|0|15360|7168|0|0|0'
        '8134|9053|UpperOther|0|1|25|0|17|60|1|1|1|5|500|300|0|5|0|9|0|15360|7168|0|0|0'
        '8133|5464|60050|0|1|1|100|100|0|0|0|0|0|0|0|0|0'
        '8134|5465|60050|0|136|1|13|12|145|1|2|3|4|1|6|7|8'
        '8133|3|5'
        '8133|7|2'
        '8134|3|4'
        '8133|Skill|7|-1|1'
        '8133|SU|-1|3|2'
        '8133|Skill|7|1|2'
        '8133|SU|-1|2|1'
        '8133|548|548|341|290|1|1|0|54|0|15|25|0|15360|7168|0'
        '8133|548|548|290|290|1|1|54|54|15|15|25|0|15360|7168|0'
        '0'
        '0'
    )
    if(($rows -join "`n") -cne ($expected -join "`n")){throw "$Label UpperSlash SQL skill/points/saves/foreign rows differed: '$($rows -join ', ')'."}
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SET XACT_ABORT ON;
BEGIN TRANSACTION;
UPDATE dbo.Player SET CurMP=341,SUPoint=3,Exp=0,Rage=0
WHERE PID=8133 AND UID=9052 AND CurHP=548 AND CurMP=290 AND SUPoint=1 AND Exp=15 AND Rage=54;
IF @@ROWCOUNT<>1 THROW 51000,'UpperSlash player reset failed.',1;
DELETE dbo.Skill WHERE PID=8133 AND [Index]=7 AND [Level]=2;
IF @@ROWCOUNT<>1 THROW 51000,'UpperSlash learned skill reset failed.',1;
DELETE dbo.UpperPlayerAudit;DELETE dbo.UpperSkillAudit;DELETE dbo.UpperItemAudit;
COMMIT TRANSACTION;
'@)
    "PASS $Label UpperSlash rank2/SU1, MP290 EXP15 Rage54, two exact full saves and unchanged foreign metadata"
}

function Get-SessionUpperSlashLogs([int]$Passes,[switch]$Sql) {
    for($pass=0;$pass -lt $Passes;++$pass){
        foreach($row in @('0|14|8133|0|0|7|1|0|0','0|18|8133|0|0|24|2|0|0','0|14|8133|0|0|7|2|0|0','0|18|8133|0|0|24|1|0|0')){
            if($Sql){$row}else{'normal LOG_DB('+$row.Replace('|',',')+')'}
        }
    }
}

function Assert-SessionUpperSlashLogs([string]$Directory,[int]$Passes) {
    $rows=@(Get-LogContents $Directory | Where-Object {$_ -cmatch '^(normal|error) LOG_DB\([^,]+,[^,]+,813[34],'})
    $expected=@(Get-SessionUpperSlashLogs $Passes)
    if((($rows|Sort-Object)-join "`n") -cne (($expected|Sort-Object)-join "`n")){throw "UpperSlash text audits differed: '$($rows -join ', ')'."}
    'PASS exact UpperSlash learned rank and paid SU text audits'
}

function Assert-SessionUpperSlashSqlLogs([string]$Database,[int]$Passes) {
    $rows=@(Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SELECT MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4 FROM dbo.Log WHERE MainType<>8 AND ID1 IN (8133,8134);
'@))
    $expected=@(Get-SessionUpperSlashLogs $Passes -Sql)
    if((($rows|Sort-Object)-join "`n") -cne (($expected|Sort-Object)-join "`n")){throw "UpperSlash nine-field SQL audits differed: '$($rows -join ', ')'."}
    'PASS all nine fields of four UpperSlash skill/point SQL audits per harness'
}
