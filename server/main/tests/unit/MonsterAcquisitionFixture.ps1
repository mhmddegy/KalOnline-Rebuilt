function Initialize-SessionMonsterAcquisition([string]$Database) {
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SET IDENTITY_INSERT dbo.Player ON;
INSERT dbo.Player (UID, PID, [Name], Class, Specialty, [Level], Strength, Health, Intelligence, Wisdom, Dexterity,
    CurHP, CurMP, PUPoint, SUPoint, [Map], X, Y, Z, Face, Hair)
VALUES (9029, 8110, 'AcqFixture', 0, 0, 2, 60, 1, 1, 1, 5, 149, 157, 0, 0, 0, 4320, 4096, 0, 0, 0),
       (9030, 8111, 'AcqOther', 0, 0, 2, 60, 1, 1, 1, 5, 149, 157, 0, 0, 0, 4320, 4096, 0, 0, 0);
SET IDENTITY_INSERT dbo.Player OFF;
CREATE TABLE dbo.MonsterAcquisitionPlayerAudit (
    AuditID int IDENTITY(1,1) NOT NULL PRIMARY KEY,
    PID int NOT NULL,
    OldHP smallint NOT NULL,
    NewHP smallint NOT NULL,
    OldMP smallint NOT NULL,
    NewMP smallint NOT NULL,
    OldExperience bigint NOT NULL,
    NewExperience bigint NOT NULL,
    [Level] tinyint NOT NULL,
    [Map] tinyint NOT NULL,
    X int NOT NULL,
    Y int NOT NULL,
    Z int NOT NULL
);
'@)
    Invoke-SessionFixtureSql $Database @('-Q', @'
CREATE TRIGGER dbo.AuditFixtureMonsterAcquisition ON dbo.Player AFTER UPDATE AS
BEGIN
    SET NOCOUNT ON;
    IF NOT UPDATE([Level]) RETURN;
    INSERT dbo.MonsterAcquisitionPlayerAudit
        (PID, OldHP, NewHP, OldMP, NewMP, OldExperience, NewExperience, [Level], [Map], X, Y, Z)
    SELECT i.PID, d.CurHP, i.CurHP, d.CurMP, i.CurMP, d.Exp, i.Exp, i.[Level], i.[Map], i.X, i.Y, i.Z
    FROM inserted AS i JOIN deleted AS d ON i.PID = d.PID
    WHERE i.PID IN (8110, 8111);
END;
'@)
}

function Initialize-SessionMonsterAcquisitionAuth([string]$Database) {
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
INSERT dbo.Login (UID, ID, PWD, Birth, [Type], ExpTime)
VALUES (9029, 'acqacct', 0xFE1FFCB01F79, '19800101', 8, 0);
'@)
}

function Assert-SessionMonsterAcquisition([string]$Database, [string]$Label) {
    $rows = @(Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SELECT PID, UID, [Level], Exp, CurHP, CurMP, PUPoint, SUPoint, Killed, Rage, [Map], X, Y, Z
FROM dbo.Player WHERE PID IN (8110, 8111) ORDER BY PID;
SELECT PID, IID, [Index], Num FROM dbo.Item WHERE PID IN (8110, 8111) ORDER BY PID, IID;
SELECT PID, [Index], [Level] FROM dbo.Skill WHERE PID IN (8110, 8111) ORDER BY PID, [Index];
SELECT PID, OldHP, NewHP, OldMP, NewMP, OldExperience, NewExperience, [Level], [Map], X, Y, Z
FROM dbo.MonsterAcquisitionPlayerAudit ORDER BY AuditID;
'@))
    $expected = @(
        '8110|9029|2|0|124|157|0|0|0|0|0|4320|4096|0'
        '8111|9030|2|0|149|157|0|0|0|0|0|4320|4096|0'
        '8110|149|124|157|157|0|0|2|0|4320|4096|0'
    )
    if (($rows -join "`n") -cne ($expected -join "`n")) {
        throw "$Label acquisition did not persist the exact unprovoked HP loss, one owned save, and unchanged foreign character. Observed '$($rows -join ', ')'."
    }
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SET XACT_ABORT ON;
BEGIN TRANSACTION;
UPDATE dbo.Player SET CurHP = 149 WHERE PID = 8110 AND UID = 9029 AND [Level] = 2 AND Exp = 0
    AND CurHP = 124 AND CurMP = 157 AND PUPoint = 0 AND SUPoint = 0 AND Killed = 0 AND Rage = 0
    AND [Map] = 0 AND X = 4320 AND Y = 4096 AND Z = 0;
IF @@ROWCOUNT <> 1 THROW 51000, 'The acquisition fixture player could not be reset.', 1;
DELETE dbo.MonsterAcquisitionPlayerAudit;
COMMIT TRANSACTION;
'@)
    "PASS $Label DataSvrT persisted unprovoked HP124 with one owned save and preserved the other character"
}
