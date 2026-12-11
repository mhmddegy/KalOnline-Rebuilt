function Initialize-SessionGroundItems([string]$Database) {
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SET IDENTITY_INSERT dbo.Player ON;
INSERT dbo.Player (UID, PID, [Name], Class, Specialty, [Level], Strength, Health, Intelligence, Wisdom, Dexterity,
    CurHP, CurMP, PUPoint, SUPoint, [Map], X, Y, Z, Face, Hair)
VALUES (9025, 8106, 'LootFixture', 0, 0, 2, 60, 1, 1, 1, 5, 149, 157, 0, 0, 0, 2056, 2048, 0, 4, 7),
       (9026, 8107, 'LootOther', 0, 0, 2, 60, 1, 1, 1, 5, 149, 157, 0, 0, 0, 2056, 2048, 0, 4, 7);
SET IDENTITY_INSERT dbo.Player OFF;
INSERT dbo.Item (PID, IID, [Index], Prefix, Info, Num, MaxEnd, CurEnd, SetGem, XAttack, XMagic, XDefense,
    XHit, XDodge, Protect, Special, Scale)
VALUES (8106, 5404, 60010, 0, 1, 1, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0),
       (8106, 5405, 60009, 0, 0, 5, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0),
       (8107, 5406, 60010, 0, 1, 1, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0),
       (8107, 5407, 60009, 0, 0, 9, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
CREATE TABLE dbo.GroundItemPlayerAudit (
    AuditID int IDENTITY(1,1) NOT NULL PRIMARY KEY,
    PID int NOT NULL,
    OldExperience bigint NOT NULL,
    NewExperience bigint NOT NULL,
    [Level] tinyint NOT NULL,
    CurHP smallint NOT NULL,
    CurMP smallint NOT NULL,
    [Map] tinyint NOT NULL,
    X int NOT NULL,
    Y int NOT NULL,
    Z int NOT NULL
);
CREATE TABLE dbo.GroundItemWriteAudit (
    AuditID int IDENTITY(1,1) NOT NULL PRIMARY KEY,
    IID int NOT NULL,
    OldPID int NULL,
    NewPID int NULL,
    [Index] int NOT NULL,
    OldNum int NULL,
    NewNum int NULL,
    OtherFieldsChanged bit NOT NULL
);
'@)
    Invoke-SessionFixtureSql $Database @('-Q', @'
CREATE TRIGGER dbo.AuditFixtureGroundItemPlayer ON dbo.Player AFTER UPDATE AS
BEGIN
    SET NOCOUNT ON;
    IF NOT UPDATE([Level]) RETURN;
    INSERT dbo.GroundItemPlayerAudit (PID, OldExperience, NewExperience, [Level], CurHP, CurMP, [Map], X, Y, Z)
    SELECT i.PID, d.Exp, i.Exp, i.[Level], i.CurHP, i.CurMP, i.[Map], i.X, i.Y, i.Z
    FROM inserted AS i JOIN deleted AS d ON i.PID = d.PID
    WHERE i.PID IN (8106, 8107);
END;
'@)
    Invoke-SessionFixtureSql $Database @('-Q', @'
CREATE TRIGGER dbo.AuditFixtureGroundItemWrites ON dbo.Item AFTER INSERT, UPDATE, DELETE AS
BEGIN
    SET NOCOUNT ON;
    INSERT dbo.GroundItemWriteAudit (IID, OldPID, NewPID, [Index], OldNum, NewNum, OtherFieldsChanged)
    SELECT COALESCE(i.IID, d.IID), d.PID, i.PID, COALESCE(i.[Index], d.[Index]), d.Num, i.Num,
        CASE WHEN i.IID IS NOT NULL AND d.IID IS NOT NULL AND EXISTS (
            SELECT i.[Index], i.Prefix, i.Info, i.MaxEnd, i.CurEnd, i.SetGem, i.XAttack, i.XMagic,
                i.XDefense, i.XHit, i.XDodge, i.Protect, i.Special, i.Scale
            EXCEPT
            SELECT d.[Index], d.Prefix, d.Info, d.MaxEnd, d.CurEnd, d.SetGem, d.XAttack, d.XMagic,
                d.XDefense, d.XHit, d.XDodge, d.Protect, d.Special, d.Scale
        ) THEN 1 ELSE 0 END
    FROM inserted AS i FULL JOIN deleted AS d ON i.IID = d.IID
    WHERE i.PID IN (8106, 8107) OR d.PID IN (8106, 8107);
END;
'@)
}

function Initialize-SessionGroundItemsAuth([string]$Database) {
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
INSERT dbo.Login (UID, ID, PWD, Birth, [Type], ExpTime)
VALUES (9025, 'lootacct', 0xFE1FFCB01F79, '19800101', 8, 0);
'@)
}

function Assert-SessionGroundItems([string]$Database, [string]$Label, [string[]]$Baseline) {
    $rows = @(Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SELECT PID, UID, [Level], Exp, CurHP, CurMP, PUPoint, SUPoint, Killed, [Map], X, Y, Z
FROM dbo.Player WHERE PID IN (8106, 8107) ORDER BY PID;
SELECT PID, IID, [Index], Prefix, Info, Num, MaxEnd, CurEnd, SetGem, XAttack, XMagic, XDefense,
    XHit, XDodge, Protect, Special, Scale
FROM dbo.Item WHERE PID IN (8106, 8107) ORDER BY PID, [Index];
SELECT PID, [Index], [Level] FROM dbo.Skill WHERE PID IN (8106, 8107) ORDER BY PID, [Index];
SELECT PID, OldExperience, NewExperience, [Level], CurHP, CurMP, [Map], X, Y, Z
FROM dbo.GroundItemPlayerAudit ORDER BY AuditID;
SELECT IID, ISNULL(OldPID, -1), ISNULL(NewPID, -1), [Index], ISNULL(OldNum, -1), ISNULL(NewNum, -1), OtherFieldsChanged
FROM dbo.GroundItemWriteAudit ORDER BY [Index], AuditID;
'@))
    [int]$newItemId = 0
    $baselineItemIds = @($Baseline | Where-Object { $_.StartsWith('Item|') } |
        ForEach-Object { [int](($_ -split '\|')[2]) })
    $highestBaselineId = ($baselineItemIds | Measure-Object -Maximum).Maximum
    if ($rows.Count -ne 10 -or ![int]::TryParse(($rows[2] -split '\|')[1], [ref]$newItemId) -or
            $newItemId -le $highestBaselineId) {
        throw "$Label ground pickup did not allocate one new IID above the catalog baseline. Observed '$($rows -join ', ')'."
    }
    $expected = @(
        '8106|9025|2|12|149|157|0|0|0|0|2056|2048|0'
        '8107|9026|2|0|149|157|0|0|0|0|2056|2048|0'
        "8106|$newItemId|60008|0|0|1|0|0|0|0|0|0|0|0|0|0|0"
        '8106|5405|60009|0|0|7|0|0|0|0|0|0|0|0|0|0|0'
        '8106|5404|60010|0|1|1|100|100|0|0|0|0|0|0|0|0|0'
        '8107|5407|60009|0|0|9|0|0|0|0|0|0|0|0|0|0|0'
        '8107|5406|60010|0|1|1|100|100|0|0|0|0|0|0|0|0|0'
        '8106|0|12|2|149|157|0|2056|2048|0'
        "$newItemId|-1|8106|60008|-1|1|0"
        '5405|8106|8106|60009|5|7|0'
    )
    if (($rows -join "`n") -cne ($expected -join "`n")) {
        throw "$Label ground pickup did not persist one insertion, one stack increment, and one owned save with the foreign owner preserved. Observed '$($rows -join ', ')'."
    }
    Invoke-SessionFixtureSql $Database @('-Q', @"
SET NOCOUNT ON;
SET XACT_ABORT ON;
BEGIN TRANSACTION;
DELETE dbo.Item WHERE PID = 8106 AND IID = $newItemId AND [Index] = 60008 AND Prefix = 0 AND Info = 0 AND Num = 1;
IF @@ROWCOUNT <> 1 THROW 51000, 'The picked-up fixture item could not be removed.', 1;
UPDATE dbo.Item SET Num = 5 WHERE PID = 8106 AND IID = 5405 AND [Index] = 60009 AND Num = 7;
IF @@ROWCOUNT <> 1 THROW 51000, 'The ground stack fixture could not be reset.', 1;
UPDATE dbo.Player SET Exp = 0 WHERE PID = 8106 AND UID = 9025 AND [Level] = 2 AND Exp = 12
    AND CurHP = 149 AND CurMP = 157 AND PUPoint = 0 AND SUPoint = 0 AND Killed = 0
    AND [Map] = 0 AND X = 2056 AND Y = 2048 AND Z = 0;
IF @@ROWCOUNT <> 1 THROW 51000, 'The ground pickup fixture player could not be reset.', 1;
DELETE dbo.GroundItemWriteAudit;
DELETE dbo.GroundItemPlayerAudit;
COMMIT TRANSACTION;
"@)
    return $newItemId
}

function Assert-SessionGroundItemLogs([string]$Directory, [int[]]$InsertedIds) {
    $lines = @(Get-LogContents $Directory | Where-Object { $_ -cmatch '^(normal|error) LOG_DB\([0-9]+,12,810[67],' })
    $expected = @($InsertedIds | ForEach-Object { "normal LOG_DB(2,12,8106,0,$_,60008,1,0,0)" })
    if (($lines -join "`n") -cne ($expected -join "`n")) {
        throw "DataSvrT ground pickup audit did not contain only the new-row group-2 writes. Observed '$($lines -join ', ')'."
    }
    'PASS DataSvrT logged each ground insertion and suppressed the small reason-12 stack increment audit'
}
