function Initialize-SessionStatAllocation([string]$Database) {
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SET IDENTITY_INSERT dbo.Player ON;
INSERT dbo.Player (UID, PID, [Name], Class, Strength, Health, Intelligence, Wisdom, Dexterity,
    CurHP, CurMP, PUPoint, [Map], X, Y, Z, Face, Hair)
VALUES (5678, 7601, 'StatFixture', 0, 59, 249, 1, 1, 5, 10, 10, 13, 0, 96, 128, 0, 0, 0),
       (5679, 7602, 'StatOther', 0, 59, 249, 1, 1, 5, 10, 10, 13, 0, 96, 128, 0, 0, 0);
SET IDENTITY_INSERT dbo.Player OFF;
INSERT dbo.Skill (PID, [Index], [Level]) VALUES (7601, 30, 2);
CREATE TABLE dbo.StatAllocationAudit (
    AuditID int IDENTITY(1,1) NOT NULL PRIMARY KEY,
    PID int NOT NULL,
    PropertyType tinyint NOT NULL,
    OldValue smallint NOT NULL,
    NewValue smallint NOT NULL
);
'@)
    Invoke-SessionFixtureSql $Database @('-Q', @'
CREATE TRIGGER dbo.AuditFixtureStatAllocation ON dbo.Player AFTER UPDATE AS
BEGIN
    SET NOCOUNT ON;
    -- Disconnect writes the complete profile, including its level.
    IF UPDATE([Level]) RETURN;
    INSERT dbo.StatAllocationAudit (PID, PropertyType, OldValue, NewValue)
    SELECT i.PID, stat.PropertyType, stat.OldValue, stat.NewValue
    FROM inserted AS i JOIN deleted AS d ON i.PID = d.PID
    CROSS APPLY (VALUES
        (23, d.PUPoint, i.PUPoint), (0, d.Strength, i.Strength), (1, d.Health, i.Health),
        (2, d.Intelligence, i.Intelligence), (3, d.Wisdom, i.Wisdom), (4, d.Dexterity, i.Dexterity)
    ) AS stat(PropertyType, OldValue, NewValue)
    WHERE i.PID IN (7601, 7602) AND stat.OldValue <> stat.NewValue;
END;
'@)
}

function Initialize-SessionStatAuth([string]$Database) {
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
INSERT dbo.Login (UID, ID, PWD, Birth, [Type], ExpTime)
VALUES (5678, 'statacct', 0xFE1FFCB01F79, '19800101', 8, 0);
'@)
}

function Assert-SessionStatAllocation([string]$Database, [string]$Label) {
    $rows = @(Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SELECT PID, UID, Strength, Health, Intelligence, Wisdom, Dexterity, CurHP, CurMP, PUPoint
FROM dbo.Player WHERE PID IN (7601, 7602) ORDER BY PID;
SELECT PID, [Index], [Level] FROM dbo.Skill WHERE PID IN (7601, 7602) ORDER BY PID, [Index];
SELECT PID, PropertyType, OldValue, NewValue FROM dbo.StatAllocationAudit ORDER BY AuditID;
'@))
    $expected = @(
        '7601|5678|60|250|2|2|6|10|10|1'
        '7602|5679|59|249|1|1|5|10|10|13'
        '7601|30|2'
        '7601|23|13|5'
        '7601|1|249|250'
        '7601|23|5|4'
        '7601|2|1|2'
        '7601|23|4|3'
        '7601|3|1|2'
        '7601|23|3|2'
        '7601|4|5|6'
        '7601|23|2|1'
        '7601|0|59|60'
    )
    if (($rows -join "`n") -cne ($expected -join "`n")) {
        throw "$Label DataSvrT did not persist the exact owned stat allocation rows and update order. Observed '$($rows -join ', ')'."
    }
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SET XACT_ABORT ON;
BEGIN TRANSACTION;
UPDATE dbo.Player SET Strength = 59, Health = 249, Intelligence = 1, Wisdom = 1, Dexterity = 5, PUPoint = 13
WHERE PID = 7601 AND UID = 5678 AND Strength = 60 AND Health = 250 AND Intelligence = 2 AND Wisdom = 2
    AND Dexterity = 6 AND PUPoint = 1;
IF @@ROWCOUNT <> 1 THROW 51000, 'The fixture stat allocation could not be reset.', 1;
DELETE dbo.StatAllocationAudit;
COMMIT TRANSACTION;
'@)
    "PASS $Label DataSvrT persisted five owned stat allocations with exact point balances, current vitals and passive skill"
}

function Assert-SessionStatAllocationLogs([string]$Directory, [int]$HarnessCount) {
    $lines = @(Get-LogContents $Directory | Where-Object { $_ -cmatch '^(normal|error) LOG_DB\(0,18,760[12],' })
    $expected = @(for ($i = 0; $i -lt $HarnessCount; ++$i) {
        'normal LOG_DB(0,18,7601,0,0,23,5,0,0)'
        'normal LOG_DB(0,18,7601,0,0,1,250,0,0)'
        'normal LOG_DB(0,18,7601,0,0,23,4,0,0)'
        'normal LOG_DB(0,18,7601,0,0,2,2,0,0)'
        'normal LOG_DB(0,18,7601,0,0,23,3,0,0)'
        'normal LOG_DB(0,18,7601,0,0,3,2,0,0)'
        'normal LOG_DB(0,18,7601,0,0,23,2,0,0)'
        'normal LOG_DB(0,18,7601,0,0,4,6,0,0)'
        'normal LOG_DB(0,18,7601,0,0,23,1,0,0)'
        'normal LOG_DB(0,18,7601,0,0,0,60,0,0)'
    })
    if (($lines -join "`n") -cne ($expected -join "`n")) {
        throw "DataSvrT did not record the exact point-before-stat audit order. Observed '$($lines -join ', ')'."
    }
    'PASS DataSvrT logged each point balance before the corresponding stat in both harnesses'
}
