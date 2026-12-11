function Initialize-SessionEquipmentTransfers([string]$Database){
    Invoke-SessionFixtureSql $Database @('-Q',@'
SET NOCOUNT ON;
SET IDENTITY_INSERT dbo.Player ON;
INSERT dbo.Player(UID,PID,[Name],Class,Specialty,[Level],Strength,Health,Intelligence,Wisdom,Dexterity,
 CurHP,CurMP,PUPoint,SUPoint,[Map],X,Y,Z,Face,Hair,Exp,Rage,GRole)
VALUES(9090,8171,'EquipOwner',0,0,2,60,1,1,1,5,149,157,0,0,0,31744,7168,0,0,0,0,0,0),
      (9091,8172,'EquipBuyer',0,0,2,60,1,1,1,5,149,157,0,0,0,31776,7168,0,0,0,0,0,0),
      (9092,8173,'EquipOther',0,0,2,60,1,1,1,5,77,88,0,5,0,31744,7168,0,0,0,17,9,255);
SET IDENTITY_INSERT dbo.Player OFF;
INSERT dbo.Item(PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale)
SELECT 8171,5600+n,60090+n,0,0,1,CASE WHEN n<3 THEN 100 ELSE 4 END,CASE WHEN n<3 THEN 99 ELSE 3 END,
 197+n,1,2,3,4,1,6,7,8 FROM (VALUES(0),(1),(2),(3),(4),(5),(6),(7),(8)) slots(n);
INSERT dbo.Item(PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale)
VALUES(8171,5609,60099,0,0,1000,0,0,0,0,0,0,0,0,0,0,0),
      (8172,5610,60099,0,0,100,0,0,0,0,0,0,0,0,0,0,0),
      (8173,5699,60090,0,136,1,13,12,145,1,2,3,4,1,6,7,8);
CREATE TABLE dbo.EquipmentTransferItemAudit(AuditID int IDENTITY PRIMARY KEY,Kind char(1),IID int,OldPID int,NewPID int,
 OldNum int,NewNum int,OldInfo int,NewInfo int,OtherFieldsChanged bit);
CREATE TABLE dbo.EquipmentTransferSaveAudit(AuditID int IDENTITY PRIMARY KEY,PID int,OtherFieldsChanged bit);
'@)
    Invoke-SessionFixtureSql $Database @('-Q',@'
CREATE TRIGGER dbo.AuditFixtureEquipmentTransferItem ON dbo.Item AFTER INSERT,UPDATE,DELETE AS
BEGIN
 SET NOCOUNT ON;
 INSERT dbo.EquipmentTransferItemAudit(Kind,IID,OldPID,NewPID,OldNum,NewNum,OldInfo,NewInfo,OtherFieldsChanged)
 SELECT CASE WHEN d.IID IS NULL THEN 'I' WHEN i.IID IS NULL THEN 'D' ELSE 'U' END,
  COALESCE(i.IID,d.IID),COALESCE(d.PID,0),COALESCE(i.PID,0),COALESCE(d.Num,0),COALESCE(i.Num,0),COALESCE(d.Info,0),COALESCE(i.Info,0),
  CASE WHEN i.IID IS NOT NULL AND d.IID IS NOT NULL AND EXISTS(
   SELECT i.[Index],i.Prefix,i.MaxEnd,i.CurEnd,i.SetGem,i.XAttack,i.XMagic,i.XDefense,i.XHit,i.XDodge,i.Protect,i.Special,i.Scale
   EXCEPT
   SELECT d.[Index],d.Prefix,d.MaxEnd,d.CurEnd,d.SetGem,d.XAttack,d.XMagic,d.XDefense,d.XHit,d.XDodge,d.Protect,d.Special,d.Scale
  ) THEN 1 ELSE 0 END
 FROM inserted i FULL OUTER JOIN deleted d ON i.IID=d.IID
 WHERE i.PID IN(8171,8172,8173) OR d.PID IN(8171,8172,8173)
    OR COALESCE(i.IID,d.IID) BETWEEN 5600 AND 5610 OR COALESCE(i.IID,d.IID)=5699;
END;
'@)
    Invoke-SessionFixtureSql $Database @('-Q',@'
CREATE TRIGGER dbo.AuditFixtureEquipmentTransferSave ON dbo.Player AFTER UPDATE AS
BEGIN
 SET NOCOUNT ON;
 IF NOT UPDATE([Level]) RETURN;
 INSERT dbo.EquipmentTransferSaveAudit(PID,OtherFieldsChanged)
 SELECT i.PID,CASE WHEN EXISTS(
  SELECT i.UID,i.PID,i.Admin,i.[Name],i.Class,i.Specialty,i.[Level],i.Contribute,i.Exp,i.GID,i.GRole,
   i.Strength,i.Health,i.Intelligence,i.Wisdom,i.Dexterity,i.CurHP,i.CurMP,i.PUPoint,i.SUPoint,i.Killed,i.[Map],i.X,i.Y,i.Z,i.Face,i.Hair,i.RevivalId,i.Rage
  EXCEPT SELECT d.UID,d.PID,d.Admin,d.[Name],d.Class,d.Specialty,d.[Level],d.Contribute,d.Exp,d.GID,d.GRole,
   d.Strength,d.Health,d.Intelligence,d.Wisdom,d.Dexterity,d.CurHP,d.CurMP,d.PUPoint,d.SUPoint,d.Killed,d.[Map],d.X,d.Y,d.Z,d.Face,d.Hair,d.RevivalId,d.Rage
 ) THEN 1 ELSE 0 END FROM inserted i JOIN deleted d ON i.PID=d.PID WHERE i.PID IN(8171,8172,8173);
END;
'@)
}
function Initialize-SessionEquipmentTransfersAuth([string]$Database){
    Invoke-SessionFixtureSql $Database @('-Q',@'
SET NOCOUNT ON;
INSERT dbo.Login(UID,ID,PWD,Birth,[Type],ExpTime)
VALUES(9090,'equipown',0xFE1FFCB01F79,'19800101',8,0),(9091,'equipbuy',0xFE1FFCB01F79,'19800101',8,0);
'@)
}
function Get-EquipmentTransferWearValues([int]$ItemId){
    switch($ItemId){
        5600 {return ,@(1,0,1,0,1,0)}
        5601 {return ,@(1,0,1,0)}
        5603 {return ,@(1,0,1,0)}
        default {return ,@(1,0)}
    }
}
function Assert-SessionEquipmentTransfers([string]$Database,[string]$Label){
    $rows=@(Invoke-SessionFixtureSql $Database @('-Q',@'
SET NOCOUNT ON;
SELECT PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale
 FROM dbo.Item WHERE PID IN(8171,8172,8173) ORDER BY IID;
SELECT Kind,IID,OldPID,NewPID,OldNum,NewNum,OldInfo,NewInfo,OtherFieldsChanged
 FROM dbo.EquipmentTransferItemAudit ORDER BY IID,AuditID;
SELECT PID,OtherFieldsChanged FROM dbo.EquipmentTransferSaveAudit ORDER BY PID,AuditID;
SELECT UID,PID,Admin,[Name],Class,Specialty,[Level],Contribute,Exp,GID,GRole,Strength,Health,Intelligence,Wisdom,Dexterity,
 CurHP,CurMP,PUPoint,SUPoint,Killed,[Map],X,Y,Z,Face,Hair,RevivalId,Rage FROM dbo.Player WHERE PID IN(8171,8172,8173) ORDER BY PID;
SELECT (SELECT COUNT(*) FROM dbo.Skill WHERE PID IN(8171,8172,8173))+
 (SELECT COUNT(*) FROM dbo.Quest WHERE PID IN(8171,8172,8173))+(SELECT COUNT(*) FROM dbo.BuffRemain WHERE PID IN(8171,8172,8173));
'@))
    $expected=[Collections.Generic.List[string]]::new()
    for($slot=0;$slot-lt9;++$slot){
        $iid=5600+$slot;$index=60090+$slot;$version=197+$slot
        $max=if($slot-lt3){100}else{4};$cur=if($slot-lt3){99}else{3}
        $expected.Add("8171|$iid|$index|0|0|1|$max|$cur|$version|1|2|3|4|1|6|7|8")
    }
    foreach($row in @('8171|5609|60099|0|0|910|0|0|0|0|0|0|0|0|0|0|0',
        '8172|5610|60099|0|0|190|0|0|0|0|0|0|0|0|0|0|0',
        '8173|5699|60090|0|136|1|13|12|145|1|2|3|4|1|6|7|8')){$expected.Add($row)}
    for($iid=5600;$iid-le5608;++$iid){
        # Data reason10 explicitly sets then clears Info4; reason26 changes PID alone.
        foreach($row in @("U|$iid|8171|0|1|1|0|4|0","U|$iid|0|8172|1|1|4|0|0",
            "U|$iid|8172|0|1|1|0|0|0","U|$iid|0|8171|1|1|0|0|0")){$expected.Add($row)}
        $old=0
        foreach($value in (Get-EquipmentTransferWearValues $iid)){
            $expected.Add("U|$iid|8171|8171|1|1|$old|$value|0");$old=$value
        }
    }
    for($sale=0;$sale-lt9;++$sale){$old=1000-10*$sale;$new=$old-10;$expected.Add("U|5609|8171|8171|$old|$new|0|0|0")}
    for($sale=0;$sale-lt9;++$sale){$old=100+10*$sale;$new=$old+10;$expected.Add("U|5610|8172|8172|$old|$new|0|0|0")}
    foreach($row in @('8171|0','8171|0','8172|0',
        '9090|8171|0|EquipOwner|0|0|2|0|0|0|0|60|1|1|1|5|149|157|0|0|0|0|31744|7168|0|0|0|0|0',
        '9091|8172|0|EquipBuyer|0|0|2|0|0|0|0|60|1|1|1|5|149|157|0|0|0|0|31776|7168|0|0|0|0|0',
        '9092|8173|0|EquipOther|0|0|2|0|17|0|255|60|1|1|1|5|77|88|0|5|0|0|31744|7168|0|0|0|0|9','0')){$expected.Add($row)}
    if(($rows-join"`n")-cne($expected-join"`n")){throw "$Label equipment SQL owner/metadata/wear/wallet/save audits differ: $($rows-join', ')"}
    Invoke-SessionFixtureSql $Database @('-Q',@'
SET NOCOUNT ON;SET XACT_ABORT ON;
BEGIN TRANSACTION;
UPDATE dbo.Item SET Num=1000 WHERE IID=5609 AND PID=8171 AND [Index]=60099 AND Num=910 AND Info=0;
IF @@ROWCOUNT<>1 THROW 51000,'Equipment owner wallet baseline reset failed.',1;
UPDATE dbo.Item SET Num=100 WHERE IID=5610 AND PID=8172 AND [Index]=60099 AND Num=190 AND Info=0;
IF @@ROWCOUNT<>1 THROW 51000,'Equipment buyer wallet baseline reset failed.',1;
DELETE dbo.EquipmentTransferItemAudit;DELETE dbo.EquipmentTransferSaveAudit;
COMMIT TRANSACTION;
'@)
    "PASS $Label nine equipment classes preserve all metadata through trade, shop, reload and wear;80 updates,zero inserts/deletes,three exact saves"
}
function Get-SessionEquipmentTransfersLogs([int]$Passes,[switch]$Sql){
    for($pass=0;$pass-lt$Passes;++$pass){
        for($slot=0;$slot-lt9;++$slot){
            $iid=5600+$slot;$index=60090+$slot
            foreach($row in @("3|10|8171|0|$iid|$index|1|0|0","3|10|0|8172|$iid|$index|1|0|0",
                "3|26|8172|0|$iid|$index|1|0|0","3|26|0|8171|$iid|$index|1|0|0",
                '4|26|8171|0|5609|60099|-10|0|0','4|26|8172|0|5610|60099|10|0|0')){
                if($Sql){$row}else{'normal LOG_DB('+$row.Replace('|',',')+')'}
            }
        }
    }
}
function Assert-SessionEquipmentTransfersLogs([string]$Directory,[int]$Passes){
    $rows=@(Get-LogContents $Directory|Where-Object{$_-cmatch'^(normal|error) LOG_DB\([^,]+,[^,]+,817[123],'-or$_-cmatch'^(normal|error) LOG_DB\([^,]+,[^,]+,0,817[123],'})
    $expected=@(Get-SessionEquipmentTransfersLogs $Passes)
    if((($rows|Sort-Object)-join"`n")-cne(($expected|Sort-Object)-join"`n")){throw "Equipment transfer text audits differ: $($rows-join', ')"}
    'PASS 54 exact equipment trade, shop and small wallet text audits per harness'
}
function Assert-SessionEquipmentTransfersSqlLogs([string]$Database,[int]$Passes){
    $rows=@(Invoke-SessionFixtureSql $Database @('-Q',@'
SET NOCOUNT ON;SELECT MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4 FROM dbo.Log
WHERE MainType<>8 AND (ID1 IN(8171,8172,8173) OR ID2 IN(8171,8172,8173) OR IID BETWEEN 5600 AND 5610 OR IID=5699);
'@))
    $expected=@(Get-SessionEquipmentTransfersLogs $Passes -Sql)
    if((($rows|Sort-Object)-join"`n")-cne(($expected|Sort-Object)-join"`n")){throw "Equipment transfer nine-field SQL audits differ: $($rows-join', ')"}
    'PASS all nine fields of 54 equipment reason10/26 SQL audit records per harness'
}
