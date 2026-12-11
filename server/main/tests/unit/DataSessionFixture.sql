SET NOCOUNT ON;
SET XACT_ABORT ON;

BEGIN TRANSACTION;

-- LoadPlayer uses SELECT * and reads these columns by ordinal.
CREATE TABLE dbo.Player (
    UID int NOT NULL,
    PID int IDENTITY(1, 1) NOT NULL PRIMARY KEY,
    Admin tinyint NOT NULL DEFAULT 0,
    [Name] varchar(16) NOT NULL,
    Class tinyint NOT NULL,
    Specialty tinyint NOT NULL DEFAULT 0,
    [Level] tinyint NOT NULL DEFAULT 1,
    Contribute smallint NOT NULL DEFAULT 0,
    Exp bigint NOT NULL DEFAULT 0,
    GID int NOT NULL DEFAULT 0,
    GRole tinyint NOT NULL DEFAULT 0,
    Strength tinyint NOT NULL,
    Health tinyint NOT NULL,
    Intelligence tinyint NOT NULL,
    Wisdom tinyint NOT NULL,
    Dexterity tinyint NOT NULL,
    CurHP smallint NOT NULL,
    CurMP smallint NOT NULL,
    PUPoint smallint NOT NULL DEFAULT 0,
    SUPoint smallint NOT NULL DEFAULT 0,
    Killed tinyint NOT NULL DEFAULT 0,
    [Map] tinyint NOT NULL,
    X int NOT NULL,
    Y int NOT NULL,
    Z int NOT NULL,
    Face tinyint NOT NULL,
    Hair tinyint NOT NULL,
    RevivalId tinyint NOT NULL DEFAULT 0,
    Rage int NOT NULL DEFAULT 0
);

SET IDENTITY_INSERT dbo.Player ON;
INSERT dbo.Player (
    UID, PID, Admin, [Name], Class, Specialty, [Level], Contribute, Exp, GID, GRole,
    Strength, Health, Intelligence, Wisdom, Dexterity, CurHP, CurMP, PUPoint, SUPoint,
    Killed, [Map], X, Y, Z, Face, Hair, RevivalId, Rage
) VALUES
    (1234, 4321, 0, 'FixtureCharacter', 0, 0, 1, 0, 0, 0, 0,
     1, 1, 1, 1, 1, 10, 10, 0, 0,
     0, 0, 96, 128, 0, 0, 0, 0, 0),
    (2345, 5432, 0, 'FixtureRoster', 2, 0, 4, 0, 0, 0, 0,
     1, 1, 1, 1, 1, 10, 10, 0, 0,
     0, 0, 96, 128, 0, 0, 0, 0, 0),
    (3456, 7401, 0, 'AddFixture', 0, 0, 1, 0, 0, 0, 0,
     1, 1, 1, 1, 1, 10, 10, 0, 0,
     0, 0, 96, 128, 0, 0, 0, 0, 0);
SET IDENTITY_INSERT dbo.Player OFF;

CREATE TABLE dbo.ReservedName ([Name] varchar(16) NOT NULL PRIMARY KEY);
INSERT dbo.ReservedName ([Name]) VALUES ('ReservedProbe');

CREATE TABLE dbo.PlayerSaveAudit (PID int NOT NULL, [Map] tinyint NOT NULL, X int NOT NULL, Y int NOT NULL, Z int NOT NULL);
CREATE TABLE dbo.PlayerRosterAudit (
    AuditID int IDENTITY(1, 1) NOT NULL PRIMARY KEY,
    PID int NOT NULL,
    OldUID int NOT NULL,
    NewUID int NOT NULL
);

