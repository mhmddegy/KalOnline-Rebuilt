function Initialize-SessionQuestInteraction([string]$Database) {
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SET IDENTITY_INSERT dbo.Player ON;
INSERT dbo.Player (UID,PID,[Name],Class,Specialty,[Level],Strength,Health,Intelligence,Wisdom,Dexterity,
    CurHP,CurMP,PUPoint,SUPoint,[Map],X,Y,Z,Face,Hair)
VALUES (9036,8117,'QuestFixture',0,0,2,60,1,1,1,5,149,157,0,0,0,7168,7168,0,0,0),
       (9037,8118,'QuestOther',0,0,2,60,1,1,1,5,149,157,0,0,0,7168,7168,0,0,0);
SET IDENTITY_INSERT dbo.Player OFF;
INSERT dbo.Item (PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale)
VALUES (8117,5440,60020,0,0,2,0,0,0,0,0,0,0,0,0,0,0),
       (8118,5441,60020,0,0,5,0,0,0,0,0,0,0,0,0,0,0);
INSERT dbo.Quest (PID,Quest,Flag,[Clear]) VALUES (8118,15020,1,0);
CREATE TABLE dbo.QuestInteractionPlayerAudit (
    AuditID int IDENTITY PRIMARY KEY,PID int NOT NULL,
    OldHP smallint NOT NULL,NewHP smallint NOT NULL,OldMP smallint NOT NULL,NewMP smallint NOT NULL,
    OldExperience bigint NOT NULL,NewExperience bigint NOT NULL,
    [Level] tinyint NOT NULL,[Map] tinyint NOT NULL,X int NOT NULL,Y int NOT NULL,Z int NOT NULL
);
CREATE TABLE dbo.QuestInteractionItemAudit (
    AuditID int IDENTITY PRIMARY KEY,IID int NOT NULL,
    OldPID int NULL,NewPID int NULL,[Index] int NOT NULL,
    OldNum int NULL,NewNum int NULL,OtherFieldsChanged bit NOT NULL
);
CREATE TABLE dbo.QuestInteractionFlagAudit (
    AuditID int IDENTITY PRIMARY KEY,PID int NOT NULL,Quest int NOT NULL,
    OldFlag int NULL,NewFlag int NULL,OldClear int NULL,NewClear int NULL
);
'@)
    Invoke-SessionFixtureSql $Database @('-Q', @'
CREATE TRIGGER dbo.AuditFixtureQuestInteractionPlayers ON dbo.Player AFTER UPDATE AS
BEGIN
    SET NOCOUNT ON;
    IF NOT UPDATE([Level]) RETURN;
    INSERT dbo.QuestInteractionPlayerAudit
        (PID,OldHP,NewHP,OldMP,NewMP,OldExperience,NewExperience,[Level],[Map],X,Y,Z)
    SELECT i.PID,d.CurHP,i.CurHP,d.CurMP,i.CurMP,d.Exp,i.Exp,i.[Level],i.[Map],i.X,i.Y,i.Z
    FROM inserted i JOIN deleted d ON i.PID=d.PID WHERE i.PID IN (8117,8118);
END;
'@)
    Invoke-SessionFixtureSql $Database @('-Q', @'
CREATE TRIGGER dbo.AuditFixtureQuestInteractionItems ON dbo.Item AFTER INSERT,UPDATE,DELETE AS
BEGIN
    SET NOCOUNT ON;
    INSERT dbo.QuestInteractionItemAudit (IID,OldPID,NewPID,[Index],OldNum,NewNum,OtherFieldsChanged)
    SELECT COALESCE(i.IID,d.IID),d.PID,i.PID,COALESCE(i.[Index],d.[Index]),d.Num,i.Num,
        CASE WHEN i.IID IS NOT NULL AND d.IID IS NOT NULL AND EXISTS (
            SELECT i.[Index],i.Prefix,i.Info,i.MaxEnd,i.CurEnd,i.SetGem,i.XAttack,i.XMagic,
                i.XDefense,i.XHit,i.XDodge,i.Protect,i.Special,i.Scale
            EXCEPT
            SELECT d.[Index],d.Prefix,d.Info,d.MaxEnd,d.CurEnd,d.SetGem,d.XAttack,d.XMagic,
                d.XDefense,d.XHit,d.XDodge,d.Protect,d.Special,d.Scale
        ) THEN 1 ELSE 0 END
    FROM inserted i FULL JOIN deleted d ON i.IID=d.IID
    WHERE i.PID IN (8117,8118) OR d.PID IN (8117,8118);
END;
'@)
    Invoke-SessionFixtureSql $Database @('-Q', @'
CREATE TRIGGER dbo.AuditFixtureQuestInteractionFlags ON dbo.Quest AFTER INSERT,UPDATE,DELETE AS
BEGIN
    SET NOCOUNT ON;
    INSERT dbo.QuestInteractionFlagAudit (PID,Quest,OldFlag,NewFlag,OldClear,NewClear)
    SELECT COALESCE(i.PID,d.PID),COALESCE(i.Quest,d.Quest),d.Flag,i.Flag,d.[Clear],i.[Clear]
    FROM inserted i FULL JOIN deleted d ON i.PID=d.PID AND i.Quest=d.Quest
    WHERE i.PID IN (8117,8118) OR d.PID IN (8117,8118);
END;
'@)
}

function Initialize-SessionQuestInteractionAuth([string]$Database) {
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
INSERT dbo.Login (UID,ID,PWD,Birth,[Type],ExpTime)
VALUES (9036,'questacct',0xFE1FFCB01F79,'19800101',8,0);
'@)
}

function Assert-SessionQuestInteraction([string]$Database,[string]$Label,[string[]]$Baseline) {
    $rows = @(Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SELECT PID,UID,[Level],Exp,CurHP,CurMP,PUPoint,SUPoint,Killed,Rage,[Map],X,Y,Z
FROM dbo.Player WHERE PID IN (8117,8118) ORDER BY PID;
SELECT PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale
FROM dbo.Item WHERE PID IN (8117,8118) ORDER BY PID,[Index];
SELECT PID,Quest,Flag,[Clear] FROM dbo.Quest WHERE PID IN (8117,8118) ORDER BY PID,Quest;
SELECT PID,[Index],[Level] FROM dbo.Skill WHERE PID IN (8117,8118) ORDER BY PID,[Index];
SELECT PID,OldHP,NewHP,OldMP,NewMP,OldExperience,NewExperience,[Level],[Map],X,Y,Z
FROM dbo.QuestInteractionPlayerAudit ORDER BY PID,AuditID;
SELECT PID,Quest,ISNULL(OldFlag,-1),ISNULL(NewFlag,-1),ISNULL(OldClear,-1),ISNULL(NewClear,-1)
FROM dbo.QuestInteractionFlagAudit ORDER BY PID,AuditID;
SELECT IID,ISNULL(OldPID,-1),ISNULL(NewPID,-1),[Index],ISNULL(OldNum,-1),ISNULL(NewNum,-1),OtherFieldsChanged
FROM dbo.QuestInteractionItemAudit ORDER BY [Index],AuditID;
'@))
    [int]$rewardId = 0
    $highestBaselineId = ($Baseline | Where-Object { $_.StartsWith('Item|') } |
        ForEach-Object { [int](($_ -split '\|')[2]) } | Measure-Object -Maximum).Maximum
    if ($rows.Count -ne 12 -or ![int]::TryParse(($rows[2] -split '\|')[1],[ref]$rewardId) -or $rewardId -le $highestBaselineId) {
        throw "$Label quest did not allocate exactly one fresh reward and persist the expected quest/item effects. Observed '$($rows -join ', ')'."
    }
    $expected = @(
        '8117|9036|2|0|149|157|0|0|0|0|0|7168|7168|0'
        '8118|9037|2|0|149|157|0|0|0|0|0|7168|7168|0'
        "8117|$rewardId|60021|0|0|3|0|0|0|0|0|0|0|0|0|0|0"
        '8118|5441|60020|0|0|5|0|0|0|0|0|0|0|0|0|0|0'
        '8117|15020|3|1'
        '8118|15020|1|0'
        '8117|149|149|157|157|0|0|2|0|7168|7168|0'
        '8117|15020|-1|1|-1|0'
        '8117|15020|1|2|0|0'
        '8117|15020|2|3|0|1'
        '5440|8117|-1|60020|2|-1|0'
        "$rewardId|-1|8117|60021|-1|3|0"
    )
    if (($rows -join "`n") -cne ($expected -join "`n")) {
        throw "$Label quest inventory, progress/clear, exact save/audit effects or other-owner preservation differed. Observed '$($rows -join ', ')'."
    }
    Invoke-SessionFixtureSql $Database @('-Q', @"
SET NOCOUNT ON;
SET XACT_ABORT ON;
BEGIN TRANSACTION;
DELETE dbo.Item WHERE PID=8117 AND IID=$rewardId AND [Index]=60021 AND Num=3;
IF @@ROWCOUNT<>1 THROW 51000,'Could not restore the quest reward row.',1;
INSERT dbo.Item (PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale)
VALUES (8117,5440,60020,0,0,2,0,0,0,0,0,0,0,0,0,0,0);
DELETE dbo.Quest WHERE PID=8117 AND Quest=15020 AND Flag=3 AND [Clear]=1;
IF @@ROWCOUNT<>1 THROW 51000,'Could not restore the quest completion row.',1;
DELETE dbo.QuestInteractionPlayerAudit;
DELETE dbo.QuestInteractionItemAudit;
DELETE dbo.QuestInteractionFlagAudit;
COMMIT TRANSACTION;
"@)
    return $rewardId
}

function Get-SessionQuestInteractionExpectedLogs([int[]]$RewardIds,[switch]$Sql) {
    foreach ($rewardId in $RewardIds) {
        $rows = @(
            '7|16|8117|0|0|15020|1|0|0'
            '1|16|8117|0|5440|60020|2|0|0'
            '7|16|8117|0|0|15020|2|0|0'
            "2|16|8117|0|$rewardId|60021|3|0|0"
            '7|16|8117|0|0|15020|3|1|0'
        )
        foreach ($row in $rows) {
            if ($Sql) { $row } else { 'normal LOG_DB(' + $row.Replace('|',',') + ')' }
        }
    }
}

function Assert-SessionQuestInteractionLogs([string]$Directory,[int[]]$RewardIds) {
    $rows = @(Get-LogContents $Directory | Where-Object { $_ -cmatch '^(normal|error) LOG_DB\([0-9]+,16,811[78],' })
    $expected = @(Get-SessionQuestInteractionExpectedLogs $RewardIds)
    if ((($rows | Sort-Object) -join "`n") -cne (($expected | Sort-Object) -join "`n")) {
        throw "DataSvrT quest text audits differed from all five expected item and flag writes. Observed '$($rows -join ', ')'."
    }
    'PASS DataSvrT logged exact quest start, consumption, progress, reward and completion audits'
}

function Assert-SessionQuestInteractionSqlLogs([string]$Database,[int[]]$RewardIds) {
    $rows = @(Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SELECT MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4
FROM dbo.Log WHERE ID1 IN (8117,8118) AND LogType=16;
'@))
    $expected = @(Get-SessionQuestInteractionExpectedLogs $RewardIds -Sql)
    if ((($rows | Sort-Object) -join "`n") -cne (($expected | Sort-Object) -join "`n")) {
        throw "DataSvrT SQL quest audits did not persist all five writes and all nine fields. Observed '$($rows -join ', ')'."
    }
    'PASS DataSvrT SQL Log persisted every exact quest and reason16 item audit'
}
