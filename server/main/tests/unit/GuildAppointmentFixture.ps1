function Initialize-SessionGuildAppointment([string]$Database){
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;SET XACT_ABORT ON;BEGIN TRANSACTION;
IF EXISTS(SELECT 1 FROM dbo.Player WHERE PID=8373 OR UID=9292) THROW 51000,'Guild appointment identity collision.',1;
INSERT dbo.Guild VALUES(8374,'ForeignGuild',456,17,'Foreign text','FLeader','FDeputy','FCent','FTen','FMember','FTemp',16,8,4,2,1,0);
INSERT dbo.GuildEntryBaselineGuild SELECT * FROM dbo.Guild WHERE GID=8374;
SET IDENTITY_INSERT dbo.Player ON;
INSERT dbo.Player(UID,PID,[Name],Class,Specialty,[Level],GID,GRole,Strength,Health,Intelligence,Wisdom,Dexterity,CurHP,CurMP,PUPoint,SUPoint,[Map],X,Y,Z,Face,Hair,Exp,Rage)
VALUES(9292,8373,'GuildTarget',0,0,2,8371,0,60,1,1,1,5,149,157,0,0,0,106528,7168,0,4,7,0,0);
SET IDENTITY_INSERT dbo.Player OFF;
INSERT dbo.GuildMember VALUES(8371,8373,6,0,0),(8374,8372,4,0,123);
SET IDENTITY_INSERT dbo.GuildEntryBaselinePlayer ON;
INSERT dbo.GuildEntryBaselinePlayer(UID,PID,Admin,[Name],Class,Specialty,[Level],Contribute,Exp,GID,GRole,Strength,Health,Intelligence,Wisdom,Dexterity,CurHP,CurMP,PUPoint,SUPoint,Killed,[Map],X,Y,Z,Face,Hair,RevivalId,Rage)
 SELECT UID,PID,Admin,[Name],Class,Specialty,[Level],Contribute,Exp,GID,GRole,Strength,Health,Intelligence,Wisdom,Dexterity,CurHP,CurMP,PUPoint,SUPoint,Killed,[Map],X,Y,Z,Face,Hair,RevivalId,Rage FROM dbo.Player WHERE PID=8373;
SET IDENTITY_INSERT dbo.GuildEntryBaselinePlayer OFF;
DELETE dbo.GuildEntryBaselineMember;INSERT dbo.GuildEntryBaselineMember SELECT * FROM dbo.GuildMember;
CREATE TABLE dbo.GuildAppointmentAudit(AuditID int IDENTITY PRIMARY KEY,GID int,PID int,OldClass int,OldDate int,NewClass int,NewDate int);
DELETE dbo.GuildEntryMutationAudit;DELETE dbo.GuildEntrySaveAudit;
COMMIT TRANSACTION;
'@)
    Invoke-SessionFixtureSql $Database @('-Q', @'
CREATE TRIGGER dbo.AuditGuildAppointment ON dbo.GuildMember AFTER UPDATE AS BEGIN SET NOCOUNT ON;
 INSERT dbo.GuildAppointmentAudit(GID,PID,OldClass,OldDate,NewClass,NewDate)
 SELECT i.GID,i.PID,d.[Class],d.[Date],i.[Class],i.[Date] FROM inserted i JOIN deleted d ON i.GID=d.GID AND i.PID=d.PID;
END;
'@)
}
function Assert-SessionGuildAppointment([string]$Database,[string]$Label,[string]$Directory){
    $rows=@(Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SELECT * INTO #ExpectedMember FROM dbo.GuildEntryBaselineMember;UPDATE #ExpectedMember SET [Class]=5,[Date]=0 WHERE GID=8371 AND PID=8373;
IF EXISTS(SELECT * FROM dbo.Player WHERE PID IN(8371,8372,8373) EXCEPT SELECT * FROM dbo.GuildEntryBaselinePlayer)
 OR EXISTS(SELECT * FROM dbo.GuildEntryBaselinePlayer EXCEPT SELECT * FROM dbo.Player WHERE PID IN(8371,8372,8373))
 OR EXISTS(SELECT * FROM dbo.Guild EXCEPT SELECT * FROM dbo.GuildEntryBaselineGuild) OR EXISTS(SELECT * FROM dbo.GuildEntryBaselineGuild EXCEPT SELECT * FROM dbo.Guild)
 OR EXISTS(SELECT * FROM dbo.GuildMember EXCEPT SELECT * FROM #ExpectedMember) OR EXISTS(SELECT * FROM #ExpectedMember EXCEPT SELECT * FROM dbo.GuildMember)
 OR EXISTS(SELECT * FROM dbo.Item EXCEPT SELECT * FROM dbo.GuildEntryBaselineItem) OR EXISTS(SELECT * FROM dbo.GuildEntryBaselineItem EXCEPT SELECT * FROM dbo.Item)
 THROW 51000,'Guild appointment full Player/Guild/Member/Item rows differ.',1;
SELECT GID,PID,OldClass,OldDate,NewClass,NewDate FROM dbo.GuildAppointmentAudit ORDER BY AuditID;
SELECT [TableName],InsertedRows,DeletedRows FROM dbo.GuildEntryMutationAudit ORDER BY AuditID;
SELECT PID,OtherFieldsChanged FROM dbo.GuildEntrySaveAudit ORDER BY AuditID;
SELECT MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4 FROM dbo.Log WHERE MainType<>8 AND (ID1 IN(8371,8372,8373) OR ID2 IN(8371,8372,8373));
'@))
    [IO.File]::WriteAllLines((Join-Path $Directory "guild-appointment-sql-$Label.txt"),[string[]]$rows,[Text.UTF8Encoding]::new($false))
    if(($rows -join "`n") -cne "8371|8373|6|0|5|0`nGuildMember|1|1`n8371|0"){throw "$Label guild appointment SQL/audits differ: $($rows -join ', ')"}
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;SET XACT_ABORT ON;BEGIN TRANSACTION;
UPDATE dbo.GuildMember SET [Class]=6,[Date]=0 WHERE GID=8371 AND PID=8373;
DELETE dbo.GuildAppointmentAudit;DELETE dbo.GuildEntryMutationAudit;DELETE dbo.GuildEntrySaveAudit;
COMMIT TRANSACTION;
'@)
    "PASS $Label guild appointment persisted rank and foreign full-row preservation"
}