-- LoadPlayer uses SELECT * for item rows and reads these columns by ordinal.
CREATE TABLE dbo.Item (
    PID int NOT NULL,
    IID int NOT NULL PRIMARY KEY,
    [Index] int NOT NULL,
    Prefix tinyint NOT NULL,
    Info int NOT NULL,
    Num int NOT NULL,
    MaxEnd tinyint NOT NULL,
    CurEnd tinyint NOT NULL,
    SetGem tinyint NOT NULL,
    -- DB6 inserts through SetGem; unmentioned extension fields use neutral fixture defaults.
    XAttack tinyint NOT NULL DEFAULT 0,
    XMagic tinyint NOT NULL DEFAULT 0,
    XDefense tinyint NOT NULL DEFAULT 0,
    XHit tinyint NOT NULL DEFAULT 0,
    XDodge tinyint NOT NULL DEFAULT 0,
    Protect tinyint NOT NULL DEFAULT 0,
    Special tinyint NOT NULL DEFAULT 0,
    Scale tinyint NOT NULL DEFAULT 0
);
INSERT dbo.Item (
    PID, IID, [Index], Prefix, Info, Num, MaxEnd, CurEnd, SetGem,
    XAttack, XMagic, XDefense, XHit, XDodge, Protect, Special, Scale
) VALUES
    (0, 4660, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0),
    (4321, 4661, 40001, 0, 0, 1, 0, 0, 197, 0, 0, 0, 0, 0, 0, 0, 0),
    -- Account storage uses the UID in Item.PID and sets Info bit 0x10.
    (1234, 4662, 40004, 0, 16, 3, 41, 37, 193, 5, 6, 7, 8, 9, 10, 11, 12),
    (2345, 4663, 40001, 0, 16, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0),
    (4321, 4664, 40001, 0, 16, 5, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0),
    (1234, 4665, 40001, 0, 0, 6, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0),
    (4321, 4917, 40005, 0, 0, 120, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);

-- DelPlayer inserts these columns in their positional order.
CREATE TABLE dbo.PlayerDeleted (PID int NOT NULL, UID int NOT NULL, DeletedTime datetime2 NOT NULL);
CREATE TABLE dbo.Skill (PID int NOT NULL, [Index] int NOT NULL, [Level] int NOT NULL);
INSERT dbo.Skill (PID, [Index], [Level]) VALUES (4321, 7, 2);
CREATE TABLE dbo.Quest (PID int NOT NULL, Quest int NOT NULL, Flag int NOT NULL, [Clear] int NOT NULL);
INSERT dbo.Quest (PID, Quest, Flag, [Clear]) VALUES (4321, 32385, 90, 165), (5432, 32386, 12, 34);
CREATE TABLE dbo.MLM (
    PID int NOT NULL, Relation int NOT NULL, [Name] varchar(16) NOT NULL,
    RPID int NOT NULL, RUID int NOT NULL, Class int NOT NULL, [Level] int NOT NULL
);
CREATE TABLE dbo.MLMMsg (PID int NOT NULL PRIMARY KEY);
CREATE TABLE dbo.BuffRemain (PID int NOT NULL, [Type] int NOT NULL, Remain int NOT NULL);
CREATE TABLE dbo.GuildCastle (
    CID int NOT NULL, GID int NOT NULL, Tax int NOT NULL, TaxRate tinyint NOT NULL, GateLimit tinyint NOT NULL
);
CREATE TABLE dbo.GuildWar (GID1 int NOT NULL, GID2 int NOT NULL, PID int NOT NULL);
CREATE TABLE dbo.Mail (
    MID int IDENTITY(1, 1) NOT NULL PRIMARY KEY,
    Priority tinyint NOT NULL,
    [Type] tinyint NOT NULL,
    [Status] tinyint NOT NULL,
    SPID int NOT NULL,
    SName varchar(20) NOT NULL,
    RPID int NOT NULL,
    RName varchar(20) NOT NULL,
    TimetS int NOT NULL,
    TimetE int NOT NULL,
    IID int NOT NULL,
    Ver tinyint NOT NULL,
    [Index] smallint NOT NULL,
    Prefix tinyint NOT NULL,
    Num int NOT NULL,
    Pay int NOT NULL,
    Msg varbinary(512) NOT NULL
);
SET IDENTITY_INSERT dbo.Mail ON;
INSERT dbo.Mail (MID, Priority, [Type], [Status], SPID, SName, RPID, RName, TimetS, TimetE, IID, Ver, [Index], Prefix, Num, Pay, Msg)
VALUES
    (40, 0, 1, 0, 0, '', 0, '', 0, 0, 0, 0, 0, 0, 0, 0, 0x),
    (53, 3, 0, 1, 5432, 'FixtureRoster', 4321, 'FixtureCharacter', 123456789, 2147483647, 0, 17, 0, 0, 0, 0, 0x410042FF),
    (54, 3, 0, 0, 4321, 'FixtureCharacter', 5432, 'FixtureRoster', 123456789, 2147483647, 0, 17, 0, 0, 0, 0, 0xBB0054),
    (55, 3, 0, 2, 5432, 'FixtureRoster', 4321, 'FixtureCharacter', 123456789, 2147483647, 0, 17, 0, 0, 0, 0, 0xCC0055);
