# Extends the disposable GuildEntry fixture; importing does not access SQL.
function Initialize-SessionGuildExperience([string]$Database) {
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON; SET XACT_ABORT ON; BEGIN TRANSACTION;
UPDATE dbo.Player SET Exp=7 WHERE PID=8371;
UPDATE dbo.GuildEntryBaselinePlayer SET Exp=7 WHERE PID=8371;
INSERT dbo.Guild VALUES(8373,'ForeignGuild',456,17,'Foreign text','FLeader','FDeputy','FCent','FTen','FMember','FTemp',16,8,4,2,1,0);
INSERT dbo.GuildEntryBaselineGuild SELECT * FROM dbo.Guild WHERE GID=8373;
DELETE dbo.GuildEntrySaveAudit; DELETE dbo.GuildEntryMutationAudit;
COMMIT TRANSACTION;
'@)
}
function Assert-SessionGuildExperience([string]$Database,[string]$Label,[string]$Directory) {
    $rows=@(Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SELECT * INTO #ExpectedPlayer FROM dbo.GuildEntryBaselinePlayer;
UPDATE #ExpectedPlayer SET Exp=0 WHERE PID=8371;
SELECT * INTO #ExpectedGuild FROM dbo.GuildEntryBaselineGuild;
UPDATE #ExpectedGuild SET Exp=7 WHERE GID=8371;
IF EXISTS(SELECT * FROM dbo.Player WHERE PID IN(8371,8372) EXCEPT SELECT * FROM #ExpectedPlayer)
 OR EXISTS(SELECT * FROM #ExpectedPlayer EXCEPT SELECT * FROM dbo.Player WHERE PID IN(8371,8372))
 OR EXISTS(SELECT * FROM dbo.Guild EXCEPT SELECT * FROM #ExpectedGuild)
 OR EXISTS(SELECT * FROM #ExpectedGuild EXCEPT SELECT * FROM dbo.Guild)
 OR EXISTS(SELECT * FROM dbo.GuildMember EXCEPT SELECT * FROM dbo.GuildEntryBaselineMember)
 OR EXISTS(SELECT * FROM dbo.GuildEntryBaselineMember EXCEPT SELECT * FROM dbo.GuildMember)
 OR EXISTS(SELECT * FROM dbo.Item EXCEPT SELECT * FROM dbo.GuildEntryBaselineItem)
 OR EXISTS(SELECT * FROM dbo.GuildEntryBaselineItem EXCEPT SELECT * FROM dbo.Item)
 THROW 51000,'Guild experience changed unrelated Player, Guild, Member or Item fields.',1;
SELECT PID,OtherFieldsChanged FROM dbo.GuildEntrySaveAudit ORDER BY AuditID;
SELECT [TableName],InsertedRows,DeletedRows FROM dbo.GuildEntryMutationAudit ORDER BY AuditID;
SELECT MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4 FROM dbo.Log WHERE MainType=0 AND LogType=32 AND ID1=8371 AND ID2=8371 ORDER BY Val1;
SELECT (SELECT COUNT(*) FROM dbo.Skill WHERE PID IN(8371,8372))+(SELECT COUNT(*) FROM dbo.Quest WHERE PID IN(8371,8372))+
 (SELECT COUNT(*) FROM dbo.MLM WHERE PID IN(8371,8372))+(SELECT COUNT(*) FROM dbo.BuffRemain WHERE PID IN(8371,8372))+
 (SELECT COUNT(*) FROM dbo.GuildCastle)+(SELECT COUNT(*) FROM dbo.GuildWar);
'@))
    [IO.File]::WriteAllLines((Join-Path $Directory "guild-experience-sql-$Label.txt"),[string[]]$rows,[Text.UTF8Encoding]::new($false))
    $expected="8371|1`n8371|0`nGuild|1|1`nGuild|1|1`n0|32|8371|8371|0|2|0|0|0`n0|32|8371|8371|0|5|0|0|0`n0"
    if(($rows -join "`n") -cne $expected){throw "$Label guild EXP SQL/audits differ: $($rows -join ', ')"}
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON; SET XACT_ABORT ON; BEGIN TRANSACTION;
UPDATE dbo.Player SET Exp=7 WHERE PID=8371; UPDATE dbo.Guild SET Exp=0 WHERE GID=8371;
DELETE dbo.GuildEntrySaveAudit; DELETE dbo.GuildEntryMutationAudit;
DELETE dbo.Log WHERE MainType=0 AND LogType=32 AND ID1=8371 AND ID2=8371;
COMMIT TRANSACTION;
'@)
    "PASS $Label guild EXP Data50, retirement, full rows and foreign preservation"
}
