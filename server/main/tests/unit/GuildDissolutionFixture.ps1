function Assert-SessionGuildDissolution([string]$Database,[string]$Label,[string]$Directory,[string]$Work){
    $bounds=[IO.File]::ReadAllText((Join-Path $Work 'guild-dissolution-time-bounds.txt')).Trim()
    if($bounds -cnotmatch '^([0-9]+)\|([0-9]+)$'){throw 'Missing guild dissolution epoch bounds.'};$before=[long]$Matches[1];$after=[long]$Matches[2]
    if($after -lt $before -or $after -gt 4294708095){throw 'Invalid guild dissolution epoch bounds.'}
    $query=@'
SET NOCOUNT ON;
IF (SELECT COUNT(*) FROM dbo.GuildSecessionMemberAudit)<>3 OR
 (SELECT COUNT(*) FROM dbo.GuildSecessionMemberAudit WHERE PID IN(8371,8372,8374) AND OldGID=8371 AND NewGID=0 AND OldDate=0 AND NewDate BETWEEN __LOW__ AND __HIGH__ AND OtherFieldsChanged=0)<>3
 THROW 51000,'Dissolution member cooldowns differ.',1;
IF (SELECT COUNT(*) FROM dbo.GuildSecessionMutationAudit)<>2 OR
 (SELECT COUNT(*) FROM dbo.GuildSecessionMutationAudit WHERE [TableName]='Guild' AND InsertedRows=0 AND DeletedRows=1)<>1 OR
 (SELECT COUNT(*) FROM dbo.GuildSecessionMutationAudit WHERE [TableName]='GuildMember' AND InsertedRows=3 AND DeletedRows=3)<>1
 THROW 51000,'Dissolution statement effects differ.',1;
IF (SELECT COUNT(*) FROM dbo.GuildSecessionPlayerAudit)<>4 OR
 (SELECT COUNT(*) FROM dbo.GuildSecessionPlayerAudit WHERE PID IN(8371,8372) AND OldGID=8371 AND NewGID=0 AND OtherFieldsChanged=0)<>2 OR
 (SELECT COUNT(*) FROM dbo.GuildSecessionPlayerAudit WHERE PID IN(8371,8372) AND OldGID=0 AND NewGID=0 AND OtherFieldsChanged=0)<>2 OR
 (SELECT COUNT(*) FROM dbo.GuildRemovalOfflineAudit WHERE PID=8374 AND OldGID=8371 AND NewGID=0 AND OtherFieldsChanged=0)<>1
 THROW 51000,'Dissolution player detachment and saves differ.',1;
SELECT * INTO #ExpectedPlayer FROM dbo.GuildSecessionBaselinePlayer;UPDATE #ExpectedPlayer SET GID=0 WHERE PID IN(8371,8372,8374);
IF EXISTS(SELECT * FROM dbo.Player WHERE PID IN(8371,8372,8373,8374) EXCEPT SELECT * FROM #ExpectedPlayer) OR EXISTS(SELECT * FROM #ExpectedPlayer EXCEPT SELECT * FROM dbo.Player WHERE PID IN(8371,8372,8373,8374))
 OR EXISTS(SELECT * FROM dbo.Item EXCEPT SELECT * FROM dbo.GuildSecessionBaselineItem) OR EXISTS(SELECT * FROM dbo.GuildSecessionBaselineItem EXCEPT SELECT * FROM dbo.Item)
 OR EXISTS(SELECT * FROM dbo.Guild EXCEPT SELECT * FROM dbo.GuildSecessionBaselineGuild WHERE GID<>8371) OR EXISTS(SELECT * FROM dbo.GuildSecessionBaselineGuild WHERE GID<>8371 EXCEPT SELECT * FROM dbo.Guild)
 THROW 51000,'Dissolution Player, Item or remaining Guild rows differ.',1;
SELECT * INTO #ExpectedMember FROM dbo.GuildSecessionBaselineMember;
UPDATE e SET GID=0,[Date]=a.NewDate FROM #ExpectedMember e JOIN dbo.GuildSecessionMemberAudit a ON a.PID=e.PID WHERE e.PID IN(8371,8372,8374);
IF EXISTS(SELECT * FROM dbo.GuildMember EXCEPT SELECT * FROM #ExpectedMember) OR EXISTS(SELECT * FROM #ExpectedMember EXCEPT SELECT * FROM dbo.GuildMember) THROW 51000,'Dissolution Member rows differ.',1;
IF EXISTS(SELECT 1 FROM dbo.Log WHERE MainType<>8 AND (ID1 IN(8371,8372,8373,8374) OR ID2 IN(8371,8372,8373,8374))) THROW 51000,'Dissolution emitted unexpected SQL audit.',1;
SELECT 'guild-dissolution|1guild|3cooldowns|3detached|2saves|0other';
'@
    $query=$query.Replace('__LOW__',[string]($before+259200)).Replace('__HIGH__',[string]($after+259200))
    $rows=@(Invoke-SessionFixtureSql $Database @('-Q',$query));[IO.File]::WriteAllLines((Join-Path $Directory "guild-dissolution-$Label-sql.txt"),[string[]]$rows,[Text.UTF8Encoding]::new($false))
    if(($rows -join "`n") -cne 'guild-dissolution|1guild|3cooldowns|3detached|2saves|0other'){throw "$Label guild dissolution SQL differs."}
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;SET XACT_ABORT ON;BEGIN TRANSACTION;
INSERT dbo.Guild SELECT * FROM dbo.GuildSecessionBaselineGuild WHERE GID=8371;
UPDATE dbo.GuildMember SET GID=8371,[Date]=0 WHERE PID IN(8371,8372,8374);UPDATE dbo.Player SET GID=8371 WHERE PID IN(8371,8372,8374);
DELETE dbo.GuildSecessionMemberAudit;DELETE dbo.GuildSecessionPlayerAudit;DELETE dbo.GuildSecessionMutationAudit;DELETE dbo.GuildRemovalOfflineAudit;
COMMIT TRANSACTION;
'@)
    "PASS $Label guild dissolution, cooldowns and full-row preservation"
}
