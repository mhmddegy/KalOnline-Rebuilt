# Extends disposable GuildEntry catalog; import does not access SQL.
function Initialize-SessionGuildRename([string]$Database){
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON; SET XACT_ABORT ON; BEGIN TRANSACTION;
IF EXISTS(SELECT 1 FROM dbo.Item WHERE IID=981070) THROW 51000,'Guild rename item identity collision.',1;
INSERT dbo.Guild VALUES(8373,'ForeignGuild',456,17,'Foreign text','FLeader','FDeputy','FCent','FTen','FMember','FTemp',16,8,4,2,1,0);
INSERT dbo.GuildEntryBaselineGuild SELECT * FROM dbo.Guild WHERE GID=8373;
INSERT dbo.Item(PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale)
VALUES(8371,981070,640,0,136,2,0,0,197,0,0,0,0,0,0,0,0);
INSERT dbo.GuildEntryBaselineItem SELECT * FROM dbo.Item WHERE IID=981070;
CREATE TABLE dbo.NameChanged(ChangedAt datetime NOT NULL,[Type] int NOT NULL,GID int NOT NULL,OldName varchar(16) NOT NULL,NewName varchar(16) NOT NULL);
CREATE TABLE dbo.GuildRenameItemAudit(AuditID int IDENTITY PRIMARY KEY,IID int,OldNum int,NewNum int);
DELETE dbo.GuildEntryMutationAudit;DELETE dbo.GuildEntrySaveAudit;
COMMIT TRANSACTION;
'@)
    Invoke-SessionFixtureSql $Database @('-Q', @'
CREATE TRIGGER dbo.AuditGuildRenameItem ON dbo.Item AFTER UPDATE AS BEGIN SET NOCOUNT ON;
 INSERT dbo.GuildRenameItemAudit(IID,OldNum,NewNum) SELECT i.IID,d.Num,i.Num FROM inserted i JOIN deleted d ON i.IID=d.IID WHERE i.IID=981070;
END;
'@)
}
function Assert-SessionGuildRename([string]$Database,[string]$Label,[string]$Directory){
    $rows=@(Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SELECT * INTO #ExpectedGuild FROM dbo.GuildEntryBaselineGuild; UPDATE #ExpectedGuild SET [Name]='GuildRenamed' WHERE GID=8371;
SELECT * INTO #ExpectedItem FROM dbo.GuildEntryBaselineItem; UPDATE #ExpectedItem SET Num=1 WHERE IID=981070;
IF EXISTS(SELECT * FROM dbo.Player WHERE PID IN(8371,8372) EXCEPT SELECT * FROM dbo.GuildEntryBaselinePlayer)
 OR EXISTS(SELECT * FROM dbo.GuildEntryBaselinePlayer EXCEPT SELECT * FROM dbo.Player WHERE PID IN(8371,8372))
 OR EXISTS(SELECT * FROM dbo.Guild EXCEPT SELECT * FROM #ExpectedGuild) OR EXISTS(SELECT * FROM #ExpectedGuild EXCEPT SELECT * FROM dbo.Guild)
 OR EXISTS(SELECT * FROM dbo.GuildMember EXCEPT SELECT * FROM dbo.GuildEntryBaselineMember) OR EXISTS(SELECT * FROM dbo.GuildEntryBaselineMember EXCEPT SELECT * FROM dbo.GuildMember)
 OR EXISTS(SELECT * FROM dbo.Item WHERE IID NOT IN(4661,4662,4917) EXCEPT SELECT * FROM #ExpectedItem WHERE IID NOT IN(4661,4662,4917))
 OR EXISTS(SELECT * FROM #ExpectedItem WHERE IID NOT IN(4661,4662,4917) EXCEPT SELECT * FROM dbo.Item WHERE IID NOT IN(4661,4662,4917))
 THROW 51000,'Guild rename full Player, Guild, Member or Item rows differ.',1;
IF (SELECT COUNT(*) FROM dbo.BuffRemain WHERE PID=8371 AND [Type]=98 AND Remain BETWEEN DATEDIFF(second,'19700101',GETUTCDATE())+1814300 AND DATEDIFF(second,'19700101',GETUTCDATE())+1814400)<>1
 OR EXISTS(SELECT 1 FROM dbo.BuffRemain WHERE PID=8372 OR (PID=8371 AND [Type]<>98)) THROW 51000,'Guild rename cooldown differs.',1;
SELECT IID,OldNum,NewNum FROM dbo.GuildRenameItemAudit ORDER BY AuditID;
SELECT [TableName],InsertedRows,DeletedRows FROM dbo.GuildEntryMutationAudit ORDER BY [TableName];
SELECT PID,OtherFieldsChanged FROM dbo.GuildEntrySaveAudit ORDER BY AuditID;
SELECT [Type],GID,OldName,NewName FROM dbo.NameChanged;
SELECT MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4 FROM dbo.Log WHERE MainType<>8 AND (ID1 IN(8371,8372) OR IID=981070);
'@))
    [IO.File]::WriteAllLines((Join-Path $Directory "guild-rename-sql-$Label.txt"),[string[]]$rows,[Text.UTF8Encoding]::new($false))
    $expected="981070|2|1`nGuild|1|1`nItem|1|1`n8371|0`n1|8371|FixtureGuild|GuildRenamed"
    if(($rows -join "`n") -cne $expected){throw "$Label guild rename SQL/audits differ: $($rows -join ', ')"}
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;SET XACT_ABORT ON;BEGIN TRANSACTION;
UPDATE dbo.Guild SET [Name]='FixtureGuild' WHERE GID=8371;UPDATE dbo.Item SET Num=2 WHERE IID=981070;
DELETE dbo.BuffRemain WHERE PID=8371 AND [Type]=98;DELETE dbo.NameChanged;
DELETE dbo.GuildRenameItemAudit;DELETE dbo.GuildEntryMutationAudit;DELETE dbo.GuildEntrySaveAudit;
COMMIT TRANSACTION;
'@)
    "PASS $Label guild rename full rows, reason9, cooldown and foreign preservation"
}
function Assert-SessionGuildRenameGlobalItems([string]$Database,[string]$Label){
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
IF EXISTS(SELECT * FROM dbo.Item EXCEPT SELECT * FROM dbo.GuildEntryBaselineItem)
 OR EXISTS(SELECT * FROM dbo.GuildEntryBaselineItem EXCEPT SELECT * FROM dbo.Item)
 THROW 51000,'Guild rename final global Item baseline differs.',1;
'@)
    "PASS $Label guild rename final global full17 Item baseline"
}
