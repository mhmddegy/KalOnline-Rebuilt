# Disposable SQL acceptance of neutral ordinary secession. No processes/SQL on import.
# Main behavior is tied to D7 Original traces; canonical Data GuildSeceder SQL
# is an interoperability lead, not Original Data binary parity evidence.
function Initialize-SessionGuildSecession([string]$Database) {
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;SET XACT_ABORT ON;BEGIN TRANSACTION;
IF EXISTS(SELECT 1 FROM dbo.Player WHERE PID IN(8371,8372,8373) OR UID IN(9290,9291,9292))
 THROW 51000,'Guild secession reserved identities collide.',1;
CREATE TABLE dbo.Guild(GID int PRIMARY KEY,[Name] varchar(16),[Date] int,Exp int,TodayMessage varchar(180),
 Leader varchar(14),SubLeader varchar(14),Centurion varchar(14),Ten varchar(14),Regular varchar(14),Temp varchar(14),
 SubLeaderAble int,CenturionAble int,TenAble int,RegularAble int,TempAble int,AID int);
CREATE TABLE dbo.GuildMember(GID int,PID int,[Class] int,ConnectTell int,[Date] int,PRIMARY KEY(GID,PID));
INSERT dbo.Guild VALUES(8371,'FixtureGuild',123,0,'','Leader','Deputy','Cent','Ten','Member','Temp',1,2,4,8,16,0),
 (8373,'ForeignGuild',456,17,'Foreign text','FLeader','FDeputy','FCent','FTen','FMember','FTemp',16,8,4,2,1,0);
INSERT dbo.GuildMember VALUES(8371,8371,1,1,0),(8371,8372,6,0,0),(8373,8373,5,1,789);
SET IDENTITY_INSERT dbo.Player ON;
INSERT dbo.Player(UID,PID,[Name],Class,Specialty,[Level],GID,GRole,Strength,Health,Intelligence,Wisdom,Dexterity,
 CurHP,CurMP,PUPoint,SUPoint,[Map],X,Y,Z,Face,Hair,Exp,Rage)
VALUES(9290,8371,'GuildEntryA',0,0,2,8371,0,60,1,1,1,5,149,157,0,0,0,106496,7168,0,4,7,0,0),
 (9291,8372,'GuildLeaveB',0,0,2,8371,0,60,1,1,1,5,149,157,0,0,0,106528,7168,0,4,7,0,0),
 (9292,8373,'GuildForeign',0,0,2,0,255,60,1,1,1,5,77,88,0,5,0,106560,7168,0,6,8,17,9);
SET IDENTITY_INSERT dbo.Player OFF;
SELECT * INTO dbo.GuildSecessionBaselinePlayer FROM dbo.Player WHERE PID IN(8371,8372,8373);
SELECT * INTO dbo.GuildSecessionBaselineItem FROM dbo.Item;
SELECT * INTO dbo.GuildSecessionBaselineGuild FROM dbo.Guild;
SELECT * INTO dbo.GuildSecessionBaselineMember FROM dbo.GuildMember;
CREATE TABLE dbo.GuildSecessionPlayerAudit(AuditID int IDENTITY PRIMARY KEY,PID int,OldGID int,NewGID int,OtherFieldsChanged bit);
CREATE TABLE dbo.GuildSecessionMemberAudit(AuditID int IDENTITY PRIMARY KEY,PID int,OldGID int,NewGID int,OldDate int,NewDate int,OtherFieldsChanged bit);
CREATE TABLE dbo.GuildSecessionMutationAudit(AuditID int IDENTITY PRIMARY KEY,[TableName] varchar(16),InsertedRows int,DeletedRows int);
COMMIT TRANSACTION;
'@)
    Invoke-SessionFixtureSql $Database @('-Q', @'
CREATE TRIGGER dbo.AuditGuildSecessionPlayer ON dbo.Player AFTER UPDATE AS
BEGIN
 SET NOCOUNT ON;
 INSERT dbo.GuildSecessionPlayerAudit(PID,OldGID,NewGID,OtherFieldsChanged)
 SELECT i.PID,d.GID,i.GID,CASE WHEN EXISTS(
 SELECT i.UID,i.PID,i.Admin,i.[Name],i.Class,i.Specialty,i.[Level],i.Contribute,i.Exp,i.GRole,
 i.Strength,i.Health,i.Intelligence,i.Wisdom,i.Dexterity,i.CurHP,i.CurMP,i.PUPoint,i.SUPoint,i.Killed,i.[Map],i.X,i.Y,i.Z,i.Face,i.Hair,i.RevivalId,i.Rage
 EXCEPT SELECT d.UID,d.PID,d.Admin,d.[Name],d.Class,d.Specialty,d.[Level],d.Contribute,d.Exp,d.GRole,
 d.Strength,d.Health,d.Intelligence,d.Wisdom,d.Dexterity,d.CurHP,d.CurMP,d.PUPoint,d.SUPoint,d.Killed,d.[Map],d.X,d.Y,d.Z,d.Face,d.Hair,d.RevivalId,d.Rage
 ) THEN 1 ELSE 0 END FROM inserted i JOIN deleted d ON i.PID=d.PID WHERE i.PID IN(8371,8372,8373);
END;
'@)
    Invoke-SessionFixtureSql $Database @('-Q', @'
CREATE TRIGGER dbo.AuditGuildSecessionMember ON dbo.GuildMember AFTER INSERT,UPDATE,DELETE AS
BEGIN
 SET NOCOUNT ON;
 INSERT dbo.GuildSecessionMemberAudit(PID,OldGID,NewGID,OldDate,NewDate,OtherFieldsChanged)
 SELECT COALESCE(i.PID,d.PID),d.GID,i.GID,d.[Date],i.[Date],
 CASE WHEN i.PID IS NULL OR d.PID IS NULL OR EXISTS(SELECT i.[Class],i.ConnectTell EXCEPT SELECT d.[Class],d.ConnectTell) THEN 1 ELSE 0 END
 FROM inserted i FULL OUTER JOIN deleted d ON i.PID=d.PID;
END;
'@)
    foreach($table in @('Item','Guild','GuildMember')) {
        $scope=if($table -eq 'Item'){'WHERE EXISTS(SELECT 1 FROM inserted WHERE PID IN(8371,8372,8373)) OR EXISTS(SELECT 1 FROM deleted WHERE PID IN(8371,8372,8373))'}else{'WHERE EXISTS(SELECT 1 FROM inserted) OR EXISTS(SELECT 1 FROM deleted)'}
        Invoke-SessionFixtureSql $Database @('-Q', "CREATE TRIGGER dbo.AuditGuildSecession$table ON dbo.[$table] AFTER INSERT,UPDATE,DELETE AS BEGIN SET NOCOUNT ON;INSERT dbo.GuildSecessionMutationAudit([TableName],InsertedRows,DeletedRows) SELECT '$table',(SELECT COUNT(*) FROM inserted),(SELECT COUNT(*) FROM deleted) $scope;END;")
    }
}
function Initialize-SessionGuildSecessionAuth([string]$Database) {
    Invoke-SessionFixtureSql $Database @('-Q', "SET NOCOUNT ON;IF EXISTS(SELECT 1 FROM dbo.Login WHERE UID IN(9290,9291,9292) OR ID IN('guildentrya','guildleaveb')) THROW 51000,'Guild secession Auth identities collide.',1;INSERT dbo.Login(UID,ID,PWD,Birth,[Type],ExpTime) VALUES(9290,'guildentrya',0xFE1FFCB01F79,'19800101',8,0),(9291,'guildleaveb',0xFE1FFCB01F79,'19800101',8,0);")
}
function Write-SessionGuildSecessionFailure([string]$Database,[string]$Directory,[string]$Label) {
    $query=@'
SET NOCOUNT ON;
SELECT 'Player',* FROM dbo.Player WHERE PID IN(8371,8372,8373) ORDER BY PID;
SELECT 'BaselinePlayer',* FROM dbo.GuildSecessionBaselinePlayer ORDER BY PID;
SELECT 'Guild',* FROM dbo.Guild ORDER BY GID;
SELECT 'BaselineGuild',* FROM dbo.GuildSecessionBaselineGuild ORDER BY GID;
SELECT 'GuildMember',* FROM dbo.GuildMember ORDER BY GID,PID;
SELECT 'BaselineMember',* FROM dbo.GuildSecessionBaselineMember ORDER BY GID,PID;
SELECT 'Item',* FROM dbo.Item ORDER BY IID;
SELECT 'BaselineItem',* FROM dbo.GuildSecessionBaselineItem ORDER BY IID;
SELECT 'PlayerAudit',* FROM dbo.GuildSecessionPlayerAudit ORDER BY AuditID;
SELECT 'MemberAudit',* FROM dbo.GuildSecessionMemberAudit ORDER BY AuditID;
SELECT 'Mutation',* FROM dbo.GuildSecessionMutationAudit ORDER BY AuditID;
SELECT 'Log',MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4 FROM dbo.Log WHERE ID1 IN(8371,8372,8373,9290,9291,9292) OR ID2 IN(8371,8372,8373,9290,9291,9292);
SELECT 'Skill',* FROM dbo.Skill WHERE PID IN(8371,8372,8373);
SELECT 'Quest',* FROM dbo.Quest WHERE PID IN(8371,8372,8373);
SELECT 'MLM',* FROM dbo.MLM WHERE PID IN(8371,8372,8373);
SELECT 'Buff',* FROM dbo.BuffRemain WHERE PID IN(8371,8372,8373);
SELECT 'GuildCastle',* FROM dbo.GuildCastle;
SELECT 'GuildWar',* FROM dbo.GuildWar;
'@
    [IO.File]::WriteAllText((Join-Path $Directory "guild-secession-$Label-query.sql"),$query,[Text.UTF8Encoding]::new($false))
    try {$rows=@(Invoke-SessionFixtureSql $Database @('-Q',$query));[IO.File]::WriteAllLines((Join-Path $Directory "guild-secession-$Label-full-sql.txt"),[string[]]$rows,[Text.UTF8Encoding]::new($false))}catch{}
}
function Assert-SessionGuildSecession([string]$Database,[string]$Label,[string]$Directory,[string]$HarnessDirectory) {
    $bounds=[IO.File]::ReadAllText((Join-Path $HarnessDirectory 'guild-secession-time-bounds.txt')).Trim()
    if($bounds -cnotmatch '^([0-9]+)\|([0-9]+)$'){throw 'Missing exact secession request/result epoch bounds.'}
    $before=[long]$Matches[1];$after=[long]$Matches[2]
    if($after -lt $before -or $before -lt 0 -or $after -gt 4294708095){throw 'Invalid secession epoch bounds.'}
    [IO.File]::WriteAllText((Join-Path $Directory "guild-secession-$Label-time-bounds.txt"),$bounds,[Text.UTF8Encoding]::new($false))
    # Capture full evidence before any assertion/reset, including a failure.
    Write-SessionGuildSecessionFailure $Database $Directory $Label
    $query=@'
SET NOCOUNT ON;
DECLARE @deadline int=(SELECT NewDate FROM dbo.GuildSecessionMemberAudit WHERE PID=8372);
IF (SELECT COUNT(*) FROM dbo.GuildSecessionMemberAudit)<>1 OR NOT EXISTS(
 SELECT 1 FROM dbo.GuildSecessionMemberAudit WHERE PID=8372 AND OldGID=8371 AND NewGID=0 AND OldDate=0
 AND NewDate BETWEEN __LOW__ AND __HIGH__ AND OtherFieldsChanged=0)
 THROW 51000,'GuildMember must retain one row with exact GID0 and bounded three-day cooldown.',1;
IF (SELECT COUNT(*) FROM dbo.GuildSecessionMutationAudit)<>1 OR NOT EXISTS(
 SELECT 1 FROM dbo.GuildSecessionMutationAudit WHERE [TableName]='GuildMember' AND InsertedRows=1 AND DeletedRows=1)
 THROW 51000,'Expected exactly one member UPDATE and zero other guild/item mutations.',1;
IF (SELECT COUNT(*) FROM dbo.GuildSecessionPlayerAudit)<>4
 OR (SELECT COUNT(*) FROM dbo.GuildSecessionPlayerAudit WHERE PID=8371 AND OldGID=8371 AND NewGID=8371 AND OtherFieldsChanged=0)<>2
 OR (SELECT COUNT(*) FROM dbo.GuildSecessionPlayerAudit WHERE PID=8372 AND OldGID=8371 AND NewGID=0 AND OtherFieldsChanged=0)<>1
 OR (SELECT COUNT(*) FROM dbo.GuildSecessionPlayerAudit WHERE PID=8372 AND OldGID=0 AND NewGID=0 AND OtherFieldsChanged=0)<>1
 OR EXISTS(SELECT 1 FROM dbo.GuildSecessionPlayerAudit a JOIN dbo.GuildSecessionPlayerAudit b ON a.PID=b.PID
  WHERE a.PID=8372 AND a.OldGID=8371 AND b.OldGID=0 AND a.AuditID>b.AuditID)
 THROW 51000,'Expected exactly three unchanged saves and one preceding member PlayerGID update.',1;
SELECT * INTO #ExpectedPlayer FROM dbo.GuildSecessionBaselinePlayer;
UPDATE #ExpectedPlayer SET GID=0 WHERE PID=8372;
IF EXISTS(SELECT * FROM dbo.Player WHERE PID IN(8371,8372,8373) EXCEPT SELECT * FROM #ExpectedPlayer)
 OR EXISTS(SELECT * FROM #ExpectedPlayer EXCEPT SELECT * FROM dbo.Player WHERE PID IN(8371,8372,8373))
 THROW 51000,'Guild secession full29 Player rows differ beyond member GID.',1;
IF EXISTS(SELECT * FROM dbo.Item EXCEPT SELECT * FROM dbo.GuildSecessionBaselineItem)
 OR EXISTS(SELECT * FROM dbo.GuildSecessionBaselineItem EXCEPT SELECT * FROM dbo.Item)
 THROW 51000,'Guild secession global full17 Item rows differ.',1;
IF EXISTS(SELECT * FROM dbo.Guild EXCEPT SELECT * FROM dbo.GuildSecessionBaselineGuild)
 OR EXISTS(SELECT * FROM dbo.GuildSecessionBaselineGuild EXCEPT SELECT * FROM dbo.Guild)
 THROW 51000,'Guild secession changed owning or foreign guild rows.',1;
SELECT * INTO #ExpectedMember FROM dbo.GuildSecessionBaselineMember;
UPDATE #ExpectedMember SET GID=0,[Date]=@deadline WHERE PID=8372;
IF EXISTS(SELECT * FROM dbo.GuildMember EXCEPT SELECT * FROM #ExpectedMember)
 OR EXISTS(SELECT * FROM #ExpectedMember EXCEPT SELECT * FROM dbo.GuildMember)
 THROW 51000,'Guild secession deleted a member or changed foreign/member metadata.',1;
IF EXISTS(SELECT 1 FROM dbo.Skill WHERE PID IN(8371,8372,8373))
 OR EXISTS(SELECT 1 FROM dbo.Quest WHERE PID IN(8371,8372,8373))
 OR EXISTS(SELECT 1 FROM dbo.MLM WHERE PID IN(8371,8372,8373))
 OR EXISTS(SELECT 1 FROM dbo.BuffRemain WHERE PID IN(8371,8372,8373))
 OR EXISTS(SELECT 1 FROM dbo.GuildCastle) OR EXISTS(SELECT 1 FROM dbo.GuildWar)
 THROW 51000,'Guild secession changed unrelated collections or guild state.',1;
SELECT 'guild-secession|3saves|1PlayerGID|1MemberCooldown|0other';
'@
    $query=$query.Replace('__LOW__',[string]($before+259200)).Replace('__HIGH__',[string]($after+259200))
    $rows=@(Invoke-SessionFixtureSql $Database @('-Q',$query))
    [IO.File]::WriteAllLines((Join-Path $Directory "guild-secession-$Label-assertions.txt"),[string[]]$rows,[Text.UTF8Encoding]::new($false))
    if(($rows -join "`n") -cne 'guild-secession|3saves|1PlayerGID|1MemberCooldown|0other'){throw "$Label unexpected guild SQL acceptance output: $($rows -join ', ')"}
    # Reset only authored disposable actor state for the next Main configuration.
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;SET XACT_ABORT ON;BEGIN TRANSACTION;
UPDATE dbo.GuildMember SET GID=8371,[Date]=0 WHERE PID=8372;
UPDATE dbo.Player SET GID=8371 WHERE PID=8372;
DELETE dbo.GuildSecessionMemberAudit;DELETE dbo.GuildSecessionPlayerAudit;DELETE dbo.GuildSecessionMutationAudit;
COMMIT TRANSACTION;
'@)
    "PASS $Label guild secession3 exact saves,1PlayerGID/1retainedMemberCooldown,full29/17 and foreign/global preservation"
}
function Assert-SessionGuildSecessionLogs([string]$Directory) {
    $rows=@(Get-LogContents $Directory|Where-Object{$_ -cmatch '^(normal|error) LOG_DB\('}|Where-Object{
        $parts=$_.Substring($_.IndexOf('(')+1).TrimEnd(')').Split(',');if($parts.Count -ne 9){throw 'Malformed secession LOG_DB shape'}
        $parts[2] -in @('8371','8372','8373','9290','9291','9292') -or $parts[3] -in @('8371','8372','8373','9290','9291','9292')
    })
    if($rows.Count){throw "Guild secession emitted unexpected item/application audits: $($rows -join ', ')"}
    'PASS guild secession zero eligible nine-field text audits'
}
function Assert-SessionGuildSecessionSqlLogs([string]$Database) {
    $rows=@(Invoke-SessionFixtureSql $Database @('-Q','SET NOCOUNT ON;SELECT COUNT(*) FROM dbo.Log WHERE MainType<>8 AND (ID1 IN(8371,8372,8373,9290,9291,9292) OR ID2 IN(8371,8372,8373,9290,9291,9292));'))
    if(($rows -join '') -cne '0'){throw 'Guild secession emitted non-Auth SQL audits.'}
    'PASS guild secession zero eligible nine-field SQL audits'
}
