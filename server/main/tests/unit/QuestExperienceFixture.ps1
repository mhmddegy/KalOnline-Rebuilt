function Initialize-SessionQuestExperience([string]$Database) {
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SET IDENTITY_INSERT dbo.Player ON;
INSERT dbo.Player (UID, PID, [Name], Class, Specialty, [Level], Strength, Health, Intelligence, Wisdom, Dexterity,
    CurHP, CurMP, PUPoint, SUPoint, [Map], X, Y, Z, Face, Hair)
VALUES (9046, 8127, 'QuestExpFixture', 0, 0, 2, 60, 1, 1, 1, 5, 149, 157, 0, 0, 0, 11264, 7168, 0, 0, 0),
       (9047, 8128, 'QuestExpOther', 0, 0, 2, 60, 1, 1, 1, 5, 149, 157, 0, 0, 0, 11264, 7168, 0, 0, 0);

SET IDENTITY_INSERT dbo.Player OFF;
INSERT dbo.MLM (PID, Relation, [Name], RPID, RUID, Class, [Level])
VALUES (8128, 1, 'QuestExpFixture', 8127, 9046, 0, 2),
       (8128, 0, 'QuestExpFixture', 8127, 9046, 0, 2),
       (8128, 1, 'QuestExpOther', 8128, 9047, 0, 2);
CREATE TABLE dbo.QuestExpPlayerAudit (
    AuditID int IDENTITY(1,1) NOT NULL PRIMARY KEY,
    PID int NOT NULL,
    OldLevel tinyint NOT NULL,
    NewLevel tinyint NOT NULL,
    OldExperience bigint NOT NULL,
    NewExperience bigint NOT NULL,
    PUPoint smallint NOT NULL,
    SUPoint smallint NOT NULL,
    CurHP smallint NOT NULL,
    CurMP smallint NOT NULL,
    Rage int NOT NULL
);
CREATE TABLE dbo.QuestExpMlmAudit (
    AuditID int IDENTITY(1,1) NOT NULL PRIMARY KEY,
    PID int NOT NULL,
    RPID int NOT NULL,
    Relation int NOT NULL,
    OldLevel int NOT NULL,
    NewLevel int NOT NULL
);
'@)
    Invoke-SessionFixtureSql $Database @('-Q', @'
CREATE TRIGGER dbo.AuditFixtureQuestExperience ON dbo.Player AFTER UPDATE AS
BEGIN
    SET NOCOUNT ON;
    IF NOT UPDATE([Level]) RETURN;
    INSERT dbo.QuestExpPlayerAudit (PID, OldLevel, NewLevel, OldExperience, NewExperience, PUPoint,
        SUPoint, CurHP, CurMP, Rage)
    SELECT i.PID, d.[Level], i.[Level], d.Exp, i.Exp, i.PUPoint, i.SUPoint, i.CurHP, i.CurMP, i.Rage
    FROM inserted AS i JOIN deleted AS d ON i.PID = d.PID
    WHERE i.PID IN (8127, 8128);
END;
'@)
    Invoke-SessionFixtureSql $Database @('-Q', @'
CREATE TRIGGER dbo.AuditFixtureQuestExperienceMlm ON dbo.MLM AFTER UPDATE AS
BEGIN
    SET NOCOUNT ON;
    IF NOT UPDATE([Level]) RETURN;
    INSERT dbo.QuestExpMlmAudit (PID, RPID, Relation, OldLevel, NewLevel)
    SELECT i.PID, i.RPID, i.Relation, d.[Level], i.[Level]
    FROM inserted AS i JOIN deleted AS d ON i.PID = d.PID AND i.RPID = d.RPID AND i.Relation = d.Relation
    WHERE i.PID IN (8127, 8128) OR i.RPID IN (8127, 8128);
END;
'@)
}

function Initialize-SessionQuestExperienceAuth([string]$Database) {
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
INSERT dbo.Login (UID, ID, PWD, Birth, [Type], ExpTime)
VALUES (9046, 'qexpacct', 0xFE1FFCB01F79, '19800101', 8, 0);
'@)
}

function Assert-SessionQuestExperience([string]$Database, [string]$Label) {
    $rows = @(Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SELECT PID, UID, [Level], Exp, PUPoint, SUPoint, CurHP, CurMP, Rage, Killed
FROM dbo.Player WHERE PID IN (8127, 8128) ORDER BY PID;
SELECT PID, RPID, Relation, [Level] FROM dbo.MLM WHERE PID IN (8127, 8128) ORDER BY PID, Relation, RPID;
SELECT PID, OldLevel, NewLevel, OldExperience, NewExperience, PUPoint, SUPoint, CurHP, CurMP, Rage
FROM dbo.QuestExpPlayerAudit ORDER BY AuditID;
SELECT PID, RPID, Relation, OldLevel, NewLevel FROM dbo.QuestExpMlmAudit ORDER BY AuditID;
'@))
    $expected = @(
        '8127|9046|3|6|5|1|167|165|0|0'
        '8128|9047|2|0|0|0|149|157|0|0'
        '8128|8127|0|2'
        '8128|8127|1|3'
        '8128|8128|1|2'
        '8127|2|3|0|6|5|1|167|165|0'
        '8127|3|3|6|6|5|1|167|165|0'
        '8128|8127|1|2|3'
    )
    if (($rows -join "`n") -cne ($expected -join "`n")) {
        throw "$Label DataSvrT did not produce the expected promotion, logout save and related level write. Observed '$($rows -join ', ')'."
    }
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SET XACT_ABORT ON;
BEGIN TRANSACTION;
UPDATE dbo.Player SET [Level] = 2, Exp = 0, PUPoint = 0, SUPoint = 0, CurHP = 149, CurMP = 157
WHERE PID = 8127 AND UID = 9046 AND [Level] = 3 AND Exp = 6 AND PUPoint = 5 AND SUPoint = 1
    AND CurHP = 167 AND CurMP = 165 AND Rage = 0 AND Killed = 0;
IF @@ROWCOUNT <> 1 THROW 51000, 'The promoted fixture player could not be reset.', 1;
UPDATE dbo.MLM SET [Level] = 2 WHERE PID = 8128 AND RPID = 8127 AND RUID = 9046 AND Relation = 1 AND [Level] = 3;
IF @@ROWCOUNT <> 1 THROW 51000, 'The fixture mentoring row could not be reset.', 1;
DELETE dbo.QuestExpPlayerAudit;
DELETE dbo.QuestExpMlmAudit;
COMMIT TRANSACTION;
'@)
    "PASS $Label DataSvrT persisted quest EXP6 at LV3, two exact full saves, related MLM level and unchanged foreign owner"
}

function Assert-SessionQuestExperienceLogs([string]$Directory, [int]$HarnessCount) {
    $lines = @(Get-LogContents $Directory | Where-Object { $_ -cmatch '^(normal|error) LOG_DB\(0,18,812[78],' })
    $expected = @(for ($i = 0; $i -lt $HarnessCount; ++$i) {
        'normal LOG_DB(0,18,8127,0,0,26,3,0,0)'
        'normal LOG_DB(0,18,8127,0,0,23,5,0,0)'
        'normal LOG_DB(0,18,8127,0,0,24,1,0,0)'
    })
    if (($lines -join "`n") -cne ($expected -join "`n")) {
        throw "DataSvrT did not log one level, property-point and skill-point sequence per promotion. Observed '$($lines -join ', ')'."
    }
    'PASS DataSvrT logged one promotion audit sequence per harness'
}

function Assert-SessionQuestExperienceSqlLogs([string]$Database,[int]$Passes) {
    $rows=@(Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SELECT MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4
FROM dbo.Log WHERE MainType=0 AND LogType=18 AND ID1 IN (8127,8128);
'@))
    $expected=@(for($i=0;$i -lt $Passes;++$i){
        '0|18|8127|0|0|26|3|0|0'
        '0|18|8127|0|0|23|5|0|0'
        '0|18|8127|0|0|24|1|0|0'
    })
    if((($rows|Sort-Object)-join [Environment]::NewLine) -cne (($expected|Sort-Object)-join [Environment]::NewLine)) {
        throw "Quest EXP SQL audits did not retain all nine fields. Observed '$($rows -join ', ')'."
    }
    'PASS DataSvrT SQL Log retained the three exact quest promotion audits per harness'
}
