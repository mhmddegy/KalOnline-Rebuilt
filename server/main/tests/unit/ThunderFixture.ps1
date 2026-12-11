function Initialize-SessionThunder([string]$Database) {
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SET IDENTITY_INSERT dbo.Player ON;
INSERT dbo.Player (UID, PID, [Name], Class, Specialty, [Level], Strength, Health, Intelligence, Wisdom, Dexterity,
    CurHP, CurMP, PUPoint, SUPoint, [Map], X, Y, Z, Face, Hair)
VALUES (9023, 8104, 'ThunderFixture', 0, 0, 2, 60, 1, 1, 1, 5, 149, 157, 0, 0, 0, 1032, 1024, 0, 4, 7),
       (9024, 8105, 'ThunderOther', 0, 0, 2, 60, 1, 1, 1, 5, 149, 157, 0, 0, 0, 1032, 1024, 0, 4, 7);
SET IDENTITY_INSERT dbo.Player OFF;
INSERT dbo.Skill (PID, [Index], [Level]) VALUES (8104, 3, 1), (8105, 3, 4);
INSERT dbo.Item (PID, IID, [Index], Prefix, Info, Num, MaxEnd, CurEnd, SetGem, XAttack, XMagic, XDefense,
    XHit, XDodge, Protect, Special, Scale)
VALUES (8104, 5402, 60007, 0, 1, 1, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0),
       (8105, 5403, 60007, 0, 1, 1, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0);
CREATE TABLE dbo.ThunderPlayerAudit (
    AuditID int IDENTITY(1,1) NOT NULL PRIMARY KEY,
    PID int NOT NULL,
    OldExperience bigint NOT NULL,
    NewExperience bigint NOT NULL,
    OldMP smallint NOT NULL,
    NewMP smallint NOT NULL,
    [Level] tinyint NOT NULL,
    CurHP smallint NOT NULL,
    [Map] tinyint NOT NULL,
    X int NOT NULL,
    Y int NOT NULL,
    Z int NOT NULL
);
'@)
    Invoke-SessionFixtureSql $Database @('-Q', @'
CREATE TRIGGER dbo.AuditFixtureThunder ON dbo.Player AFTER UPDATE AS
BEGIN
    SET NOCOUNT ON;
    IF NOT UPDATE([Level]) RETURN;
    INSERT dbo.ThunderPlayerAudit (PID, OldExperience, NewExperience, OldMP, NewMP, [Level], CurHP, [Map], X, Y, Z)
    SELECT i.PID, d.Exp, i.Exp, d.CurMP, i.CurMP, i.[Level], i.CurHP, i.[Map], i.X, i.Y, i.Z
    FROM inserted AS i JOIN deleted AS d ON i.PID = d.PID
    WHERE i.PID IN (8104, 8105);
END;
'@)
}

function Initialize-SessionThunderAuth([string]$Database) {
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
INSERT dbo.Login (UID, ID, PWD, Birth, [Type], ExpTime)
VALUES (9023, 'thunderacct', 0xFE1FFCB01F79, '19800101', 8, 0);
'@)
}

function Assert-SessionThunder([string]$Database, [string]$Label) {
    $rows = @(Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SELECT PID, UID, [Level], Exp, CurHP, CurMP, PUPoint, SUPoint, Killed, [Map], X, Y, Z
FROM dbo.Player WHERE PID IN (8104, 8105) ORDER BY PID;
SELECT PID, [Index], [Level] FROM dbo.Skill WHERE PID IN (8104, 8105) ORDER BY PID, [Index];
SELECT PID, IID, [Index], Info, Num FROM dbo.Item WHERE PID IN (8104, 8105) ORDER BY PID, IID;
SELECT PID, OldExperience, NewExperience, OldMP, NewMP, [Level], CurHP, [Map], X, Y, Z
FROM dbo.ThunderPlayerAudit ORDER BY AuditID;
'@))
    $expected = @(
        '8104|9023|2|15|149|46|0|0|0|0|1032|1024|0'
        '8105|9024|2|0|149|157|0|0|0|0|1032|1024|0'
        '8104|3|1'
        '8105|3|4'
        '8104|5402|60007|1|1'
        '8105|5403|60007|1|1'
        '8104|0|15|157|46|2|149|0|1032|1024|0'
    )
    if (($rows -join "`n") -cne ($expected -join "`n")) {
        throw "$Label Thunder did not persist the exact MP, experience, unchanged learned rank, weapon and owned save. Observed '$($rows -join ', ')'."
    }
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SET XACT_ABORT ON;
BEGIN TRANSACTION;
UPDATE dbo.Player SET Exp = 0, CurMP = 157, Z = 0
WHERE PID = 8104 AND UID = 9023 AND [Level] = 2 AND Exp = 15 AND CurHP = 149 AND CurMP = 46
    AND PUPoint = 0 AND SUPoint = 0 AND Killed = 0 AND [Map] = 0 AND X = 1032 AND Y = 1024 AND Z = 0;
IF @@ROWCOUNT <> 1 THROW 51000, 'The Thunder fixture player could not be reset.', 1;
DELETE dbo.ThunderPlayerAudit;
COMMIT TRANSACTION;
'@)
    "PASS $Label DataSvrT persisted Thunder MP46 and EXP15 with one ordinary save and preserved the other owner"
}
