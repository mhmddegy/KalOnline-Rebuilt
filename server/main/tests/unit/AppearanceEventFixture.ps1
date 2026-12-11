function Initialize-SessionAppearanceEvent([string]$Database){
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;SET XACT_ABORT ON;BEGIN TRANSACTION;
IF EXISTS(SELECT 1 FROM dbo.Player WHERE PID IN(8651,8652) OR UID IN(9480,9481)) THROW 51000,'Appearance fixture identity collision.',1;
SET IDENTITY_INSERT dbo.Player ON;
INSERT dbo.Player(UID,PID,[Name],Class,Specialty,[Level],GRole,Strength,Health,Intelligence,Wisdom,Dexterity,CurHP,CurMP,PUPoint,SUPoint,[Map],X,Y,Z,Face,Hair,Exp,Rage)
VALUES(9480,8651,'FaceFixture',0,0,2,0,60,1,1,1,5,149,157,0,0,0,19456,7168,0,4,7,0,0),
 (9481,8652,'FaceForeign',0,0,2,255,60,1,1,1,5,77,88,0,5,0,19488,7168,0,8,5,17,9);
SET IDENTITY_INSERT dbo.Player OFF;
SELECT * INTO dbo.AppearanceBaselinePlayer FROM dbo.Player;SELECT * INTO dbo.AppearanceBaselineItem FROM dbo.Item;
SELECT * INTO dbo.AppearanceExpectedPlayer FROM dbo.Player;UPDATE dbo.AppearanceExpectedPlayer SET Face=6,Hair=9 WHERE PID=8651;
CREATE TABLE dbo.AppearancePlayerAudit(AuditID int IDENTITY PRIMARY KEY,PID int,FaceTouched bit,OldFace int,OldHair int,NewFace int,NewHair int);
CREATE TABLE dbo.AppearanceBuffAudit(AuditID int IDENTITY PRIMARY KEY,Kind char(1),PID int,[Type] int);
COMMIT TRANSACTION;
'@)
    Invoke-SessionFixtureSql $Database @('-Q', @'
CREATE TRIGGER dbo.AuditAppearancePlayer ON dbo.Player AFTER UPDATE AS BEGIN SET NOCOUNT ON;DECLARE @face bit=0;IF UPDATE(Face) SET @face=1;
 INSERT dbo.AppearancePlayerAudit(PID,FaceTouched,OldFace,OldHair,NewFace,NewHair) SELECT i.PID,@face,d.Face,d.Hair,i.Face,i.Hair FROM inserted i JOIN deleted d ON i.PID=d.PID WHERE i.PID IN(8651,8652);
END;
'@)
    Invoke-SessionFixtureSql $Database @('-Q', @'
CREATE TRIGGER dbo.AuditAppearanceBuff ON dbo.BuffRemain AFTER INSERT,UPDATE,DELETE AS BEGIN SET NOCOUNT ON;
 INSERT dbo.AppearanceBuffAudit(Kind,PID,[Type]) SELECT CASE WHEN d.PID IS NULL THEN 'I' WHEN i.PID IS NULL THEN 'D' ELSE 'U' END,COALESCE(i.PID,d.PID),COALESCE(i.[Type],d.[Type])
 FROM inserted i FULL JOIN deleted d ON i.PID=d.PID AND i.[Type]=d.[Type] WHERE COALESCE(i.PID,d.PID) IN(8651,8652);
END;
'@)
}
function Initialize-SessionAppearanceEventAuth([string]$Database){Invoke-SessionFixtureSql $Database @('-Q',"SET NOCOUNT ON;IF EXISTS(SELECT 1 FROM dbo.Login WHERE UID IN(9480,9481) OR ID='respecacct') THROW 51000,'Appearance login collision.',1;INSERT dbo.Login(UID,ID,PWD,Birth,[Type],ExpTime) VALUES(9480,'respecacct',0xFE1FFCB01F79,'19800101',8,0);")}
function Assert-SessionAppearanceEvent([string]$Database,[string]$Label,[string]$Directory){
    # Data75 updates before its separate audit. A Data1 readback is not a fence
    # for the audit, so observe the actual committed nine-field row.
    $deadline=[DateTime]::UtcNow.AddSeconds(10)
    do{$audit=@(Invoke-SessionFixtureSql $Database @('-Q','SET NOCOUNT ON;SELECT COUNT(*) FROM dbo.Log WHERE MainType=0 AND LogType=52 AND ID1=8651 AND ID2=0 AND IID=0 AND Val1=6 AND Val2=9 AND Val3=0 AND Val4=0;'));if($audit.Count -eq 1 -and [int]$audit[0] -eq 1){break};Start-Sleep -Milliseconds 100}while([DateTime]::UtcNow -lt $deadline)
    if($audit.Count -ne 1 -or [int]$audit[0] -ne 1){throw 'Appearance Data75 audit did not commit.'}
    $rows=@(Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
IF EXISTS(SELECT * FROM dbo.Player WHERE PID<>4321 EXCEPT SELECT * FROM dbo.AppearanceExpectedPlayer WHERE PID<>4321)
 OR EXISTS(SELECT * FROM dbo.AppearanceExpectedPlayer WHERE PID<>4321 EXCEPT SELECT * FROM dbo.Player WHERE PID<>4321)
 OR EXISTS(SELECT * FROM dbo.Item WHERE IID NOT IN(4661,4662,4917) EXCEPT SELECT * FROM dbo.AppearanceBaselineItem WHERE IID NOT IN(4661,4662,4917))
 OR EXISTS(SELECT * FROM dbo.AppearanceBaselineItem WHERE IID NOT IN(4661,4662,4917) EXCEPT SELECT * FROM dbo.Item WHERE IID NOT IN(4661,4662,4917))
 THROW 51000,'Appearance full Player/Item rows differ.',1;
IF (SELECT COUNT(*) FROM dbo.BuffRemain WHERE PID=8651 AND [Type]=102 AND Remain BETWEEN DATEDIFF(second,'19700101',GETUTCDATE())+1814300 AND DATEDIFF(second,'19700101',GETUTCDATE())+1814400)<>1
 OR EXISTS(SELECT 1 FROM dbo.BuffRemain WHERE PID=8652 OR (PID=8651 AND [Type]<>102)) THROW 51000,'Appearance cooldown102 rows differ.',1;
SELECT PID,FaceTouched,OldFace,OldHair,NewFace,NewHair FROM dbo.AppearancePlayerAudit ORDER BY AuditID;
SELECT Kind,PID,[Type] FROM dbo.AppearanceBuffAudit ORDER BY AuditID;
SELECT MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4 FROM dbo.Log WHERE MainType<>8 AND ID1 IN(8651,8652);
'@))
    [IO.File]::WriteAllLines((Join-Path $Directory "appearance-event-sql-$Label.txt"),[string[]]$rows,[Text.UTF8Encoding]::new($false))
    $expected="8651|1|4|7|6|9`n8651|0|6|9|6|9`nI|8651|102`n0|52|8651|0|0|6|9|0|0"
    if(($rows -join "`n") -cne $expected){throw "$Label appearance audit chain differs: $($rows -join ', ')"}
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;SET XACT_ABORT ON;BEGIN TRANSACTION;
UPDATE dbo.Player SET Face=4,Hair=7 WHERE PID=8651;DELETE dbo.BuffRemain WHERE PID=8651 AND [Type]=102;
DELETE dbo.AppearancePlayerAudit;DELETE dbo.AppearanceBuffAudit;DELETE dbo.Log WHERE MainType<>8 AND ID1 IN(8651,8652);
COMMIT TRANSACTION;
'@)
    "PASS $Label appearance Data75, cooldown102, full rows and foreign preservation"
}
