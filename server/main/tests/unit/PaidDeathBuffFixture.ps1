# Imported only for the independent disposable paid-buff SQL lane.
function Initialize-SessionPaidDeathBuff([string]$Database){
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON; SET XACT_ABORT ON; BEGIN TRANSACTION;
IF EXISTS(SELECT 1 FROM dbo.Player WHERE PID IN(8645,8646) OR UID IN(9480,9481) OR [Name] IN('BuffFixture','BuffForeign'))
 OR EXISTS(SELECT 1 FROM dbo.Item WHERE IID IN(981060,981061)) THROW 51000,'Paid buff fixture identity collision.',1;
SET IDENTITY_INSERT dbo.Player ON;
INSERT dbo.Player(UID,PID,[Name],Class,Specialty,[Level],GRole,Strength,Health,Intelligence,Wisdom,Dexterity,CurHP,CurMP,PUPoint,SUPoint,[Map],X,Y,Z,Face,Hair,Exp,Rage)
VALUES(9480,8645,'BuffFixture',0,0,6,0,60,1,1,1,5,219,189,0,0,0,19456,7168,0,4,7,0,0),
 (9481,8646,'BuffForeign',0,0,2,255,60,1,1,1,5,77,88,0,5,0,19488,7168,0,6,8,17,9);
SET IDENTITY_INSERT dbo.Player OFF;
INSERT dbo.Item(PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale)
VALUES(8645,981060,31,0,136,1000,0,0,197,0,0,0,0,0,0,0,0),
 (8646,981061,31,7,200,19,13,12,222,1,2,3,4,1,6,7,8);
SELECT * INTO dbo.PaidBuffBaselinePlayer FROM dbo.Player;
SELECT * INTO dbo.PaidBuffBaselineItem FROM dbo.Item;
SELECT * INTO dbo.PaidBuffExpectedItem FROM dbo.Item; UPDATE dbo.PaidBuffExpectedItem SET Num=694 WHERE IID=981060;
CREATE TABLE dbo.PaidBuffItemAudit(AuditID int IDENTITY PRIMARY KEY,IID int,OldNum int,NewNum int);
CREATE TABLE dbo.PaidBuffStateAudit(AuditID int IDENTITY PRIMARY KEY,Kind char(1),PID int,[Type] int,Remain int);
CREATE TABLE dbo.PaidBuffSaveAudit(AuditID int IDENTITY PRIMARY KEY,PID int,Changed bit);
COMMIT TRANSACTION;
'@)
    Invoke-SessionFixtureSql $Database @('-Q', @'
CREATE TRIGGER dbo.AuditPaidBuffItem ON dbo.Item AFTER UPDATE AS BEGIN SET NOCOUNT ON;
 INSERT dbo.PaidBuffItemAudit(IID,OldNum,NewNum) SELECT i.IID,d.Num,i.Num FROM inserted i JOIN deleted d ON i.IID=d.IID WHERE i.IID IN(981060,981061);
END;
'@)
    Invoke-SessionFixtureSql $Database @('-Q', @'
CREATE TRIGGER dbo.AuditPaidBuffState ON dbo.BuffRemain AFTER INSERT,UPDATE,DELETE AS BEGIN SET NOCOUNT ON;
 INSERT dbo.PaidBuffStateAudit(Kind,PID,[Type],Remain)
 SELECT CASE WHEN d.PID IS NULL THEN 'I' WHEN i.PID IS NULL THEN 'D' ELSE 'U' END,COALESCE(i.PID,d.PID),COALESCE(i.[Type],d.[Type]),COALESCE(i.Remain,d.Remain)
 FROM inserted i FULL JOIN deleted d ON i.PID=d.PID AND i.[Type]=d.[Type] WHERE COALESCE(i.PID,d.PID) IN(8645,8646);
END;
'@)
    Invoke-SessionFixtureSql $Database @('-Q', @'
CREATE TRIGGER dbo.AuditPaidBuffPlayer ON dbo.Player AFTER UPDATE AS BEGIN SET NOCOUNT ON;
 INSERT dbo.PaidBuffSaveAudit(PID,Changed)
 SELECT i.PID,CASE WHEN EXISTS(SELECT i.UID,i.PID,i.Admin,i.[Name],i.Class,i.Specialty,i.[Level],i.Contribute,i.Exp,i.GID,i.GRole,i.Strength,i.Health,i.Intelligence,i.Wisdom,i.Dexterity,i.CurHP,i.CurMP,i.PUPoint,i.SUPoint,i.Killed,i.[Map],i.X,i.Y,i.Z,i.Face,i.Hair,i.RevivalId,i.Rage
 EXCEPT SELECT d.UID,d.PID,d.Admin,d.[Name],d.Class,d.Specialty,d.[Level],d.Contribute,d.Exp,d.GID,d.GRole,d.Strength,d.Health,d.Intelligence,d.Wisdom,d.Dexterity,d.CurHP,d.CurMP,d.PUPoint,d.SUPoint,d.Killed,d.[Map],d.X,d.Y,d.Z,d.Face,d.Hair,d.RevivalId,d.Rage) THEN 1 ELSE 0 END
 FROM inserted i JOIN deleted d ON i.PID=d.PID WHERE i.PID IN(8645,8646);
END;
'@)
}
function Initialize-SessionPaidDeathBuffAuth([string]$Database){
    Invoke-SessionFixtureSql $Database @('-Q',"SET NOCOUNT ON; IF EXISTS(SELECT 1 FROM dbo.Login WHERE UID IN(9480,9481) OR ID='respecacct') THROW 51000,'Paid buff login collision.',1; INSERT dbo.Login(UID,ID,PWD,Birth,[Type],ExpTime) VALUES(9480,'respecacct',0xFE1FFCB01F79,'19800101',8,0);")
}
function Assert-SessionPaidDeathBuff([string]$Database,[string]$Label,[string]$Directory){
    # Data25 uses independent workers. Equal inserted/retired countdowns in a
    # Data1 reply cannot prove that retirement's two UPDATEs have committed.
    $deadline=[DateTime]::UtcNow.AddSeconds(10)
    do {
        $updates=@(Invoke-SessionFixtureSql $Database @('-Q',"SET NOCOUNT ON;SELECT COUNT(*) FROM dbo.PaidBuffStateAudit WHERE Kind='U' AND PID=8645 AND [Type] IN(16,17);"))
        if($updates.Count -eq 1 -and [int]$updates[0] -eq 2){break}
        Start-Sleep -Milliseconds 100
    } while([DateTime]::UtcNow -lt $deadline)
    if($updates.Count -ne 1 -or [int]$updates[0] -ne 2){throw "$Label did not observe both Data25 retirement updates."}
    $rows=@(Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
IF EXISTS(SELECT * FROM dbo.Player WHERE PID<>4321 EXCEPT SELECT * FROM dbo.PaidBuffBaselinePlayer WHERE PID<>4321)
 OR EXISTS(SELECT * FROM dbo.PaidBuffBaselinePlayer WHERE PID<>4321 EXCEPT SELECT * FROM dbo.Player WHERE PID<>4321)
 OR EXISTS(SELECT * FROM dbo.Item WHERE IID NOT IN(4661,4662,4917) EXCEPT SELECT * FROM dbo.PaidBuffExpectedItem WHERE IID NOT IN(4661,4662,4917))
 OR EXISTS(SELECT * FROM dbo.PaidBuffExpectedItem WHERE IID NOT IN(4661,4662,4917) EXCEPT SELECT * FROM dbo.Item WHERE IID NOT IN(4661,4662,4917))
 THROW 51000,'Paid buff Player/Item full rows or foreign sentinels differ.',1;
IF (SELECT COUNT(*) FROM dbo.BuffRemain WHERE PID=8645 AND [Type] IN(16,17) AND Remain BETWEEN 3590 AND 3600)<>2
 OR EXISTS(SELECT 1 FROM dbo.BuffRemain WHERE PID=8646 OR (PID=8645 AND [Type] NOT IN(16,17)))
 THROW 51000,'Paid buff countdown rows differ.',1;
SELECT IID,OldNum,NewNum FROM dbo.PaidBuffItemAudit ORDER BY AuditID;
SELECT Kind,PID,[Type] FROM dbo.PaidBuffStateAudit ORDER BY [Type],Kind;
SELECT PID,Changed FROM dbo.PaidBuffSaveAudit ORDER BY AuditID;
SELECT MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4 FROM dbo.Log WHERE MainType<>8 AND (ID1 IN(8645,8646) OR IID IN(981060,981061)) ORDER BY Val2;
'@))
    [IO.File]::WriteAllLines((Join-Path $Directory "paid-buff-sql-$Label.txt"),[string[]]$rows,[Text.UTF8Encoding]::new($false))
    $expected="981060|1000|802`n981060|802|694`nI|8645|16`nU|8645|16`nI|8645|17`nU|8645|17`n8645|0`n4|39|8645|0|981060|31|-198|0|0`n4|39|8645|0|981060|31|-108|0|0"
    if(($rows -join "`n") -cne $expected){throw "$Label paid buff SQL/audits differ: $($rows -join ', ')"}
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON; SET XACT_ABORT ON; BEGIN TRANSACTION;
UPDATE dbo.Item SET Num=1000 WHERE IID=981060;
DELETE dbo.BuffRemain WHERE PID=8645 AND [Type] IN(16,17);
DELETE dbo.PaidBuffItemAudit;DELETE dbo.PaidBuffStateAudit;DELETE dbo.PaidBuffSaveAudit;
DELETE dbo.Log WHERE MainType<>8 AND (ID1 IN(8645,8646) OR IID IN(981060,981061));
COMMIT TRANSACTION;
'@)
    "PASS $Label both paid buff rows, reason39 debits, retirement and full foreign preservation"
}
