function Initialize-SessionWeaponLoad([string]$Database, [bool]$ManualEquipment = $false) {
    $currentHp = if ($ManualEquipment) { 132 } else { 10 }
    $currentMp = if ($ManualEquipment) { 149 } else { 10 }
    Invoke-SessionFixtureSql $Database @('-Q', @"
SET NOCOUNT ON;
SET IDENTITY_INSERT dbo.Player ON;
INSERT dbo.Player (UID, PID, [Name], Class, Specialty, [Level], Strength, Health, Intelligence, Wisdom, Dexterity,
    CurHP, CurMP, PUPoint, SUPoint, [Map], X, Y, Z, Face, Hair)
VALUES (9010, 8001, 'WeaponFixture', 0, 0, 1, 60, 1, 1, 1, 5, $currentHp, $currentMp, 0, 0, 0, 96, 128, 0, 4, 7),
       (9011, 8002, 'WeaponOther', 0, 0, 1, 60, 1, 1, 1, 5, 10, 10, 0, 0, 0, 96, 128, 0, 4, 7);
SET IDENTITY_INSERT dbo.Player OFF;
INSERT dbo.Item (PID, IID, [Index], Prefix, Info, Num, MaxEnd, CurEnd, SetGem, XAttack, XMagic, XDefense,
    XHit, XDodge, Protect, Special, Scale)
VALUES (8001, 5657, 60002, 0, 1, 1, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0),
       (8002, 5909, 60002, 0, 1, 1, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0),
       (8001, 5913, 60002, 0, 1, 1, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0);
CREATE TABLE dbo.WeaponLoadAudit (
    AuditID int IDENTITY(1,1) NOT NULL PRIMARY KEY,
    IID int NOT NULL,
    OldPID int NULL,
    NewPID int NULL,
    OldInfo int NULL,
    NewInfo int NULL,
    OtherFieldsChanged bit NOT NULL
);
"@)
    Invoke-SessionFixtureSql $Database @('-Q', @'
CREATE TRIGGER dbo.AuditFixtureWeaponLoad ON dbo.Item AFTER INSERT, UPDATE, DELETE AS
BEGIN
    SET NOCOUNT ON;
    INSERT dbo.WeaponLoadAudit (IID, OldPID, NewPID, OldInfo, NewInfo, OtherFieldsChanged)
    SELECT COALESCE(i.IID, d.IID), d.PID, i.PID, d.Info, i.Info,
        CASE WHEN EXISTS (
            SELECT i.[Index], i.Prefix, i.Num, i.MaxEnd, i.CurEnd, i.SetGem, i.XAttack, i.XMagic,
                i.XDefense, i.XHit, i.XDodge, i.Protect, i.Special, i.Scale
            EXCEPT
            SELECT d.[Index], d.Prefix, d.Num, d.MaxEnd, d.CurEnd, d.SetGem, d.XAttack, d.XMagic,
                d.XDefense, d.XHit, d.XDodge, d.Protect, d.Special, d.Scale
        ) THEN 1 ELSE 0 END
    FROM inserted AS i FULL JOIN deleted AS d ON i.IID = d.IID
    WHERE COALESCE(i.IID, d.IID) IN (5657, 5909, 5913);
END;
'@)
}

function Initialize-SessionWeaponAuth([string]$Database) {
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
INSERT dbo.Login (UID, ID, PWD, Birth, [Type], ExpTime)
VALUES (9010, 'weaponacct', 0xFE1FFCB01F79, '19800101', 8, 0);
'@)
}

function Assert-SessionWeaponLoad([string]$Database, [string]$Label, [bool]$ManualEquipment = $false) {
    $rows = @(Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SELECT PID, IID, [Index], Prefix, Info, Num, MaxEnd, CurEnd, SetGem, XAttack, XMagic, XDefense,
    XHit, XDodge, Protect, Special, Scale
FROM dbo.Item WHERE IID IN (5657, 5909, 5913) OR PID IN (8001, 8002) ORDER BY IID;
SELECT IID, OldPID, NewPID, OldInfo, NewInfo, OtherFieldsChanged FROM dbo.WeaponLoadAudit ORDER BY AuditID;
'@))
    $expected = @(
        '8001|5657|60002|0|1|1|100|100|0|0|0|0|0|0|0|0|0'
        '8002|5909|60002|0|1|1|100|100|0|0|0|0|0|0|0|0|0'
        '8001|5913|60002|0|0|1|100|100|0|0|0|0|0|0|0|0|0'
        '5913|8001|8001|1|0|0'
        if ($ManualEquipment) {
            '5657|8001|8001|1|0|0'
            '5913|8001|8001|0|1|0'
            '5913|8001|8001|1|0|0'
            '5657|8001|8001|0|1|0'
        }
    )
    if (($rows -join "`n") -cne ($expected -join "`n")) {
        throw "$Label DataSvrT did not produce the expected sword rows and ordered wear transitions. Observed '$($rows -join ', ')'."
    }
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SET XACT_ABORT ON;
BEGIN TRANSACTION;
UPDATE dbo.Item SET Info = 1 WHERE IID = 5913 AND PID = 8001 AND [Index] = 60002 AND Info = 0;
IF @@ROWCOUNT <> 1 THROW 51000, 'The duplicate fixture weapon could not be reset.', 1;
DELETE dbo.WeaponLoadAudit;
COMMIT TRANSACTION;
'@)
    if ($ManualEquipment) {
        "PASS $Label DataSvrT persisted the load correction and all four manual wear transitions in order"
    } else {
        "PASS $Label DataSvrT cleared only the duplicate weapon's wear flag and retained both owners' sword rows"
    }
}