SET IDENTITY_INSERT dbo.Mail OFF;
-- A copied MID is ordinary audit data and must not acquire its own identity.
SELECT TOP (0) CONVERT(int, MID) AS MID, Priority, [Type], [Status], SPID, SName, RPID, RName, TimetS, TimetE,
       IID, Ver, [Index], Prefix, Num, Pay, Msg
INTO dbo.MailDeletionAudit FROM dbo.Mail;

CREATE TABLE dbo.Friend (
    PID int NOT NULL,
    FPID int NOT NULL,
    FName varchar(16) NOT NULL,
    PRIMARY KEY (PID, FPID)
);
INSERT dbo.Friend (PID, FPID, FName) VALUES
    (4321, 7311, 'OfflineFixture'),
    (4321, 5432, 'FixtureRoster'),
    (5432, 6001, 'OtherOwner'),
    (5432, 7311, 'OtherSameFriend');

CREATE TABLE dbo.PKBulletin (
    [Index] int NOT NULL PRIMARY KEY,
    NameGuild varchar(16) NOT NULL,
    NameCatch varchar(16) NOT NULL,
    NameAssassin varchar(16) NOT NULL
);
INSERT dbo.PKBulletin VALUES (12, 'Q', 'Dog', 'Z'), (37, 'GuildLong', 'CatchWide', 'ActorLong');

CREATE TABLE dbo.Teleport (
    PID int NOT NULL,
    LocName varchar(20) NOT NULL,
    [Map] tinyint NOT NULL,
    X int NOT NULL,
    Y int NOT NULL,
    Z int NOT NULL,
    PRIMARY KEY (PID, LocName)
);
INSERT dbo.Teleport (PID, LocName, [Map], X, Y, Z) VALUES
    (4321, 'FixtureZ', 0, 80, 64, 1),
    (4321, 'FixtureA', 0, 128, 192, 0),
    (5432, 'FixtureA', 1, 321, 654, 9),
    (5432, 'FixtureZ', 2, 987, 456, 7);

CREATE TABLE dbo.Shortcut (
    PID int NOT NULL PRIMARY KEY,
    [Keys] varbinary(40) NOT NULL
);
INSERT dbo.Shortcut (PID, [Keys]) VALUES
    (4321, 0x000102030405060708090A0B0C0D0E0F101112131415161718191A1B1C1D1E1F2021222324252627),
    (5432, 0x5A5A5A5A5A5A5A5A5A5A5A5A5A5A5A5A5A5A5A5A5A5A5A5A5A5A5A5A5A5A5A5A5A5A5A5A5A5A5A5A);

COMMIT TRANSACTION;
GO

CREATE TRIGGER dbo.AuditFixtureMailDeletion ON dbo.Mail AFTER DELETE AS
BEGIN
    SET NOCOUNT ON;
    INSERT dbo.MailDeletionAudit SELECT * FROM deleted;
END;
GO

CREATE TRIGGER dbo.AuditFixturePlayerUpdate ON dbo.Player AFTER UPDATE AS
BEGIN
    SET NOCOUNT ON;
    IF UPDATE([Level])
        INSERT dbo.PlayerSaveAudit (PID, [Map], X, Y, Z)
            SELECT PID, [Map], X, Y, Z FROM inserted WHERE PID = 4321;
    INSERT dbo.PlayerRosterAudit (PID, OldUID, NewUID)
        SELECT i.PID, d.UID, i.UID
        FROM inserted AS i JOIN deleted AS d ON i.PID = d.PID
        WHERE i.PID = 5432 AND i.UID <> d.UID;
END;
GO
