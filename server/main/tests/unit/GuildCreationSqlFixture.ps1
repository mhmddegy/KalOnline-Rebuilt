# Disposable six-player guild creation inputs. Importing this file performs no I/O.
function Write-SessionGuildCreationFailure([string]$Database,[string]$Directory,[string]$Label){
    $rows=@(Invoke-SessionFixtureSql $Database @('-Q', "SET NOCOUNT ON;SELECT 'Player',* FROM dbo.Player WHERE PID BETWEEN 8420 AND 8426 ORDER BY PID;SELECT 'Guild',* FROM dbo.Guild ORDER BY GID;SELECT 'Member',* FROM dbo.GuildMember ORDER BY PID;SELECT 'Wallet',* FROM dbo.Item WHERE IID=8501;"))
    [IO.File]::WriteAllLines((Join-Path $Directory "guild-creation-$Label-failure.txt"),[string[]]$rows,[Text.UTF8Encoding]::new($false))
}
function Initialize-SessionGuildCreation([string]$Database) {
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;SET XACT_ABORT ON;BEGIN TRANSACTION;
IF EXISTS(SELECT 1 FROM dbo.Player WHERE PID BETWEEN 8420 AND 8426 OR UID BETWEEN 9340 AND 9346)
 THROW 51000,'Guild creation fixture identities collide.',1;
IF EXISTS(SELECT 1 FROM dbo.Item WHERE IID=8501) THROW 51000,'Guild creation wallet identity collides.',1;
CREATE TABLE dbo.Guild(GID int PRIMARY KEY,[Name] varchar(16),[Date] int,Exp int,TodayMessage varchar(180),
 Leader varchar(14),SubLeader varchar(14),Centurion varchar(14),Ten varchar(14),Regular varchar(14),Temp varchar(14),
 SubLeaderAble int,CenturionAble int,TenAble int,RegularAble int,TempAble int,AID int);
CREATE TABLE dbo.GuildMember(GID int,PID int,[Class] int,ConnectTell int,[Date] int,PRIMARY KEY(GID,PID));
INSERT dbo.Guild VALUES(8426,'ForeignGuild',456,17,'foreign','L','S','C','T','R','M',1,2,3,4,5,0);
INSERT dbo.GuildMember VALUES(8426,8426,5,1,789),(0,8425,6,0,1);
SET IDENTITY_INSERT dbo.Player ON;
INSERT dbo.Player(UID,PID,[Name],Class,Specialty,[Level],GID,GRole,Strength,Health,Intelligence,Wisdom,Dexterity,CurHP,CurMP,PUPoint,SUPoint,[Map],X,Y,Z,Face,Hair,Contribute,Exp,Rage)
VALUES(9340,8420,'GuildTrialA',0,0,30,0,0,60,1,1,1,5,635,381,0,0,0,106560,7168,0,4,7,10,0,0),
 (9341,8421,'GuildTrialB',0,0,30,0,0,60,1,1,1,5,635,381,0,0,0,106592,7168,0,4,7,10,0,0),
 (9342,8422,'GuildTrialC',0,0,30,0,0,60,1,1,1,5,635,381,0,0,0,106624,7168,0,4,7,10,0,0),
 (9343,8423,'GuildTrialD',0,0,30,0,0,60,1,1,1,5,635,381,0,0,0,106656,7168,0,4,7,10,0,0),
 (9344,8424,'GuildTrialE',0,0,30,0,0,60,1,1,1,5,635,381,0,0,0,106688,7168,0,4,7,10,0,0),
 (9345,8425,'GuildTrialF',0,0,2,0,0,60,1,1,1,5,149,157,0,0,0,106720,7168,0,4,7,10,0,0),
 (9346,8426,'GuildForeign',0,0,2,0,255,60,1,1,1,5,77,88,0,5,0,106752,7168,0,6,8,0,17,9);
SET IDENTITY_INSERT dbo.Player OFF;
INSERT dbo.Item(PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale)
 VALUES(8420,8501,31,0,0,100001,0,0,0,0,0,0,0,0,0,0,0);
SELECT * INTO dbo.GuildCreationBaselinePlayer FROM dbo.Player WHERE PID BETWEEN 8420 AND 8426;
SELECT * INTO dbo.GuildCreationBaselineItem FROM dbo.Item;
SELECT * INTO dbo.GuildCreationBaselineGuild FROM dbo.Guild;
SELECT * INTO dbo.GuildCreationBaselineMember FROM dbo.GuildMember;
COMMIT TRANSACTION;
'@)
}
function Initialize-SessionGuildCreationAuth([string]$Database) {
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
IF EXISTS(SELECT 1 FROM dbo.Login WHERE UID BETWEEN 9340 AND 9345 OR ID IN('guildtrial0','guildtrial1','guildtrial2','guildtrial3','guildtrial4','guildtrial5')) THROW 51000,'Guild creation Auth identity collision.',1;
INSERT dbo.Login(UID,ID,PWD,Birth,[Type],ExpTime) VALUES
 (9340,'guildtrial0',0xFE1FFCB01F79,'19800101',8,0),(9341,'guildtrial1',0xFE1FFCB01F79,'19800101',8,0),
 (9342,'guildtrial2',0xFE1FFCB01F79,'19800101',8,0),(9343,'guildtrial3',0xFE1FFCB01F79,'19800101',8,0),
 (9344,'guildtrial4',0xFE1FFCB01F79,'19800101',8,0),(9345,'guildtrial5',0xFE1FFCB01F79,'19800101',8,0);
'@)
}
function Assert-SessionGuildCreation([string]$Database,[string]$Label,[string]$Directory) {
    $rows=@(Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
IF (SELECT COUNT(*) FROM dbo.Guild WHERE GID=8420 AND [Name]='FixtureGuild' AND [Date]=0 AND Exp=0 AND TodayMessage='' AND SubLeaderAble=3 AND CenturionAble=1 AND TenAble=1 AND RegularAble=0 AND TempAble=0 AND AID=0
 AND CONVERT(varbinary(14),Leader)=0xB1BAC1D6 AND CONVERT(varbinary(14),SubLeader)=0xBACEB1BAC1D6 AND CONVERT(varbinary(14),Centurion)=0xB9E9BACEC0E5
 AND CONVERT(varbinary(14),Ten)=0xBDCABACEC0E5 AND CONVERT(varbinary(14),Regular)=0xC1A4BDC4B1B8BCBABFF8 AND CONVERT(varbinary(14),Temp)=0xC0D3BDC3B1B8BCBABFF8)<>1
 THROW 51000,'Created guild row differs.',1;
IF (SELECT COUNT(*) FROM dbo.GuildMember WHERE GID=8420 AND PID BETWEEN 8420 AND 8425 AND [Class]=CASE WHEN PID=8420 THEN 1 ELSE 6 END AND ConnectTell=1 AND [Date]=0)<>6
 OR (SELECT COUNT(*) FROM dbo.GuildMember WHERE PID BETWEEN 8420 AND 8425)<>6 THROW 51000,'Created member rows or expired cooldown differ.',1;
SELECT * INTO #ExpectedPlayer FROM dbo.GuildCreationBaselinePlayer;UPDATE #ExpectedPlayer SET GID=8420 WHERE PID BETWEEN 8420 AND 8425;
IF EXISTS(SELECT * FROM dbo.Player WHERE PID BETWEEN 8420 AND 8426 EXCEPT SELECT * FROM #ExpectedPlayer) OR EXISTS(SELECT * FROM #ExpectedPlayer EXCEPT SELECT * FROM dbo.Player WHERE PID BETWEEN 8420 AND 8426)
 THROW 51000,'Guild creation player rows differ.',1;
SELECT * INTO #ExpectedItem FROM dbo.GuildCreationBaselineItem;UPDATE #ExpectedItem SET Num=1 WHERE IID=8501;
IF EXISTS(SELECT * FROM dbo.Item EXCEPT SELECT * FROM #ExpectedItem) OR EXISTS(SELECT * FROM #ExpectedItem EXCEPT SELECT * FROM dbo.Item) THROW 51000,'Guild creation wallet or foreign items differ.',1;
IF EXISTS(SELECT * FROM dbo.Guild WHERE GID<>8420 EXCEPT SELECT * FROM dbo.GuildCreationBaselineGuild) OR EXISTS(SELECT * FROM dbo.GuildCreationBaselineGuild EXCEPT SELECT * FROM dbo.Guild WHERE GID<>8420)
 OR EXISTS(SELECT * FROM dbo.GuildMember WHERE PID NOT BETWEEN 8420 AND 8425 EXCEPT SELECT * FROM dbo.GuildCreationBaselineMember WHERE PID NOT BETWEEN 8420 AND 8425)
 OR EXISTS(SELECT * FROM dbo.GuildCreationBaselineMember WHERE PID NOT BETWEEN 8420 AND 8425 EXCEPT SELECT * FROM dbo.GuildMember WHERE PID NOT BETWEEN 8420 AND 8425)
 THROW 51000,'Foreign guild or membership changed.',1;
SELECT 'guild-creation|1guild|6members|expired-cooldown|wallet-100000|foreign-preserved';
'@))
    [IO.File]::WriteAllLines((Join-Path $Directory "guild-creation-$Label-sql.txt"),[string[]]$rows,[Text.UTF8Encoding]::new($false))
    if(($rows -join "`n") -cne 'guild-creation|1guild|6members|expired-cooldown|wallet-100000|foreign-preserved'){throw "$Label guild creation SQL differs."}
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;SET XACT_ABORT ON;BEGIN TRANSACTION;
DELETE dbo.GuildMember WHERE GID=8420;DELETE dbo.Guild WHERE GID=8420;
INSERT dbo.GuildMember SELECT * FROM dbo.GuildCreationBaselineMember WHERE PID BETWEEN 8420 AND 8425;
UPDATE dbo.Player SET GID=0 WHERE PID BETWEEN 8420 AND 8425;UPDATE dbo.Item SET Num=100001 WHERE IID=8501;
COMMIT TRANSACTION;
'@)
}
