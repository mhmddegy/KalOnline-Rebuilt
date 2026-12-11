function Initialize-SessionPrivateShop([string]$Database){
    Invoke-SessionFixtureSql $Database @('-Q',@'
SET NOCOUNT ON;
SET IDENTITY_INSERT dbo.Player ON;
INSERT dbo.Player(UID,PID,[Name],Class,Specialty,[Level],Strength,Health,Intelligence,Wisdom,Dexterity,
 CurHP,CurMP,PUPoint,SUPoint,[Map],X,Y,Z,Face,Hair,Exp,Rage)
VALUES(9068,8149,'ShopSeller',0,0,2,60,1,1,1,5,149,157,0,0,0,21760,7168,0,0,0,0,0),
      (9069,8150,'ShopBuyer',0,0,2,60,1,1,1,5,149,157,0,0,0,21792,7168,0,0,0,0,0),
      (9070,8151,'ShopOther',0,0,2,60,1,1,1,5,77,88,0,5,0,21760,7168,0,0,0,17,9);
SET IDENTITY_INSERT dbo.Player OFF;
INSERT dbo.Item(PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale)
VALUES(8149,5520,60070,0,0,5,4,3,197,1,2,3,4,1,6,7,8),
      (8149,5521,31,0,0,100,0,0,0,0,0,0,0,0,0,0,0),
      (8149,5522,60071,0,0,1,7,6,145,2,3,4,5,1,2,3,4),
      (8150,5523,31,0,0,1000,0,0,0,0,0,0,0,0,0,0,0),
      (8151,5529,60070,7,136,9,13,12,145,1,2,3,4,1,6,7,8);
CREATE TABLE dbo.PrivateShopItemAudit(AuditID int IDENTITY PRIMARY KEY,Kind char(1),IID int,OldPID int,NewPID int,
 OldNum int,NewNum int,OldInfo int,NewInfo int,OtherFieldsChanged bit);
CREATE TABLE dbo.PrivateShopSaveAudit(AuditID int IDENTITY PRIMARY KEY,PID int,OtherFieldsChanged bit);
'@)
    Invoke-SessionFixtureSql $Database @('-Q',@'
CREATE TRIGGER dbo.AuditFixturePrivateShopItems ON dbo.Item AFTER INSERT,UPDATE,DELETE AS
BEGIN
 SET NOCOUNT ON;
 INSERT dbo.PrivateShopItemAudit(Kind,IID,OldPID,NewPID,OldNum,NewNum,OldInfo,NewInfo,OtherFieldsChanged)
 SELECT CASE WHEN d.IID IS NULL THEN 'I' WHEN i.IID IS NULL THEN 'D' ELSE 'U' END,
  COALESCE(i.IID,d.IID),COALESCE(d.PID,0),COALESCE(i.PID,0),COALESCE(d.Num,0),COALESCE(i.Num,0),COALESCE(d.Info,0),COALESCE(i.Info,0),
  CASE WHEN i.IID IS NOT NULL AND d.IID IS NOT NULL AND EXISTS(
   SELECT i.[Index],i.Prefix,i.MaxEnd,i.CurEnd,i.SetGem,i.XAttack,i.XMagic,i.XDefense,i.XHit,i.XDodge,i.Protect,i.Special,i.Scale
   EXCEPT
   SELECT d.[Index],d.Prefix,d.MaxEnd,d.CurEnd,d.SetGem,d.XAttack,d.XMagic,d.XDefense,d.XHit,d.XDodge,d.Protect,d.Special,d.Scale
  ) THEN 1 ELSE 0 END
 FROM inserted i FULL OUTER JOIN deleted d ON i.IID=d.IID
 WHERE COALESCE(i.PID,d.PID) IN(8149,8150,8151) OR COALESCE(i.IID,d.IID) IN(5520,5521,5522,5523,5529);
END;
'@)
    Invoke-SessionFixtureSql $Database @('-Q',@'
CREATE TRIGGER dbo.AuditFixturePrivateShopSaves ON dbo.Player AFTER UPDATE AS
BEGIN
 SET NOCOUNT ON;
 IF NOT UPDATE([Level]) RETURN;
 INSERT dbo.PrivateShopSaveAudit(PID,OtherFieldsChanged)
 SELECT i.PID,CASE WHEN EXISTS(SELECT i.UID,i.Admin,i.[Name],i.Class,i.Specialty,i.[Level],i.Contribute,i.Exp,i.GID,i.GRole,
  i.Strength,i.Health,i.Intelligence,i.Wisdom,i.Dexterity,i.CurHP,i.CurMP,i.PUPoint,i.SUPoint,i.Killed,i.[Map],i.X,i.Y,i.Z,i.Face,i.Hair,i.RevivalId,i.Rage
  EXCEPT SELECT d.UID,d.Admin,d.[Name],d.Class,d.Specialty,d.[Level],d.Contribute,d.Exp,d.GID,d.GRole,
  d.Strength,d.Health,d.Intelligence,d.Wisdom,d.Dexterity,d.CurHP,d.CurMP,d.PUPoint,d.SUPoint,d.Killed,d.[Map],d.X,d.Y,d.Z,d.Face,d.Hair,d.RevivalId,d.Rage)
  THEN 1 ELSE 0 END
 FROM inserted i JOIN deleted d ON i.PID=d.PID WHERE i.PID IN(8149,8150,8151);
END;
'@)
}
function Initialize-SessionPrivateShopAuth([string]$Database){
    Invoke-SessionFixtureSql $Database @('-Q',@'
SET NOCOUNT ON;
INSERT dbo.Login(UID,ID,PWD,Birth,[Type],ExpTime)
VALUES(9068,'shopacct',0xFE1FFCB01F79,'19800101',8,0),(9069,'buyacct',0xFE1FFCB01F79,'19800101',8,0);
'@)
}
function Assert-SessionPrivateShop([string]$Database,[string]$Label){
    $fresh=@(Invoke-SessionFixtureSql $Database @('-Q',@'
SET NOCOUNT ON;SELECT IID FROM dbo.Item WHERE PID=8150 AND [Index]=60070;
'@))
    if($fresh.Count-ne1-or[int]$fresh[0]-le5529){throw 'Expected one fresh purchased General IID'}
    $iid=[int]$fresh[0]
    $rows=@(Invoke-SessionFixtureSql $Database @('-Q',@'
SET NOCOUNT ON;
SELECT PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale
 FROM dbo.Item WHERE PID IN(8149,8150,8151) ORDER BY IID;
SELECT Kind,IID,OldPID,NewPID,OldNum,NewNum,OldInfo,NewInfo,OtherFieldsChanged FROM dbo.PrivateShopItemAudit ORDER BY IID,AuditID;
SELECT PID,OtherFieldsChanged FROM dbo.PrivateShopSaveAudit ORDER BY PID;
SELECT UID,PID,Admin,[Name],Class,Specialty,[Level],Contribute,Exp,GID,GRole,Strength,Health,Intelligence,Wisdom,Dexterity,
 CurHP,CurMP,PUPoint,SUPoint,Killed,[Map],X,Y,Z,Face,Hair,RevivalId,Rage FROM dbo.Player WHERE PID IN(8149,8150,8151) ORDER BY PID;
SELECT (SELECT COUNT(*) FROM dbo.Skill WHERE PID IN(8149,8150,8151))+
 (SELECT COUNT(*) FROM dbo.Quest WHERE PID IN(8149,8150,8151))+(SELECT COUNT(*) FROM dbo.BuffRemain WHERE PID IN(8149,8150,8151));
'@))
    $expected=@(
      '8149|5520|60070|0|0|3|4|3|197|1|2|3|4|1|6|7|8',
      '8149|5521|31|0|0|130|0|0|0|0|0|0|0|0|0|0|0',
      '8150|5522|60071|0|0|1|7|6|145|2|3|4|5|1|2|3|4',
      '8150|5523|31|0|0|970|0|0|0|0|0|0|0|0|0|0|0',
      '8151|5529|60070|7|136|9|13|12|145|1|2|3|4|1|6|7|8',
      "8150|$iid|60070|0|0|2|0|0|0|0|0|0|0|0|0|0|0",
      'U|5520|8149|8149|5|3|0|0|0','U|5521|8149|8149|100|120|0|0|0','U|5521|8149|8149|120|130|0|0|0',
      'U|5522|8149|0|1|1|0|0|0','U|5522|0|8150|1|1|0|0|0',
      'U|5523|8150|8150|1000|980|0|0|0','U|5523|8150|8150|980|970|0|0|0',
      "I|$iid|0|8150|0|2|0|0|0",'8149|0','8150|0',
      '9068|8149|0|ShopSeller|0|0|2|0|0|0|0|60|1|1|1|5|149|157|0|0|0|0|21760|7168|0|0|0|0|0',
      '9069|8150|0|ShopBuyer|0|0|2|0|0|0|0|60|1|1|1|5|149|157|0|0|0|0|21792|7168|0|0|0|0|0',
      '9070|8151|0|ShopOther|0|0|2|0|17|0|0|60|1|1|1|5|77|88|0|5|0|0|21760|7168|0|0|0|0|9','0')
    if(($rows-join"`n")-cne($expected-join"`n")){throw "$Label private-shop ownership, metadata, audits, saves or foreign rows differ: $($rows-join', ')"}
    Invoke-SessionFixtureSql $Database @('-Q',@"
SET NOCOUNT ON;SET XACT_ABORT ON;BEGIN TRANSACTION;
UPDATE dbo.Item SET Num=5 WHERE IID=5520 AND PID=8149 AND Num=3;
IF @@ROWCOUNT<>1 THROW 51000,'Could not reset partial shop stock.',1;
UPDATE dbo.Item SET Num=100 WHERE IID=5521 AND PID=8149 AND Num=130;
IF @@ROWCOUNT<>1 THROW 51000,'Could not reset seller wallet.',1;
UPDATE dbo.Item SET PID=8149 WHERE IID=5522 AND PID=8150 AND Info=0 AND Num=1;
IF @@ROWCOUNT<>1 THROW 51000,'Could not reset whole shop stock.',1;
UPDATE dbo.Item SET Num=1000 WHERE IID=5523 AND PID=8150 AND Num=970;
IF @@ROWCOUNT<>1 THROW 51000,'Could not reset buyer wallet.',1;
DELETE dbo.Item WHERE IID=$iid AND PID=8150 AND [Index]=60070 AND Num=2 AND Info=0;
IF @@ROWCOUNT<>1 THROW 51000,'Could not remove purchased fresh split.',1;
DELETE dbo.PrivateShopItemAudit;DELETE dbo.PrivateShopSaveAudit;COMMIT TRANSACTION;
"@)
    Write-Host "PASS $Label DataSvrT persisted partial and whole shop sales, durable Info0, seven updates/one insert, two saves and foreign metadata"
    return $iid
}
function Get-SessionPrivateShopLogs([int[]]$FreshIds,[switch]$Sql){
    foreach($iid in $FreshIds){
        foreach($row in @('4|26|8149|0|5520|60070|-2|0|0',"2|26|8150|0|$iid|60070|2|0|0",
            '4|26|8150|0|5523|31|-20|0|0','4|26|8149|0|5521|31|20|0|0',
            '3|26|8149|0|5522|60071|1|0|0','3|26|0|8150|5522|60071|1|0|0',
            '4|26|8150|0|5523|31|-10|0|0','4|26|8149|0|5521|31|10|0|0')){
            if($Sql){$row}else{'normal LOG_DB('+$row.Replace('|',',')+')'}
        }
    }
}
function Assert-SessionPrivateShopLogs([string]$Directory,[int[]]$FreshIds){
    $rows=@(Get-LogContents $Directory|Where-Object{$_-cmatch'^(normal|error) LOG_DB\([1234],26,'})
    $expected=@(Get-SessionPrivateShopLogs $FreshIds)
    if((($rows|Sort-Object)-join"`n")-cne(($expected|Sort-Object)-join"`n")){throw 'Private-shop text audit fields differ'}
    'PASS DataSvrT private-shop text audits retain eight exact reason26 records per harness'
}
function Assert-SessionPrivateShopSqlLogs([string]$Database,[int[]]$FreshIds){
    $rows=@(Invoke-SessionFixtureSql $Database @('-Q',@'
SET NOCOUNT ON;SELECT MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4 FROM dbo.Log
WHERE LogType=26 AND (ID1 IN(8149,8150,8151) OR ID2 IN(8149,8150,8151) OR IID IN(5520,5521,5522,5523,5529));
'@))
    $expected=@(Get-SessionPrivateShopLogs $FreshIds -Sql)
    if((($rows|Sort-Object)-join"`n")-cne(($expected|Sort-Object)-join"`n")){throw "Private-shop SQL audit fields differ: $($rows-join', ')"}
    'PASS DataSvrT private-shop SQL audits retain all nine exact fields and small reason26 deltas'
}
