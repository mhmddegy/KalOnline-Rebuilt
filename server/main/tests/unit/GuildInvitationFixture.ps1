# Neutral invitation SQL fixture. Import performs no SQL/process work.
# Matching MainD7 observed903/40/10/43; fresh F5 Data40 only checks cooldown.
# F5 Data43 inserts rank6,ConnectTell1,date0 then updates Player.GID.
# Independent disposable catalog: prior guild identities9290..92/8371..73
# are deliberately reused. Readback/fence callbacks reserve1c00..03.
function Initialize-SessionGuildInvitation([string]$Database) {
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;SET XACT_ABORT ON;BEGIN TRANSACTION;
IF EXISTS(SELECT 1 FROM dbo.Player WHERE PID IN(8371,8372,8373) OR UID IN(9290,9291,9292))
 THROW 51000,'Guild invitation identities collide.',1;
CREATE TABLE dbo.Guild(GID int PRIMARY KEY,[Name] varchar(16),[Date] int,Exp int,TodayMessage varchar(180),
 Leader varchar(14),SubLeader varchar(14),Centurion varchar(14),Ten varchar(14),Regular varchar(14),Temp varchar(14),
 SubLeaderAble int,CenturionAble int,TenAble int,RegularAble int,TempAble int,AID int);
CREATE TABLE dbo.GuildMember(GID int,PID int,[Class] int,ConnectTell int,[Date] int,PRIMARY KEY(GID,PID));
INSERT dbo.Guild VALUES(8371,'FixtureGuild',123,0,'','Leader','Deputy','Cent','Ten','Member','Temp',1,2,4,8,16,0),
 (8373,'ForeignGuild',456,17,'Foreign text','FLeader','FDeputy','FCent','FTen','FMember','FTemp',16,8,4,2,1,0);
-- Target has no row, including no GID0 cooldown tombstone: Data40 mutateszero.
INSERT dbo.GuildMember VALUES(8371,8371,1,1,0),(8373,8373,5,1,789);
SET IDENTITY_INSERT dbo.Player ON;
INSERT dbo.Player(UID,PID,[Name],Class,Specialty,[Level],GID,GRole,Strength,Health,Intelligence,Wisdom,Dexterity,
 CurHP,CurMP,PUPoint,SUPoint,[Map],X,Y,Z,Face,Hair,Exp,Rage)
VALUES(9290,8371,'GuildEntryA',0,0,2,8371,0,60,1,1,1,5,149,157,0,0,0,106496,7168,0,4,7,0,0),
 (9291,8372,'GuildJoinB',0,0,2,0,0,60,1,1,1,5,149,157,0,0,0,106528,7168,0,4,7,0,0),
 (9292,8373,'GuildForeign',0,0,2,0,255,60,1,1,1,5,77,88,0,5,0,106560,7168,0,6,8,17,9);
SET IDENTITY_INSERT dbo.Player OFF;
SELECT * INTO dbo.GuildInvitationBaselinePlayer FROM dbo.Player WHERE PID IN(8371,8372,8373);
SELECT * INTO dbo.GuildInvitationBaselineItem FROM dbo.Item;
SELECT * INTO dbo.GuildInvitationBaselineGuild FROM dbo.Guild;
SELECT * INTO dbo.GuildInvitationBaselineMember FROM dbo.GuildMember;
CREATE TABLE dbo.GuildInvitationAudit(AuditID int IDENTITY PRIMARY KEY,[TableName] varchar(16),PID int NULL,
 OldGID int NULL,NewGID int NULL,OldClass int NULL,NewClass int NULL,OldTell int NULL,NewTell int NULL,
 OldDate int NULL,NewDate int NULL,InsertedRows int,DeletedRows int,OtherFieldsChanged bit);
COMMIT TRANSACTION;
'@)
    Invoke-SessionFixtureSql $Database @('-Q', @'
CREATE TRIGGER dbo.AuditGuildInvitationPlayer ON dbo.Player AFTER UPDATE AS
BEGIN
 SET NOCOUNT ON;
 INSERT dbo.GuildInvitationAudit([TableName],PID,OldGID,NewGID,InsertedRows,DeletedRows,OtherFieldsChanged)
 SELECT 'Player',i.PID,d.GID,i.GID,1,1,CASE WHEN EXISTS(
 SELECT i.UID,i.PID,i.Admin,i.[Name],i.Class,i.Specialty,i.[Level],i.Contribute,i.Exp,i.GRole,
 i.Strength,i.Health,i.Intelligence,i.Wisdom,i.Dexterity,i.CurHP,i.CurMP,i.PUPoint,i.SUPoint,i.Killed,i.[Map],i.X,i.Y,i.Z,i.Face,i.Hair,i.RevivalId,i.Rage
 EXCEPT SELECT d.UID,d.PID,d.Admin,d.[Name],d.Class,d.Specialty,d.[Level],d.Contribute,d.Exp,d.GRole,
 d.Strength,d.Health,d.Intelligence,d.Wisdom,d.Dexterity,d.CurHP,d.CurMP,d.PUPoint,d.SUPoint,d.Killed,d.[Map],d.X,d.Y,d.Z,d.Face,d.Hair,d.RevivalId,d.Rage
 ) THEN 1 ELSE 0 END FROM inserted i JOIN deleted d ON i.PID=d.PID WHERE i.PID IN(8371,8372,8373);
END;
'@)
    Invoke-SessionFixtureSql $Database @('-Q', @'
CREATE TRIGGER dbo.AuditGuildInvitationMember ON dbo.GuildMember AFTER INSERT,UPDATE,DELETE AS
BEGIN
 SET NOCOUNT ON;
 INSERT dbo.GuildInvitationAudit([TableName],PID,OldGID,NewGID,OldClass,NewClass,OldTell,NewTell,OldDate,NewDate,InsertedRows,DeletedRows,OtherFieldsChanged)
 SELECT 'GuildMember',COALESCE(i.PID,d.PID),d.GID,i.GID,d.[Class],i.[Class],d.ConnectTell,i.ConnectTell,d.[Date],i.[Date],
 CASE WHEN i.PID IS NULL THEN 0 ELSE 1 END,CASE WHEN d.PID IS NULL THEN 0 ELSE 1 END,
 CASE WHEN i.PID IS NULL OR d.PID IS NULL OR EXISTS(SELECT i.[Class],i.ConnectTell EXCEPT SELECT d.[Class],d.ConnectTell) THEN 1 ELSE 0 END
 FROM inserted i FULL OUTER JOIN deleted d ON i.PID=d.PID;
END;
'@)
    foreach($table in @('Item','Guild')) {
        $scope=if($table-eq'Item'){'WHERE EXISTS(SELECT 1 FROM inserted WHERE PID IN(8371,8372,8373)) OR EXISTS(SELECT 1 FROM deleted WHERE PID IN(8371,8372,8373))'}else{'WHERE EXISTS(SELECT 1 FROM inserted) OR EXISTS(SELECT 1 FROM deleted)'}
        Invoke-SessionFixtureSql $Database @('-Q', "CREATE TRIGGER dbo.AuditGuildInvitation$table ON dbo.[$table] AFTER INSERT,UPDATE,DELETE AS BEGIN SET NOCOUNT ON;INSERT dbo.GuildInvitationAudit([TableName],InsertedRows,DeletedRows,OtherFieldsChanged) SELECT '$table',(SELECT COUNT(*) FROM inserted),(SELECT COUNT(*) FROM deleted),1 $scope;END;")
    }
}
function Initialize-SessionGuildInvitationAuth([string]$Database) {
    # Dedicated Auth fixture credential hash is secret; scripted Original used fixturepass.
    Invoke-SessionFixtureSql $Database @('-Q', "SET NOCOUNT ON;IF EXISTS(SELECT 1 FROM dbo.Login WHERE UID IN(9290,9291,9292) OR ID IN('guildentrya','guildjoinb')) THROW 51000,'Guild invitation Auth identities collide.',1;INSERT dbo.Login(UID,ID,PWD,Birth,[Type],ExpTime) VALUES(9290,'guildentrya',0xFE1FFCB01F79,'19800101',8,0),(9291,'guildjoinb',0xFE1FFCB01F79,'19800101',8,0);")
}
function Write-SessionGuildInvitationFailure([string]$Database,[string]$Directory,[string]$Label) {
    $query=@'
SET NOCOUNT ON;
SELECT 'Player',* FROM dbo.Player WHERE PID IN(8371,8372,8373) ORDER BY PID;
SELECT 'BaselinePlayer',* FROM dbo.GuildInvitationBaselinePlayer ORDER BY PID;
SELECT 'Guild',* FROM dbo.Guild ORDER BY GID;
SELECT 'BaselineGuild',* FROM dbo.GuildInvitationBaselineGuild ORDER BY GID;
SELECT 'Member',* FROM dbo.GuildMember ORDER BY GID,PID;
SELECT 'BaselineMember',* FROM dbo.GuildInvitationBaselineMember ORDER BY GID,PID;
SELECT 'Item',* FROM dbo.Item ORDER BY IID;
SELECT 'BaselineItem',* FROM dbo.GuildInvitationBaselineItem ORDER BY IID;
SELECT 'Audit',* FROM dbo.GuildInvitationAudit ORDER BY AuditID;
SELECT 'Log',MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4 FROM dbo.Log WHERE ID1 IN(8371,8372,8373,9290,9291,9292) OR ID2 IN(8371,8372,8373,9290,9291,9292);
SELECT 'Skill',* FROM dbo.Skill WHERE PID IN(8371,8372,8373);
SELECT 'Quest',* FROM dbo.Quest WHERE PID IN(8371,8372,8373);
SELECT 'MLM',* FROM dbo.MLM WHERE PID IN(8371,8372,8373);
SELECT 'Buff',* FROM dbo.BuffRemain WHERE PID IN(8371,8372,8373);
SELECT 'Castle',* FROM dbo.GuildCastle;SELECT 'War',* FROM dbo.GuildWar;
'@
    [IO.File]::WriteAllText((Join-Path $Directory "guild-invitation-$Label-query.sql"),$query,[Text.UTF8Encoding]::new($false))
    try{$rows=@(Invoke-SessionFixtureSql $Database @('-Q',$query));[IO.File]::WriteAllLines((Join-Path $Directory "guild-invitation-$Label-full-sql.txt"),[string[]]$rows,[Text.UTF8Encoding]::new($false))}catch{}
}
function Assert-SessionGuildInvitation([string]$Database,[string]$Label,[string]$Directory) {
    # Caller fences GID/PID queues and completes full29 Data readbacks before reset.
    # Three entered retirements save; extra loaded-only reload adds Authpair4, no4thsave.
    Write-SessionGuildInvitationFailure $Database $Directory $Label
    $query=@'
SET NOCOUNT ON;
IF (SELECT COUNT(*) FROM dbo.GuildInvitationAudit)<>5
 OR (SELECT COUNT(*) FROM dbo.GuildInvitationAudit WHERE [TableName]='GuildMember')<>1
 OR NOT EXISTS(SELECT 1 FROM dbo.GuildInvitationAudit WHERE [TableName]='GuildMember' AND PID=8372
  AND OldGID IS NULL AND NewGID=8371 AND OldClass IS NULL AND NewClass=6 AND OldTell IS NULL AND NewTell=1
  AND OldDate IS NULL AND NewDate=0 AND InsertedRows=1 AND DeletedRows=0)
 THROW 51000,'Data40 must mutatezero; Data43 inserts exactly one full temporary member row.',1;
IF (SELECT COUNT(*) FROM dbo.GuildInvitationAudit WHERE [TableName]='Player')<>4
 OR (SELECT COUNT(*) FROM dbo.GuildInvitationAudit WHERE [TableName]='Player' AND PID=8372 AND OldGID=0 AND NewGID=8371 AND OtherFieldsChanged=0)<>1
 OR (SELECT COUNT(*) FROM dbo.GuildInvitationAudit WHERE [TableName]='Player' AND PID=8371 AND OldGID=8371 AND NewGID=8371 AND OtherFieldsChanged=0)<>1
 OR (SELECT COUNT(*) FROM dbo.GuildInvitationAudit WHERE [TableName]='Player' AND PID=8372 AND OldGID=NewGID AND OldGID IN(0,8371) AND OtherFieldsChanged=0)<>2
 THROW 51000,'Expected one targetGID change and exactly three otherwise unchanged full saves.',1;
IF NOT EXISTS(SELECT 1 FROM dbo.GuildInvitationAudit m JOIN dbo.GuildInvitationAudit p ON m.AuditID<p.AuditID
 WHERE m.[TableName]='GuildMember' AND p.[TableName]='Player' AND p.PID=8372 AND p.OldGID=0 AND p.NewGID=8371)
 THROW 51000,'Data43 memberINSERT must precede targetPlayerGID update.',1;
-- No totalorder among unchanged saves from different PID queues is asserted.
SELECT * INTO #ExpectedPlayer FROM dbo.GuildInvitationBaselinePlayer;
UPDATE #ExpectedPlayer SET GID=8371 WHERE PID=8372;
IF EXISTS(SELECT * FROM dbo.Player WHERE PID IN(8371,8372,8373) EXCEPT SELECT * FROM #ExpectedPlayer)
 OR EXISTS(SELECT * FROM #ExpectedPlayer EXCEPT SELECT * FROM dbo.Player WHERE PID IN(8371,8372,8373))
 THROW 51000,'Invitation full29 Player rows differ beyond targetGID; master/foreign must remain exact.',1;
IF EXISTS(SELECT * FROM dbo.Item EXCEPT SELECT * FROM dbo.GuildInvitationBaselineItem)
 OR EXISTS(SELECT * FROM dbo.GuildInvitationBaselineItem EXCEPT SELECT * FROM dbo.Item)
 THROW 51000,'Invitation global full17 Item baseline changed.',1;
IF EXISTS(SELECT * FROM dbo.Guild EXCEPT SELECT * FROM dbo.GuildInvitationBaselineGuild)
 OR EXISTS(SELECT * FROM dbo.GuildInvitationBaselineGuild EXCEPT SELECT * FROM dbo.Guild)
 THROW 51000,'Invitation changed master or foreign guild metadata.',1;
SELECT * INTO #ExpectedMember FROM dbo.GuildInvitationBaselineMember;
INSERT #ExpectedMember(GID,PID,[Class],ConnectTell,[Date]) VALUES(8371,8372,6,1,0);
IF EXISTS(SELECT * FROM dbo.GuildMember EXCEPT SELECT * FROM #ExpectedMember)
 OR EXISTS(SELECT * FROM #ExpectedMember EXCEPT SELECT * FROM dbo.GuildMember)
 THROW 51000,'Invitation durable member/master/foreign full5 rows differ.',1;
IF EXISTS(SELECT 1 FROM dbo.Skill WHERE PID IN(8371,8372,8373)) OR EXISTS(SELECT 1 FROM dbo.Quest WHERE PID IN(8371,8372,8373))
 OR EXISTS(SELECT 1 FROM dbo.MLM WHERE PID IN(8371,8372,8373)) OR EXISTS(SELECT 1 FROM dbo.BuffRemain WHERE PID IN(8371,8372,8373))
 OR EXISTS(SELECT 1 FROM dbo.GuildCastle) OR EXISTS(SELECT 1 FROM dbo.GuildWar)
 THROW 51000,'Invitation changed unrelated owned collections or active guild state.',1;
SELECT 'guild-invitation|3saves|1PlayerGID|1MemberInsert|0other';
'@
    $rows=@(Invoke-SessionFixtureSql $Database @('-Q',$query))
    [IO.File]::WriteAllLines((Join-Path $Directory "guild-invitation-$Label-assertions.txt"),[string[]]$rows,[Text.UTF8Encoding]::new($false))
    if(($rows-join[Environment]::NewLine)-cne'guild-invitation|3saves|1PlayerGID|1MemberInsert|0other'){throw "$Label unexpected guild invitation SQL acceptance output: $($rows-join', ')"}
    # Reset only dedicated target after evidence/readbacks/assertions.
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;SET XACT_ABORT ON;BEGIN TRANSACTION;
DELETE dbo.GuildMember WHERE PID=8372;
UPDATE dbo.Player SET GID=0 WHERE PID=8372;
DELETE dbo.GuildInvitationAudit;
COMMIT TRANSACTION;
'@)
    "PASS $Label guild invitation3 exact saves,1memberINSERT/1targetGID,full29/17/5 and master/foreign preservation"
}
function Assert-SessionGuildInvitationLogs([string]$Directory) {
    $rows=@(Get-LogContents $Directory|Where-Object{$_-cmatch'^(normal|error) LOG_DB\('}|Where-Object{
        $parts=$_.Substring($_.IndexOf('(')+1).TrimEnd(')').Split(',');if($parts.Count-ne9){throw 'Malformed invitation nine-field LOG_DB shape'}
        $parts[2]-in@('8371','8372','8373','9290','9291','9292')-or$parts[3]-in@('8371','8372','8373','9290','9291','9292')
    })
    if($rows.Count){throw "Guild invitation emitted unexpected application text audits: $($rows-join', ')"}
    'PASS guild invitation zero eligible nine-field text audits'
}
function Assert-SessionGuildInvitationSqlLogs([string]$Database) {
    $rows=@(Invoke-SessionFixtureSql $Database @('-Q','SET NOCOUNT ON;SELECT COUNT(*) FROM dbo.Log WHERE MainType<>8 AND (ID1 IN(8371,8372,8373,9290,9291,9292) OR ID2 IN(8371,8372,8373,9290,9291,9292));'))
    if(($rows-join'')-cne'0'){throw 'Guild invitation emitted non-Auth SQL audits.'}
    'PASS guild invitation zero eligible nine-field SQL audits'
}
