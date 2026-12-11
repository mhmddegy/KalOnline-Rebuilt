# Independent disposable country2 paid epoch item and owner/foreign rows.
function Initialize-SessionPaidEpochPotion([string]$Database,[int]$Type){
    $index=@{30=469;31=473;32=477}[$Type]
    $query=@'
SET NOCOUNT ON;SET XACT_ABORT ON;BEGIN TRANSACTION;
IF EXISTS(SELECT 1 FROM dbo.Player WHERE PID IN(8645,8646) OR UID IN(9480,9481)) OR EXISTS(SELECT 1 FROM dbo.Item WHERE IID IN(981060,981061)) THROW 51000,'Paid epoch fixture identity collision.',1;
SET IDENTITY_INSERT dbo.Player ON;
INSERT dbo.Player(UID,PID,[Name],Class,Specialty,[Level],GRole,Strength,Health,Intelligence,Wisdom,Dexterity,CurHP,CurMP,PUPoint,SUPoint,[Map],X,Y,Z,Face,Hair,Exp,Rage)
VALUES(9480,8645,'BuffFixture',0,0,6,0,60,1,1,1,5,219,189,0,0,0,19456,7168,0,4,7,0,0),
 (9481,8646,'BuffForeign',0,0,2,255,60,1,1,1,5,77,88,0,5,0,19488,7168,0,6,8,17,9);
SET IDENTITY_INSERT dbo.Player OFF;
INSERT dbo.Item(PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale)
VALUES(8645,981060,__INDEX__,0,136,2,0,0,197,0,0,0,0,0,0,0,0),(8646,981061,31,7,200,19,13,12,222,1,2,3,4,1,6,7,8);
SELECT * INTO dbo.PaidEpochBaselinePlayer FROM dbo.Player;SELECT * INTO dbo.PaidEpochBaselineItem FROM dbo.Item;SELECT * INTO dbo.PaidEpochBaselineBuff FROM dbo.BuffRemain;
CREATE TABLE dbo.PaidEpochItemAudit(IID int,OldNum int,NewNum int);CREATE TABLE dbo.PaidEpochBuffAudit(Kind char(1),PID int,[Type] int,Remain int);
COMMIT TRANSACTION;
'@
    Invoke-SessionFixtureSql $Database @('-Q',$query.Replace('__INDEX__',[string]$index))
    Invoke-SessionFixtureSql $Database @('-Q',@'
CREATE TRIGGER dbo.AuditPaidEpochItem ON dbo.Item AFTER UPDATE AS BEGIN SET NOCOUNT ON;
 INSERT dbo.PaidEpochItemAudit SELECT i.IID,d.Num,i.Num FROM inserted i JOIN deleted d ON i.IID=d.IID WHERE i.IID IN(981060,981061); END;
'@)
    Invoke-SessionFixtureSql $Database @('-Q',@'
CREATE TRIGGER dbo.AuditPaidEpochBuff ON dbo.BuffRemain AFTER INSERT,UPDATE,DELETE AS BEGIN SET NOCOUNT ON;
 INSERT dbo.PaidEpochBuffAudit SELECT CASE WHEN d.PID IS NULL THEN 'I' WHEN i.PID IS NULL THEN 'D' ELSE 'U' END,COALESCE(i.PID,d.PID),COALESCE(i.[Type],d.[Type]),COALESCE(i.Remain,d.Remain)
 FROM inserted i FULL JOIN deleted d ON i.PID=d.PID AND i.[Type]=d.[Type] WHERE COALESCE(i.PID,d.PID) IN(8645,8646); END;
'@)
}
function Assert-SessionPaidEpochPotion([string]$Database,[string]$Label,[string]$Directory,[int]$Type){
    $index=@{30=469;31=473;32=477}[$Type]
    $query=@'
SET NOCOUNT ON;
SELECT * INTO #ExpectedItem FROM dbo.PaidEpochBaselineItem;UPDATE #ExpectedItem SET Num=1 WHERE IID=981060;
IF EXISTS(SELECT * FROM dbo.Player WHERE PID<>4321 EXCEPT SELECT * FROM dbo.PaidEpochBaselinePlayer WHERE PID<>4321) OR EXISTS(SELECT * FROM dbo.PaidEpochBaselinePlayer WHERE PID<>4321 EXCEPT SELECT * FROM dbo.Player WHERE PID<>4321) THROW 51000,'Paid epoch Player rows differ.',1;
IF EXISTS(SELECT * FROM dbo.Item WHERE IID NOT IN(4661,4662,4917) EXCEPT SELECT * FROM #ExpectedItem WHERE IID NOT IN(4661,4662,4917)) OR EXISTS(SELECT * FROM #ExpectedItem WHERE IID NOT IN(4661,4662,4917) EXCEPT SELECT * FROM dbo.Item WHERE IID NOT IN(4661,4662,4917)) THROW 51000,'Paid epoch Item rows differ.',1;
DECLARE @now int=DATEDIFF(second,CONVERT(datetime,'19700101',112),GETUTCDATE());
IF EXISTS(SELECT * FROM dbo.BuffRemain WHERE PID<>8645 EXCEPT SELECT * FROM dbo.PaidEpochBaselineBuff WHERE PID<>8645) OR EXISTS(SELECT * FROM dbo.PaidEpochBaselineBuff WHERE PID<>8645 EXCEPT SELECT * FROM dbo.BuffRemain WHERE PID<>8645) THROW 51000,'Paid epoch unrelated buff rows differ.',1;
IF (SELECT COUNT(*) FROM dbo.BuffRemain WHERE PID=8645 AND [Type]=__TYPE__ AND Remain BETWEEN @now+86370 AND @now+86401)<>1 OR EXISTS(SELECT * FROM dbo.BuffRemain WHERE PID=8646 OR (PID=8645 AND [Type]<>__TYPE__)) THROW 51000,'Paid epoch absolute expiry differs.',1;
IF (SELECT COUNT(*) FROM dbo.PaidEpochBuffAudit WHERE Kind='I' AND PID=8645 AND [Type]=__TYPE__ AND Remain BETWEEN @now+86370 AND @now+86401)<>1 OR (SELECT COUNT(*) FROM dbo.PaidEpochBuffAudit)<>1 THROW 51000,'Paid epoch Data25 insert/retirement differs.',1;
IF (SELECT COUNT(*) FROM dbo.PaidEpochItemAudit WHERE IID=981060 AND OldNum=2 AND NewNum=1)<>1 OR (SELECT COUNT(*) FROM dbo.PaidEpochItemAudit)<>1 THROW 51000,'Paid epoch reason43 debit differs.',1;
SELECT MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4 FROM dbo.Log WHERE MainType<>8 AND (ID1 IN(8645,8646) OR IID IN(981060,981061));
SELECT PID,[Type],Remain FROM dbo.BuffRemain WHERE PID IN(8645,8646);
'@
    $rows=@(Invoke-SessionFixtureSql $Database @('-Q',$query.Replace('__TYPE__',[string]$Type)))
    [IO.File]::WriteAllLines((Join-Path $Directory "paid-epoch-$Type-$Label-sql.txt"),[string[]]$rows,[Text.UTF8Encoding]::new($false))
    if($rows.Count-ne2-or$rows[0]-cne"4|43|8645|0|981060|$index|-1|0|0"-or$rows[1]-notmatch"^8645\|$Type\|[0-9]+$"){throw "$Label paid epoch SQL audit differs: $($rows -join ', ')"}
    Invoke-SessionFixtureSql $Database @('-Q',@'
SET NOCOUNT ON;SET XACT_ABORT ON;BEGIN TRANSACTION;
UPDATE dbo.Item SET Num=2 WHERE IID=981060;DELETE dbo.BuffRemain WHERE PID=8645;
DELETE dbo.PaidEpochItemAudit;DELETE dbo.PaidEpochBuffAudit;DELETE dbo.Log WHERE MainType<>8 AND (ID1 IN(8645,8646) OR IID IN(981060,981061));COMMIT TRANSACTION;
'@)
    "PASS $Label paid epoch type$Type, absolute expiry, one reason43 debit and foreign preservation"
}
