function Write-SessionPaidChatFailure([string]$Database,[string]$Directory,[string]$Label){
    $rows=@(Invoke-SessionFixtureSql $Database @('-Q',"SET NOCOUNT ON;SELECT 'Player',* FROM dbo.Player WHERE PID BETWEEN 8420 AND 8423 ORDER BY PID;SELECT 'Item',* FROM dbo.Item WHERE IID IN(981080,981081);SELECT 'ItemAudit',* FROM dbo.PaidChatItemAudit;SELECT 'Log',MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4 FROM dbo.Log WHERE MainType<>8 AND (ID1 BETWEEN 8420 AND 8423 OR IID IN(981080,981081));"))
    [IO.File]::WriteAllLines((Join-Path $Directory "paid-chat-$Label-failure.txt"),[string[]]$rows,[Text.UTF8Encoding]::new($false))
}
function Initialize-SessionPaidChat([string]$Database){
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;SET XACT_ABORT ON;BEGIN TRANSACTION;
IF EXISTS(SELECT 1 FROM dbo.Player WHERE PID BETWEEN 8420 AND 8423 OR UID BETWEEN 9340 AND 9343) OR EXISTS(SELECT 1 FROM dbo.Item WHERE IID IN(981080,981081)) THROW 51000,'Paid chat identity collision.',1;
SET IDENTITY_INSERT dbo.Player ON;
INSERT dbo.Player(UID,PID,[Name],Class,Specialty,[Level],GRole,Strength,Health,Intelligence,Wisdom,Dexterity,CurHP,CurMP,PUPoint,SUPoint,[Map],X,Y,Z,Face,Hair,Exp,Rage)
VALUES(9340,8420,'ChatSender',0,0,2,0,60,1,1,1,5,149,157,0,0,0,106560,7168,0,4,7,0,0),
 (9341,8421,'ChatEdge',0,0,2,0,60,1,1,1,5,149,157,0,0,0,108160,7168,0,4,7,0,0),
 (9342,8422,'ChatOutside',0,0,2,0,60,1,1,1,5,149,157,0,0,0,104928,7168,0,4,7,0,0),
 (9343,8423,'ChatLoaded',0,0,2,0,60,1,1,1,5,149,157,0,0,0,106560,7168,0,4,7,0,0);
SET IDENTITY_INSERT dbo.Player OFF;
INSERT dbo.Item(PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale)
VALUES(8420,981080,513,0,0,2,0,0,197,0,0,0,0,0,0,0,0),(8420,981081,515,0,0,2,0,0,196,0,0,0,0,0,0,0,0);
SELECT * INTO dbo.PaidChatBaselinePlayer FROM dbo.Player;SELECT * INTO dbo.PaidChatBaselineItem FROM dbo.Item;
CREATE TABLE dbo.PaidChatItemAudit(IID int,OldNum int,NewNum int,Kind char(1));
COMMIT TRANSACTION;
'@)
    Invoke-SessionFixtureSql $Database @('-Q', @'
CREATE TRIGGER dbo.AuditPaidChatItem ON dbo.Item AFTER UPDATE,DELETE AS BEGIN SET NOCOUNT ON;
 INSERT dbo.PaidChatItemAudit SELECT COALESCE(i.IID,d.IID),d.Num,i.Num,CASE WHEN i.IID IS NULL THEN 'D' ELSE 'U' END
 FROM inserted i FULL JOIN deleted d ON i.IID=d.IID WHERE COALESCE(i.IID,d.IID) IN(981080,981081); END;
'@)
}
function Assert-SessionPaidChat([string]$Database,[string]$Label,[string]$Directory){
    $rows=@(Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
IF EXISTS(SELECT * FROM dbo.Player WHERE PID<>4321 EXCEPT SELECT * FROM dbo.PaidChatBaselinePlayer WHERE PID<>4321) OR EXISTS(SELECT * FROM dbo.PaidChatBaselinePlayer WHERE PID<>4321 EXCEPT SELECT * FROM dbo.Player WHERE PID<>4321) THROW 51000,'Paid chat player rows differ.',1;
IF EXISTS(SELECT * FROM dbo.Item WHERE IID NOT IN(4661,4662,4917) EXCEPT SELECT * FROM dbo.PaidChatBaselineItem WHERE IID NOT IN(4661,4662,4917,981080,981081)) OR EXISTS(SELECT * FROM dbo.PaidChatBaselineItem WHERE IID NOT IN(4661,4662,4917,981080,981081) EXCEPT SELECT * FROM dbo.Item WHERE IID NOT IN(4661,4662,4917)) THROW 51000,'Paid chat item or foreign rows differ.',1;
SELECT IID,OldNum,ISNULL(NewNum,-1),Kind FROM dbo.PaidChatItemAudit ORDER BY IID,Kind DESC;
SELECT MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4 FROM dbo.Log WHERE MainType<>8 AND (ID1 BETWEEN 8420 AND 8423 OR IID IN(981080,981081)) ORDER BY IID,Val2;
'@))
    [IO.File]::WriteAllLines((Join-Path $Directory "paid-chat-$Label-sql.txt"),[string[]]$rows,[Text.UTF8Encoding]::new($false))
    # Data8 reason9 is audit-silent; the final Data3 carries the paid version byte.
    $expected="981080|2|1|U`n981080|1|-1|D`n981081|2|1|U`n981081|1|-1|D`n1|9|8420|0|981080|513|1|50432|0`n1|9|8420|0|981081|515|1|50176|0"
    if(($rows -join "`n") -cne $expected){throw "$Label paid chat SQL audit differs: $($rows -join ', ')"}
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;SET XACT_ABORT ON;BEGIN TRANSACTION;
INSERT dbo.Item SELECT * FROM dbo.PaidChatBaselineItem WHERE IID IN(981080,981081);DELETE dbo.PaidChatItemAudit;
DELETE dbo.Log WHERE MainType<>8 AND (ID1 BETWEEN 8420 AND 8423 OR IID IN(981080,981081));COMMIT TRANSACTION;
'@)
    "PASS $Label paid chat token updates/deletes and full-row preservation"
}
