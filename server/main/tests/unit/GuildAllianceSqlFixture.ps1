function Write-SessionGuildAllianceFailure([string]$Database,[string]$Directory,[string]$Label){
    $rows=@(Invoke-SessionFixtureSql $Database @('-Q',"SET NOCOUNT ON;SELECT 'Player',* FROM dbo.Player WHERE PID BETWEEN 8420 AND 8423 ORDER BY PID;SELECT 'Guild',* FROM dbo.Guild ORDER BY GID;SELECT 'Member',* FROM dbo.GuildMember ORDER BY PID;SELECT 'Alliance',* FROM dbo.GuildAlliance;"))
    [IO.File]::WriteAllLines((Join-Path $Directory "guild-alliance-$Label-failure.txt"),[string[]]$rows,[Text.UTF8Encoding]::new($false))
}
function Initialize-SessionGuildAlliance([string]$Database){
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;SET XACT_ABORT ON;BEGIN TRANSACTION;
IF EXISTS(SELECT 1 FROM dbo.Player WHERE PID BETWEEN 8420 AND 8423 OR UID BETWEEN 9340 AND 9343) THROW 51000,'Alliance fixture identities collide.',1;
CREATE TABLE dbo.Guild(GID int PRIMARY KEY,[Name] varchar(16),[Date] int,Exp int,TodayMessage varchar(180),Leader varchar(14),SubLeader varchar(14),Centurion varchar(14),Ten varchar(14),Regular varchar(14),Temp varchar(14),SubLeaderAble int,CenturionAble int,TenAble int,RegularAble int,TempAble int,AID int);
CREATE TABLE dbo.GuildMember(GID int,PID int,[Class] int,ConnectTell int,[Date] int,PRIMARY KEY(GID,PID));
CREATE TABLE dbo.GuildAlliance(GID1 int NOT NULL,GID2 int NOT NULL,GID3 int NOT NULL,GID4 int NOT NULL,GID5 int NOT NULL,GID6 int NOT NULL,GID7 int NOT NULL,GID8 int NOT NULL,[Date] int NOT NULL);
INSERT dbo.Guild VALUES(8420,'AllianceOak',123,0,'','Leader','Deputy','Cent','Ten','Member','Temp',0,0,0,0,0,8420),
 (8421,'AllianceAsh',123,0,'','Leader','Deputy','Cent','Ten','Member','Temp',0,0,0,0,0,8420),
 (8422,'AllianceElm',123,0,'','Leader','Deputy','Cent','Ten','Member','Temp',0,0,0,0,0,8420);
INSERT dbo.GuildMember VALUES(8420,8420,1,1,0),(8421,8421,1,1,0),(8422,8422,1,1,0);
INSERT dbo.GuildAlliance VALUES(8420,8421,8422,0,0,0,0,0,2147483646),(9900,9901,0,0,0,0,0,0,2147483645);
SET IDENTITY_INSERT dbo.Player ON;
INSERT dbo.Player(UID,PID,[Name],Class,Specialty,[Level],GID,GRole,Strength,Health,Intelligence,Wisdom,Dexterity,CurHP,CurMP,PUPoint,SUPoint,[Map],X,Y,Z,Face,Hair,Exp,Rage)
VALUES(9340,8420,'OakOwner',0,0,2,8420,0,60,1,1,1,5,149,157,0,0,0,106560,7168,0,4,7,0,0),
 (9341,8421,'AshOwner',0,0,2,8421,0,60,1,1,1,5,149,157,0,0,0,108576,7168,0,4,7,0,0),
 (9342,8422,'ElmOwner',0,0,2,8422,0,60,1,1,1,5,149,157,0,0,0,110624,7168,0,4,7,0,0),
 (9343,8423,'OutsideOwner',0,0,2,0,0,60,1,1,1,5,149,157,0,0,0,112672,7168,0,4,7,0,0);
SET IDENTITY_INSERT dbo.Player OFF;
SELECT * INTO dbo.AllianceSessionBaselinePlayer FROM dbo.Player;SELECT * INTO dbo.AllianceSessionBaselineItem FROM dbo.Item;
SELECT * INTO dbo.AllianceSessionBaselineGuild FROM dbo.Guild;SELECT * INTO dbo.AllianceSessionBaselineMember FROM dbo.GuildMember;SELECT * INTO dbo.AllianceSessionBaselineAlliance FROM dbo.GuildAlliance;
CREATE TABLE dbo.AllianceSessionAudit([TableName] varchar(16),InsertedRows int,DeletedRows int);
COMMIT TRANSACTION;
'@)
    foreach($table in @('Guild','GuildMember','GuildAlliance')){
        Invoke-SessionFixtureSql $Database @('-Q',"CREATE TRIGGER dbo.AuditAllianceSession$table ON dbo.[$table] AFTER INSERT,UPDATE,DELETE AS BEGIN SET NOCOUNT ON; INSERT dbo.AllianceSessionAudit SELECT '$table',(SELECT COUNT(*) FROM inserted),(SELECT COUNT(*) FROM deleted);END;")
    }
}
function Assert-SessionGuildAlliance([string]$Database,[string]$Label,[string]$Directory){
    $rows=@(Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
IF EXISTS(SELECT * FROM dbo.Player WHERE PID<>4321 EXCEPT SELECT * FROM dbo.AllianceSessionBaselinePlayer WHERE PID<>4321) OR EXISTS(SELECT * FROM dbo.AllianceSessionBaselinePlayer WHERE PID<>4321 EXCEPT SELECT * FROM dbo.Player WHERE PID<>4321) THROW 51000,'Alliance player rows differ.',1;
IF EXISTS(SELECT * FROM dbo.Item EXCEPT SELECT * FROM dbo.AllianceSessionBaselineItem) OR EXISTS(SELECT * FROM dbo.AllianceSessionBaselineItem EXCEPT SELECT * FROM dbo.Item) THROW 51000,'Alliance item rows differ.',1;
IF EXISTS(SELECT * FROM dbo.Guild EXCEPT SELECT * FROM dbo.AllianceSessionBaselineGuild) OR EXISTS(SELECT * FROM dbo.AllianceSessionBaselineGuild EXCEPT SELECT * FROM dbo.Guild) THROW 51000,'Alliance guild rows differ.',1;
IF EXISTS(SELECT * FROM dbo.GuildMember EXCEPT SELECT * FROM dbo.AllianceSessionBaselineMember) OR EXISTS(SELECT * FROM dbo.AllianceSessionBaselineMember EXCEPT SELECT * FROM dbo.GuildMember) THROW 51000,'Alliance member rows differ.',1;
IF EXISTS(SELECT * FROM dbo.GuildAlliance EXCEPT SELECT * FROM dbo.AllianceSessionBaselineAlliance) OR EXISTS(SELECT * FROM dbo.AllianceSessionBaselineAlliance EXCEPT SELECT * FROM dbo.GuildAlliance) THROW 51000,'Alliance rows differ.',1;
IF EXISTS(SELECT 1 FROM dbo.AllianceSessionAudit) THROW 51000,'Alliance chat attempted a guild/alliance mutation.',1;
IF EXISTS(SELECT 1 FROM dbo.Log WHERE MainType<>8 AND (ID1 BETWEEN 8420 AND 8423 OR ID2 BETWEEN 8420 AND 8423)) THROW 51000,'Alliance chat emitted an unexpected SQL audit.',1;
SELECT 'alliance|3guilds|3descriptors|foreign-preserved|no-audit';
'@))
    [IO.File]::WriteAllLines((Join-Path $Directory "guild-alliance-$Label-sql.txt"),[string[]]$rows,[Text.UTF8Encoding]::new($false))
    if(($rows -join "`n") -cne 'alliance|3guilds|3descriptors|foreign-preserved|no-audit'){throw "$Label alliance SQL differs."}
    "PASS $Label alliance SQL full rows and no unexpected audit"
}
