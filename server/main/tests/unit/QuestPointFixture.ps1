function Initialize-SessionQuestPointRewards([string]$Database) {
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SET IDENTITY_INSERT dbo.Player ON;
INSERT dbo.Player (UID,PID,[Name],Class,Specialty,[Level],Strength,Health,Intelligence,Wisdom,Dexterity,
    CurHP,CurMP,PUPoint,SUPoint,[Map],X,Y,Z,Face,Hair)
VALUES (9042,8123,'QPointFixture',0,0,2,60,1,1,1,5,149,157,0,0,0,9216,7168,0,0,0),
       (9043,8124,'QuestPointOther',0,0,2,60,1,1,1,5,149,157,0,0,0,9216,7168,0,0,0);
SET IDENTITY_INSERT dbo.Player OFF;
CREATE TABLE dbo.QuestPointRewardAudit (
    AuditID int IDENTITY PRIMARY KEY,PID int NOT NULL,
    OldContribution smallint,NewContribution smallint,OldSU smallint,NewSU smallint,
    FullSave bit,OtherFieldsChanged bit
);
'@)
    Invoke-SessionFixtureSql $Database @('-Q', @'
CREATE TRIGGER dbo.AuditFixtureQuestPointRewards ON dbo.Player AFTER UPDATE AS
BEGIN
    SET NOCOUNT ON;
    IF NOT (UPDATE(Contribute) OR UPDATE(SUPoint) OR UPDATE([Level])) RETURN;
    DECLARE @fullSave bit=0;
    IF UPDATE([Level]) SET @fullSave=1;
    INSERT dbo.QuestPointRewardAudit (PID,OldContribution,NewContribution,OldSU,NewSU,FullSave,OtherFieldsChanged)
    SELECT i.PID,d.Contribute,i.Contribute,d.SUPoint,i.SUPoint,@fullSave,
        CASE WHEN EXISTS (
            SELECT i.UID,i.[Name],i.Class,i.Specialty,i.[Level],i.Exp,i.Strength,i.Health,i.Intelligence,i.Wisdom,
                i.Dexterity,i.CurHP,i.CurMP,i.PUPoint,i.Killed,i.Rage,i.[Map],i.X,i.Y,i.Z,i.Face,i.Hair
            EXCEPT
            SELECT d.UID,d.[Name],d.Class,d.Specialty,d.[Level],d.Exp,d.Strength,d.Health,d.Intelligence,d.Wisdom,
                d.Dexterity,d.CurHP,d.CurMP,d.PUPoint,d.Killed,d.Rage,d.[Map],d.X,d.Y,d.Z,d.Face,d.Hair
        ) THEN 1 ELSE 0 END
    FROM inserted i JOIN deleted d ON i.PID=d.PID WHERE i.PID IN (8123,8124);
END;
'@)
}

function Initialize-SessionQuestPointRewardsAuth([string]$Database) {
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
INSERT dbo.Login (UID,ID,PWD,Birth,[Type],ExpTime)
VALUES (9042,'qpointacct',0xFE1FFCB01F79,'19800101',8,0);
'@)
}

function Assert-SessionQuestPointRewards([string]$Database,[string]$Label) {
    $rows=@(Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SELECT PID,UID,[Level],Contribute,SUPoint,Exp,CurHP,CurMP,PUPoint,Killed,Rage,[Map],X,Y,Z
FROM dbo.Player WHERE PID IN (8123,8124) ORDER BY PID;
SELECT PID,IID,[Index],Num FROM dbo.Item WHERE PID IN (8123,8124) ORDER BY PID,IID;
SELECT PID,[Index],[Level] FROM dbo.Skill WHERE PID IN (8123,8124) ORDER BY PID,[Index];
SELECT PID,Quest,Flag,[Clear] FROM dbo.Quest WHERE PID IN (8123,8124) ORDER BY PID,Quest;
SELECT PID,OldContribution,NewContribution,OldSU,NewSU,FullSave,OtherFieldsChanged
FROM dbo.QuestPointRewardAudit ORDER BY AuditID;
'@))
    $expected=@(
        '8123|9042|2|9|5|0|149|157|0|0|0|0|9216|7168|0'
        '8124|9043|2|0|0|0|149|157|0|0|0|0|9216|7168|0'
        '8123|0|7|0|0|0|0'
        '8123|7|7|0|3|0|0'
        '8123|7|9|3|3|0|0'
        '8123|9|9|3|5|0|0'
        '8123|9|9|5|5|1|0'
    )
    if(($rows -join "`n") -cne ($expected -join "`n")){
        throw "$Label quest points differed from four exact DB16 updates, one full save, empty collections or foreign preservation. Observed '$($rows -join ', ')'."
    }
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SET XACT_ABORT ON;
BEGIN TRANSACTION;
UPDATE dbo.Player SET Contribute=0,SUPoint=0 WHERE PID=8123 AND UID=9042 AND Contribute=9 AND SUPoint=5;
IF @@ROWCOUNT<>1 THROW 51000,'Could not reset owned quest points.',1;
DELETE dbo.QuestPointRewardAudit;
COMMIT TRANSACTION;
'@)
    "PASS $Label DataSvrT persisted contribution9 and SU5, four point writes, one save and unchanged foreign owner"
}

function Get-SessionQuestPointRewardLogs([int]$Passes,[switch]$Sql){
    for($pass=0;$pass -lt $Passes;++$pass){
        foreach($row in @('0|18|8123|0|0|30|7|0|0','0|18|8123|0|0|24|3|0|0','0|18|8123|0|0|30|9|0|0','0|18|8123|0|0|24|5|0|0')){
            if($Sql){$row}else{'normal LOG_DB('+$row.Replace('|',',')+')'}
        }
    }
}

function Assert-SessionQuestPointRewardLogs([string]$Directory,[int]$Passes){
    $rows=@(Get-LogContents $Directory | Where-Object { $_ -cmatch '^(normal|error) LOG_DB\(0,18,812[34],' })
    $expected=@(Get-SessionQuestPointRewardLogs $Passes)
    if((($rows|Sort-Object)-join "`n") -cne (($expected|Sort-Object)-join "`n")){throw 'Quest point text audit fields differed.'}
    'PASS DataSvrT text audits retain all four exact point updates per harness'
}

function Assert-SessionQuestPointRewardSqlLogs([string]$Database,[int]$Passes){
    $rows=@(Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SELECT MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4
FROM dbo.Log WHERE MainType=0 AND LogType=18 AND ID1 IN (8123,8124);
'@))
    $expected=@(Get-SessionQuestPointRewardLogs $Passes -Sql)
    if((($rows|Sort-Object)-join "`n") -cne (($expected|Sort-Object)-join "`n")){throw "Quest point SQL audit fields differed: '$($rows -join ', ')'."}
    'PASS DataSvrT SQL Log retains all nine fields for every point update'
}
