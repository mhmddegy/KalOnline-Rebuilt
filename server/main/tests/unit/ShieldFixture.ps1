function Initialize-SessionShieldTwoHand([string]$Database) {
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SET IDENTITY_INSERT dbo.Player ON;
INSERT dbo.Player (UID, PID, [Name], Class, Specialty, [Level], Strength, Health, Intelligence, Wisdom, Dexterity,
    CurHP, CurMP, PUPoint, SUPoint, [Map], X, Y, Z, Face, Hair)
VALUES (9040, 8121, 'ShieldFixture', 0, 0, 2, 60, 1, 1, 1, 5, 149, 157, 0, 0, 0, 8192, 7168, 0, 0, 0),
       (9041, 8122, 'ShieldOther', 0, 0, 2, 60, 1, 1, 1, 5, 149, 157, 0, 0, 0, 8192, 7168, 0, 0, 0);
SET IDENTITY_INSERT dbo.Player OFF;
INSERT dbo.Item (PID, IID, [Index], Prefix, Info, Num, MaxEnd, CurEnd, SetGem, XAttack, XMagic, XDefense,
    XHit, XDodge, Protect, Special, Scale)
VALUES (8121, 5445, 60035, 0, 0, 1, 4, 3, 197, 0, 0, 0, 0, 0, 0, 7, 8),
       (8122, 5449, 60035, 0, 136, 1, 13, 12, 145, 1, 2, 3, 4, 1, 6, 7, 8),
       (8121, 5447, 60002, 0, 1, 1, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0),
       (8121, 5448, 60036, 0, 0, 1, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0);
CREATE TABLE dbo.ShieldTwoHandPlayerAudit (
    AuditID int IDENTITY(1,1) NOT NULL PRIMARY KEY,
    PID int, OldHP smallint, NewHP smallint, OldMP smallint, NewMP smallint,
    OldExp bigint, NewExp bigint, [Level] tinyint, [Map] tinyint, X int, Y int, Z int
);
CREATE TABLE dbo.ShieldTwoHandItemAudit (
    AuditID int IDENTITY(1,1) NOT NULL PRIMARY KEY,
    IID int, OldInfo int, NewInfo int, OtherFieldsChanged bit
);
'@)
    Invoke-SessionFixtureSql $Database @('-Q', @'
CREATE TRIGGER dbo.AuditFixtureShieldTwoHandPlayer ON dbo.Player AFTER UPDATE AS
BEGIN
    SET NOCOUNT ON;
    IF NOT UPDATE([Level]) RETURN;
    INSERT dbo.ShieldTwoHandPlayerAudit (PID, OldHP, NewHP, OldMP, NewMP, OldExp, NewExp, [Level], [Map], X, Y, Z)
    SELECT i.PID, d.CurHP, i.CurHP, d.CurMP, i.CurMP, d.Exp, i.Exp, i.[Level], i.[Map], i.X, i.Y, i.Z
    FROM inserted i JOIN deleted d ON i.PID=d.PID WHERE i.PID IN (8121,8122);
END;
'@)
    Invoke-SessionFixtureSql $Database @('-Q', @'
CREATE TRIGGER dbo.AuditFixtureShieldTwoHandItem ON dbo.Item AFTER INSERT, UPDATE, DELETE AS
BEGIN
    SET NOCOUNT ON;
    INSERT dbo.ShieldTwoHandItemAudit (IID, OldInfo, NewInfo, OtherFieldsChanged)
    SELECT COALESCE(i.IID,d.IID), d.Info, i.Info,
        CASE WHEN i.IID IS NULL OR d.IID IS NULL OR EXISTS (
            SELECT i.PID,i.[Index],i.Prefix,i.Num,i.MaxEnd,i.CurEnd,i.SetGem,i.XAttack,i.XMagic,
                i.XDefense,i.XHit,i.XDodge,i.Protect,i.Special,i.Scale
            EXCEPT
            SELECT d.PID,d.[Index],d.Prefix,d.Num,d.MaxEnd,d.CurEnd,d.SetGem,d.XAttack,d.XMagic,
                d.XDefense,d.XHit,d.XDodge,d.Protect,d.Special,d.Scale
        ) THEN 1 ELSE 0 END
    FROM inserted i FULL JOIN deleted d ON i.IID=d.IID
    WHERE i.IID IN (5445,5447,5448,5449) OR d.IID IN (5445,5447,5448,5449);
END;
'@)
}

function Initialize-SessionShieldTwoHandAuth([string]$Database) {
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
INSERT dbo.Login (UID, ID, PWD, Birth, [Type], ExpTime)
VALUES (9040, 'shieldacct', 0xFE1FFCB01F79, '19800101', 8, 0);
'@)
}

function Assert-SessionShieldTwoHand([string]$Database, [string]$Label) {
    $rows = @(Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SELECT PID, UID, [Level], Exp, CurHP, CurMP, PUPoint, SUPoint, Killed, Rage, [Map], X, Y, Z
FROM dbo.Player WHERE PID IN (8121,8122) ORDER BY PID;
SELECT PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale
FROM dbo.Item WHERE IID IN (5445,5447,5448,5449) ORDER BY IID;
SELECT PID,[Index],[Level] FROM dbo.Skill WHERE PID IN (8121,8122) ORDER BY PID,[Index];
SELECT PID,OldHP,NewHP,OldMP,NewMP,OldExp,NewExp,[Level],[Map],X,Y,Z FROM dbo.ShieldTwoHandPlayerAudit ORDER BY AuditID;
SELECT IID,OldInfo,NewInfo,OtherFieldsChanged FROM dbo.ShieldTwoHandItemAudit ORDER BY IID,AuditID;
'@))
    $expected = @(
        '8121|9040|2|0|80|157|0|0|0|0|0|8192|7168|0'
        '8122|9041|2|0|149|157|0|0|0|0|0|8192|7168|0'
        '8121|5445|60035|0|0|1|4|3|197|0|0|0|0|0|0|7|8'
        '8121|5447|60002|0|1|1|100|100|0|0|0|0|0|0|0|0|0'
        '8121|5448|60036|0|0|1|100|100|0|0|0|0|0|0|0|0|0'
        '8122|5449|60035|0|136|1|13|12|145|1|2|3|4|1|6|7|8'
        '8121|149|80|157|157|0|0|2|0|8192|7168|0'
        '8121|80|80|157|157|0|0|2|0|8192|7168|0'
        '5445|0|1|0'
        '5445|1|0|0'
        '5445|0|1|0'
        '5445|1|0|0'
        '5445|0|1|0'
        '5445|1|0|0'
        '5447|1|0|0'
        '5447|0|1|0'
        '5448|0|1|0'
        '5448|1|0|0'
    )
    if (($rows -join "`n") -cne ($expected -join "`n")) {
        throw "$Label shield did not preserve exact wear transitions, metadata, two HP80 saves and the foreign owner. Observed '$($rows -join ', ')'."
    }
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SET XACT_ABORT ON;
BEGIN TRANSACTION;
UPDATE dbo.Player SET CurHP=149 WHERE PID=8121 AND UID=9040 AND CurHP=80 AND CurMP=157;
IF @@ROWCOUNT <> 1 THROW 51000, 'The shield fixture could not restore its owned HP.', 1;
DELETE dbo.ShieldTwoHandPlayerAudit;
DELETE dbo.ShieldTwoHandItemAudit;
COMMIT TRANSACTION;
'@)
    "PASS $Label DataSvrT persisted shield wear, full metadata, damage HP80 and reload with the foreign owner preserved"
}
