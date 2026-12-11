function Initialize-SessionPlayerTrade([string]$Database){
    Invoke-SessionFixtureSql $Database @('-Q',@'
SET NOCOUNT ON;
SET IDENTITY_INSERT dbo.Player ON;
INSERT dbo.Player(UID,PID,[Name],Class,Specialty,[Level],Strength,Health,Intelligence,Wisdom,Dexterity,
 CurHP,CurMP,PUPoint,SUPoint,[Map],X,Y,Z,Face,Hair,Exp,Rage)
VALUES(9060,8141,'TradeFixtureA',0,0,2,60,1,1,1,5,149,157,0,0,0,18432,7168,0,0,0,0,0),
      (9061,8142,'TradeFixtureB',0,0,2,60,1,1,1,5,149,157,0,0,0,18464,7168,0,0,0,0,0),
      (9062,8143,'TradeOther',0,0,2,60,1,1,1,5,77,88,0,5,0,18432,7168,0,0,0,17,9);
SET IDENTITY_INSERT dbo.Player OFF;
INSERT dbo.Item(PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale)
VALUES(8141,5470,60060,0,0,2,4,3,197,1,2,3,4,1,6,7,8),
      (8141,5471,31,0,0,100,0,0,0,0,0,0,0,0,0,0,0),
      (8142,5472,60061,0,0,5,7,6,145,2,3,4,5,1,2,3,4),
      (8142,5473,31,0,0,40,0,0,0,0,0,0,0,0,0,0,0),
      (8143,5479,60060,7,136,9,13,12,145,1,2,3,4,1,6,7,8);
CREATE TABLE dbo.PlayerTradeItemAudit(AuditID int IDENTITY PRIMARY KEY,Kind char(1),IID int,OldPID int,NewPID int,
 OldNum int,NewNum int,OldInfo int,NewInfo int,OtherFieldsChanged bit);
CREATE TABLE dbo.PlayerTradeSaveAudit(AuditID int IDENTITY PRIMARY KEY,PID int,OtherFieldsChanged bit);
'@)
    Invoke-SessionFixtureSql $Database @('-Q',@'
CREATE TRIGGER dbo.AuditFixturePlayerTradeItems ON dbo.Item AFTER INSERT,UPDATE,DELETE AS
BEGIN
 SET NOCOUNT ON;
 INSERT dbo.PlayerTradeItemAudit(Kind,IID,OldPID,NewPID,OldNum,NewNum,OldInfo,NewInfo,OtherFieldsChanged)
 SELECT CASE WHEN d.IID IS NULL THEN 'I' WHEN i.IID IS NULL THEN 'D' ELSE 'U' END,
  COALESCE(i.IID,d.IID),COALESCE(d.PID,0),COALESCE(i.PID,0),COALESCE(d.Num,0),COALESCE(i.Num,0),COALESCE(d.Info,0),COALESCE(i.Info,0),
  CASE WHEN i.IID IS NOT NULL AND d.IID IS NOT NULL AND EXISTS(
   SELECT i.[Index],i.Prefix,i.MaxEnd,i.CurEnd,i.SetGem,i.XAttack,i.XMagic,i.XDefense,i.XHit,i.XDodge,i.Protect,i.Special,i.Scale
   EXCEPT
   SELECT d.[Index],d.Prefix,d.MaxEnd,d.CurEnd,d.SetGem,d.XAttack,d.XMagic,d.XDefense,d.XHit,d.XDodge,d.Protect,d.Special,d.Scale
  ) THEN 1 ELSE 0 END
 FROM inserted i FULL OUTER JOIN deleted d ON i.IID=d.IID
 WHERE COALESCE(i.PID,d.PID) IN(8141,8142,8143) OR COALESCE(i.IID,d.IID) IN(5470,5471,5472,5473,5479);
END;
'@)
    Invoke-SessionFixtureSql $Database @('-Q',@'
CREATE TRIGGER dbo.AuditFixturePlayerTradeSaves ON dbo.Player AFTER UPDATE AS
BEGIN
 SET NOCOUNT ON;
 IF NOT UPDATE([Level]) RETURN;
 INSERT dbo.PlayerTradeSaveAudit(PID,OtherFieldsChanged)
 SELECT i.PID,CASE WHEN EXISTS(SELECT i.UID,i.Admin,i.[Name],i.Class,i.Specialty,i.[Level],i.Contribute,i.Exp,i.GID,i.GRole,
  i.Strength,i.Health,i.Intelligence,i.Wisdom,i.Dexterity,i.CurHP,i.CurMP,i.PUPoint,i.SUPoint,i.Killed,i.[Map],i.X,i.Y,i.Z,i.Face,i.Hair,i.RevivalId,i.Rage
  EXCEPT SELECT d.UID,d.Admin,d.[Name],d.Class,d.Specialty,d.[Level],d.Contribute,d.Exp,d.GID,d.GRole,
  d.Strength,d.Health,d.Intelligence,d.Wisdom,d.Dexterity,d.CurHP,d.CurMP,d.PUPoint,d.SUPoint,d.Killed,d.[Map],d.X,d.Y,d.Z,d.Face,d.Hair,d.RevivalId,d.Rage)
  THEN 1 ELSE 0 END
 FROM inserted i JOIN deleted d ON i.PID=d.PID WHERE i.PID IN(8141,8142,8143);
END;
'@)
}
function Initialize-SessionPlayerTradeAuth([string]$Database){
    Invoke-SessionFixtureSql $Database @('-Q',@'
SET NOCOUNT ON;
INSERT dbo.Login(UID,ID,PWD,Birth,[Type],ExpTime)
VALUES(9060,'tradeaccta',0xFE1FFCB01F79,'19800101',8,0),(9061,'tradeacctb',0xFE1FFCB01F79,'19800101',8,0);
'@)
}
function Assert-SessionPlayerTrade([string]$Database,[string]$Label){
    $fresh=@(Invoke-SessionFixtureSql $Database @('-Q',@'
SET NOCOUNT ON;SELECT IID FROM dbo.Item WHERE PID=8141 AND [Index]=60061;
'@))
    if($fresh.Count-ne1-or[int]$fresh[0]-le5479){throw 'Expected one freshly allocated recipient General IID'}
    $iid=[int]$fresh[0]
    $rows=@(Invoke-SessionFixtureSql $Database @('-Q',@'
SET NOCOUNT ON;
SELECT PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale
 FROM dbo.Item WHERE PID IN(8141,8142,8143) ORDER BY IID;
SELECT Kind,IID,OldPID,NewPID,OldNum,NewNum,OldInfo,NewInfo,OtherFieldsChanged FROM dbo.PlayerTradeItemAudit ORDER BY IID,AuditID;
SELECT PID,OtherFieldsChanged FROM dbo.PlayerTradeSaveAudit ORDER BY PID;
SELECT UID,PID,Admin,[Name],Class,Specialty,[Level],Contribute,Exp,GID,GRole,Strength,Health,Intelligence,Wisdom,Dexterity,
 CurHP,CurMP,PUPoint,SUPoint,Killed,[Map],X,Y,Z,Face,Hair,RevivalId,Rage FROM dbo.Player WHERE PID IN(8141,8142,8143) ORDER BY PID;
SELECT (SELECT COUNT(*) FROM dbo.Skill WHERE PID IN(8141,8142,8143))+
 (SELECT COUNT(*) FROM dbo.Quest WHERE PID IN(8141,8142,8143))+(SELECT COUNT(*) FROM dbo.BuffRemain WHERE PID IN(8141,8142,8143));
'@))
    $expected=@('8142|5470|60060|0|0|2|4|3|197|1|2|3|4|1|6|7|8',
        '8141|5471|31|0|0|75|0|0|0|0|0|0|0|0|0|0|0',
        '8142|5472|60061|0|0|3|7|6|145|2|3|4|5|1|2|3|4',
        '8142|5473|31|0|0|65|0|0|0|0|0|0|0|0|0|0|0',
        '8143|5479|60060|7|136|9|13|12|145|1|2|3|4|1|6|7|8',
        "8141|$iid|60061|0|0|2|0|0|0|0|0|0|0|0|0|0|0",
        'U|5470|8141|0|2|2|0|4|0','U|5470|0|8142|2|2|4|0|0',
        'U|5471|8141|8141|100|75|0|0|0','U|5472|8142|8142|5|3|0|0|0','U|5473|8142|8142|40|65|0|0|0',
        "I|$iid|0|8141|0|2|0|0|0",'8141|0','8142|0',
        '9060|8141|0|TradeFixtureA|0|0|2|0|0|0|0|60|1|1|1|5|149|157|0|0|0|0|18432|7168|0|0|0|0|0',
        '9061|8142|0|TradeFixtureB|0|0|2|0|0|0|0|60|1|1|1|5|149|157|0|0|0|0|18464|7168|0|0|0|0|0',
        '9062|8143|0|TradeOther|0|0|2|0|17|0|0|60|1|1|1|5|77|88|0|5|0|0|18432|7168|0|0|0|0|9','0')
    if(($rows-join"`n")-cne($expected-join"`n")){throw "$Label exact trade item ownership/metadata/audit/save/foreign rows differ: $($rows-join', ')"}
    Invoke-SessionFixtureSql $Database @('-Q',@"
SET NOCOUNT ON;SET XACT_ABORT ON;BEGIN TRANSACTION;
UPDATE dbo.Item SET PID=8141 WHERE IID=5470 AND PID=8142 AND Num=2;
IF @@ROWCOUNT<>1 THROW 51000,'Could not restore whole trade source.',1;
UPDATE dbo.Item SET Num=100 WHERE IID=5471 AND PID=8141 AND Num=75;
IF @@ROWCOUNT<>1 THROW 51000,'Could not restore first trade wallet.',1;
UPDATE dbo.Item SET Num=5 WHERE IID=5472 AND PID=8142 AND Num=3;
IF @@ROWCOUNT<>1 THROW 51000,'Could not restore split trade source.',1;
UPDATE dbo.Item SET Num=40 WHERE IID=5473 AND PID=8142 AND Num=65;
IF @@ROWCOUNT<>1 THROW 51000,'Could not restore recipient trade wallet.',1;
DELETE dbo.Item WHERE IID=$iid AND PID=8141 AND [Index]=60061 AND Num=2;
IF @@ROWCOUNT<>1 THROW 51000,'Could not remove new trade split.',1;
DELETE dbo.PlayerTradeItemAudit;DELETE dbo.PlayerTradeSaveAudit;COMMIT TRANSACTION;
"@)
    Write-Host "PASS $Label DataSvrT persisted two-sided trade, exact whole IID and fresh split, five updates/one insert, two saves and foreign metadata"
    return $iid
}
function Get-SessionPlayerTradeLogs([int[]]$FreshIds,[switch]$Sql){
    foreach($iid in $FreshIds){foreach($row in @('3|10|8141|0|5470|60060|2|0|0','3|10|0|8142|5470|60060|2|0|0',
        '4|10|8141|0|5471|31|-25|0|0','4|10|8142|0|5473|31|25|0|0','4|10|8142|0|5472|60061|-2|0|0',"2|10|8141|0|$iid|60061|2|0|0")){
        if($Sql){$row}else{'normal LOG_DB('+$row.Replace('|',',')+')'}
    }}
}
function Assert-SessionPlayerTradeLogs([string]$Directory,[int[]]$FreshIds){
    $rows=@(Get-LogContents $Directory|Where-Object{$_-cmatch'^(normal|error) LOG_DB\([1234],10,'})
    $expected=@(Get-SessionPlayerTradeLogs $FreshIds)
    if((($rows|Sort-Object)-join"`n")-cne(($expected|Sort-Object)-join"`n")){throw 'Trade text SQL audit fields differ'}
    'PASS DataSvrT text trade audits retain six exact reason10 records per harness'
}
function Assert-SessionPlayerTradeSqlLogs([string]$Database,[int[]]$FreshIds){
    $rows=@(Invoke-SessionFixtureSql $Database @('-Q',@'
SET NOCOUNT ON;SELECT MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4 FROM dbo.Log
WHERE LogType=10 AND (ID1 IN(8141,8142,8143) OR ID2 IN(8141,8142,8143) OR IID IN(5470,5471,5472,5473,5479));
'@))
    $expected=@(Get-SessionPlayerTradeLogs $FreshIds -Sql)
    if((($rows|Sort-Object)-join"`n")-cne(($expected|Sort-Object)-join"`n")){throw "Trade SQL audit fields differ: $($rows-join', ')"}
    'PASS DataSvrT SQL trade audits retain all nine exact fields and unconditional reason10 deltas'
}
