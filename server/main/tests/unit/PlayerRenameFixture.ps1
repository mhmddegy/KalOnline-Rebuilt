# Disposable, guildless rename fixture; import has no side effects.
function Initialize-SessionPlayerRename([string]$Database){
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON; SET XACT_ABORT ON; BEGIN TRANSACTION;
IF EXISTS(SELECT 1 FROM dbo.Player WHERE PID IN(8643,8644) OR UID IN(9480,9481) OR [Name] IN('RenameOld','RenameNew','RenameForeign'))
 OR EXISTS(SELECT 1 FROM dbo.Item WHERE IID IN(981050,981051)) THROW 51000,'Rename fixture identity collision.',1;
SET IDENTITY_INSERT dbo.Player ON;
INSERT dbo.Player(UID,PID,[Name],Class,Specialty,[Level],GRole,Strength,Health,Intelligence,Wisdom,Dexterity,CurHP,CurMP,PUPoint,SUPoint,[Map],X,Y,Z,Face,Hair,Exp,Rage)
VALUES(9480,8643,'RenameOld',0,0,2,0,60,1,1,1,5,149,157,0,0,0,19456,7168,0,4,7,0,0),
 (9481,8644,'RenameForeign',0,0,2,255,60,1,1,1,5,77,88,0,5,0,19488,7168,0,6,8,17,9);
SET IDENTITY_INSERT dbo.Player OFF;
INSERT dbo.Item(PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale)
VALUES(8643,981050,639,0,136,2,0,0,197,0,0,0,0,0,0,0,0),
 (8644,981051,639,7,200,19,13,12,222,1,2,3,4,1,6,7,8);
CREATE TABLE dbo.NameChanged(ChangedAt datetime NOT NULL,[Type] int NOT NULL,PID int NOT NULL,OldName varchar(16) NOT NULL,NewName varchar(16) NOT NULL);
INSERT dbo.MLM(PID,Relation,[Name],RPID,RUID,Class,[Level]) VALUES(8990,1,'RenameOld',8643,9480,0,2),(8990,0,'RenameOld',8643,9480,0,2);
INSERT dbo.Friend(PID,FPID,FName) VALUES(8990,8643,'RenameOld');
SELECT * INTO dbo.RenameBaselinePlayer FROM dbo.Player;
SELECT * INTO dbo.RenameBaselineItem FROM dbo.Item;
SELECT * INTO dbo.RenameExpectedPlayer FROM dbo.Player; UPDATE dbo.RenameExpectedPlayer SET [Name]='RenameNew' WHERE PID=8643;
SELECT * INTO dbo.RenameExpectedItem FROM dbo.Item; UPDATE dbo.RenameExpectedItem SET Num=1 WHERE IID=981050;
CREATE TABLE dbo.RenameItemAudit(AuditID int IDENTITY PRIMARY KEY,IID int,OldNum int,NewNum int);
CREATE TABLE dbo.RenamePlayerAudit(AuditID int IDENTITY PRIMARY KEY,PID int,OldName varchar(16),NewName varchar(16));
COMMIT TRANSACTION;
'@)
    Invoke-SessionFixtureSql $Database @('-Q', @'
CREATE TRIGGER dbo.AuditRenameItem ON dbo.Item AFTER UPDATE AS BEGIN SET NOCOUNT ON;
 INSERT dbo.RenameItemAudit(IID,OldNum,NewNum) SELECT i.IID,d.Num,i.Num FROM inserted i JOIN deleted d ON i.IID=d.IID WHERE i.IID IN(981050,981051);
END;
'@)
    Invoke-SessionFixtureSql $Database @('-Q', @'
CREATE TRIGGER dbo.AuditRenamePlayer ON dbo.Player AFTER UPDATE AS BEGIN SET NOCOUNT ON;
 INSERT dbo.RenamePlayerAudit(PID,OldName,NewName) SELECT i.PID,d.[Name],i.[Name] FROM inserted i JOIN deleted d ON i.PID=d.PID WHERE i.PID IN(8643,8644);
END;
'@)
}
function Initialize-SessionPlayerRenameAuth([string]$Database){
    Invoke-SessionFixtureSql $Database @('-Q',"SET NOCOUNT ON; IF EXISTS(SELECT 1 FROM dbo.Login WHERE UID IN(9480,9481) OR ID='respecacct') THROW 51000,'Rename login collision.',1; INSERT dbo.Login(UID,ID,PWD,Birth,[Type],ExpTime) VALUES(9480,'respecacct',0xFE1FFCB01F79,'19800101',8,0);")
}
function Assert-SessionPlayerRename([string]$Database,[string]$Label,[string]$Directory){
    $rows=@(Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
IF EXISTS(SELECT * FROM dbo.Player WHERE PID<>4321 EXCEPT SELECT * FROM dbo.RenameExpectedPlayer WHERE PID<>4321)
 OR EXISTS(SELECT * FROM dbo.RenameExpectedPlayer WHERE PID<>4321 EXCEPT SELECT * FROM dbo.Player WHERE PID<>4321)
 OR EXISTS(SELECT * FROM dbo.Item WHERE IID NOT IN(4661,4662,4917) EXCEPT SELECT * FROM dbo.RenameExpectedItem WHERE IID NOT IN(4661,4662,4917))
 OR EXISTS(SELECT * FROM dbo.RenameExpectedItem WHERE IID NOT IN(4661,4662,4917) EXCEPT SELECT * FROM dbo.Item WHERE IID NOT IN(4661,4662,4917))
 THROW 51000,'Rename full Player/Item rows or sentinels differ.',1;
IF (SELECT COUNT(*) FROM dbo.BuffRemain WHERE PID=8643 AND [Type]=97 AND Remain BETWEEN DATEDIFF(second,'19700101',GETUTCDATE())+1814300 AND DATEDIFF(second,'19700101',GETUTCDATE())+1814400)<>1
 OR EXISTS(SELECT 1 FROM dbo.BuffRemain WHERE PID=8644) THROW 51000,'Rename epoch marker missing or foreign marker changed.',1;
SELECT IID,OldNum,NewNum FROM dbo.RenameItemAudit ORDER BY AuditID;
SELECT PID,OldName,NewName FROM dbo.RenamePlayerAudit ORDER BY AuditID;
SELECT [Type],PID,OldName,NewName FROM dbo.NameChanged;
SELECT Relation,[Name] FROM dbo.MLM WHERE PID=8990 AND RPID=8643 ORDER BY Relation;
SELECT FName FROM dbo.Friend WHERE PID=8990 AND FPID=8643;
SELECT MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4 FROM dbo.Log WHERE MainType<>8 AND (ID1 IN(8643,8644) OR IID IN(981050,981051));
'@))
    [IO.File]::WriteAllLines((Join-Path $Directory "player-rename-sql-$Label.txt"),[string[]]$rows,[Text.UTF8Encoding]::new($false))
    # Original UpdateItemNum suppresses LOG_DB for reason 9. The trailing Log
    # query above must therefore return zero rows for this actor/item.
    if(($rows -join "`n") -cne "981050|2|1`n8643|RenameOld|RenameNew`n8643|RenameNew|RenameNew`n0|8643|RenameOld|RenameNew`n0|RenameOld`n1|RenameNew`nRenameNew") {throw "$Label rename SQL/audit chain differs: $($rows -join ', ')"}
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON; SET XACT_ABORT ON; BEGIN TRANSACTION;
UPDATE dbo.Player SET [Name]='RenameOld' WHERE PID=8643;
UPDATE dbo.Item SET Num=2 WHERE IID=981050;
DELETE dbo.BuffRemain WHERE PID=8643 AND [Type]=97;
DELETE dbo.NameChanged; DELETE dbo.RenameItemAudit; DELETE dbo.RenamePlayerAudit;
DELETE dbo.Log WHERE MainType<>8 AND (ID1 IN(8643,8644) OR IID IN(981050,981051));
UPDATE dbo.MLM SET [Name]='RenameOld' WHERE PID=8990 AND RPID=8643;
UPDATE dbo.Friend SET FName='RenameOld' WHERE PID=8990 AND FPID=8643;
COMMIT TRANSACTION;
'@)
    "PASS $Label persisted rename, scroll, epoch and foreign full rows"
}
