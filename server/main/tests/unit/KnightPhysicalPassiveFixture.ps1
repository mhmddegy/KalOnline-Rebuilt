function Initialize-SessionKnightPhysicalPassive([string]$Database) {
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SET IDENTITY_INSERT dbo.Player ON;
INSERT dbo.Player (UID,PID,[Name],Class,Specialty,[Level],Strength,Health,Intelligence,Wisdom,Dexterity,
 CurHP,CurMP,PUPoint,SUPoint,Exp,Rage,GRole,[Map],X,Y,Z,Face,Hair)
VALUES (9071,8152,'PassiveFixture',0,1,2,60,1,1,1,5,149,157,0,3,0,0,0,0,23744,7168,0,0,0),
       (9072,8153,'PassiveOther',0,1,2,60,1,1,1,5,77,88,0,5,17,9,255,0,23744,7168,0,0,0);
SET IDENTITY_INSERT dbo.Player OFF;
INSERT dbo.Item (PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale)
VALUES (8152,5560,60075,0,1,1,100,100,197,0,0,0,0,0,0,0,0),
       (8153,5569,60075,0,136,1,13,12,145,1,2,3,4,1,6,7,8);
CREATE TABLE dbo.KnightPlayerAudit (AuditID int IDENTITY PRIMARY KEY,PID int,OldHP int,NewHP int,OldMP int,NewMP int,
 OldSU int,NewSU int,OldRage int,NewRage int,OldExp bigint,NewExp bigint,[Level] int,[Map] int,X int,Y int,Z int);
CREATE TABLE dbo.KnightSkillAudit (AuditID int IDENTITY PRIMARY KEY,PID int,FieldName varchar(8),SkillIndex int,OldValue int,NewValue int);
CREATE TABLE dbo.KnightItemAudit (AuditID int IDENTITY PRIMARY KEY,IID int);
'@)
    Invoke-SessionFixtureSql $Database @('-Q', @'
CREATE TRIGGER dbo.AuditFixtureKnightPlayer ON dbo.Player AFTER UPDATE AS
BEGIN
 SET NOCOUNT ON;
 IF UPDATE([Level])
  INSERT dbo.KnightPlayerAudit(PID,OldHP,NewHP,OldMP,NewMP,OldSU,NewSU,OldRage,NewRage,OldExp,NewExp,[Level],[Map],X,Y,Z)
  SELECT i.PID,d.CurHP,i.CurHP,d.CurMP,i.CurMP,d.SUPoint,i.SUPoint,d.Rage,i.Rage,d.Exp,i.Exp,i.[Level],i.[Map],i.X,i.Y,i.Z
  FROM inserted i JOIN deleted d ON i.PID=d.PID WHERE i.PID IN (8152,8153);
 ELSE IF UPDATE(SUPoint)
  INSERT dbo.KnightSkillAudit(PID,FieldName,SkillIndex,OldValue,NewValue)
  SELECT i.PID,'SU',-1,d.SUPoint,i.SUPoint FROM inserted i JOIN deleted d ON i.PID=d.PID WHERE i.PID IN (8152,8153);
END;
'@)
    Invoke-SessionFixtureSql $Database @('-Q', @'
CREATE TRIGGER dbo.AuditFixtureKnightSkill ON dbo.Skill AFTER INSERT,UPDATE,DELETE AS
BEGIN
 SET NOCOUNT ON;
 INSERT dbo.KnightSkillAudit(PID,FieldName,SkillIndex,OldValue,NewValue)
 SELECT COALESCE(i.PID,d.PID),'Skill',COALESCE(i.[Index],d.[Index]),ISNULL(d.[Level],-1),ISNULL(i.[Level],-1)
 FROM inserted i FULL JOIN deleted d ON i.PID=d.PID AND i.[Index]=d.[Index]
 WHERE COALESCE(i.PID,d.PID) IN (8152,8153);
END;
'@)
    Invoke-SessionFixtureSql $Database @('-Q', @'
CREATE TRIGGER dbo.AuditFixtureKnightItem ON dbo.Item AFTER INSERT,UPDATE,DELETE AS
BEGIN
 SET NOCOUNT ON;
 INSERT dbo.KnightItemAudit(IID)
 SELECT COALESCE(i.IID,d.IID) FROM inserted i FULL JOIN deleted d ON i.IID=d.IID
 WHERE i.IID IN (5560,5569) OR d.IID IN (5560,5569);
END;
'@)
}

function Initialize-SessionKnightFatalPassive([string]$Database) {
    Invoke-SessionFixtureSql $Database @('-Q', 'SET NOCOUNT ON; UPDATE dbo.Player SET [Level]=11 WHERE PID=8152; DELETE dbo.KnightPlayerAudit;')
}
function Initialize-SessionKnightPhysicalPassiveAuth([string]$Database) {
    Invoke-SessionFixtureSql $Database @('-Q', "SET NOCOUNT ON; INSERT dbo.Login (UID,ID,PWD,Birth,[Type],ExpTime) VALUES (9071,'passiveacct',0xFE1FFCB01F79,'19800101',8,0);")
}

function Assert-SessionKnightPhysicalPassive([string]$Database,[string]$Label) {
    $rows=@(Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SELECT PID,UID,[Name],Class,Specialty,[Level],Contribute,Exp,Strength,Health,Intelligence,Wisdom,Dexterity,
 CurHP,CurMP,PUPoint,SUPoint,Killed,Rage,GRole,[Map],X,Y,Z,Face,Hair FROM dbo.Player WHERE PID IN (8152,8153) ORDER BY PID;
SELECT PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale
 FROM dbo.Item WHERE IID IN (5560,5569) ORDER BY IID;
SELECT PID,[Index],[Level] FROM dbo.Skill WHERE PID IN (8152,8153) ORDER BY PID,[Index];
SELECT PID,FieldName,SkillIndex,OldValue,NewValue FROM dbo.KnightSkillAudit ORDER BY AuditID;
SELECT PID,OldHP,NewHP,OldMP,NewMP,OldSU,NewSU,OldRage,NewRage,OldExp,NewExp,[Level],[Map],X,Y,Z
 FROM dbo.KnightPlayerAudit ORDER BY AuditID;
SELECT COUNT(*) FROM dbo.KnightItemAudit;
SELECT COUNT(*) FROM dbo.Quest WHERE PID IN (8152,8153);
'@))
    $expected=@(
        '8152|9071|PassiveFixture|0|1|2|0|0|60|1|1|1|5|149|157|0|1|0|0|0|0|23744|7168|0|0|0'
        '8153|9072|PassiveOther|0|1|2|0|17|60|1|1|1|5|77|88|0|5|0|9|255|0|23744|7168|0|0|0'
        '8152|5560|60075|0|1|1|100|100|197|0|0|0|0|0|0|0|0'
        '8153|5569|60075|0|136|1|13|12|145|1|2|3|4|1|6|7|8'
        '8152|2|2'
        '8152|Skill|2|-1|1'
        '8152|SU|-1|3|2'
        '8152|Skill|2|1|2'
        '8152|SU|-1|2|1'
        '8152|149|149|157|157|1|1|0|0|0|0|2|0|23744|7168|0'
        '0'
        '0'
    )
    if ($VerifyKnightFatalPassiveSql) {
        $expected=@($expected | ForEach-Object { $_.Replace('8152|9071|PassiveFixture|0|1|2|','8152|9071|PassiveFixture|0|1|11|').Replace('8152|2|2','8152|12|2').Replace('8152|Skill|2|','8152|Skill|12|').Replace('|0|0|2|0|23744|7168|0','|0|0|11|0|23744|7168|0') })
    }
    if(($rows -join "`n") -cne ($expected -join "`n")){throw "$Label KnightPhysicalPassive SQL skill/points/saves/foreign rows differed: '$($rows -join ', ')'."}
    $skillIndex=if($VerifyKnightFatalPassiveSql){12}else{2}
    Invoke-SessionFixtureSql $Database @('-Q', @"
SET NOCOUNT ON;
SET XACT_ABORT ON;
BEGIN TRANSACTION;
UPDATE dbo.Player SET SUPoint=3
WHERE PID=8152 AND UID=9071 AND CurHP=149 AND CurMP=157 AND SUPoint=1 AND Exp=0 AND Rage=0 AND GRole=0;
IF @@ROWCOUNT<>1 THROW 51000,'Physical passive player reset failed.',1;
DELETE dbo.Skill WHERE PID=8152 AND [Index]=$skillIndex AND [Level]=2;
IF @@ROWCOUNT<>1 THROW 51000,'Physical passive learned skill reset failed.',1;
DELETE dbo.KnightPlayerAudit;DELETE dbo.KnightSkillAudit;DELETE dbo.KnightItemAudit;
COMMIT TRANSACTION;
"@)
    "PASS $Label physical passive rank2/SU1, one exact full save, no item writes and unchanged foreign metadata"
}

function Get-SessionKnightPhysicalPassiveLogs([int]$Passes,[switch]$Sql) {
    $index=if($VerifyKnightFatalPassiveSql){12}else{2}
    for($pass=0;$pass -lt $Passes;++$pass){
        foreach($row in @("0|14|8152|0|0|$index|1|0|0",'0|18|8152|0|0|24|2|0|0',"0|14|8152|0|0|$index|2|0|0",'0|18|8152|0|0|24|1|0|0')){
            if($Sql){$row}else{'normal LOG_DB('+$row.Replace('|',',')+')'}
        }
    }
}

function Assert-SessionKnightPhysicalPassiveLogs([string]$Directory,[int]$Passes) {
    $rows=@(Get-LogContents $Directory | Where-Object {$_ -cmatch '^(normal|error) LOG_DB\([^,]+,[^,]+,815[23],'})
    $expected=@(Get-SessionKnightPhysicalPassiveLogs $Passes)
    if((($rows|Sort-Object)-join "`n") -cne (($expected|Sort-Object)-join "`n")){throw "KnightPhysicalPassive text audits differed: '$($rows -join ', ')'."}
    'PASS exact KnightPhysicalPassive learned rank and paid SU text audits'
}

function Assert-SessionKnightPhysicalPassiveSqlLogs([string]$Database,[int]$Passes) {
    $rows=@(Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SELECT MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4 FROM dbo.Log WHERE MainType<>8 AND ID1 IN (8152,8153);
'@))
    $expected=@(Get-SessionKnightPhysicalPassiveLogs $Passes -Sql)
    if((($rows|Sort-Object)-join "`n") -cne (($expected|Sort-Object)-join "`n")){throw "KnightPhysicalPassive nine-field SQL audits differed: '$($rows -join ', ')'."}
    'PASS all nine fields of four KnightPhysicalPassive skill/point SQL audits per harness'
}
