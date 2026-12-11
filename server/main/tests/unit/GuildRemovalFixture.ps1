# Builds on the disposable GuildSecession catalog; importing is read-only.
function Initialize-SessionGuildRemoval([string]$Database){
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;SET XACT_ABORT ON;BEGIN TRANSACTION;
IF EXISTS(SELECT 1 FROM dbo.Player WHERE PID=8374 OR UID=9293) THROW 51000,'Guild removal offline identity collision.',1;
SET IDENTITY_INSERT dbo.Player ON;
INSERT dbo.Player(UID,PID,[Name],Class,Specialty,[Level],GID,GRole,Strength,Health,Intelligence,Wisdom,Dexterity,CurHP,CurMP,PUPoint,SUPoint,[Map],X,Y,Z,Face,Hair,Exp,Rage)
VALUES(9293,8374,'GuildOffline',0,0,2,8371,0,60,1,1,1,5,149,157,0,0,0,106560,7168,0,4,7,0,0);
SET IDENTITY_INSERT dbo.Player OFF;
INSERT dbo.GuildMember VALUES(8371,8374,6,0,0);
SET IDENTITY_INSERT dbo.GuildSecessionBaselinePlayer ON;
INSERT dbo.GuildSecessionBaselinePlayer(UID,PID,Admin,[Name],Class,Specialty,[Level],Contribute,Exp,GID,GRole,Strength,Health,Intelligence,Wisdom,Dexterity,CurHP,CurMP,PUPoint,SUPoint,Killed,[Map],X,Y,Z,Face,Hair,RevivalId,Rage)
 SELECT UID,PID,Admin,[Name],Class,Specialty,[Level],Contribute,Exp,GID,GRole,Strength,Health,Intelligence,Wisdom,Dexterity,CurHP,CurMP,PUPoint,SUPoint,Killed,[Map],X,Y,Z,Face,Hair,RevivalId,Rage FROM dbo.Player WHERE PID=8374;
SET IDENTITY_INSERT dbo.GuildSecessionBaselinePlayer OFF;
INSERT dbo.GuildSecessionBaselineMember SELECT * FROM dbo.GuildMember WHERE PID=8374;
CREATE TABLE dbo.GuildRemovalOfflineAudit(AuditID int IDENTITY PRIMARY KEY,PID int,OldGID int,NewGID int,OtherFieldsChanged bit);
DELETE dbo.GuildSecessionPlayerAudit;DELETE dbo.GuildSecessionMemberAudit;DELETE dbo.GuildSecessionMutationAudit;
COMMIT TRANSACTION;
'@)
    Invoke-SessionFixtureSql $Database @('-Q', @'
CREATE TRIGGER dbo.AuditGuildRemovalOffline ON dbo.Player AFTER UPDATE AS BEGIN SET NOCOUNT ON;
 INSERT dbo.GuildRemovalOfflineAudit(PID,OldGID,NewGID,OtherFieldsChanged)
 SELECT i.PID,d.GID,i.GID,CASE WHEN EXISTS(
 SELECT i.UID,i.PID,i.Admin,i.[Name],i.Class,i.Specialty,i.[Level],i.Contribute,i.Exp,i.GRole,i.Strength,i.Health,i.Intelligence,i.Wisdom,i.Dexterity,i.CurHP,i.CurMP,i.PUPoint,i.SUPoint,i.Killed,i.[Map],i.X,i.Y,i.Z,i.Face,i.Hair,i.RevivalId,i.Rage
 EXCEPT SELECT d.UID,d.PID,d.Admin,d.[Name],d.Class,d.Specialty,d.[Level],d.Contribute,d.Exp,d.GRole,d.Strength,d.Health,d.Intelligence,d.Wisdom,d.Dexterity,d.CurHP,d.CurMP,d.PUPoint,d.SUPoint,d.Killed,d.[Map],d.X,d.Y,d.Z,d.Face,d.Hair,d.RevivalId,d.Rage) THEN 1 ELSE 0 END
 FROM inserted i JOIN deleted d ON i.PID=d.PID WHERE i.PID=8374;
END;
'@)
}
function Assert-SessionGuildRemoval([string]$Database,[string]$Label,[string]$Directory,[string]$Work){
    $bounds=[IO.File]::ReadAllText((Join-Path $Work 'guild-removal-time-bounds.txt')).Trim()
    if($bounds -cnotmatch '^([0-9]+)\|([0-9]+)$'){throw 'Missing guild removal request epoch bounds.'};$before=[long]$Matches[1];$after=[long]$Matches[2]
    if($after -lt $before -or $after -gt 4294708095){throw 'Invalid guild removal epoch bounds.'}
    $query=@'
SET NOCOUNT ON;
IF (SELECT COUNT(*) FROM dbo.GuildSecessionMemberAudit)<>2 OR
 (SELECT COUNT(*) FROM dbo.GuildSecessionMemberAudit WHERE PID IN(8372,8374) AND OldGID=8371 AND NewGID=0 AND OldDate=0 AND NewDate BETWEEN __LOW__ AND __HIGH__ AND OtherFieldsChanged=0)<>2
 THROW 51000,'Guild removal retained-member deadlines differ.',1;
IF (SELECT COUNT(*) FROM dbo.GuildSecessionMutationAudit)<>2 OR
 (SELECT COUNT(*) FROM dbo.GuildSecessionMutationAudit WHERE [TableName]='GuildMember' AND InsertedRows=1 AND DeletedRows=1)<>2
 THROW 51000,'Guild removal member mutation count differs.',1;
IF (SELECT COUNT(*) FROM dbo.GuildSecessionPlayerAudit)<>3 OR
 (SELECT COUNT(*) FROM dbo.GuildSecessionPlayerAudit WHERE PID=8371 AND OldGID=8371 AND NewGID=8371 AND OtherFieldsChanged=0)<>1 OR
 (SELECT COUNT(*) FROM dbo.GuildSecessionPlayerAudit WHERE PID=8372 AND OldGID=8371 AND NewGID=0 AND OtherFieldsChanged=0)<>1 OR
 (SELECT COUNT(*) FROM dbo.GuildSecessionPlayerAudit WHERE PID=8372 AND OldGID=0 AND NewGID=0 AND OtherFieldsChanged=0)<>1 OR
 (SELECT COUNT(*) FROM dbo.GuildRemovalOfflineAudit WHERE PID=8374 AND OldGID=8371 AND NewGID=0 AND OtherFieldsChanged=0)<>1
 THROW 51000,'Guild removal Player GID/save effects differ.',1;
SELECT * INTO #ExpectedPlayer FROM dbo.GuildSecessionBaselinePlayer;UPDATE #ExpectedPlayer SET GID=0 WHERE PID IN(8372,8374);
IF EXISTS(SELECT * FROM dbo.Player WHERE PID IN(8371,8372,8373,8374) EXCEPT SELECT * FROM #ExpectedPlayer)
 OR EXISTS(SELECT * FROM #ExpectedPlayer EXCEPT SELECT * FROM dbo.Player WHERE PID IN(8371,8372,8373,8374))
 OR EXISTS(SELECT * FROM dbo.Item EXCEPT SELECT * FROM dbo.GuildSecessionBaselineItem) OR EXISTS(SELECT * FROM dbo.GuildSecessionBaselineItem EXCEPT SELECT * FROM dbo.Item)
 OR EXISTS(SELECT * FROM dbo.Guild EXCEPT SELECT * FROM dbo.GuildSecessionBaselineGuild) OR EXISTS(SELECT * FROM dbo.GuildSecessionBaselineGuild EXCEPT SELECT * FROM dbo.Guild)
 THROW 51000,'Guild removal full Player/Item/Guild rows differ.',1;
SELECT * INTO #ExpectedMember FROM dbo.GuildSecessionBaselineMember;
UPDATE e SET GID=0,[Date]=a.NewDate FROM #ExpectedMember e JOIN dbo.GuildSecessionMemberAudit a ON a.PID=e.PID WHERE e.PID IN(8372,8374);
IF EXISTS(SELECT * FROM dbo.GuildMember EXCEPT SELECT * FROM #ExpectedMember) OR EXISTS(SELECT * FROM #ExpectedMember EXCEPT SELECT * FROM dbo.GuildMember)
 THROW 51000,'Guild removal full Member rows differ.',1;
IF EXISTS(SELECT 1 FROM dbo.Log WHERE MainType<>8 AND (ID1 IN(8371,8372,8373,8374) OR ID2 IN(8371,8372,8373,8374))) THROW 51000,'Guild removal emitted unexpected SQL audit.',1;
SELECT 'guild-removal|2MemberCooldown|2PlayerGID|2saves|0other';
'@
    $query=$query.Replace('__LOW__',[string]($before+259200)).Replace('__HIGH__',[string]($after+259200))
    $rows=@(Invoke-SessionFixtureSql $Database @('-Q',$query));[IO.File]::WriteAllLines((Join-Path $Directory "guild-removal-$Label-sql.txt"),[string[]]$rows,[Text.UTF8Encoding]::new($false))
    if(($rows -join "`n") -cne 'guild-removal|2MemberCooldown|2PlayerGID|2saves|0other'){throw "$Label guild removal SQL differs."}
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;SET XACT_ABORT ON;BEGIN TRANSACTION;
UPDATE dbo.GuildMember SET GID=8371,[Date]=0 WHERE PID IN(8372,8374);UPDATE dbo.Player SET GID=8371 WHERE PID IN(8372,8374);
DELETE dbo.GuildSecessionMemberAudit;DELETE dbo.GuildSecessionPlayerAudit;DELETE dbo.GuildSecessionMutationAudit;DELETE dbo.GuildRemovalOfflineAudit;
COMMIT TRANSACTION;
'@)
    "PASS $Label online/offline guild removal, retained cooldowns and full-row preservation"
}
