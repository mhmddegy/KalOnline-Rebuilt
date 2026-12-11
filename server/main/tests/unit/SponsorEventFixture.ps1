# Disposable Data38 -> Auth11 mode3 integration and SQL accounting.
function Initialize-SessionSponsorEvent([string]$Database){
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;SET XACT_ABORT ON;BEGIN TRANSACTION;
IF EXISTS(SELECT 1 FROM dbo.Player WHERE PID IN(8861,8862) OR UID IN(443210,443211) OR [Name] IN('SponsorOwner','OfflineSponsor'))
 THROW 51000,'Sponsor fixture player collision.',1;
SET IDENTITY_INSERT dbo.Player ON;
INSERT dbo.Player(UID,PID,[Name],Class,Specialty,[Level],GRole,Strength,Health,Intelligence,Wisdom,Dexterity,CurHP,CurMP,PUPoint,SUPoint,[Map],X,Y,Z,Face,Hair,Exp,Rage,Contribute)
VALUES(443210,8861,'SponsorOwner',0,0,5,0,60,1,1,1,5,201,181,0,0,0,19456,7168,0,4,7,0,0,10),
 (443211,8862,'OfflineSponsor',0,0,2,255,60,1,1,1,5,77,88,0,5,0,19488,7168,0,6,8,17,9,7);
SET IDENTITY_INSERT dbo.Player OFF;
SELECT * INTO dbo.SponsorBaselinePlayer FROM dbo.Player;
IF OBJECT_ID('dbo.NMLogin','U') IS NOT NULL THROW 51000,'Sponsor fixture expects no existing NMLogin.',1;
CREATE TABLE dbo.NMLogin(UID int NOT NULL PRIMARY KEY,Info int NOT NULL,Temp int NOT NULL);
INSERT dbo.NMLogin VALUES(443210,2,17),(443211,4,8),(443212,6,13);
CREATE TABLE dbo.SponsorEventAudit(AuditID int IDENTITY PRIMARY KEY,UID int,OldInfo int,NewInfo int,OldTemp int,NewTemp int);
COMMIT TRANSACTION;
'@)
    Invoke-SessionFixtureSql $Database @('-Q', @'
CREATE TRIGGER dbo.AuditSponsorEvent ON dbo.NMLogin AFTER UPDATE AS BEGIN SET NOCOUNT ON;
INSERT dbo.SponsorEventAudit(UID,OldInfo,NewInfo,OldTemp,NewTemp)
SELECT i.UID,d.Info,i.Info,d.Temp,i.Temp FROM inserted i JOIN deleted d ON i.UID=d.UID;
END;
'@)
}
function Initialize-SessionSponsorEventAuth([string]$Database){
    Invoke-SessionFixtureSql $Database @('-Q',"SET NOCOUNT ON;IF EXISTS(SELECT 1 FROM dbo.Login WHERE UID=443210 OR ID='sponsoracct') THROW 51000,'Sponsor login collision.',1;INSERT dbo.Login(UID,ID,PWD,Birth,[Type],ExpTime) VALUES(443210,'sponsoracct',0xFE1FFCB01F79,'19800101',8,0);")
}
function Assert-SessionSponsorEvent([string]$Database,[string]$Label,[string]$Work,[string]$Directory){
    $rows=@(Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
IF EXISTS(SELECT * FROM dbo.Player WHERE PID=8862 EXCEPT SELECT * FROM dbo.SponsorBaselinePlayer WHERE PID=8862)
 OR EXISTS(SELECT * FROM dbo.SponsorBaselinePlayer WHERE PID=8862 EXCEPT SELECT * FROM dbo.Player WHERE PID=8862)
 THROW 51000,'Offline sponsor Player row changed.',1;
IF (SELECT COUNT(*) FROM dbo.NMLogin)<>3 OR NOT EXISTS(SELECT 1 FROM dbo.NMLogin WHERE UID=443210 AND Info=3 AND Temp=17)
 OR NOT EXISTS(SELECT 1 FROM dbo.NMLogin WHERE UID=443211 AND Info=4 AND Temp=9)
 OR NOT EXISTS(SELECT 1 FROM dbo.NMLogin WHERE UID=443212 AND Info=6 AND Temp=13)
 THROW 51000,'Unexpected sponsor accounting.',1;
IF (SELECT COUNT(*) FROM dbo.SponsorEventAudit)<>2 OR NOT EXISTS(SELECT 1 FROM dbo.SponsorEventAudit WHERE AuditID=1 AND UID=443210 AND OldInfo=2 AND NewInfo=3 AND OldTemp=17 AND NewTemp=17)
 OR NOT EXISTS(SELECT 1 FROM dbo.SponsorEventAudit WHERE AuditID=2 AND UID=443211 AND OldInfo=4 AND NewInfo=4 AND OldTemp=8 AND NewTemp=9)
 THROW 51000,'Unexpected sponsor event audit.',1;
SELECT 'PASS sponsor Data38 to Auth11 SQL and unchanged foreign player';
'@))
    if($rows -cnotcontains 'PASS sponsor Data38 to Auth11 SQL and unchanged foreign player'){throw "$Label sponsor SQL acceptance missing"}
    $audit=@(Invoke-SessionFixtureSql $Database @('-Q',"SET NOCOUNT ON;SELECT AuditID,UID,OldInfo,NewInfo,OldTemp,NewTemp FROM dbo.SponsorEventAudit ORDER BY AuditID;SELECT UID,Info,Temp FROM dbo.NMLogin ORDER BY UID;"))
    [IO.File]::WriteAllLines((Join-Path $Work 'sponsor-event-verified-sql.txt'),[string[]]$audit,[Text.UTF8Encoding]::new($false))
    # Each Main image needs independent input state. Capture the verified rows before
    # restoring the disposable fixture and clearing only its dedicated audit table.
    Invoke-SessionFixtureSql $Database @('-Q',"SET NOCOUNT ON;SET XACT_ABORT ON;BEGIN TRANSACTION;UPDATE dbo.NMLogin SET Info=2 WHERE UID=443210 AND Info=3 AND Temp=17;IF @@ROWCOUNT<>1 THROW 51000,'Sponsor owner reset failed.',1;UPDATE dbo.NMLogin SET Temp=8 WHERE UID=443211 AND Info=4 AND Temp=9;IF @@ROWCOUNT<>1 THROW 51000,'Sponsor target reset failed.',1;DELETE dbo.SponsorEventAudit;DBCC CHECKIDENT ('dbo.SponsorEventAudit', RESEED, 0) WITH NO_INFOMSGS;COMMIT TRANSACTION;")
}
