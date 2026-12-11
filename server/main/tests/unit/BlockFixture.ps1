function Initialize-SessionLearnedBlocking([string]$Database) {
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SET IDENTITY_INSERT dbo.Player ON;
INSERT dbo.Player (UID,PID,[Name],Class,Specialty,[Level],Strength,Health,Intelligence,Wisdom,Dexterity,
    CurHP,CurMP,PUPoint,SUPoint,[Map],X,Y,Z,Face,Hair)
VALUES (9044,8125,'BlockFixture',0,1,31,60,1,1,1,5,652,389,0,3,0,10240,7168,0,0,0),
       (9045,8126,'BlockOther',0,1,31,60,1,1,1,5,652,389,0,3,0,10240,7168,0,0,0);
SET IDENTITY_INSERT dbo.Player OFF;
INSERT dbo.Item (PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale)
VALUES (8125,5450,60038,0,0,1,4,3,197,0,0,0,0,0,0,7,8),
       (8126,5451,60038,0,136,1,13,12,145,1,2,3,4,1,6,7,8),
       (8125,5452,60002,0,1,1,100,100,0,0,0,0,0,0,0,0,0);
CREATE TABLE dbo.BlockPlayerAudit (
    AuditID int IDENTITY PRIMARY KEY,PID int,OldHP int,NewHP int,OldMP int,NewMP int,
    OldSU int,NewSU int,OldRage int,NewRage int,Exp bigint,[Level] int,[Map] int,X int,Y int,Z int
);
CREATE TABLE dbo.BlockItemAudit (AuditID int IDENTITY PRIMARY KEY,IID int,OldInfo int,NewInfo int,OtherFieldsChanged bit);
CREATE TABLE dbo.BlockSkillAudit (AuditID int IDENTITY PRIMARY KEY,PID int,FieldName varchar(8),SkillIndex int,OldValue int,NewValue int);
'@)
    Invoke-SessionFixtureSql $Database @('-Q', @'
CREATE TRIGGER dbo.AuditFixtureBlockPlayer ON dbo.Player AFTER UPDATE AS
BEGIN
    SET NOCOUNT ON;
    IF UPDATE([Level])
        INSERT dbo.BlockPlayerAudit (PID,OldHP,NewHP,OldMP,NewMP,OldSU,NewSU,OldRage,NewRage,Exp,[Level],[Map],X,Y,Z)
        SELECT i.PID,d.CurHP,i.CurHP,d.CurMP,i.CurMP,d.SUPoint,i.SUPoint,d.Rage,i.Rage,i.Exp,i.[Level],i.[Map],i.X,i.Y,i.Z
        FROM inserted i JOIN deleted d ON i.PID=d.PID WHERE i.PID IN (8125,8126);
    ELSE IF UPDATE(SUPoint)
        INSERT dbo.BlockSkillAudit (PID,FieldName,SkillIndex,OldValue,NewValue)
        SELECT i.PID,'SU',-1,d.SUPoint,i.SUPoint FROM inserted i JOIN deleted d ON i.PID=d.PID WHERE i.PID IN (8125,8126);
END;
'@)
    Invoke-SessionFixtureSql $Database @('-Q', @'
CREATE TRIGGER dbo.AuditFixtureBlockSkill ON dbo.Skill AFTER INSERT,UPDATE,DELETE AS
BEGIN
    SET NOCOUNT ON;
    INSERT dbo.BlockSkillAudit (PID,FieldName,SkillIndex,OldValue,NewValue)
    SELECT COALESCE(i.PID,d.PID),'Skill',COALESCE(i.[Index],d.[Index]),ISNULL(d.[Level],-1),ISNULL(i.[Level],-1)
    FROM inserted i FULL JOIN deleted d ON i.PID=d.PID AND i.[Index]=d.[Index]
    WHERE COALESCE(i.PID,d.PID) IN (8125,8126);
END;
'@)
    Invoke-SessionFixtureSql $Database @('-Q', @'
CREATE TRIGGER dbo.AuditFixtureBlockItem ON dbo.Item AFTER INSERT,UPDATE,DELETE AS
BEGIN
    SET NOCOUNT ON;
    INSERT dbo.BlockItemAudit (IID,OldInfo,NewInfo,OtherFieldsChanged)
    SELECT COALESCE(i.IID,d.IID),d.Info,i.Info,
        CASE WHEN i.IID IS NULL OR d.IID IS NULL OR EXISTS (
            SELECT i.PID,i.[Index],i.Prefix,i.Num,i.MaxEnd,i.CurEnd,i.SetGem,i.XAttack,i.XMagic,i.XDefense,i.XHit,i.XDodge,i.Protect,i.Special,i.Scale
            EXCEPT
            SELECT d.PID,d.[Index],d.Prefix,d.Num,d.MaxEnd,d.CurEnd,d.SetGem,d.XAttack,d.XMagic,d.XDefense,d.XHit,d.XDodge,d.Protect,d.Special,d.Scale
        ) THEN 1 ELSE 0 END
    FROM inserted i FULL JOIN deleted d ON i.IID=d.IID
    WHERE i.IID IN (5450,5451,5452) OR d.IID IN (5450,5451,5452);
END;
'@)
}

function Initialize-SessionLearnedBlockingAuth([string]$Database) {
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
INSERT dbo.Login (UID,ID,PWD,Birth,[Type],ExpTime)
VALUES (9044,'blockacct',0xFE1FFCB01F79,'19800101',8,0);
'@)
}

function Assert-SessionLearnedBlocking([string]$Database,[string]$Label) {
    $rows=@(Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SELECT PID,UID,Class,Specialty,[Level],Exp,CurHP,CurMP,PUPoint,SUPoint,Killed,Rage,[Map],X,Y,Z
FROM dbo.Player WHERE PID IN (8125,8126) ORDER BY PID;
SELECT PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale
FROM dbo.Item WHERE IID IN (5450,5451,5452) ORDER BY IID;
SELECT PID,[Index],[Level] FROM dbo.Skill WHERE PID IN (8125,8126) ORDER BY PID,[Index];
SELECT PID,Quest,Flag,[Clear] FROM dbo.Quest WHERE PID IN (8125,8126) ORDER BY PID,Quest;
SELECT PID,FieldName,SkillIndex,OldValue,NewValue FROM dbo.BlockSkillAudit ORDER BY AuditID;
SELECT PID,OldHP,NewHP,OldMP,NewMP,OldSU,NewSU,OldRage,NewRage,Exp,[Level],[Map],X,Y,Z FROM dbo.BlockPlayerAudit ORDER BY AuditID;
SELECT IID,OldInfo,NewInfo,OtherFieldsChanged FROM dbo.BlockItemAudit ORDER BY IID,AuditID;
'@))
    $expected=@(
        '8125|9044|0|1|31|0|627|389|0|2|0|8|0|10240|7168|0'
        '8126|9045|0|1|31|0|652|389|0|3|0|0|0|10240|7168|0'
        '8125|5450|60038|0|0|1|4|3|197|0|0|0|0|0|0|7|8'
        '8126|5451|60038|0|136|1|13|12|145|1|2|3|4|1|6|7|8'
        '8125|5452|60002|0|1|1|100|100|0|0|0|0|0|0|0|0|0'
        '8125|6|2'
        '8125|Skill|6|-1|1'
        '8125|SU|-1|3|3'
        '8125|Skill|6|1|2'
        '8125|SU|-1|3|2'
        '8125|652|627|389|389|2|2|0|4|0|31|0|10240|7168|0'
        '8125|627|627|389|389|2|2|4|8|0|31|0|10240|7168|0'
        '5450|0|1|0'
        '5450|1|0|0'
        '5450|0|1|0'
        '5450|1|0|0'
    )
    if(($rows -join "`n") -cne ($expected -join "`n")){throw "$Label learned blocking SQL effects differed: '$($rows -join ', ')'."}
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SET XACT_ABORT ON;
BEGIN TRANSACTION;
UPDATE dbo.Player SET CurHP=652,SUPoint=3,Rage=0
WHERE PID=8125 AND UID=9044 AND CurHP=627 AND CurMP=389 AND SUPoint=2 AND Rage=8;
IF @@ROWCOUNT<>1 THROW 51000,'Could not restore learned-block player.',1;
DELETE dbo.Skill WHERE PID=8125 AND [Index]=6 AND [Level]=2;
IF @@ROWCOUNT<>1 THROW 51000,'Could not restore learned-block skill.',1;
DELETE dbo.BlockPlayerAudit;DELETE dbo.BlockSkillAudit;DELETE dbo.BlockItemAudit;
COMMIT TRANSACTION;
'@)
    "PASS $Label DataSvrT retained rank2/SU2, four wear writes, two HP627 saves, rage4/8 and the foreign owner"
}

function Get-SessionLearnedBlockingLogs([int]$Passes,[switch]$Sql){
    for($pass=0;$pass -lt $Passes;++$pass){
        foreach($row in @('0|14|8125|0|0|6|1|0|0','0|18|8125|0|0|24|3|0|0','0|14|8125|0|0|6|2|0|0','0|18|8125|0|0|24|2|0|0')){
            if($Sql){$row}else{'normal LOG_DB('+$row.Replace('|',',')+')'}
        }
    }
}
function Assert-SessionLearnedBlockingLogs([string]$Directory,[int]$Passes){
    $rows=@(Get-LogContents $Directory | Where-Object { $_ -cmatch '^(normal|error) LOG_DB\(0,(14|18),812[56],' })
    $expected=@(Get-SessionLearnedBlockingLogs $Passes)
    if((($rows|Sort-Object)-join "`n") -cne (($expected|Sort-Object)-join "`n")){throw 'Learned-blocking text audit fields differed.'}
    'PASS DataSvrT logged the exact learned skill result and free/paid SU balances'
}
function Assert-SessionLearnedBlockingSqlLogs([string]$Database,[int]$Passes){
    $rows=@(Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SELECT MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4
FROM dbo.Log WHERE MainType=0 AND LogType IN (14,18) AND ID1 IN (8125,8126);
'@))
    $expected=@(Get-SessionLearnedBlockingLogs $Passes -Sql)
    if((($rows|Sort-Object)-join "`n") -cne (($expected|Sort-Object)-join "`n")){throw "Learned-blocking SQL audit fields differed: '$($rows -join ', ')'."}
    'PASS DataSvrT SQL Log retained all nine skill/point audit fields'
}
