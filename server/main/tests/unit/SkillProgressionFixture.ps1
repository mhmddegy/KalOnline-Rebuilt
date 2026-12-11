function Initialize-SessionSkillProgression([string]$Database) {
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SET IDENTITY_INSERT dbo.Player ON;
INSERT dbo.Player (UID, PID, [Name], Class, Specialty, [Level], Strength, Health, Intelligence, Wisdom, Dexterity,
    CurHP, CurMP, SUPoint, [Map], X, Y, Z, Face, Hair)
VALUES (6789, 7701, 'SkillFixture', 0, 1, 2, 1, 1, 1, 1, 1, 10, 10, 3, 0, 96, 128, 0, 0, 0),
       (6790, 7702, 'SkillOther', 0, 1, 2, 1, 1, 1, 1, 1, 10, 10, 3, 0, 96, 128, 0, 0, 0);
SET IDENTITY_INSERT dbo.Player OFF;
INSERT dbo.Skill (PID, [Index], [Level]) VALUES (7701, 1, 1), (7702, 1, 1);
CREATE TABLE dbo.SkillProgressionAudit (
    AuditID int IDENTITY(1,1) NOT NULL PRIMARY KEY,
    PID int NOT NULL,
    FieldName varchar(8) NOT NULL,
    SkillIndex int NOT NULL,
    OldValue int NULL,
    NewValue int NULL
);
'@)
    Invoke-SessionFixtureSql $Database @('-Q', @'
CREATE TRIGGER dbo.AuditFixtureSkillRank ON dbo.Skill AFTER INSERT, UPDATE, DELETE AS
BEGIN
    SET NOCOUNT ON;
    INSERT dbo.SkillProgressionAudit (PID, FieldName, SkillIndex, OldValue, NewValue)
    SELECT COALESCE(i.PID, d.PID), 'Skill', COALESCE(i.[Index], d.[Index]), d.[Level], i.[Level]
    FROM inserted AS i FULL JOIN deleted AS d ON i.PID = d.PID AND i.[Index] = d.[Index]
    WHERE COALESCE(i.PID, d.PID) IN (7701, 7702)
        AND (i.PID IS NULL OR d.PID IS NULL OR i.[Level] <> d.[Level]);
END;
'@)
    Invoke-SessionFixtureSql $Database @('-Q', @'
CREATE TRIGGER dbo.AuditFixtureSkillPoints ON dbo.Player AFTER UPDATE AS
BEGIN
    SET NOCOUNT ON;
    -- The full disconnect save includes the level and cannot stand in for a skill-point write.
    IF UPDATE([Level]) RETURN;
    INSERT dbo.SkillProgressionAudit (PID, FieldName, SkillIndex, OldValue, NewValue)
    SELECT i.PID, 'SUPoint', -1, d.SUPoint, i.SUPoint
    FROM inserted AS i JOIN deleted AS d ON i.PID = d.PID
    WHERE i.PID IN (7701, 7702) AND i.SUPoint <> d.SUPoint;
END;
'@)
}

function Initialize-SessionSkillAuth([string]$Database) {
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
INSERT dbo.Login (UID, ID, PWD, Birth, [Type], ExpTime)
VALUES (6789, 'skillacct', 0xFE1FFCB01F79, '19800101', 8, 0);
'@)
}

function Assert-SessionSkillProgression([string]$Database, [string]$Label) {
    $rows = @(Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SELECT PID, UID, Class, Specialty, [Level], SUPoint FROM dbo.Player WHERE PID IN (7701, 7702) ORDER BY PID;
SELECT PID, [Index], [Level] FROM dbo.Skill WHERE PID IN (7701, 7702) ORDER BY PID, [Index];
SELECT PID, FieldName, SkillIndex, OldValue, NewValue FROM dbo.SkillProgressionAudit ORDER BY AuditID;
'@))
    $expected = @(
        '7701|6789|0|1|2|1'
        '7702|6790|0|1|2|3'
        '7701|1|2'
        '7701|3|1'
        '7702|1|1'
        '7701|Skill|1|1|2'
        '7701|SUPoint|-1|3|2'
        '7701|Skill|3|NULL|1'
        '7701|SUPoint|-1|2|1'
    )
    if (($rows -join "`n") -cne ($expected -join "`n")) {
        throw "$Label DataSvrT did not persist the exact owned skill progression and write order. Observed '$($rows -join ', ')'."
    }
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SET XACT_ABORT ON;
BEGIN TRANSACTION;
UPDATE dbo.Player SET SUPoint = 3 WHERE PID = 7701 AND UID = 6789 AND SUPoint = 1;
IF @@ROWCOUNT <> 1 THROW 51000, 'The fixture skill points could not be reset.', 1;
UPDATE dbo.Skill SET [Level] = 1 WHERE PID = 7701 AND [Index] = 1 AND [Level] = 2;
IF @@ROWCOUNT <> 1 THROW 51000, 'The upgraded fixture skill could not be reset.', 1;
DELETE dbo.Skill WHERE PID = 7701 AND [Index] = 3 AND [Level] = 1;
IF @@ROWCOUNT <> 1 THROW 51000, 'The learned fixture skill could not be reset.', 1;
DELETE dbo.SkillProgressionAudit;
COMMIT TRANSACTION;
'@)
    "PASS $Label DataSvrT persisted the owned rank upgrade, first learn and both skill-point debits in order"
}

function Assert-SessionSkillProgressionLogs([string]$Directory, [int]$HarnessCount) {
    $lines = @(Get-LogContents $Directory | Where-Object { $_ -cmatch '^(normal|error) LOG_DB\(0,(14|18),770[12],' })
    $expected = @(for ($i = 0; $i -lt $HarnessCount; ++$i) {
        'normal LOG_DB(0,14,7701,0,0,1,2,0,0)'
        'normal LOG_DB(0,18,7701,0,0,24,2,0,0)'
        'normal LOG_DB(0,14,7701,0,0,3,1,0,0)'
        'normal LOG_DB(0,18,7701,0,0,24,1,0,0)'
    })
    if (($lines -join "`n") -cne ($expected -join "`n")) {
        throw "DataSvrT did not record the exact upgrade and learn audits. Observed '$($lines -join ', ')'."
    }
    'PASS DataSvrT logged each skill result before its updated balance in both harnesses'
}
