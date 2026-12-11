function Initialize-SessionNpcMerchant([string]$Database) {
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SET IDENTITY_INSERT dbo.Player ON;
INSERT dbo.Player (UID, PID, [Name], Class, Specialty, [Level], Strength, Health, Intelligence, Wisdom, Dexterity,
    CurHP, CurMP, PUPoint, SUPoint, [Map], X, Y, Z, Face, Hair)
VALUES (9031, 8112, 'ShopFixture', 0, 0, 2, 60, 1, 1, 1, 5, 149, 157, 0, 0, 0, 5120, 5120, 0, 0, 0),
       (9032, 8113, 'ShopOther', 0, 0, 2, 60, 1, 1, 1, 5, 149, 157, 0, 0, 0, 5120, 5120, 0, 0, 0);
SET IDENTITY_INSERT dbo.Player OFF;
INSERT dbo.Item (PID, IID, [Index], Prefix, Info, Num, MaxEnd, CurEnd, SetGem, XAttack, XMagic, XDefense,
    XHit, XDodge, Protect, Special, Scale)
VALUES (8112, 5420, 31, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0),
       (8113, 5421, 31, 0, 0, 91, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0),
       (8113, 5422, 60014, 0, 0, 5, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
CREATE TABLE dbo.NpcMerchantPlayerAudit (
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
CREATE TABLE dbo.NpcMerchantWriteAudit (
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
CREATE TRIGGER dbo.AuditFixtureNpcMerchantPlayer ON dbo.Player AFTER UPDATE AS
BEGIN
    SET NOCOUNT ON;
    IF NOT UPDATE([Level]) RETURN;
    INSERT dbo.NpcMerchantPlayerAudit
        (PID, OldHP, NewHP, OldMP, NewMP, OldExperience, NewExperience, [Level], [Map], X, Y, Z)
    SELECT i.PID, d.CurHP, i.CurHP, d.CurMP, i.CurMP, d.Exp, i.Exp, i.[Level], i.[Map], i.X, i.Y, i.Z
    FROM inserted AS i JOIN deleted AS d ON i.PID = d.PID
    WHERE i.PID IN (8112, 8113);
END;
'@)
    Invoke-SessionFixtureSql $Database @('-Q', @'
CREATE TRIGGER dbo.AuditFixtureNpcMerchantWrites ON dbo.Item AFTER INSERT, UPDATE, DELETE AS
BEGIN
    SET NOCOUNT ON;
    INSERT dbo.NpcMerchantWriteAudit (IID, OldPID, NewPID, [Index], OldNum, NewNum, OtherFieldsChanged)
    SELECT COALESCE(i.IID, d.IID), d.PID, i.PID, COALESCE(i.[Index], d.[Index]), d.Num, i.Num,
        CASE WHEN i.IID IS NOT NULL AND d.IID IS NOT NULL AND EXISTS (
            SELECT i.[Index], i.Prefix, i.Info, i.MaxEnd, i.CurEnd, i.SetGem, i.XAttack, i.XMagic,
                i.XDefense, i.XHit, i.XDodge, i.Protect, i.Special, i.Scale
            EXCEPT
            SELECT d.[Index], d.Prefix, d.Info, d.MaxEnd, d.CurEnd, d.SetGem, d.XAttack, d.XMagic,
                d.XDefense, d.XHit, d.XDodge, d.Protect, d.Special, d.Scale
        ) THEN 1 ELSE 0 END
    FROM inserted AS i FULL JOIN deleted AS d ON i.IID = d.IID
    WHERE i.PID IN (8112, 8113) OR d.PID IN (8112, 8113);
END;
'@)
}

function Initialize-SessionNpcMerchantAuth([string]$Database) {
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
INSERT dbo.Login (UID, ID, PWD, Birth, [Type], ExpTime)
VALUES (9031, 'shopacct', 0xFE1FFCB01F79, '19800101', 8, 0);
'@)
}

function Assert-SessionNpcMerchant([string]$Database, [string]$Label, [string[]]$Baseline) {
    $rows = @(Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SELECT PID, UID, [Level], Exp, CurHP, CurMP, PUPoint, SUPoint, Killed, Rage, [Map], X, Y, Z
FROM dbo.Player WHERE PID IN (8112, 8113) ORDER BY PID;
SELECT PID, IID, [Index], Prefix, Info, Num, MaxEnd, CurEnd, SetGem, XAttack, XMagic, XDefense,
    XHit, XDodge, Protect, Special, Scale
FROM dbo.Item WHERE PID IN (8112, 8113) ORDER BY PID, [Index];
SELECT PID, [Index], [Level] FROM dbo.Skill WHERE PID IN (8112, 8113) ORDER BY PID, [Index];
SELECT PID, OldHP, NewHP, OldMP, NewMP, OldExperience, NewExperience, [Level], [Map], X, Y, Z
FROM dbo.NpcMerchantPlayerAudit ORDER BY AuditID;
SELECT IID, ISNULL(OldPID, -1), ISNULL(NewPID, -1), [Index], ISNULL(OldNum, -1), ISNULL(NewNum, -1), OtherFieldsChanged
FROM dbo.NpcMerchantWriteAudit ORDER BY [Index], AuditID;
'@))
    [int]$newItemId = 0
    $baselineItemIds = @($Baseline | Where-Object { $_.StartsWith('Item|') } |
        ForEach-Object { [int](($_ -split '\|')[2]) })
    $highestBaselineId = ($baselineItemIds | Measure-Object -Maximum).Maximum
    if ($rows.Count -ne 11 -or ![int]::TryParse(($rows[3] -split '\|')[1], [ref]$newItemId) -or
            $newItemId -le $highestBaselineId) {
        throw "$Label merchant did not allocate exactly one merchandise IID above the catalog baseline. Observed '$($rows -join ', ')'."
    }
    $expected = @(
        '8112|9031|2|0|149|157|0|0|0|0|0|5120|5120|0'
        '8113|9032|2|0|149|157|0|0|0|0|0|5120|5120|0'
        '8112|5420|31|0|0|75|0|0|0|0|0|0|0|0|0|0|0'
        "8112|$newItemId|60014|0|0|1|0|0|0|0|0|0|0|0|0|0|0"
        '8113|5421|31|0|0|91|0|0|0|0|0|0|0|0|0|0|0'
        '8113|5422|60014|0|0|5|0|0|0|0|0|0|0|0|0|0|0'
        '8112|149|149|157|157|0|0|2|0|5120|5120|0'
        '5420|8112|8112|31|100|67|0'
        '5420|8112|8112|31|67|75|0'
        "$newItemId|-1|8112|60014|-1|3|0"
        "$newItemId|8112|8112|60014|3|1|0"
    )
    if (($rows -join "`n") -cne ($expected -join "`n")) {
        throw "$Label merchant did not persist the exact purchase, partial sale, wallet writes and owned save with the foreign rows preserved. Observed '$($rows -join ', ')'."
    }
    Invoke-SessionFixtureSql $Database @('-Q', @"
SET NOCOUNT ON;
SET XACT_ABORT ON;
BEGIN TRANSACTION;
DELETE dbo.Item WHERE PID = 8112 AND IID = $newItemId AND [Index] = 60014 AND Prefix = 0 AND Info = 0 AND Num = 1;
IF @@ROWCOUNT <> 1 THROW 51000, 'The purchased fixture merchandise could not be removed.', 1;
UPDATE dbo.Item SET Num = 100 WHERE PID = 8112 AND IID = 5420 AND [Index] = 31 AND Num = 75;
IF @@ROWCOUNT <> 1 THROW 51000, 'The merchant fixture wallet could not be reset.', 1;
DELETE dbo.NpcMerchantWriteAudit;
DELETE dbo.NpcMerchantPlayerAudit;
COMMIT TRANSACTION;
"@)
    return $newItemId
}

function Assert-SessionNpcMerchantLogs([string]$Directory, [int[]]$InsertedIds) {
    $lines = @(Get-LogContents $Directory | Where-Object { $_ -cmatch '^(normal|error) LOG_DB\([0-9]+,(7|8),811[23],' })
    $expected = @($InsertedIds | ForEach-Object {
        "normal LOG_DB(2,7,8112,0,$_,60014,3,0,0)"
        'normal LOG_DB(4,7,8112,0,5420,31,-33,0,0)'
        "normal LOG_DB(4,8,8112,0,$_,60014,-2,0,0)"
        'normal LOG_DB(4,8,8112,0,5420,31,8,0,0)'
    })
    if ((($lines | Sort-Object) -join "`n") -cne (($expected | Sort-Object) -join "`n")) {
        throw "DataSvrT merchant audits did not contain exactly the purchase and sale writes. Observed '$($lines -join ', ')'."
    }
    'PASS DataSvrT logged the exact merchandise insertion, sale decrement and both wallet changes'
}

function Assert-SessionNpcMerchantSqlLogs([string]$Database, [int[]]$InsertedIds) {
    $rows = @(Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SELECT MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4
FROM dbo.Log WHERE ID1 IN (8112,8113) AND LogType IN (7,8);
'@))
    $expected = @($InsertedIds | ForEach-Object {
        "2|7|8112|0|$_|60014|3|0|0"
        '4|7|8112|0|5420|31|-33|0|0'
        "4|8|8112|0|$_|60014|-2|0|0"
        '4|8|8112|0|5420|31|8|0|0'
    })
    if ((($rows | Sort-Object) -join "`n") -cne (($expected | Sort-Object) -join "`n")) {
        throw "DataSvrT SQL Log rows did not match the exact merchant insertion, sale and wallet audits. Observed '$($rows -join ', ')'."
    }
    'PASS DataSvrT SQL Log persisted all nine exact fields for every NPC merchant audit'
}
