function Initialize-SessionPlayerAutosave([string]$Database){
    Invoke-SessionFixtureSql $Database @('-Q',@'
SET NOCOUNT ON;
SET IDENTITY_INSERT dbo.Player ON;
INSERT dbo.Player(UID,PID,[Name],Class,Specialty,[Level],Strength,Health,Intelligence,Wisdom,Dexterity,
 CurHP,CurMP,PUPoint,SUPoint,[Map],X,Y,Z,Face,Hair)
VALUES(9058,8139,'AutosaveFixture',0,0,2,60,1,1,1,5,10,10,0,0,0,128,128,0,0,0),
      (9059,8140,'AutosaveOther',0,0,2,60,1,1,1,5,77,88,0,0,0,128,128,0,0,0);
SET IDENTITY_INSERT dbo.Player OFF;
CREATE TABLE dbo.PlayerAutosaveAudit(AuditID int IDENTITY PRIMARY KEY,PID int,OldHP smallint,NewHP smallint,
 OldMP smallint,NewMP smallint,OtherFieldsChanged bit);
'@)
    Invoke-SessionFixtureSql $Database @('-Q',@'
CREATE TRIGGER dbo.AuditFixturePlayerAutosave ON dbo.Player AFTER UPDATE AS
BEGIN
 SET NOCOUNT ON;
 IF NOT UPDATE([Level]) RETURN;
 INSERT dbo.PlayerAutosaveAudit(PID,OldHP,NewHP,OldMP,NewMP,OtherFieldsChanged)
 SELECT i.PID,d.CurHP,i.CurHP,d.CurMP,i.CurMP,
  CASE WHEN EXISTS(
   SELECT i.UID,i.PID,i.Admin,i.[Name],i.Class,i.Specialty,i.[Level],i.Contribute,i.Exp,i.GID,i.GRole,
    i.Strength,i.Health,i.Intelligence,i.Wisdom,i.Dexterity,i.PUPoint,i.SUPoint,i.Killed,i.[Map],i.X,i.Y,i.Z,i.Face,i.Hair,i.RevivalId,i.Rage
   EXCEPT
   SELECT d.UID,d.PID,d.Admin,d.[Name],d.Class,d.Specialty,d.[Level],d.Contribute,d.Exp,d.GID,d.GRole,
    d.Strength,d.Health,d.Intelligence,d.Wisdom,d.Dexterity,d.PUPoint,d.SUPoint,d.Killed,d.[Map],d.X,d.Y,d.Z,d.Face,d.Hair,d.RevivalId,d.Rage
  ) THEN 1 ELSE 0 END
 FROM inserted i JOIN deleted d ON i.PID=d.PID WHERE i.PID IN(8139,8140);
END;
'@)
}

function Initialize-SessionPlayerAutosaveAuth([string]$Database){
    Invoke-SessionFixtureSql $Database @('-Q',@'
SET NOCOUNT ON;
INSERT dbo.Login(UID,ID,PWD,Birth,[Type],ExpTime)VALUES(9058,'saveacct',0xFE1FFCB01F79,'19800101',8,0);
'@)
}

function Assert-SessionPlayerAutosave([string]$Database,[string]$Label){
    $rows=@(Invoke-SessionFixtureSql $Database @('-Q',@'
SET NOCOUNT ON;
SELECT UID,PID,Admin,[Name],Class,Specialty,[Level],Contribute,Exp,GID,GRole,Strength,Health,Intelligence,Wisdom,Dexterity,
 CurHP,CurMP,PUPoint,SUPoint,Killed,[Map],X,Y,Z,Face,Hair,RevivalId,Rage FROM dbo.Player WHERE PID IN(8139,8140) ORDER BY PID;
SELECT PID,OldHP,NewHP,OldMP,NewMP,OtherFieldsChanged FROM dbo.PlayerAutosaveAudit ORDER BY AuditID;
SELECT (SELECT COUNT(*) FROM dbo.Item WHERE PID IN(8139,8140))+
 (SELECT COUNT(*) FROM dbo.Skill WHERE PID IN(8139,8140))+
 (SELECT COUNT(*) FROM dbo.Quest WHERE PID IN(8139,8140))+
 (SELECT COUNT(*) FROM dbo.BuffRemain WHERE PID IN(8139,8140));
'@))
    $expected=@('9058|8139|0|AutosaveFixture|0|0|2|0|0|0|0|60|1|1|1|5|12|12|0|0|0|0|128|128|0|0|0|0|0',
        '9059|8140|0|AutosaveOther|0|0|2|0|0|0|0|60|1|1|1|5|77|88|0|0|0|0|128|128|0|0|0|0|0',
        '8139|10|11|10|11|0','8139|11|11|11|11|0','8139|11|12|11|12|0','0')
    if(($rows-join"`n")-cne($expected-join"`n")){throw "$Label periodic autosave rows/count/foreign metadata differed: $($rows-join', ')"}
    Invoke-SessionFixtureSql $Database @('-Q',@'
SET NOCOUNT ON;SET XACT_ABORT ON;BEGIN TRANSACTION;
UPDATE dbo.Player SET CurHP=10,CurMP=10 WHERE PID=8139 AND UID=9058 AND CurHP=12 AND CurMP=12;
IF @@ROWCOUNT<>1 THROW 51000,'Could not reset autosave owner.',1;
DELETE dbo.PlayerAutosaveAudit;
COMMIT TRANSACTION;
'@)
    "PASS $Label DataSvrT persisted exactly three autosave/retirement saves11,11,12, empty collections and unchanged foreign owner"
}

function Assert-SessionPlayerAutosaveLogs([string]$Directory){
    $rows=@(Get-LogContents $Directory|Where-Object{$_-cmatch'^(normal|error) LOG_DB\([^,]+,[^,]+,81(?:39|40),'})
    if($rows.Count){throw 'Neutral periodic autosave added an unexpected text SQL audit'}
    'PASS neutral periodic autosave added no DataSvrT text audit'
}

function Assert-SessionPlayerAutosaveSqlLogs([string]$Database){
    $rows=@(Invoke-SessionFixtureSql $Database @('-Q',@'
SET NOCOUNT ON;SELECT COUNT(*) FROM dbo.Log WHERE ID1 IN(8139,8140) OR ID2 IN(8139,8140);
'@))
    if(($rows-join'')-cne'0'){throw 'Neutral periodic autosave added unexpected SQL Log rows'}
    'PASS neutral periodic autosave added no SQL Log rows'
}
