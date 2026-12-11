# Uses the independent disposable catalog and baselines from GuildEntryFixture.ps1.
function Initialize-SessionGuildRankPermissions([string]$Database) {
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON; SET XACT_ABORT ON; BEGIN TRANSACTION;
INSERT dbo.Guild VALUES(8373,'ForeignGuild',456,17,'Foreign text','FLeader','FDeputy','FCent','FTen','FMember','FTemp',16,8,4,2,1,0);
INSERT dbo.GuildEntryBaselineGuild SELECT * FROM dbo.Guild WHERE GID=8373;
DELETE dbo.GuildEntryMutationAudit;
COMMIT TRANSACTION;
'@)
}

function Assert-SessionGuildRankPermissions([string]$Database,[string]$Label,[string]$Directory) {
    $rows = @(Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SELECT * INTO #ExpectedGuild FROM dbo.GuildEntryBaselineGuild;
UPDATE #ExpectedGuild SET SubLeaderAble=16909060, CenturionAble=-2147483648, TenAble=-2, RegularAble=4, TempAble=0 WHERE GID=8371;
IF EXISTS(SELECT * FROM dbo.Guild EXCEPT SELECT * FROM #ExpectedGuild)
 OR EXISTS(SELECT * FROM #ExpectedGuild EXCEPT SELECT * FROM dbo.Guild)
 THROW 51000,'Guild rank SQL did not update exactly the five owned masks and preserve the foreign guild.',1;
SELECT GID,SubLeaderAble,CenturionAble,TenAble,RegularAble,TempAble FROM dbo.Guild ORDER BY GID;
SELECT [TableName],InsertedRows,DeletedRows FROM dbo.GuildEntryMutationAudit ORDER BY AuditID;
'@))
    [IO.File]::WriteAllLines((Join-Path $Directory "guild-rank-sql-$Label.txt"),[string[]]$rows,[Text.UTF8Encoding]::new($false))
    if (($rows -join "`n") -cne "8371|16909060|-2147483648|-2|4|0`n8373|16|8|4|2|1`nGuild|1|1") {
        throw "$Label guild rank SQL returned an unexpected mutation audit: $($rows -join ', ')"
    }
    # Restore the owned row for the next configuration and the common full-table assertions.
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON; SET XACT_ABORT ON; BEGIN TRANSACTION;
UPDATE g SET SubLeaderAble=b.SubLeaderAble, CenturionAble=b.CenturionAble,
 TenAble=b.TenAble, RegularAble=b.RegularAble, TempAble=b.TempAble
 FROM dbo.Guild g JOIN dbo.GuildEntryBaselineGuild b ON b.GID=g.GID WHERE g.GID=8371;
DELETE dbo.GuildEntryMutationAudit;
COMMIT TRANSACTION;
'@)
    "PASS $Label exact five signed masks, one Guild update, and unchanged foreign Guild"
}
