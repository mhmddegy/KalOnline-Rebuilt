function Initialize-SessionItemDrop([string]$Database) {
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SET IDENTITY_INSERT dbo.Player ON;
INSERT dbo.Player (UID, PID, [Name], Class, Specialty, [Level], Strength, Health, Intelligence, Wisdom, Dexterity,
    CurHP, CurMP, PUPoint, SUPoint, [Map], X, Y, Z, Face, Hair)
VALUES (9033,8114,'DropMaker',0,0,2,60,1,1,1,5,149,157,0,0,0,6144,6144,0,0,0),
       (9034,8115,'DropReceiver',0,0,2,60,1,1,1,5,149,157,0,0,0,6152,6144,0,0,0),
       (9035,8116,'DropOther',0,0,2,60,1,1,1,5,149,157,0,0,0,6144,6144,0,0,0);
SET IDENTITY_INSERT dbo.Player OFF;
INSERT dbo.Item (PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale)
VALUES (8114,5430,60017,0,0,5,0,0,0,0,0,0,0,0,0,0,0),
       (8114,5431,60018,7,0,3,13,12,145,1,2,3,4,5,6,7,8),
       (8114,5432,31,0,0,100,0,0,0,0,0,0,0,0,0,0,0),
       (8115,5433,31,0,136,200,0,0,166,0,0,0,0,0,0,0,0),
       (8116,5434,60019,0,0,9,0,0,0,0,0,0,0,0,0,0,0);
CREATE TABLE dbo.ItemDropPlayerAudit (
    AuditID int IDENTITY PRIMARY KEY, PID int NOT NULL,
    OldHP smallint NOT NULL, NewHP smallint NOT NULL, OldMP smallint NOT NULL, NewMP smallint NOT NULL,
    OldExperience bigint NOT NULL, NewExperience bigint NOT NULL,
    [Level] tinyint NOT NULL, [Map] tinyint NOT NULL, X int NOT NULL, Y int NOT NULL, Z int NOT NULL
);
CREATE TABLE dbo.ItemDropWriteAudit (
    AuditID int IDENTITY PRIMARY KEY, IID int NOT NULL,
    OldPID int NULL, NewPID int NULL, [Index] int NOT NULL,
    OldNum int NULL, NewNum int NULL, OtherFieldsChanged bit NOT NULL
);
'@)
    Invoke-SessionFixtureSql $Database @('-Q', @'
CREATE TRIGGER dbo.AuditFixtureItemDropPlayers ON dbo.Player AFTER UPDATE AS
BEGIN
    SET NOCOUNT ON;
    IF NOT UPDATE([Level]) RETURN;
    INSERT dbo.ItemDropPlayerAudit
        (PID,OldHP,NewHP,OldMP,NewMP,OldExperience,NewExperience,[Level],[Map],X,Y,Z)
    SELECT i.PID,d.CurHP,i.CurHP,d.CurMP,i.CurMP,d.Exp,i.Exp,i.[Level],i.[Map],i.X,i.Y,i.Z
    FROM inserted i JOIN deleted d ON i.PID=d.PID WHERE i.PID IN (8114,8115,8116);
END;
'@)
    Invoke-SessionFixtureSql $Database @('-Q', @'
CREATE TRIGGER dbo.AuditFixtureItemDropWrites ON dbo.Item AFTER INSERT,UPDATE,DELETE AS
BEGIN
    SET NOCOUNT ON;
    INSERT dbo.ItemDropWriteAudit (IID,OldPID,NewPID,[Index],OldNum,NewNum,OtherFieldsChanged)
    SELECT COALESCE(i.IID,d.IID),d.PID,i.PID,COALESCE(i.[Index],d.[Index]),d.Num,i.Num,
        CASE WHEN i.IID IS NOT NULL AND d.IID IS NOT NULL AND EXISTS (
            SELECT i.[Index],i.Prefix,i.Info,i.MaxEnd,i.CurEnd,i.SetGem,i.XAttack,i.XMagic,
                i.XDefense,i.XHit,i.XDodge,i.Protect,i.Special,i.Scale
            EXCEPT
            SELECT d.[Index],d.Prefix,d.Info,d.MaxEnd,d.CurEnd,d.SetGem,d.XAttack,d.XMagic,
                d.XDefense,d.XHit,d.XDodge,d.Protect,d.Special,d.Scale
        ) THEN 1 ELSE 0 END
    FROM inserted i FULL JOIN deleted d ON i.IID=d.IID
    WHERE COALESCE(i.IID,d.IID) IN (5430,5431,5432,5433,5434)
       OR i.PID IN (8114,8115,8116) OR d.PID IN (8114,8115,8116);
END;
'@)
}

function Initialize-SessionItemDropAuth([string]$Database) {
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
INSERT dbo.Login (UID,ID,PWD,Birth,[Type],ExpTime)
VALUES (9033,'dropmaker',0xFE1FFCB01F79,'19800101',8,0),
       (9034,'dropreceiver',0xFE1FFCB01F79,'19800101',8,0);
'@)
}

function Assert-SessionItemDrop([string]$Database, [string]$Label, [string[]]$Baseline) {
    $rows = @(Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SELECT PID,UID,[Level],Exp,CurHP,CurMP,PUPoint,SUPoint,Killed,Rage,[Map],X,Y,Z
FROM dbo.Player WHERE PID IN (8114,8115,8116) ORDER BY PID;
SELECT PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale
FROM dbo.Item WHERE PID IN (8114,8115,8116) ORDER BY PID,[Index];
SELECT PID,[Index],[Level] FROM dbo.Skill WHERE PID IN (8114,8115,8116) ORDER BY PID,[Index];
SELECT PID,OldHP,NewHP,OldMP,NewMP,OldExperience,NewExperience,[Level],[Map],X,Y,Z
FROM dbo.ItemDropPlayerAudit ORDER BY PID,AuditID;
SELECT IID,ISNULL(OldPID,-1),ISNULL(NewPID,-1),[Index],ISNULL(OldNum,-1),ISNULL(NewNum,-1),OtherFieldsChanged
FROM dbo.ItemDropWriteAudit ORDER BY IID,AuditID;
'@))
    [int]$splitId = 0
    $highestBaselineId = ($Baseline | Where-Object { $_.StartsWith('Item|') } |
        ForEach-Object { [int](($_ -split '\|')[2]) } | Measure-Object -Maximum).Maximum
    if ($rows.Count -ne 21 -or ![int]::TryParse(($rows[4] -split '\|')[1], [ref]$splitId) -or
        $splitId -le $highestBaselineId) {
        throw "$Label player drops did not produce exactly one fresh split IID and 12 audited item effects. Observed '$($rows -join ', ')'."
    }
    $expected = @(
        '8114|9033|2|0|149|157|0|0|0|0|0|6144|6144|0'
        '8115|9034|2|0|149|157|0|0|0|0|0|6152|6144|0'
        '8116|9035|2|0|149|157|0|0|0|0|0|6144|6144|0'
        '8115|5433|31|0|136|300|0|0|166|0|0|0|0|0|0|0|0'
        "8115|$splitId|60017|0|0|5|0|0|0|0|0|0|0|0|0|0|0"
        '8115|5431|60018|7|0|3|13|12|145|1|2|3|4|5|6|7|8'
        '8116|5434|60019|0|0|9|0|0|0|0|0|0|0|0|0|0|0'
        '8114|149|149|157|157|0|0|2|0|6144|6144|0'
        '8115|149|149|157|157|0|0|2|0|6152|6144|0'
        '5430|8114|8114|60017|5|3|0'
        '5430|8114|0|60017|3|3|0'
        '5430|0|-1|60017|3|-1|0'
        '5431|8114|0|60018|3|3|0'
        '5431|0|8115|60018|3|3|0'
        '5432|8114|8114|31|100|63|0'
        '5432|8114|0|31|63|63|0'
        '5432|0|-1|31|63|-1|0'
        '5433|8115|8115|31|200|237|0'
        '5433|8115|8115|31|237|300|0'
        "$splitId|-1|8115|60017|-1|2|0"
        "$splitId|8115|8115|60017|2|5|0"
    )
    if (($rows -join "`n") -cne ($expected -join "`n")) {
        throw "$Label player drop inventories, owner-zero transfers, preserved metadata or exact save/audit effects differed. Observed '$($rows -join ', ')'."
    }
    # Per-IID order is meaningful; ordering between distinct Data worker buckets is not required.
    Invoke-SessionFixtureSql $Database @('-Q', @"
SET NOCOUNT ON;
SET XACT_ABORT ON;
BEGIN TRANSACTION;
DELETE dbo.Item WHERE PID=8115 AND IID=$splitId AND [Index]=60017 AND Num=5;
IF @@ROWCOUNT<>1 THROW 51000,'Could not restore the split drop row.',1;
UPDATE dbo.Item SET PID=8114 WHERE PID=8115 AND IID=5431 AND [Index]=60018 AND Num=3;
IF @@ROWCOUNT<>1 THROW 51000,'Could not restore the retained whole IID.',1;
UPDATE dbo.Item SET Num=200 WHERE PID=8115 AND IID=5433 AND [Index]=31 AND Num=300;
IF @@ROWCOUNT<>1 THROW 51000,'Could not restore the recipient wallet.',1;
INSERT dbo.Item (PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale)
VALUES (8114,5430,60017,0,0,5,0,0,0,0,0,0,0,0,0,0,0),
       (8114,5432,31,0,0,100,0,0,0,0,0,0,0,0,0,0,0);
DELETE dbo.ItemDropWriteAudit;
DELETE dbo.ItemDropPlayerAudit;
COMMIT TRANSACTION;
"@)
    return $splitId
}

function Assert-SessionItemDropLogs([string]$Directory, [int[]]$SplitIds) {
    $lines = @(Get-LogContents $Directory | Where-Object {
        $_ -cmatch '^(normal|error) LOG_DB\([0-9]+,(11|12),811[456],'
    })
    $expected = @($SplitIds | ForEach-Object {
        "normal LOG_DB(2,12,8115,0,$_,60017,2,0,0)"
        'normal LOG_DB(3,11,8114,0,5430,60017,3,0,0)'
        'normal LOG_DB(1,12,8115,0,5430,60017,3,0,0)'
        'normal LOG_DB(3,11,8114,0,5431,60018,3,0,0)'
        'normal LOG_DB(3,12,8114,8115,5431,60018,3,0,0)'
        'normal LOG_DB(3,11,8114,0,5432,31,63,0,0)'
        'normal LOG_DB(1,12,8115,0,5432,31,63,0,0)'
    })
    if ((($lines | Sort-Object) -join "`n") -cne (($expected | Sort-Object) -join "`n")) {
        throw "DataSvrT player-drop text audits differed or logged a suppressed small quantity change. Observed '$($lines -join ', ')'."
    }
    'PASS DataSvrT logged exact player drop transfers, retained-IID pickup, split insertion and source deletion'
}

function Assert-SessionItemDropSqlLogs([string]$Database, [int[]]$SplitIds) {
    $rows = @(Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SELECT MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4
FROM dbo.Log WHERE ID1 IN (8114,8115,8116) AND LogType IN (11,12);
'@))
    $expected = @($SplitIds | ForEach-Object {
        "2|12|8115|0|$_|60017|2|0|0"
        '3|11|8114|0|5430|60017|3|0|0'
        '1|12|8115|0|5430|60017|3|0|0'
        '3|11|8114|0|5431|60018|3|0|0'
        '3|12|8114|8115|5431|60018|3|0|0'
        '3|11|8114|0|5432|31|63|0|0'
        '1|12|8115|0|5432|31|63|0|0'
    })
    if ((($rows | Sort-Object) -join "`n") -cne (($expected | Sort-Object) -join "`n")) {
        throw "DataSvrT SQL Log rows did not match exact player-drop audits. Observed '$($rows -join ', ')'."
    }
    'PASS DataSvrT SQL Log persisted all nine exact fields for every player-drop audit'
}
