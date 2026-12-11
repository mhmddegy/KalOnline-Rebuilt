function Initialize-SessionArmor([string]$Database) {
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SET IDENTITY_INSERT dbo.Player ON;
INSERT dbo.Player (UID, PID, [Name], Class, Specialty, [Level], Strength, Health, Intelligence, Wisdom, Dexterity,
    CurHP, CurMP, PUPoint, SUPoint, [Map], X, Y, Z, Face, Hair)
VALUES (9038, 8119, 'ArmorFixture', 0, 0, 2, 60, 1, 1, 1, 5, 149, 157, 0, 0, 0, 3072, 7168, 0, 0, 0),
       (9039, 8120, 'ArmorOther', 0, 0, 2, 60, 1, 1, 1, 5, 149, 157, 0, 0, 0, 3072, 7168, 0, 0, 0);
SET IDENTITY_INSERT dbo.Player OFF;
INSERT dbo.Item (PID, IID, [Index], Prefix, Info, Num, MaxEnd, CurEnd, SetGem, XAttack, XMagic, XDefense,
    XHit, XDodge, Protect, Special, Scale)
VALUES (8119, 5442, 60022, 0, 0, 1, 4, 3, 197, 0, 0, 0, 0, 0, 0, 7, 8),
       (8120, 5443, 60022, 0, 136, 1, 13, 12, 145, 1, 2, 3, 4, 1, 6, 7, 8),
       (8119, 5444, 60002, 0, 1, 1, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0);
CREATE TABLE dbo.ArmorPlayerAudit (
    AuditID int IDENTITY(1,1) NOT NULL PRIMARY KEY,
    PID int, OldHP smallint, NewHP smallint, OldMP smallint, NewMP smallint,
    OldExp bigint, NewExp bigint, [Level] tinyint, [Map] tinyint, X int, Y int, Z int
);
CREATE TABLE dbo.ArmorItemAudit (
    AuditID int IDENTITY(1,1) NOT NULL PRIMARY KEY,
    IID int, OldInfo int, NewInfo int, OtherFieldsChanged bit
);
'@)
    Invoke-SessionFixtureSql $Database @('-Q', @'
CREATE TRIGGER dbo.AuditFixtureArmorPlayer ON dbo.Player AFTER UPDATE AS
BEGIN
    SET NOCOUNT ON;
    IF NOT UPDATE([Level]) RETURN;
    INSERT dbo.ArmorPlayerAudit (PID, OldHP, NewHP, OldMP, NewMP, OldExp, NewExp, [Level], [Map], X, Y, Z)
    SELECT i.PID, d.CurHP, i.CurHP, d.CurMP, i.CurMP, d.Exp, i.Exp, i.[Level], i.[Map], i.X, i.Y, i.Z
    FROM inserted i JOIN deleted d ON i.PID=d.PID WHERE i.PID IN (8119,8120);
END;
'@)
    Invoke-SessionFixtureSql $Database @('-Q', @'
CREATE TRIGGER dbo.AuditFixtureArmorItem ON dbo.Item AFTER INSERT, UPDATE, DELETE AS
BEGIN
    SET NOCOUNT ON;
    INSERT dbo.ArmorItemAudit (IID, OldInfo, NewInfo, OtherFieldsChanged)
    SELECT COALESCE(i.IID,d.IID), d.Info, i.Info,
        CASE WHEN i.IID IS NULL OR d.IID IS NULL OR EXISTS (
            SELECT i.PID,i.[Index],i.Prefix,i.Num,i.MaxEnd,i.CurEnd,i.SetGem,i.XAttack,i.XMagic,
                i.XDefense,i.XHit,i.XDodge,i.Protect,i.Special,i.Scale
            EXCEPT
            SELECT d.PID,d.[Index],d.Prefix,d.Num,d.MaxEnd,d.CurEnd,d.SetGem,d.XAttack,d.XMagic,
                d.XDefense,d.XHit,d.XDodge,d.Protect,d.Special,d.Scale
        ) THEN 1 ELSE 0 END
    FROM inserted i FULL JOIN deleted d ON i.IID=d.IID
    WHERE i.IID IN (5442,5443,5444) OR d.IID IN (5442,5443,5444);
END;
'@)
}

function Initialize-SessionArmorAuth([string]$Database) {
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
INSERT dbo.Login (UID, ID, PWD, Birth, [Type], ExpTime)
VALUES (9038, 'armoracct', 0xFE1FFCB01F79, '19800101', 8, 0);
'@)
}

function Assert-SessionArmor([string]$Database, [string]$Label) {
    $rows = @(Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SELECT PID, UID, [Level], Exp, CurHP, CurMP, PUPoint, SUPoint, Killed, Rage, [Map], X, Y, Z
FROM dbo.Player WHERE PID IN (8119,8120) ORDER BY PID;
SELECT PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale
FROM dbo.Item WHERE IID IN (5442,5443,5444) ORDER BY IID;
SELECT PID,[Index],[Level] FROM dbo.Skill WHERE PID IN (8119,8120) ORDER BY PID,[Index];
SELECT PID,OldHP,NewHP,OldMP,NewMP,OldExp,NewExp,[Level],[Map],X,Y,Z FROM dbo.ArmorPlayerAudit ORDER BY AuditID;
SELECT IID,OldInfo,NewInfo,OtherFieldsChanged FROM dbo.ArmorItemAudit ORDER BY AuditID;
'@))
    $expected = @(
        '8119|9038|2|0|80|157|0|0|0|0|0|3072|7168|0'
        '8120|9039|2|0|149|157|0|0|0|0|0|3072|7168|0'
        '8119|5442|60022|0|0|1|4|3|197|0|0|0|0|0|0|7|8'
        '8120|5443|60022|0|136|1|13|12|145|1|2|3|4|1|6|7|8'
        '8119|5444|60002|0|1|1|100|100|0|0|0|0|0|0|0|0|0'
        '8119|149|80|157|157|0|0|2|0|3072|7168|0'
        '8119|80|80|157|157|0|0|2|0|3072|7168|0'
        '5442|0|1|0'
        '5442|1|0|0'
        '5442|0|1|0'
        '5442|1|0|0'
    )
    if (($rows -join "`n") -cne ($expected -join "`n")) {
        throw "$Label armor did not preserve exact wear transitions, metadata, two HP80 saves and the foreign owner. Observed '$($rows -join ', ')'."
    }
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SET XACT_ABORT ON;
BEGIN TRANSACTION;
UPDATE dbo.Player SET CurHP=149 WHERE PID=8119 AND UID=9038 AND CurHP=80 AND CurMP=157;
IF @@ROWCOUNT <> 1 THROW 51000, 'The armor fixture could not restore its owned HP.', 1;
DELETE dbo.ArmorPlayerAudit;
DELETE dbo.ArmorItemAudit;
COMMIT TRANSACTION;
'@)
    "PASS $Label DataSvrT persisted armor wear, full metadata, damage HP80 and reload with the foreign owner preserved"
}
