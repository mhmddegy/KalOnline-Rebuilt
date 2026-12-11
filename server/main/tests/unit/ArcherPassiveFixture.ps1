function Initialize-SessionArcherPassive([string]$Database) {
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SET IDENTITY_INSERT dbo.Player ON;
INSERT dbo.Player (UID,PID,[Name],Class,Specialty,[Level],Strength,Health,Intelligence,Wisdom,Dexterity,
 CurHP,CurMP,PUPoint,SUPoint,Exp,Rage,GRole,[Map],X,Y,Z,Face,Hair)
VALUES (9170,8251,'APassiveFixture',2,1,2,60,1,1,1,5,149,157,0,3,0,0,0,0,65600,7168,0,0,0),
       (9171,8252,'APassiveOther',2,1,2,60,1,1,1,5,77,88,0,5,17,9,255,0,65600,7168,0,0,0);
SET IDENTITY_INSERT dbo.Player OFF;
INSERT dbo.Item (PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale)
VALUES (8251,6300,60250,0,1,1,100,99,197,0,0,0,0,0,0,0,0),
       (8252,6309,60250,0,136,1,13,12,145,1,2,3,4,1,6,7,8);
INSERT dbo.Skill(PID,[Index],[Level]) VALUES(8252,2,4);
SELECT * INTO dbo.ArcherPassiveBaselinePlayer FROM dbo.Player WHERE PID IN(8251,8252);
SELECT * INTO dbo.ArcherPassiveExpectedPlayer FROM dbo.ArcherPassiveBaselinePlayer;
UPDATE dbo.ArcherPassiveExpectedPlayer SET SUPoint=1,Rage=12 WHERE PID=8251;
SELECT * INTO dbo.ArcherPassiveBaselineItem FROM dbo.Item WHERE PID IN(8251,8252);
CREATE TABLE dbo.ArcherPassivePlayerAudit (AuditID int IDENTITY PRIMARY KEY,PID int,OldHP int,NewHP int,OldMP int,NewMP int,
 OldSU int,NewSU int,OldRage int,NewRage int,OldExp bigint,NewExp bigint,[Level] int,[Map] int,X int,Y int,Z int);
CREATE TABLE dbo.ArcherPassiveSkillAudit (AuditID int IDENTITY PRIMARY KEY,PID int,FieldName varchar(8),SkillIndex int,OldValue int,NewValue int);
CREATE TABLE dbo.ArcherPassiveItemAudit (AuditID int IDENTITY PRIMARY KEY,IID int);
'@)
    Invoke-SessionFixtureSql $Database @('-Q', @'
CREATE TRIGGER dbo.AuditFixtureArcherPassivePlayer ON dbo.Player AFTER UPDATE AS
BEGIN
 SET NOCOUNT ON;
 IF UPDATE([Level])
  INSERT dbo.ArcherPassivePlayerAudit(PID,OldHP,NewHP,OldMP,NewMP,OldSU,NewSU,OldRage,NewRage,OldExp,NewExp,[Level],[Map],X,Y,Z)
  SELECT i.PID,d.CurHP,i.CurHP,d.CurMP,i.CurMP,d.SUPoint,i.SUPoint,d.Rage,i.Rage,d.Exp,i.Exp,i.[Level],i.[Map],i.X,i.Y,i.Z
  FROM inserted i JOIN deleted d ON i.PID=d.PID WHERE i.PID IN (8251,8252);
 ELSE IF UPDATE(SUPoint)
  INSERT dbo.ArcherPassiveSkillAudit(PID,FieldName,SkillIndex,OldValue,NewValue)
  SELECT i.PID,'SU',-1,d.SUPoint,i.SUPoint FROM inserted i JOIN deleted d ON i.PID=d.PID WHERE i.PID IN (8251,8252);
END;
'@)
    Invoke-SessionFixtureSql $Database @('-Q', @'
CREATE TRIGGER dbo.AuditFixtureArcherPassiveSkill ON dbo.Skill AFTER INSERT,UPDATE,DELETE AS
BEGIN
 SET NOCOUNT ON;
 INSERT dbo.ArcherPassiveSkillAudit(PID,FieldName,SkillIndex,OldValue,NewValue)
 SELECT COALESCE(i.PID,d.PID),'Skill',COALESCE(i.[Index],d.[Index]),ISNULL(d.[Level],-1),ISNULL(i.[Level],-1)
 FROM inserted i FULL JOIN deleted d ON i.PID=d.PID AND i.[Index]=d.[Index]
 WHERE COALESCE(i.PID,d.PID) IN (8251,8252);
END;
'@)
    Invoke-SessionFixtureSql $Database @('-Q', @'
CREATE TRIGGER dbo.AuditFixtureArcherPassiveItem ON dbo.Item AFTER INSERT,UPDATE,DELETE AS
BEGIN
 SET NOCOUNT ON;
 INSERT dbo.ArcherPassiveItemAudit(IID)
 SELECT COALESCE(i.IID,d.IID) FROM inserted i FULL JOIN deleted d ON i.IID=d.IID
 WHERE i.IID IN (6300,6309) OR d.IID IN (6300,6309);
END;
'@)
}

function Initialize-SessionArcherPassiveAuth([string]$Database) {
    Invoke-SessionFixtureSql $Database @('-Q', "SET NOCOUNT ON; INSERT dbo.Login (UID,ID,PWD,Birth,[Type],ExpTime) VALUES (9170,'apassacct',0xFE1FFCB01F79,'19800101',8,0);")
}

function Assert-SessionArcherPassive([string]$Database,[string]$Label,[string]$Directory='') {
    Invoke-SessionFixtureSql $Database @('-Q',@'
SET NOCOUNT ON;
IF EXISTS(SELECT * FROM dbo.Player WHERE PID IN(8251,8252) EXCEPT SELECT * FROM dbo.ArcherPassiveExpectedPlayer)
 OR EXISTS(SELECT * FROM dbo.ArcherPassiveExpectedPlayer EXCEPT SELECT * FROM dbo.Player WHERE PID IN(8251,8252))
 THROW 51000,'Archer passive full29 player fields differ.',1;
IF EXISTS(SELECT * FROM dbo.Item WHERE PID IN(8251,8252) EXCEPT SELECT * FROM dbo.ArcherPassiveBaselineItem)
 OR EXISTS(SELECT * FROM dbo.ArcherPassiveBaselineItem EXCEPT SELECT * FROM dbo.Item WHERE PID IN(8251,8252))
 THROW 51000,'Archer passive full17 item fields differ.',1;
'@)
    if($Directory){
        $raw=@(Invoke-SessionFixtureSql $Database @('-Q',@'
SET NOCOUNT ON;
SELECT * FROM dbo.Player WHERE PID IN(8251,8252) ORDER BY PID;
SELECT * FROM dbo.Item WHERE PID IN(8251,8252) ORDER BY IID;
SELECT * FROM dbo.Skill WHERE PID IN(8251,8252) ORDER BY PID,[Index];
SELECT * FROM dbo.ArcherPassivePlayerAudit ORDER BY AuditID;
SELECT * FROM dbo.ArcherPassiveSkillAudit ORDER BY AuditID;
SELECT * FROM dbo.ArcherPassiveItemAudit ORDER BY AuditID;
'@))
        [IO.File]::WriteAllLines((Join-Path $Directory ("archer-passive-$Label-before-reset.txt")),[string[]]$raw,[Text.UTF8Encoding]::new($false))
    }

    $rows=@(Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SELECT PID,UID,[Name],Class,Specialty,[Level],Contribute,Exp,Strength,Health,Intelligence,Wisdom,Dexterity,
 CurHP,CurMP,PUPoint,SUPoint,Killed,Rage,GRole,[Map],X,Y,Z,Face,Hair FROM dbo.Player WHERE PID IN (8251,8252) ORDER BY PID;
SELECT PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale
 FROM dbo.Item WHERE IID IN (6300,6309) ORDER BY IID;
SELECT PID,[Index],[Level] FROM dbo.Skill WHERE PID IN (8251,8252) ORDER BY PID,[Index];
SELECT PID,FieldName,SkillIndex,OldValue,NewValue FROM dbo.ArcherPassiveSkillAudit ORDER BY AuditID;
SELECT PID,OldHP,NewHP,OldMP,NewMP,OldSU,NewSU,OldRage,NewRage,OldExp,NewExp,[Level],[Map],X,Y,Z
 FROM dbo.ArcherPassivePlayerAudit ORDER BY AuditID;
SELECT COUNT(*) FROM dbo.ArcherPassiveItemAudit;
SELECT COUNT(*) FROM dbo.Quest WHERE PID IN (8251,8252);
'@))
    $expected=@(
        '8251|9170|APassiveFixture|2|1|2|0|0|60|1|1|1|5|149|157|0|1|0|12|0|0|65600|7168|0|0|0'
        '8252|9171|APassiveOther|2|1|2|0|17|60|1|1|1|5|77|88|0|5|0|9|255|0|65600|7168|0|0|0'
        '8251|6300|60250|0|1|1|100|99|197|0|0|0|0|0|0|0|0'
        '8252|6309|60250|0|136|1|13|12|145|1|2|3|4|1|6|7|8'
        '8251|2|2'
        '8252|2|4'
        '8251|Skill|2|-1|1'
        '8251|SU|-1|3|2'
        '8251|Skill|2|1|2'
        '8251|SU|-1|2|1'
        '8251|149|149|157|157|1|1|0|12|0|0|2|0|65600|7168|0'
        '0'
        '0'
    )
    if(($rows -join "`n") -cne ($expected -join "`n")){throw "$Label ArcherPassive SQL skill/points/saves/foreign rows differed: '$($rows -join ', ')'."}
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SET XACT_ABORT ON;
BEGIN TRANSACTION;
UPDATE dbo.Player SET SUPoint=3,Rage=0
WHERE PID=8251 AND UID=9170 AND CurHP=149 AND CurMP=157 AND SUPoint=1 AND Exp=0 AND Rage=12 AND GRole=0;
IF @@ROWCOUNT<>1 THROW 51000,'Physical passive player reset failed.',1;
DELETE dbo.Skill WHERE PID=8251 AND [Index]=2 AND [Level]=2;
IF @@ROWCOUNT<>1 THROW 51000,'Physical passive learned skill reset failed.',1;
DELETE dbo.ArcherPassivePlayerAudit;DELETE dbo.ArcherPassiveSkillAudit;DELETE dbo.ArcherPassiveItemAudit;
COMMIT TRANSACTION;
'@)
    "PASS $Label archer passive rank2/SU1/Rage12, one exact full save, no item writes and unchanged foreign metadata"
}

function Get-SessionArcherPassiveLogs([int]$Passes,[switch]$Sql) {
    for($pass=0;$pass -lt $Passes;++$pass){
        foreach($row in @('0|14|8251|0|0|2|1|0|0','0|18|8251|0|0|24|2|0|0','0|14|8251|0|0|2|2|0|0','0|18|8251|0|0|24|1|0|0')){
            if($Sql){$row}else{'normal LOG_DB('+$row.Replace('|',',')+')'}
        }
    }
}

function Assert-SessionArcherPassiveLogs([string]$Directory,[int]$Passes) {
    $rows=@(Get-LogContents $Directory | Where-Object {$_ -cmatch '^(normal|error) LOG_DB\([^,]+,[^,]+,825[12],'})
    $expected=@(Get-SessionArcherPassiveLogs $Passes)
    if((($rows|Sort-Object)-join "`n") -cne (($expected|Sort-Object)-join "`n")){throw "ArcherPassive text audits differed: '$($rows -join ', ')'."}
    'PASS exact ArcherPassive learned rank and paid SU text audits'
}

function Assert-SessionArcherPassiveSqlLogs([string]$Database,[int]$Passes) {
    $rows=@(Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SELECT MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4 FROM dbo.Log WHERE MainType<>8 AND ID1 IN (8251,8252);
'@))
    $expected=@(Get-SessionArcherPassiveLogs $Passes -Sql)
    if((($rows|Sort-Object)-join "`n") -cne (($expected|Sort-Object)-join "`n")){throw "ArcherPassive nine-field SQL audits differed: '$($rows -join ', ')'."}
    'PASS all nine fields of four ArcherPassive skill/point SQL audits per harness'
}
