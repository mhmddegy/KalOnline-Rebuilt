function Initialize-SessionMonsterMoney([string]$Database) {
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SET IDENTITY_INSERT dbo.Player ON;
INSERT dbo.Player (UID, PID, [Name], Class, Specialty, [Level], Strength, Health, Intelligence, Wisdom, Dexterity,
    CurHP, CurMP, PUPoint, SUPoint, [Map], X, Y, Z, Face, Hair)
VALUES (9027, 8108, 'MoneyFixture', 0, 0, 2, 60, 1, 1, 1, 5, 149, 157, 0, 0, 0, 3080, 3072, 0, 4, 7),
       (9028, 8109, 'MoneyOther', 0, 0, 2, 60, 1, 1, 1, 5, 149, 157, 0, 0, 0, 3080, 3072, 0, 4, 7);
SET IDENTITY_INSERT dbo.Player OFF;
INSERT dbo.Item (PID, IID, [Index], Prefix, Info, Num, MaxEnd, CurEnd, SetGem, XAttack, XMagic, XDefense,
    XHit, XDodge, Protect, Special, Scale)
VALUES (8108, 5409, 60011, 0, 1, 1, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0),
       (8109, 5410, 60011, 0, 1, 1, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0),
       (8109, 5411, 31, 0, 0, 91, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
CREATE TABLE dbo.MonsterMoneyPlayerAudit (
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
CREATE TABLE dbo.MonsterMoneyWriteAudit (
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
CREATE TRIGGER dbo.AuditFixtureMonsterMoneyPlayer ON dbo.Player AFTER UPDATE AS
BEGIN
    SET NOCOUNT ON;
    IF NOT UPDATE([Level]) RETURN;
    INSERT dbo.MonsterMoneyPlayerAudit (PID, OldExperience, NewExperience, [Level], CurHP, CurMP, [Map], X, Y, Z)
    SELECT i.PID, d.Exp, i.Exp, i.[Level], i.CurHP, i.CurMP, i.[Map], i.X, i.Y, i.Z
    FROM inserted AS i JOIN deleted AS d ON i.PID = d.PID
    WHERE i.PID IN (8108, 8109);
END;
'@)
    Invoke-SessionFixtureSql $Database @('-Q', @'
CREATE TRIGGER dbo.AuditFixtureMonsterMoneyWrites ON dbo.Item AFTER INSERT, UPDATE, DELETE AS
BEGIN
    SET NOCOUNT ON;
    INSERT dbo.MonsterMoneyWriteAudit (IID, OldPID, NewPID, [Index], OldNum, NewNum, OtherFieldsChanged)
    SELECT COALESCE(i.IID, d.IID), d.PID, i.PID, COALESCE(i.[Index], d.[Index]), d.Num, i.Num,
        CASE WHEN i.IID IS NOT NULL AND d.IID IS NOT NULL AND EXISTS (
            SELECT i.[Index], i.Prefix, i.Info, i.MaxEnd, i.CurEnd, i.SetGem, i.XAttack, i.XMagic,
                i.XDefense, i.XHit, i.XDodge, i.Protect, i.Special, i.Scale
            EXCEPT
            SELECT d.[Index], d.Prefix, d.Info, d.MaxEnd, d.CurEnd, d.SetGem, d.XAttack, d.XMagic,
                d.XDefense, d.XHit, d.XDodge, d.Protect, d.Special, d.Scale
        ) THEN 1 ELSE 0 END
    FROM inserted AS i FULL JOIN deleted AS d ON i.IID = d.IID
    WHERE i.PID IN (8108, 8109) OR d.PID IN (8108, 8109);
END;
'@)
}

function Initialize-SessionMonsterMoneyAuth([string]$Database) {
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
INSERT dbo.Login (UID, ID, PWD, Birth, [Type], ExpTime)
VALUES (9027, 'moneyacct', 0xFE1FFCB01F79, '19800101', 8, 0);
'@)
}

function Assert-SessionMonsterMoney([string]$Database, [string]$Label, [string[]]$Baseline) {
    $rows = @(Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SELECT PID, UID, [Level], Exp, CurHP, CurMP, PUPoint, SUPoint, Killed, [Map], X, Y, Z
FROM dbo.Player WHERE PID IN (8108, 8109) ORDER BY PID;
SELECT PID, IID, [Index], Prefix, Info, Num, MaxEnd, CurEnd, SetGem, XAttack, XMagic, XDefense,
    XHit, XDodge, Protect, Special, Scale
FROM dbo.Item WHERE PID IN (8108, 8109) ORDER BY PID, [Index];
SELECT PID, [Index], [Level] FROM dbo.Skill WHERE PID IN (8108, 8109) ORDER BY PID, [Index];
SELECT PID, OldExperience, NewExperience, [Level], CurHP, CurMP, [Map], X, Y, Z
FROM dbo.MonsterMoneyPlayerAudit ORDER BY AuditID;
SELECT IID, ISNULL(OldPID, -1), ISNULL(NewPID, -1), [Index], ISNULL(OldNum, -1), ISNULL(NewNum, -1), OtherFieldsChanged
FROM dbo.MonsterMoneyWriteAudit ORDER BY AuditID;
'@))
    [int]$newItemId = 0
    $baselineItemIds = @($Baseline | Where-Object { $_.StartsWith('Item|') } |
        ForEach-Object { [int](($_ -split '\|')[2]) })
    $highestBaselineId = ($baselineItemIds | Measure-Object -Maximum).Maximum
    if ($rows.Count -ne 9 -or ![int]::TryParse(($rows[2] -split '\|')[1], [ref]$newItemId) -or
            $newItemId -le $highestBaselineId) {
        throw "$Label monster Money pickup did not allocate one new wallet IID above the catalog baseline. Observed '$($rows -join ', ')'."
    }
    $expected = @(
        '8108|9027|2|12|149|157|0|0|0|0|3080|3072|0'
        '8109|9028|2|0|149|157|0|0|0|0|3080|3072|0'
        "8108|$newItemId|31|0|0|74|0|0|0|0|0|0|0|0|0|0|0"
        '8108|5409|60011|0|1|1|100|100|0|0|0|0|0|0|0|0|0'
        '8109|5411|31|0|0|91|0|0|0|0|0|0|0|0|0|0|0'
        '8109|5410|60011|0|1|1|100|100|0|0|0|0|0|0|0|0|0'
        '8108|0|12|2|149|157|0|3080|3072|0'
        "$newItemId|-1|8108|31|-1|37|0"
        "$newItemId|8108|8108|31|37|74|0"
    )
    if (($rows -join "`n") -cne ($expected -join "`n")) {
        throw "$Label monster Money pickup did not persist the exact wallet insertion, increment, and owned save with the foreign owner preserved. Observed '$($rows -join ', ')'."
    }
    Invoke-SessionFixtureSql $Database @('-Q', @"
SET NOCOUNT ON;
SET XACT_ABORT ON;
BEGIN TRANSACTION;
DELETE dbo.Item WHERE PID = 8108 AND IID = $newItemId AND [Index] = 31 AND Prefix = 0 AND Info = 0 AND Num = 74;
IF @@ROWCOUNT <> 1 THROW 51000, 'The picked-up fixture wallet could not be removed.', 1;
UPDATE dbo.Player SET Exp = 0 WHERE PID = 8108 AND UID = 9027 AND [Level] = 2 AND Exp = 12
    AND CurHP = 149 AND CurMP = 157 AND PUPoint = 0 AND SUPoint = 0 AND Killed = 0
    AND [Map] = 0 AND X = 3080 AND Y = 3072 AND Z = 0;
IF @@ROWCOUNT <> 1 THROW 51000, 'The monster Money fixture player could not be reset.', 1;
DELETE dbo.MonsterMoneyWriteAudit;
DELETE dbo.MonsterMoneyPlayerAudit;
COMMIT TRANSACTION;
"@)
    return $newItemId
}

function Assert-SessionMonsterMoneyLogs([string]$Directory, [int[]]$InsertedIds) {
    $lines = @(Get-LogContents $Directory | Where-Object { $_ -cmatch '^(normal|error) LOG_DB\([0-9]+,12,810[89],' })
    $expected = @($InsertedIds | ForEach-Object { "normal LOG_DB(2,12,8108,0,$_,31,37,0,0)" })
    if (($lines -join "`n") -cne ($expected -join "`n")) {
        throw "DataSvrT monster Money audit did not contain only the first-wallet group-2 writes. Observed '$($lines -join ', ')'."
    }
    'PASS DataSvrT logged each first-wallet insertion and suppressed the small reason-12 Money credit audit'
}
