SET NOCOUNT ON;
SET XACT_ABORT ON;

CREATE TABLE dbo.Login (
    UID int NOT NULL PRIMARY KEY,
    ID varchar(12) NOT NULL UNIQUE,
    PWD varbinary(16) NOT NULL,
    Birth datetime NOT NULL,
    [Type] tinyint NOT NULL,
    ExpTime int NOT NULL
);

-- Both disposable accounts use the sibling fixture's encoded "secret" test password.
INSERT dbo.Login (UID, ID, PWD, Birth, [Type], ExpTime) VALUES
    (1234, 'fixtureacct', 0xFE1FFCB01F79, '19800101', 8, 0),
    (2345, 'rosteracct', 0xFE1FFCB01F79, '19800101', 8, 0);

CREATE TABLE dbo.Log (
    LoggedAt datetime NOT NULL,
    MainType int NOT NULL,
    LogType int NOT NULL,
    ID1 int NOT NULL,
    ID2 int NOT NULL,
    IID int NOT NULL,
    Val1 int NOT NULL,
    Val2 int NOT NULL,
    Val3 int NOT NULL,
    Val4 int NOT NULL
);
