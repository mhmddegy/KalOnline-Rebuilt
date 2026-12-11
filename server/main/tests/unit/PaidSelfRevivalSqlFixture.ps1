# Independent disposable KO marker, item and player rows; import does no I/O.
function Initialize-SessionPaidSelfRevival([string]$Database,[int]$Percent){
    $index=if($Percent -eq 80){483}else{482}
    $sql=@'
SET NOCOUNT ON;SET XACT_ABORT ON;BEGIN TRANSACTION;
IF EXISTS(SELECT 1 FROM dbo.Player WHERE PID IN(8645,8646) OR UID IN(9480,9481)) OR EXISTS(SELECT 1 FROM dbo.Item WHERE IID IN(981060,981061)) THROW 51000,'Paid revival fixture identity collision.',1;
SET IDENTITY_INSERT dbo.Player ON;
INSERT dbo.Player(UID,PID,[Name],Class,Specialty,[Level],GRole,Strength,Health,Intelligence,Wisdom,Dexterity,CurHP,CurMP,PUPoint,SUPoint,[Map],X,Y,Z,Face,Hair,Exp,Rage)
VALUES(9480,8645,'ReviveFixture',0,0,6,0,60,1,1,1,5,0,10,0,0,0,19456,7168,0,4,7,19,0),
 (9481,8646,'ReviveForeign',0,0,2,255,60,1,1,1,5,77,88,0,5,0,19488,7168,0,6,8,17,9);
SET IDENTITY_INSERT dbo.Player OFF;
INSERT dbo.Item(PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale)
VALUES(8645,981060,__INDEX__,0,0,2,0,0,0,0,0,0,0,0,0,0,0),(8646,981061,31,7,200,19,13,12,222,1,2,3,4,1,6,7,8);
INSERT dbo.BuffRemain(PID,[Type],Remain) VALUES(8645,65,600);
SELECT * INTO dbo.PaidRevivalBaselinePlayer FROM dbo.Player;SELECT * INTO dbo.PaidRevivalBaselineItem FROM dbo.Item;
SELECT * INTO dbo.PaidRevivalBaselineBuff FROM dbo.BuffRemain;
CREATE TABLE dbo.PaidRevivalItemAudit(IID int,OldNum int,NewNum int);
CREATE TABLE dbo.PaidRevivalBuffAudit(Kind char(1),PID int,[Type] int,Remain int);
COMMIT TRANSACTION;
'@
    Invoke-SessionFixtureSql $Database @('-Q',$sql.Replace('__INDEX__',[string]$index))
    Invoke-SessionFixtureSql $Database @('-Q', @'
CREATE TRIGGER dbo.AuditPaidRevivalItem ON dbo.Item AFTER UPDATE AS BEGIN SET NOCOUNT ON;
 INSERT dbo.PaidRevivalItemAudit SELECT i.IID,d.Num,i.Num FROM inserted i JOIN deleted d ON i.IID=d.IID WHERE i.IID IN(981060,981061); END;
'@)
    Invoke-SessionFixtureSql $Database @('-Q', @'
CREATE TRIGGER dbo.AuditPaidRevivalBuff ON dbo.BuffRemain AFTER INSERT,UPDATE,DELETE AS BEGIN SET NOCOUNT ON;
 INSERT dbo.PaidRevivalBuffAudit SELECT CASE WHEN d.PID IS NULL THEN 'I' WHEN i.PID IS NULL THEN 'D' ELSE 'U' END,COALESCE(i.PID,d.PID),COALESCE(i.[Type],d.[Type]),COALESCE(i.Remain,d.Remain)
 FROM inserted i FULL JOIN deleted d ON i.PID=d.PID AND i.[Type]=d.[Type] WHERE COALESCE(i.PID,d.PID) IN(8645,8646); END;
'@)
}
function Assert-SessionPaidSelfRevival([string]$Database,[string]$Label,[string]$Directory,[int]$Percent){
    $experience=if($Percent -eq 80){17}else{19}
    $query=@'
SET NOCOUNT ON;
SELECT * INTO #ExpectedPlayer FROM dbo.PaidRevivalBaselinePlayer;UPDATE #ExpectedPlayer SET CurHP=65,CurMP=56,Exp=__EXP__ WHERE PID=8645;
IF EXISTS(SELECT * FROM dbo.Player WHERE PID<>4321 EXCEPT SELECT * FROM #ExpectedPlayer WHERE PID<>4321) OR EXISTS(SELECT * FROM #ExpectedPlayer WHERE PID<>4321 EXCEPT SELECT * FROM dbo.Player WHERE PID<>4321) THROW 51000,'Paid revival Player rows differ.',1;
SELECT * INTO #ExpectedItem FROM dbo.PaidRevivalBaselineItem;UPDATE #ExpectedItem SET Num=1 WHERE IID=981060;
IF EXISTS(SELECT * FROM dbo.Item WHERE IID NOT IN(4661,4662,4917) EXCEPT SELECT * FROM #ExpectedItem WHERE IID NOT IN(4661,4662,4917)) OR EXISTS(SELECT * FROM #ExpectedItem WHERE IID NOT IN(4661,4662,4917) EXCEPT SELECT * FROM dbo.Item WHERE IID NOT IN(4661,4662,4917)) THROW 51000,'Paid revival item rows differ.',1;
IF EXISTS(SELECT * FROM dbo.BuffRemain WHERE PID IN(8645,8646)) OR (SELECT COUNT(*) FROM dbo.PaidRevivalBuffAudit WHERE Kind='D' AND PID=8645 AND [Type]=65 AND Remain BETWEEN 590 AND 600)<>1 OR (SELECT COUNT(*) FROM dbo.PaidRevivalBuffAudit)<>1 THROW 51000,'Paid revival marker deletion differs.',1;
IF (SELECT COUNT(*) FROM dbo.PaidRevivalItemAudit WHERE IID=981060 AND OldNum=2 AND NewNum=1)<>1 OR (SELECT COUNT(*) FROM dbo.PaidRevivalItemAudit)<>1 THROW 51000,'Paid revival debit differs.',1;
SELECT MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4 FROM dbo.Log WHERE MainType<>8 AND (ID1 IN(8645,8646) OR IID IN(981060,981061));
'@
    $rows=@(Invoke-SessionFixtureSql $Database @('-Q',$query.Replace('__EXP__',[string]$experience)))
    [IO.File]::WriteAllLines((Join-Path $Directory "paid-revival-$Percent-$Label-sql.txt"),[string[]]$rows,[Text.UTF8Encoding]::new($false))
    $index=if($Percent -eq 80){483}else{482};$expected="4|43|8645|0|981060|$index|-1|0|0"
    if(($rows -join "`n") -cne $expected){throw "$Label paid revival audit differs: $($rows -join ', ')"}
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;SET XACT_ABORT ON;BEGIN TRANSACTION;
UPDATE dbo.Player SET CurHP=0,CurMP=10,Exp=19 WHERE PID=8645;UPDATE dbo.Item SET Num=2 WHERE IID=981060;INSERT dbo.BuffRemain(PID,[Type],Remain) VALUES(8645,65,600);
DELETE dbo.PaidRevivalItemAudit;DELETE dbo.PaidRevivalBuffAudit;DELETE dbo.Log WHERE MainType<>8 AND (ID1 IN(8645,8646) OR IID IN(981060,981061));
COMMIT TRANSACTION;
'@)
    "PASS $Label paid revival$Percent, marker deletion, reason43 debit and full-row preservation"
}
