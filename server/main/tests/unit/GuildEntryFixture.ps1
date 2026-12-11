# Disposable normal no-alliance guild entry. Importing starts no processes/SQL.
function Initialize-SessionGuildEntry([string]$Database) {
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;SET XACT_ABORT ON;BEGIN TRANSACTION;
IF EXISTS(SELECT 1 FROM dbo.Player WHERE PID IN(8371,8372) OR UID IN(9290,9291))
 THROW 51000,'Guild entry reserved identities collide.',1;
CREATE TABLE dbo.Guild(GID int PRIMARY KEY,[Name] varchar(16),[Date] int,Exp int,TodayMessage varchar(180),
 Leader varchar(14),SubLeader varchar(14),Centurion varchar(14),Ten varchar(14),Regular varchar(14),Temp varchar(14),
 SubLeaderAble int,CenturionAble int,TenAble int,RegularAble int,TempAble int,AID int);
CREATE TABLE dbo.GuildMember(GID int,PID int,[Class] int,ConnectTell int,[Date] int,PRIMARY KEY(GID,PID));
INSERT dbo.Guild VALUES(8371,'FixtureGuild',123,0,'','Leader','Deputy','Cent','Ten','Member','Temp',1,2,4,8,16,0);
INSERT dbo.GuildMember VALUES(8371,8371,1,1,0);
SET IDENTITY_INSERT dbo.Player ON;
INSERT dbo.Player(UID,PID,[Name],Class,Specialty,[Level],GID,GRole,Strength,Health,Intelligence,Wisdom,Dexterity,
 CurHP,CurMP,PUPoint,SUPoint,[Map],X,Y,Z,Face,Hair,Exp,Rage)
VALUES(9290,8371,'GuildEntryA',0,0,2,8371,0,60,1,1,1,5,149,157,0,0,0,106496,7168,0,4,7,0,0),
 (9291,8372,'GuildForeign',0,0,2,0,255,60,1,1,1,5,77,88,0,5,0,106560,7168,0,6,8,17,9);
SET IDENTITY_INSERT dbo.Player OFF;
SELECT * INTO dbo.GuildEntryBaselinePlayer FROM dbo.Player WHERE PID IN(8371,8372);
SELECT * INTO dbo.GuildEntryBaselineItem FROM dbo.Item;
SELECT * INTO dbo.GuildEntryBaselineGuild FROM dbo.Guild;
SELECT * INTO dbo.GuildEntryBaselineMember FROM dbo.GuildMember;
CREATE TABLE dbo.GuildEntrySaveAudit(AuditID int IDENTITY PRIMARY KEY,PID int,OtherFieldsChanged bit);
CREATE TABLE dbo.GuildEntryMutationAudit(AuditID int IDENTITY PRIMARY KEY,[TableName] varchar(16),InsertedRows int,DeletedRows int);
COMMIT TRANSACTION;
'@)
    Invoke-SessionFixtureSql $Database @('-Q', @'
CREATE TRIGGER dbo.AuditGuildEntrySave ON dbo.Player AFTER UPDATE AS
BEGIN
 SET NOCOUNT ON;
 INSERT dbo.GuildEntrySaveAudit(PID,OtherFieldsChanged)
 SELECT i.PID,CASE WHEN EXISTS(
 SELECT i.UID,i.PID,i.Admin,i.[Name],i.Class,i.Specialty,i.[Level],i.Contribute,i.Exp,i.GID,i.GRole,
 i.Strength,i.Health,i.Intelligence,i.Wisdom,i.Dexterity,i.CurHP,i.CurMP,i.PUPoint,i.SUPoint,i.Killed,i.[Map],i.X,i.Y,i.Z,i.Face,i.Hair,i.RevivalId,i.Rage
 EXCEPT SELECT d.UID,d.PID,d.Admin,d.[Name],d.Class,d.Specialty,d.[Level],d.Contribute,d.Exp,d.GID,d.GRole,
 d.Strength,d.Health,d.Intelligence,d.Wisdom,d.Dexterity,d.CurHP,d.CurMP,d.PUPoint,d.SUPoint,d.Killed,d.[Map],d.X,d.Y,d.Z,d.Face,d.Hair,d.RevivalId,d.Rage
 ) THEN 1 ELSE 0 END FROM inserted i JOIN deleted d ON i.PID=d.PID WHERE i.PID IN(8371,8372);
END;
'@)
    foreach($table in @('Item','Guild','GuildMember')) {
        # The ordinary harness separately verifies every Item field for its
        # deposit/withdrawal/wallet operations, then strictly restores those rows.
        # This zero-mutation Item observer owns the guild actor and foreign PID;
        # Guild/Member observers and the later full17 Item equality stay global.
        $scope=if($table -eq 'Item'){'WHERE EXISTS(SELECT 1 FROM inserted WHERE PID IN(8371,8372)) OR EXISTS(SELECT 1 FROM deleted WHERE PID IN(8371,8372))'}else{'WHERE EXISTS(SELECT 1 FROM inserted) OR EXISTS(SELECT 1 FROM deleted)'}
        Invoke-SessionFixtureSql $Database @('-Q', "CREATE TRIGGER dbo.AuditGuildEntry$table ON dbo.[$table] AFTER INSERT,UPDATE,DELETE AS BEGIN SET NOCOUNT ON;INSERT dbo.GuildEntryMutationAudit([TableName],InsertedRows,DeletedRows) SELECT '$table',(SELECT COUNT(*) FROM inserted),(SELECT COUNT(*) FROM deleted) $scope;END;")
    }
}
function Initialize-SessionGuildEntryAuth([string]$Database) {
    Invoke-SessionFixtureSql $Database @('-Q', "SET NOCOUNT ON;IF EXISTS(SELECT 1 FROM dbo.Login WHERE UID IN(9290,9291) OR ID='guildentrya') THROW 51000,'Guild Auth identity collision.',1;INSERT dbo.Login(UID,ID,PWD,Birth,[Type],ExpTime) VALUES(9290,'guildentrya',0xFE1FFCB01F79,'19800101',8,0);")
}
function Write-SessionGuildEntryFailure([string]$Database,[string]$Directory,[string]$Label) {
    $query=@'
SET NOCOUNT ON;
SELECT 'Player',* FROM dbo.Player WHERE PID IN(8371,8372) ORDER BY PID;
SELECT 'BaselinePlayer',* FROM dbo.GuildEntryBaselinePlayer ORDER BY PID;
SELECT 'Guild',* FROM dbo.Guild ORDER BY GID;
SELECT 'GuildMember',* FROM dbo.GuildMember ORDER BY GID,PID;
SELECT 'Item',* FROM dbo.Item ORDER BY IID;
SELECT 'Save',* FROM dbo.GuildEntrySaveAudit ORDER BY AuditID;
SELECT 'Mutation',* FROM dbo.GuildEntryMutationAudit ORDER BY AuditID;
SELECT 'Log',MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4 FROM dbo.Log WHERE ID1 IN(8371,8372,9290,9291) OR ID2 IN(8371,8372,9290,9291);
SELECT 'Skill',* FROM dbo.Skill WHERE PID IN(8371,8372);
SELECT 'Quest',* FROM dbo.Quest WHERE PID IN(8371,8372);
SELECT 'MLM',* FROM dbo.MLM WHERE PID IN(8371,8372);
SELECT 'Buff',* FROM dbo.BuffRemain WHERE PID IN(8371,8372);
SELECT 'GuildCastle',* FROM dbo.GuildCastle;
SELECT 'GuildWar',* FROM dbo.GuildWar;
'@
    [IO.File]::WriteAllText((Join-Path $Directory 'guild-entry-failure-query.sql'),$query,[Text.UTF8Encoding]::new($false))
    try {$rows=@(Invoke-SessionFixtureSql $Database @('-Q',$query));[IO.File]::WriteAllLines((Join-Path $Directory 'guild-entry-failure-sql.txt'),[string[]]$rows,[Text.UTF8Encoding]::new($false))}catch{}
}
function Assert-SessionGuildEntry([string]$Database,[string]$Label,[string]$Directory) {
    $rows=@(Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
IF EXISTS(SELECT * FROM dbo.Player WHERE PID IN(8371,8372) EXCEPT SELECT * FROM dbo.GuildEntryBaselinePlayer)
 OR EXISTS(SELECT * FROM dbo.GuildEntryBaselinePlayer EXCEPT SELECT * FROM dbo.Player WHERE PID IN(8371,8372))
 THROW 51000,'Guild full29 Player fields differ.',1;
IF EXISTS(SELECT * FROM dbo.Item EXCEPT SELECT * FROM dbo.GuildEntryBaselineItem)
 OR EXISTS(SELECT * FROM dbo.GuildEntryBaselineItem EXCEPT SELECT * FROM dbo.Item)
 THROW 51000,'Guild global full17 Item fields differ.',1;
IF EXISTS(SELECT * FROM dbo.Guild EXCEPT SELECT * FROM dbo.GuildEntryBaselineGuild)
 OR EXISTS(SELECT * FROM dbo.GuildEntryBaselineGuild EXCEPT SELECT * FROM dbo.Guild)
 OR EXISTS(SELECT * FROM dbo.GuildMember EXCEPT SELECT * FROM dbo.GuildEntryBaselineMember)
 OR EXISTS(SELECT * FROM dbo.GuildEntryBaselineMember EXCEPT SELECT * FROM dbo.GuildMember)
 THROW 51000,'Read-only guild/member state changed.',1;
SELECT PID,OtherFieldsChanged FROM dbo.GuildEntrySaveAudit ORDER BY AuditID;
SELECT COUNT(*) FROM dbo.GuildEntryMutationAudit;
SELECT (SELECT COUNT(*) FROM dbo.Skill WHERE PID IN(8371,8372))+(SELECT COUNT(*) FROM dbo.Quest WHERE PID IN(8371,8372))+
 (SELECT COUNT(*) FROM dbo.MLM WHERE PID IN(8371,8372))+(SELECT COUNT(*) FROM dbo.BuffRemain WHERE PID IN(8371,8372))+
 (SELECT COUNT(*) FROM dbo.GuildCastle)+(SELECT COUNT(*) FROM dbo.GuildWar);
'@))
    [IO.File]::WriteAllLines((Join-Path $Directory ("guild-entry-sql-$Label.txt")),[string[]]$rows,[Text.UTF8Encoding]::new($false))
    if(($rows -join "`n") -cne "8371|0`n8371|0`n0`n0"){throw "$Label guild two saves/zero mutations/collections differ: $($rows -join ', ')"}
    Invoke-SessionFixtureSql $Database @('-Q','DELETE dbo.GuildEntrySaveAudit;')
    "PASS $Label guild cold/cache;two exact29-field saves,full17 Item baseline,foreign and read-only guild preservation"
}
function Assert-SessionGuildEntryLogs([string]$Directory) {
    $rows=@(Get-LogContents $Directory|Where-Object{$_ -cmatch '^(normal|error) LOG_DB\('}|Where-Object{
        $parts=$_.Substring($_.IndexOf('(')+1).TrimEnd(')').Split(',');if($parts.Count -ne 9){throw 'Malformed guild LOG_DB shape'}
        $parts[2] -in @('8371','8372') -or $parts[3] -in @('8371','8372')
    })
    if($rows.Count){throw "Read-only guild flow emitted item/application audits: $($rows -join ', ')"}
    'PASS guild zero eligible nine-field text audits'
}
function Assert-SessionGuildEntrySqlLogs([string]$Database) {
    $rows=@(Invoke-SessionFixtureSql $Database @('-Q','SET NOCOUNT ON;SELECT COUNT(*) FROM dbo.Log WHERE MainType<>8 AND (ID1 IN(8371,8372) OR ID2 IN(8371,8372));'))
    if(($rows -join '') -cne '0'){throw 'Read-only guild flow emitted non-Auth SQL audits.'}
    'PASS guild zero eligible nine-field SQL audits'
}
