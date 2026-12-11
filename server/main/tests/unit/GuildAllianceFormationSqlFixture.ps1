function Write-SessionGuildAllianceFormationFailure([string]$Database,[string]$Directory,[string]$Label){
    $rows=@(Invoke-SessionFixtureSql $Database @('-Q',"SET NOCOUNT ON;SELECT 'Player',* FROM dbo.Player WHERE PID IN(8420,8421,8422,9420,10420) ORDER BY PID;SELECT 'Guild',* FROM dbo.Guild ORDER BY GID;SELECT 'Member',* FROM dbo.GuildMember ORDER BY PID;SELECT 'Alliance',* FROM dbo.GuildAlliance;SELECT 'Audit',* FROM dbo.AllianceFormationAudit;SELECT 'Log',MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4 FROM dbo.Log WHERE MainType<>8 AND (ID1 IN(8420,8421,8422) OR ID2 IN(8420,8421,8422));"))
    [IO.File]::WriteAllLines((Join-Path $Directory "alliance-formation-$Label-failure.txt"),[string[]]$rows,[Text.UTF8Encoding]::new($false))
}
function Initialize-SessionGuildAllianceFormation([string]$Database){
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;SET XACT_ABORT ON;BEGIN TRANSACTION;
IF EXISTS(SELECT 1 FROM dbo.Player WHERE PID IN(8420,8421,8422,9420,10420) OR UID BETWEEN 9340 AND 9342) THROW 51000,'Alliance formation identities collide.',1;
CREATE TABLE dbo.Guild(GID int PRIMARY KEY,[Name] varchar(16),[Date] int,Exp int,TodayMessage varchar(180),Leader varchar(14),SubLeader varchar(14),Centurion varchar(14),Ten varchar(14),Regular varchar(14),Temp varchar(14),SubLeaderAble int,CenturionAble int,TenAble int,RegularAble int,TempAble int,AID int);
CREATE TABLE dbo.GuildMember(GID int,PID int,[Class] int,ConnectTell int,[Date] int,PRIMARY KEY(GID,PID));
CREATE TABLE dbo.GuildAlliance(GID1 int NOT NULL,GID2 int NOT NULL,GID3 int NOT NULL,GID4 int NOT NULL,GID5 int NOT NULL,GID6 int NOT NULL,GID7 int NOT NULL,GID8 int NOT NULL,[Date] int NOT NULL);
INSERT dbo.Guild VALUES(8420,'GuildVale',123,16000000,'','Leader','Deputy','Cent','Ten','Member','Temp',0,0,0,0,0,0),
 (8421,'GuildHolt',123,0,'','Leader','Deputy','Cent','Ten','Member','Temp',0,0,0,0,0,0),
 (8422,'GuildRidge',123,0,'','Leader','Deputy','Cent','Ten','Member','Temp',0,0,0,0,0,0);
INSERT dbo.GuildMember VALUES(8420,8420,1,1,0),(8420,9420,6,0,0),(8420,10420,6,0,0),(8421,8421,1,1,0),(8422,8422,1,1,0);
INSERT dbo.GuildAlliance VALUES(9900,9901,0,0,0,0,0,0,2147483645);
SET IDENTITY_INSERT dbo.Player ON;
INSERT dbo.Player(UID,PID,[Name],Class,Specialty,[Level],GID,GRole,Strength,Health,Intelligence,Wisdom,Dexterity,CurHP,CurMP,PUPoint,SUPoint,[Map],X,Y,Z,Face,Hair,Contribute,Exp,Rage)
VALUES(9340,8420,'ValeLeader',0,0,2,8420,0,60,1,1,1,5,149,157,0,0,0,106560,7168,0,4,7,400,0,0),
 (9341,8421,'HoltLeader',0,0,2,8421,0,60,1,1,1,5,149,157,0,0,0,108576,7168,0,4,7,0,0,0),
 (9342,8422,'RidgeLeader',0,0,2,8422,0,60,1,1,1,5,149,157,0,0,0,110624,7168,0,4,7,0,0,0),
 (0,9420,'ValeOne',0,0,2,8420,0,60,1,1,1,5,149,157,0,0,0,106560,7168,0,4,7,0,0,0),
 (0,10420,'ValeTwo',0,0,2,8420,0,60,1,1,1,5,149,157,0,0,0,106560,7168,0,4,7,0,0,0);
SET IDENTITY_INSERT dbo.Player OFF;
SELECT * INTO dbo.AllianceFormationBaselinePlayer FROM dbo.Player;SELECT * INTO dbo.AllianceFormationBaselineItem FROM dbo.Item;
SELECT * INTO dbo.AllianceFormationBaselineGuild FROM dbo.Guild;SELECT * INTO dbo.AllianceFormationBaselineMember FROM dbo.GuildMember;SELECT * INTO dbo.AllianceFormationBaselineAlliance FROM dbo.GuildAlliance;
CREATE TABLE dbo.AllianceFormationAudit(AuditID int IDENTITY PRIMARY KEY,[TableName] varchar(16),InsertedRows int,DeletedRows int);
COMMIT TRANSACTION;
'@)
    foreach($table in @('Guild','GuildMember','GuildAlliance')){
        Invoke-SessionFixtureSql $Database @('-Q',"CREATE TRIGGER dbo.AuditAllianceFormation$table ON dbo.[$table] AFTER INSERT,UPDATE,DELETE AS BEGIN SET NOCOUNT ON;INSERT dbo.AllianceFormationAudit SELECT '$table',(SELECT COUNT(*) FROM inserted),(SELECT COUNT(*) FROM deleted);END;")
    }
}
function Assert-SessionGuildAllianceFormation([string]$Database,[string]$Label,[string]$Directory,[string]$Work){
    $bounds=[IO.File]::ReadAllText((Join-Path $Work 'alliance-formation-date-bounds.txt')).Trim()
    if($bounds -cnotmatch '^([0-9]+)\|([0-9]+)\|([0-9]+)$'){throw 'Missing alliance formation epoch/date evidence.'};$before=[long]$Matches[1];$after=[long]$Matches[2];$date=[long]$Matches[3]
    if($date -lt $before+86400 -or $date -gt $after+86400){throw 'Alliance expiration outside observed one-day bounds.'}
    $query=@'
SET NOCOUNT ON;
SELECT * INTO #ExpectedGuild FROM dbo.AllianceFormationBaselineGuild;UPDATE #ExpectedGuild SET AID=8420 WHERE GID IN(8420,8421,8422);
IF EXISTS(SELECT * FROM dbo.Guild EXCEPT SELECT * FROM #ExpectedGuild) OR EXISTS(SELECT * FROM #ExpectedGuild EXCEPT SELECT * FROM dbo.Guild) THROW 51000,'Alliance formation guild rows differ.',1;
SELECT * INTO #ExpectedAlliance FROM dbo.AllianceFormationBaselineAlliance;INSERT #ExpectedAlliance VALUES(8420,8421,8422,0,0,0,0,0,__DATE__);
IF EXISTS(SELECT * FROM dbo.GuildAlliance EXCEPT SELECT * FROM #ExpectedAlliance) OR EXISTS(SELECT * FROM #ExpectedAlliance EXCEPT SELECT * FROM dbo.GuildAlliance) THROW 51000,'Alliance formation slots/date or foreign rows differ.',1;
IF EXISTS(SELECT * FROM dbo.GuildMember EXCEPT SELECT * FROM dbo.AllianceFormationBaselineMember) OR EXISTS(SELECT * FROM dbo.AllianceFormationBaselineMember EXCEPT SELECT * FROM dbo.GuildMember) OR EXISTS(SELECT * FROM dbo.Item EXCEPT SELECT * FROM dbo.AllianceFormationBaselineItem) OR EXISTS(SELECT * FROM dbo.AllianceFormationBaselineItem EXCEPT SELECT * FROM dbo.Item) THROW 51000,'Alliance formation member/item rows differ.',1;
IF EXISTS(SELECT * FROM dbo.Player WHERE PID<>4321 EXCEPT SELECT * FROM dbo.AllianceFormationBaselinePlayer WHERE PID<>4321) OR EXISTS(SELECT * FROM dbo.AllianceFormationBaselinePlayer WHERE PID<>4321 EXCEPT SELECT * FROM dbo.Player WHERE PID<>4321) THROW 51000,'Alliance formation player rows differ.',1;
IF (SELECT COUNT(*) FROM dbo.AllianceFormationAudit)<>6 OR (SELECT COUNT(*) FROM dbo.AllianceFormationAudit WHERE [TableName]='Guild' AND InsertedRows=1 AND DeletedRows=1)<>3 OR (SELECT COUNT(*) FROM dbo.AllianceFormationAudit WHERE [TableName]='GuildAlliance' AND InsertedRows=1 AND DeletedRows=0)<>1 OR (SELECT COUNT(*) FROM dbo.AllianceFormationAudit WHERE [TableName]='GuildAlliance' AND InsertedRows=1 AND DeletedRows=1)<>2 THROW 51000,'Alliance formation Data23/24 mutation counts differ.',1;
IF (SELECT COUNT(*) FROM dbo.Log WHERE MainType<>8 AND (ID1 IN(8420,8421,8422) OR ID2 IN(8420,8421,8422)))<>3 OR
 (SELECT COUNT(*) FROM dbo.Log WHERE MainType=11 AND LogType=33 AND ID1=8420 AND ID2=0 AND IID=0 AND Val1=__DATE__ AND Val2=0 AND Val3=0 AND Val4=0)<>1 OR
 (SELECT COUNT(*) FROM dbo.Log WHERE MainType=11 AND LogType=34 AND ID1=8420 AND ID2=8421 AND IID=0 AND Val1=1 AND Val2=0 AND Val3=0 AND Val4=0)<>1 OR
 (SELECT COUNT(*) FROM dbo.Log WHERE MainType=11 AND LogType=34 AND ID1=8420 AND ID2=8422 AND IID=0 AND Val1=2 AND Val2=0 AND Val3=0 AND Val4=0)<>1 THROW 51000,'Alliance formation SQL audit differs.',1;
SELECT 'alliance-formation|3guild-AID|1create|2slots|foreign-preserved|3-audits';
'@
    $rows=@(Invoke-SessionFixtureSql $Database @('-Q',$query.Replace('__DATE__',[string]$date)));[IO.File]::WriteAllLines((Join-Path $Directory "alliance-formation-$Label-sql.txt"),[string[]]$rows,[Text.UTF8Encoding]::new($false))
    if(($rows -join "`n") -cne 'alliance-formation|3guild-AID|1create|2slots|foreign-preserved|3-audits'){throw "$Label alliance formation SQL differs."}
    Invoke-SessionFixtureSql $Database @('-Q',@'
SET NOCOUNT ON;SET XACT_ABORT ON;BEGIN TRANSACTION;DELETE dbo.GuildAlliance WHERE GID1=8420;UPDATE dbo.Guild SET AID=0 WHERE GID IN(8420,8421,8422);DELETE dbo.AllianceFormationAudit;DELETE dbo.Log WHERE MainType<>8 AND (ID1 IN(8420,8421,8422) OR ID2 IN(8420,8421,8422));COMMIT TRANSACTION;
'@)
    "PASS $Label founding and expanded alliance SQL full-row preservation"
}
