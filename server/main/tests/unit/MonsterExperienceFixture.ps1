function Initialize-SessionMonsterExperience([string]$Database) {
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SET IDENTITY_INSERT dbo.Player ON;
INSERT dbo.Player (UID, PID, [Name], Class, Specialty, [Level], Strength, Health, Intelligence, Wisdom, Dexterity,
    CurHP, CurMP, PUPoint, SUPoint, [Map], X, Y, Z, Face, Hair)
VALUES (9020, 8101, 'ExpFixture', 0, 0, 2, 60, 1, 1, 1, 5, 149, 157, 0, 0, 0, 96, 128, 0, 4, 7),
       (9021, 8102, 'ExpOther', 0, 0, 2, 60, 1, 1, 1, 5, 149, 157, 0, 0, 0, 96, 128, 0, 4, 7),
       (9022, 8103, 'ExpMentor', 0, 0, 2, 60, 1, 1, 1, 5, 149, 157, 0, 0, 0, 96, 128, 0, 4, 7);
SET IDENTITY_INSERT dbo.Player OFF;
INSERT dbo.Item (PID, IID, [Index], Prefix, Info, Num, MaxEnd, CurEnd, SetGem, XAttack, XMagic, XDefense,
    XHit, XDodge, Protect, Special, Scale)
VALUES (8101, 5401, 60006, 0, 1, 1, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0);
INSERT dbo.MLM (PID, Relation, [Name], RPID, RUID, Class, [Level])
VALUES (8102, 1, 'ExpFixture', 8101, 9020, 0, 2),
       (8103, 0, 'ExpFixture', 8101, 9020, 0, 2),
       (8103, 1, 'ExpOther', 8102, 9021, 0, 2);
CREATE TABLE dbo.ExperiencePlayerAudit (
    AuditID int IDENTITY(1,1) NOT NULL PRIMARY KEY,
    PID int NOT NULL,
    OldLevel tinyint NOT NULL,
    NewLevel tinyint NOT NULL,
    OldExperience bigint NOT NULL,
    NewExperience bigint NOT NULL,
    PUPoint smallint NOT NULL,
    SUPoint smallint NOT NULL,
    CurHP smallint NOT NULL,
    CurMP smallint NOT NULL,
    Rage int NOT NULL
);
CREATE TABLE dbo.ExperienceMlmAudit (
    AuditID int IDENTITY(1,1) NOT NULL PRIMARY KEY,
    PID int NOT NULL,
    RPID int NOT NULL,
    Relation int NOT NULL,
    OldLevel int NOT NULL,
    NewLevel int NOT NULL
);
'@)
    Invoke-SessionFixtureSql $Database @('-Q', @'
CREATE TRIGGER dbo.AuditFixtureMonsterExperience ON dbo.Player AFTER UPDATE AS
BEGIN
    SET NOCOUNT ON;
    IF NOT UPDATE([Level]) RETURN;
    INSERT dbo.ExperiencePlayerAudit (PID, OldLevel, NewLevel, OldExperience, NewExperience, PUPoint,
        SUPoint, CurHP, CurMP, Rage)
    SELECT i.PID, d.[Level], i.[Level], d.Exp, i.Exp, i.PUPoint, i.SUPoint, i.CurHP, i.CurMP, i.Rage
    FROM inserted AS i JOIN deleted AS d ON i.PID = d.PID
    WHERE i.PID IN (8101, 8102, 8103);
END;
'@)
    Invoke-SessionFixtureSql $Database @('-Q', @'
CREATE TRIGGER dbo.AuditFixtureMonsterExperienceMlm ON dbo.MLM AFTER UPDATE AS
BEGIN
    SET NOCOUNT ON;
    IF NOT UPDATE([Level]) RETURN;
    INSERT dbo.ExperienceMlmAudit (PID, RPID, Relation, OldLevel, NewLevel)
    SELECT i.PID, i.RPID, i.Relation, d.[Level], i.[Level]
    FROM inserted AS i JOIN deleted AS d ON i.PID = d.PID AND i.RPID = d.RPID AND i.Relation = d.Relation
    WHERE i.PID IN (8101, 8102, 8103) OR i.RPID IN (8101, 8102, 8103);
END;
'@)
}

function Initialize-SessionMonsterExperienceAuth([string]$Database) {
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
INSERT dbo.Login (UID, ID, PWD, Birth, [Type], ExpTime)
VALUES (9020, 'expacct', 0xFE1FFCB01F79, '19800101', 8, 0);
'@)
}

function Assert-SessionMonsterExperience([string]$Database, [string]$Label) {
    $rows = @(Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SELECT PID, UID, [Level], Exp, PUPoint, SUPoint, CurHP, CurMP, Rage, Killed
FROM dbo.Player WHERE PID IN (8101, 8102, 8103) ORDER BY PID;
SELECT PID, RPID, Relation, [Level] FROM dbo.MLM WHERE PID IN (8101, 8102, 8103) ORDER BY PID, Relation, RPID;
SELECT PID, OldLevel, NewLevel, OldExperience, NewExperience, PUPoint, SUPoint, CurHP, CurMP, Rage
FROM dbo.ExperiencePlayerAudit ORDER BY AuditID;
SELECT PID, RPID, Relation, OldLevel, NewLevel FROM dbo.ExperienceMlmAudit ORDER BY AuditID;
'@))
    $expected = @(
        '8101|9020|3|6|5|1|167|165|0|0'
        '8102|9021|2|0|0|0|149|157|0|0'
        '8103|9022|2|0|0|0|149|157|0|0'
        '8102|8101|1|3'
        '8103|8101|0|2'
        '8103|8102|1|2'
        '8101|2|3|0|6|5|1|167|165|0'
        '8101|3|3|6|6|5|1|167|165|0'
        '8102|8101|1|2|3'
    )
    if (($rows -join "`n") -cne ($expected -join "`n")) {
        throw "$Label DataSvrT did not produce the expected promotion, logout save and related level write. Observed '$($rows -join ', ')'."
    }
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SET XACT_ABORT ON;
BEGIN TRANSACTION;
UPDATE dbo.Player SET [Level] = 2, Exp = 0, PUPoint = 0, SUPoint = 0, CurHP = 149, CurMP = 157
WHERE PID = 8101 AND UID = 9020 AND [Level] = 3 AND Exp = 6 AND PUPoint = 5 AND SUPoint = 1
    AND CurHP = 167 AND CurMP = 165 AND Rage = 0 AND Killed = 0;
IF @@ROWCOUNT <> 1 THROW 51000, 'The promoted fixture player could not be reset.', 1;
UPDATE dbo.MLM SET [Level] = 2 WHERE PID = 8102 AND RPID = 8101 AND RUID = 9020 AND Relation = 1 AND [Level] = 3;
IF @@ROWCOUNT <> 1 THROW 51000, 'The fixture mentoring row could not be reset.', 1;
DELETE dbo.ExperiencePlayerAudit;
DELETE dbo.ExperienceMlmAudit;
COMMIT TRANSACTION;
'@)
    "PASS $Label DataSvrT persisted the promoted level, residual experience, full vitals and points before the separate logout save"
}

function Assert-SessionMonsterExperienceLogs([string]$Directory, [int]$HarnessCount) {
    $lines = @(Get-LogContents $Directory | Where-Object { $_ -cmatch '^(normal|error) LOG_DB\(0,18,810[123],' })
    $expected = @(for ($i = 0; $i -lt $HarnessCount; ++$i) {
        'normal LOG_DB(0,18,8101,0,0,26,3,0,0)'
        'normal LOG_DB(0,18,8101,0,0,23,5,0,0)'
        'normal LOG_DB(0,18,8101,0,0,24,1,0,0)'
    })
    if (($lines -join "`n") -cne ($expected -join "`n")) {
        throw "DataSvrT did not log one level, property-point and skill-point sequence per promotion. Observed '$($lines -join ', ')'."
    }
    'PASS DataSvrT logged one promotion audit sequence per harness'
}
