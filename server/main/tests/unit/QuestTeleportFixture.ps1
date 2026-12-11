function Initialize-SessionQuestTeleport([string]$Database) {
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SET IDENTITY_INSERT dbo.Player ON;
INSERT dbo.Player (UID,PID,[Name],Class,Specialty,[Level],Strength,Health,Intelligence,Wisdom,Dexterity,
    CurHP,CurMP,PUPoint,SUPoint,[Map],X,Y,Z,Face,Hair)
VALUES (9050,8131,'QTelFixture',0,0,2,60,1,1,1,5,149,157,0,0,0,13312,7168,0,0,0),
       (9051,8132,'QTelOther',0,0,2,60,1,1,1,5,149,157,0,0,0,13312,7168,0,0,0);
SET IDENTITY_INSERT dbo.Player OFF;
CREATE TABLE dbo.QuestTeleportAudit (
 AuditID int IDENTITY(1,1) PRIMARY KEY, PID int, OldMap tinyint, NewMap tinyint,
 OldX int, NewX int, OldY int, NewY int, OldZ int, NewZ int,
 [Level] tinyint, Exp bigint, CurHP smallint, CurMP smallint, PUPoint smallint, SUPoint smallint, Rage int);
'@)
    Invoke-SessionFixtureSql $Database @('-Q', @'
CREATE TRIGGER dbo.AuditFixtureQuestTeleport ON dbo.Player AFTER UPDATE AS
BEGIN
 SET NOCOUNT ON;
 IF NOT UPDATE([Level]) RETURN;
 INSERT dbo.QuestTeleportAudit(PID,OldMap,NewMap,OldX,NewX,OldY,NewY,OldZ,NewZ,[Level],Exp,CurHP,CurMP,PUPoint,SUPoint,Rage)
 SELECT i.PID,d.[Map],i.[Map],d.X,i.X,d.Y,i.Y,d.Z,i.Z,i.[Level],i.Exp,i.CurHP,i.CurMP,i.PUPoint,i.SUPoint,i.Rage
 FROM inserted i JOIN deleted d ON i.PID=d.PID WHERE i.PID IN (8131,8132);
END;
'@)
}

function Initialize-SessionQuestTeleportAuth([string]$Database) {
    Invoke-SessionFixtureSql $Database @('-Q', "INSERT dbo.Login (UID,ID,PWD,Birth,[Type],ExpTime) VALUES (9050,'qtelacct',0xFE1FFCB01F79,'19800101',8,0);")
}

function Assert-SessionQuestTeleport([string]$Database,[string]$Label) {
    $rows=@(Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SELECT PID,UID,[Name],Class,Specialty,[Level],Contribute,Exp,Strength,Health,Intelligence,Wisdom,Dexterity,
 CurHP,CurMP,PUPoint,SUPoint,[Map],X,Y,Z,Rage,Killed,Face,Hair FROM dbo.Player WHERE PID IN (8131,8132) ORDER BY PID;
SELECT PID,OldMap,NewMap,OldX,NewX,OldY,NewY,OldZ,NewZ,[Level],Exp,CurHP,CurMP,PUPoint,SUPoint,Rage
 FROM dbo.QuestTeleportAudit ORDER BY AuditID;
SELECT (SELECT COUNT(*) FROM dbo.Item WHERE PID IN (8131,8132)),
 (SELECT COUNT(*) FROM dbo.Skill WHERE PID IN (8131,8132)),
 (SELECT COUNT(*) FROM dbo.Quest WHERE PID IN (8131,8132));
'@))
    $expected=@(
        '8131|9050|QTelFixture|0|0|2|0|0|60|1|1|1|5|149|157|0|0|1|14336|7168|305419896|0|0|0|0'
        '8132|9051|QTelOther|0|0|2|0|0|60|1|1|1|5|149|157|0|0|0|13312|7168|0|0|0|0|0'
        '8131|0|1|13312|14336|7168|7168|0|305419896|2|0|149|157|0|0|0'
        '0|0|0'
    )
    if(($rows -join "`n") -cne ($expected -join "`n")){throw "$Label quest teleport exact owner/foreign/save rows differed: '$($rows -join ', ')'."}
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SET XACT_ABORT ON;
BEGIN TRANSACTION;
UPDATE dbo.Player SET [Map]=0,X=13312,Y=7168,Z=0 WHERE PID=8131 AND UID=9050 AND [Map]=1 AND X=14336 AND Y=7168 AND Z=305419896;
IF @@ROWCOUNT<>1 THROW 51000,'Quest teleport owner reset failed.',1;
DELETE dbo.QuestTeleportAudit;
COMMIT TRANSACTION;
'@)
    "PASS $Label exact quest teleport full save, committed map/XYZ reload and untouched foreign owner"
}

function Assert-SessionQuestTeleportSqlLogs([string]$Database) {
    $rows=@(Invoke-SessionFixtureSql $Database @('-Q', 'SET NOCOUNT ON; SELECT COUNT(*) FROM dbo.Log WHERE MainType<>8 AND ID1 IN (8131,8132);'))
    if(($rows -join "`n") -cne '0'){throw 'Quest teleport emitted an unexpected item/property/quest Log audit.'}
    'PASS quest teleport emitted no action-specific SQL Log audits'
}
