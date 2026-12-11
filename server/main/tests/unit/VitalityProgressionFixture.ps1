function Initialize-SessionVitalityProgression([string]$Database) {
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SET IDENTITY_INSERT dbo.Player ON;
INSERT dbo.Player (UID, PID, [Name], Class, Specialty, [Level], Strength, Health, Intelligence, Wisdom, Dexterity,
    CurHP, CurMP, PUPoint, SUPoint, [Map], X, Y, Z, Face, Hair)
VALUES (7890, 7801, 'VitalityFixture', 0, 4, 55, 1, 25, 1, 1, 1, 10, 10, 0, 1, 0, 96, 128, 0, 0, 0),
       (7891, 7802, 'VitalityOther', 0, 4, 55, 1, 25, 1, 1, 1, 10, 10, 0, 1, 0, 96, 128, 0, 0, 0);
SET IDENTITY_INSERT dbo.Player OFF;
INSERT dbo.Skill (PID, [Index], [Level]) VALUES (7802, 30, 1);
CREATE TABLE dbo.VitalityProgressionAudit (
    AuditID int IDENTITY(1,1) NOT NULL PRIMARY KEY,
    PID int NOT NULL,
    FieldName varchar(8) NOT NULL,
    OldValue int NULL,
    NewValue int NULL
);
'@)
    Invoke-SessionFixtureSql $Database @('-Q', @'
CREATE TRIGGER dbo.AuditFixtureVitalityRank ON dbo.Skill AFTER INSERT, UPDATE, DELETE AS
BEGIN
    SET NOCOUNT ON;
    INSERT dbo.VitalityProgressionAudit (PID, FieldName, OldValue, NewValue)
    SELECT COALESCE(i.PID, d.PID), 'Rank', d.[Level], i.[Level]
    FROM inserted AS i FULL JOIN deleted AS d ON i.PID = d.PID AND i.[Index] = d.[Index]
    WHERE COALESCE(i.PID, d.PID) IN (7801, 7802) AND COALESCE(i.[Index], d.[Index]) = 30;
END;
'@)
    Invoke-SessionFixtureSql $Database @('-Q', @'
CREATE TRIGGER dbo.AuditFixtureVitalityPoints ON dbo.Player AFTER UPDATE AS
BEGIN
    SET NOCOUNT ON;
    IF NOT UPDATE(SUPoint) RETURN;
    -- A free skill operation still writes the balance. The complete logout save also sets the level.
    DECLARE @field varchar(8) = 'SUPoint';
    IF UPDATE([Level]) SET @field = 'Save';
    INSERT dbo.VitalityProgressionAudit (PID, FieldName, OldValue, NewValue)
    SELECT i.PID, @field, d.SUPoint, i.SUPoint
    FROM inserted AS i JOIN deleted AS d ON i.PID = d.PID
    WHERE i.PID IN (7801, 7802);
END;
'@)
}

function Initialize-SessionVitalityAuth([string]$Database) {
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
INSERT dbo.Login (UID, ID, PWD, Birth, [Type], ExpTime)
VALUES (7890, 'vitalacct', 0xFE1FFCB01F79, '19800101', 8, 0);
'@)
}

function Assert-SessionVitalityProgression([string]$Database, [string]$Label) {
    $rows = @(Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SELECT PID, UID, Class, Specialty, [Level], Strength, Health, Intelligence, Wisdom, Dexterity, CurHP, CurMP,
    PUPoint, SUPoint, [Map], X, Y, Z
FROM dbo.Player WHERE PID IN (7801, 7802) ORDER BY PID;
SELECT PID, [Index], [Level] FROM dbo.Skill WHERE PID IN (7801, 7802) ORDER BY PID, [Index];
SELECT PID, FieldName, OldValue, NewValue FROM dbo.VitalityProgressionAudit ORDER BY AuditID;
'@))
    $expected = @(
        '7801|7890|0|4|55|1|25|1|1|1|10|10|0|1|0|96|128|0'
        '7802|7891|0|4|55|1|25|1|1|1|10|10|0|1|0|96|128|0'
        '7801|30|2'
        '7802|30|1'
        '7801|Rank|NULL|1'
        '7801|SUPoint|1|1'
        '7801|Rank|1|2'
        '7801|SUPoint|1|1'
        '7801|Save|1|1'
    )
    if (($rows -join "`n") -cne ($expected -join "`n")) {
        throw "$Label DataSvrT did not persist the exact Vitality ranks, free skill-point writes and logout save. Observed '$($rows -join ', ')'."
    }
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SET XACT_ABORT ON;
BEGIN TRANSACTION;
DELETE s FROM dbo.Skill AS s JOIN dbo.Player AS p ON p.PID = s.PID
WHERE s.PID = 7801 AND p.UID = 7890 AND s.[Index] = 30 AND s.[Level] = 2;
IF @@ROWCOUNT <> 1 THROW 51000, 'The learned Vitality fixture slot could not be reset.', 1;
DELETE dbo.VitalityProgressionAudit;
COMMIT TRANSACTION;
'@)
    "PASS $Label DataSvrT persisted both Vitality ranks and wrote the unchanged point balance twice before logout"
}

function Assert-SessionVitalityProgressionLogs([string]$Directory, [int]$HarnessCount) {
    $lines = @(Get-LogContents $Directory | Where-Object { $_ -cmatch '^(normal|error) LOG_DB\(0,(14|18),780[12],' })
    $expected = @(for ($i = 0; $i -lt $HarnessCount; ++$i) {
        'normal LOG_DB(0,14,7801,0,0,30,1,0,0)'
        'normal LOG_DB(0,18,7801,0,0,24,1,0,0)'
        'normal LOG_DB(0,14,7801,0,0,30,2,0,0)'
        'normal LOG_DB(0,18,7801,0,0,24,1,0,0)'
    })
    if (($lines -join "`n") -cne ($expected -join "`n")) {
        throw "DataSvrT did not log each Vitality rank and the unchanged point balance in order. Observed '$($lines -join ', ')'."
    }
    'PASS DataSvrT logged both Vitality ranks and each unchanged point balance in both harnesses'
}
