function Initialize-SessionGenericSkillProgression([string]$Database) {
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SET IDENTITY_INSERT dbo.Player ON;
INSERT dbo.Player (UID, PID, [Name], Class, Specialty, [Level], Strength, Health, Intelligence, Wisdom, Dexterity,
    CurHP, CurMP, PUPoint, SUPoint, [Map], X, Y, Z, Face, Hair)
VALUES (8901, 7901, 'MageSkillFixture', 1, 1, 2, 1, 1, 1, 1, 1, 10, 10, 0, 3, 0, 96, 128, 0, 0, 0),
       (8902, 7902, 'RangedSkillTest', 2, 1, 2, 1, 1, 1, 1, 1, 10, 10, 0, 2, 0, 96, 128, 0, 0, 0),
       (8903, 7903, 'RangedSkillOther', 2, 1, 2, 1, 1, 1, 1, 1, 10, 10, 0, 2, 0, 96, 128, 0, 0, 0);
SET IDENTITY_INSERT dbo.Player OFF;
INSERT dbo.Skill (PID, [Index], [Level]) VALUES (7902, 6, 1), (7903, 6, 1);
CREATE TABLE dbo.GenericSkillProgressionAudit (
    AuditID int IDENTITY(1,1) NOT NULL PRIMARY KEY,
    PID int NOT NULL,
    FieldName varchar(8) NOT NULL,
    SkillIndex int NOT NULL,
    OldValue int NULL,
    NewValue int NULL
);
'@)
    Invoke-SessionFixtureSql $Database @('-Q', @'
CREATE TRIGGER dbo.AuditFixtureGenericSkillRank ON dbo.Skill AFTER INSERT, UPDATE, DELETE AS
BEGIN
    SET NOCOUNT ON;
    INSERT dbo.GenericSkillProgressionAudit (PID, FieldName, SkillIndex, OldValue, NewValue)
    SELECT COALESCE(i.PID, d.PID), 'Rank', COALESCE(i.[Index], d.[Index]), d.[Level], i.[Level]
    FROM inserted AS i FULL JOIN deleted AS d ON i.PID = d.PID AND i.[Index] = d.[Index]
    WHERE COALESCE(i.PID, d.PID) IN (7901, 7902, 7903);
END;
'@)
    Invoke-SessionFixtureSql $Database @('-Q', @'
CREATE TRIGGER dbo.AuditFixtureGenericSkillPoints ON dbo.Player AFTER UPDATE AS
BEGIN
    SET NOCOUNT ON;
    IF NOT UPDATE(SUPoint) RETURN;
    DECLARE @field varchar(8) = 'SUPoint';
    IF UPDATE([Level]) SET @field = 'Save';
    INSERT dbo.GenericSkillProgressionAudit (PID, FieldName, SkillIndex, OldValue, NewValue)
    SELECT i.PID, @field, -1, d.SUPoint, i.SUPoint
    FROM inserted AS i JOIN deleted AS d ON i.PID = d.PID
    WHERE i.PID IN (7901, 7902, 7903);
END;
'@)
}

function Initialize-SessionGenericSkillAuth([string]$Database) {
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
INSERT dbo.Login (UID, ID, PWD, Birth, [Type], ExpTime)
VALUES (8901, 'mageacct', 0xFE1FFCB01F79, '19800101', 8, 0),
       (8902, 'archeracct', 0xFE1FFCB01F79, '19800101', 8, 0);
'@)
}

function Assert-SessionGenericSkillProgression([string]$Database, [string]$Label) {
    $rows = @(Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SELECT PID, UID, Class, Specialty, [Level], CurHP, CurMP, PUPoint, SUPoint
FROM dbo.Player WHERE PID IN (7901, 7902, 7903) ORDER BY PID;
SELECT PID, [Index], [Level] FROM dbo.Skill WHERE PID IN (7901, 7902, 7903) ORDER BY PID, [Index];
SELECT PID, FieldName, SkillIndex, OldValue, NewValue FROM dbo.GenericSkillProgressionAudit ORDER BY AuditID;
'@))
    $expected = @(
        '7901|8901|1|1|2|10|10|0|3'
        '7902|8902|2|1|2|10|10|0|1'
        '7903|8903|2|1|2|10|10|0|2'
        '7901|5|2'
        '7902|6|2'
        '7903|6|1'
        '7901|Rank|5|NULL|1'
        '7901|SUPoint|-1|3|3'
        '7901|Rank|5|1|2'
        '7901|SUPoint|-1|3|3'
        '7901|Save|-1|3|3'
        '7902|Rank|6|1|2'
        '7902|SUPoint|-1|2|1'
        '7902|Save|-1|1|1'
    )
    if (($rows -join "`n") -cne ($expected -join "`n")) {
        throw "$Label DataSvrT did not persist the exact class-one and class-two skill progression. Observed '$($rows -join ', ')'."
    }
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SET XACT_ABORT ON;
BEGIN TRANSACTION;
DELETE s FROM dbo.Skill AS s JOIN dbo.Player AS p ON p.PID = s.PID
WHERE s.PID = 7901 AND p.UID = 8901 AND s.[Index] = 5 AND s.[Level] = 2;
IF @@ROWCOUNT <> 1 THROW 51000, 'The learned class-one fixture slot could not be reset.', 1;
UPDATE dbo.Player SET SUPoint = 2 WHERE PID = 7902 AND UID = 8902 AND SUPoint = 1;
IF @@ROWCOUNT <> 1 THROW 51000, 'The class-two fixture skill points could not be reset.', 1;
UPDATE dbo.Skill SET [Level] = 1 WHERE PID = 7902 AND [Index] = 6 AND [Level] = 2;
IF @@ROWCOUNT <> 1 THROW 51000, 'The upgraded class-two fixture slot could not be reset.', 1;
DELETE dbo.GenericSkillProgressionAudit;
COMMIT TRANSACTION;
'@)
    "PASS $Label DataSvrT persisted free class-one learning and upgrade and a paid class-two upgrade"
}

function Assert-SessionGenericSkillProgressionLogs([string]$Directory, [int]$HarnessCount) {
    $lines = @(Get-LogContents $Directory | Where-Object { $_ -cmatch '^(normal|error) LOG_DB\(0,(14|18),790[123],' })
    $expected = @(for ($i = 0; $i -lt $HarnessCount; ++$i) {
        'normal LOG_DB(0,14,7901,0,0,5,1,0,0)'
        'normal LOG_DB(0,18,7901,0,0,24,3,0,0)'
        'normal LOG_DB(0,14,7901,0,0,5,2,0,0)'
        'normal LOG_DB(0,18,7901,0,0,24,3,0,0)'
        'normal LOG_DB(0,14,7902,0,0,6,2,0,0)'
        'normal LOG_DB(0,18,7902,0,0,24,1,0,0)'
    })
    if (($lines -join "`n") -cne ($expected -join "`n")) {
        throw "DataSvrT did not log the exact class-one and class-two rank and point sequence. Observed '$($lines -join ', ')'."
    }
    'PASS DataSvrT logged the class-one and class-two rank and point sequences in both harnesses'
}
