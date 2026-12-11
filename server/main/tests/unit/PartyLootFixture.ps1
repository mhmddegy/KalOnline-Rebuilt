function Initialize-SessionPartyLoot([string]$Database){
    Invoke-SessionFixtureSql $Database @('-Q',@'
SET NOCOUNT ON;
SET IDENTITY_INSERT dbo.Player ON;
INSERT dbo.Player(UID,PID,[Name],Class,Specialty,[Level],GRole,Strength,Health,Intelligence,Wisdom,Dexterity,
 CurHP,CurMP,PUPoint,SUPoint,[Map],X,Y,Z,Face,Hair,Exp,Rage)
VALUES(9130,8211,'PartyLootA',0,0,2,0,60,1,1,1,5,149,157,0,0,0,45056,7168,0,0,0,0,0),
      (9131,8212,'PartyLootB',0,0,2,0,60,1,1,1,5,149,157,0,0,0,45088,7168,0,0,0,0,0),
      (9139,8220,'PartyLootOther',0,0,2,255,60,1,1,1,5,77,88,0,5,0,45056,7168,0,0,0,17,9);
SET IDENTITY_INSERT dbo.Player OFF;
INSERT dbo.Item(PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale)
VALUES(8211,5900,60140,0,1,1,100,100,0,0,0,0,0,0,0,0,0),
      (8220,5929,60140,0,136,1,13,12,145,1,2,3,4,1,6,7,8);
CREATE TABLE dbo.PartyLootSaveAudit(AuditID int IDENTITY PRIMARY KEY,PID int,OldLevel int,NewLevel int,
 OldExp bigint,NewExp bigint,PU int,SU int,HP int,MP int,Rage int,OtherFieldsChanged bit);
CREATE TABLE dbo.PartyLootItemAudit(AuditID int IDENTITY PRIMARY KEY,Kind char(1),IID int,OldRow varchar(512),NewRow varchar(512));
CREATE TABLE dbo.PartyLootCapturedItem(PassLabel varchar(32),PID int,IID int,[Index] int,Num int);
'@)
    Invoke-SessionFixtureSql $Database @('-Q',@'
CREATE TRIGGER dbo.AuditFixturePartyLootSave ON dbo.Player AFTER UPDATE AS
BEGIN
 SET NOCOUNT ON;
 IF NOT UPDATE([Level]) RETURN;
 INSERT dbo.PartyLootSaveAudit(PID,OldLevel,NewLevel,OldExp,NewExp,PU,SU,HP,MP,Rage,OtherFieldsChanged)
 SELECT i.PID,d.[Level],i.[Level],d.Exp,i.Exp,i.PUPoint,i.SUPoint,i.CurHP,i.CurMP,i.Rage,
 CASE WHEN EXISTS(
  SELECT i.UID,i.PID,i.Admin,i.[Name],i.Class,i.Specialty,i.Contribute,i.GID,i.GRole,
   i.Strength,i.Health,i.Intelligence,i.Wisdom,i.Dexterity,i.Killed,i.[Map],i.X,i.Y,i.Z,i.Face,i.Hair,i.RevivalId,i.Rage
  EXCEPT
  SELECT d.UID,d.PID,d.Admin,d.[Name],d.Class,d.Specialty,d.Contribute,d.GID,d.GRole,
   d.Strength,d.Health,d.Intelligence,d.Wisdom,d.Dexterity,d.Killed,d.[Map],d.X,d.Y,d.Z,d.Face,d.Hair,d.RevivalId,d.Rage
 ) THEN 1 ELSE 0 END
 FROM inserted i JOIN deleted d ON i.PID=d.PID WHERE i.PID IN(8211,8212,8220);
END;
'@)
    Invoke-SessionFixtureSql $Database @('-Q',@'
CREATE TRIGGER dbo.AuditFixturePartyLootItem ON dbo.Item AFTER INSERT,UPDATE,DELETE AS
BEGIN
 SET NOCOUNT ON;
 INSERT dbo.PartyLootItemAudit(Kind,IID,OldRow,NewRow)
 SELECT CASE WHEN d.IID IS NULL THEN 'I' WHEN i.IID IS NULL THEN 'D' ELSE 'U' END,COALESCE(i.IID,d.IID),
 CASE WHEN d.IID IS NULL THEN NULL ELSE CONCAT(d.PID,'|',d.IID,'|',d.[Index],'|',d.Prefix,'|',d.Info,'|',d.Num,'|',
 d.MaxEnd,'|',d.CurEnd,'|',d.SetGem,'|',d.XAttack,'|',d.XMagic,'|',d.XDefense,'|',d.XHit,'|',d.XDodge,'|',d.Protect,'|',d.Special,'|',d.Scale) END,
 CASE WHEN i.IID IS NULL THEN NULL ELSE CONCAT(i.PID,'|',i.IID,'|',i.[Index],'|',i.Prefix,'|',i.Info,'|',i.Num,'|',
 i.MaxEnd,'|',i.CurEnd,'|',i.SetGem,'|',i.XAttack,'|',i.XMagic,'|',i.XDefense,'|',i.XHit,'|',i.XDodge,'|',i.Protect,'|',i.Special,'|',i.Scale) END
 FROM inserted i FULL JOIN deleted d ON i.IID=d.IID
 WHERE i.PID IN(8211,8212,8220) OR d.PID IN(8211,8212,8220) OR COALESCE(i.IID,d.IID) IN(5900,5929);
END;
'@)
}
function Initialize-SessionPartyLootAuth([string]$Database){
    Invoke-SessionFixtureSql $Database @('-Q',@'
SET NOCOUNT ON;
INSERT dbo.Login(UID,ID,PWD,Birth,[Type],ExpTime)
VALUES(9130,'plootaccta',0xFE1FFCB01F79,'19800101',8,0),(9131,'plootacctb',0xFE1FFCB01F79,'19800101',8,0);
'@)
}
function Assert-SessionPartyLoot([string]$Database,[string]$Label,[string]$AuditDirectory){
    if($Label-notin@('Debug','Release','Grammar')){throw 'Unexpected party loot pass label'}
    $rows=@(Invoke-SessionFixtureSql $Database @('-Q',@'
SET NOCOUNT ON;
SELECT PID,UID,Admin,[Name],Class,Specialty,[Level],Contribute,Exp,GID,GRole,Strength,Health,Intelligence,Wisdom,Dexterity,
 CurHP,CurMP,PUPoint,SUPoint,Killed,[Map],X,Y,Z,Face,Hair,RevivalId,Rage FROM dbo.Player WHERE PID IN(8211,8212,8220) ORDER BY PID;
SELECT PID,OldLevel,NewLevel,OldExp,NewExp,PU,SU,HP,MP,Rage,OtherFieldsChanged
 FROM dbo.PartyLootSaveAudit ORDER BY PID,AuditID;
SELECT COUNT(*) FROM dbo.Skill WHERE PID IN(8211,8212,8220);
SELECT COUNT(*) FROM dbo.Quest WHERE PID IN(8211,8212,8220);
SELECT COUNT(*) FROM dbo.BuffRemain WHERE PID IN(8211,8212,8220);
'@))
    $expected=@(
      '8211|9130|0|PartyLootA|0|0|3|0|3|0|0|60|1|1|1|5|167|165|5|1|0|0|45056|7168|0|0|0|0|0'
      '8212|9131|0|PartyLootB|0|0|3|0|3|0|0|60|1|1|1|5|167|165|5|1|0|0|45088|7168|0|0|0|0|0'
      '8220|9139|0|PartyLootOther|0|0|2|0|17|0|255|60|1|1|1|5|77|88|0|5|0|0|45056|7168|0|0|0|0|9'
      '8211|2|3|0|3|5|1|167|165|0|0'
      '8211|3|3|3|3|5|1|167|165|0|0'
      '8212|2|3|0|3|5|1|167|165|0|0'
      '8212|3|3|3|3|5|1|167|165|0|0'
      '0';'0';'0'
    )
    if(($rows-join[Environment]::NewLine)-cne($expected-join[Environment]::NewLine)){throw "$Label party loot profiles/four saves/empty collections differ: $($rows-join', ')"}
    $items=@(Invoke-SessionFixtureSql $Database @('-Q',@'
SET NOCOUNT ON;
SELECT PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale
 FROM dbo.Item WHERE PID IN(8211,8212,8220) OR IID IN(5900,5929) ORDER BY IID;
'@))
    $sword='8211|5900|60140|0|1|1|100|100|0|0|0|0|0|0|0|0|0'
    $foreign='8220|5929|60140|0|136|1|13|12|145|1|2|3|4|1|6|7|8'
    if($items.Count-ne5-or$items[0]-cne$sword-or$items[1]-cne$foreign){throw "$Label retained swords or total inventory differ: $($items-join', ')"}
    $parsed=@();$seen=@{}
    foreach($row in @($items|Select-Object -Skip 2)){
      $v=$row.Split('|');if($v.Count-ne17){throw 'Incomplete party loot item row'}
      $owner=[int]$v[0];$iid=[int]$v[1];$index=[int]$v[2];$num=[int]$v[5]
      if($owner-notin@(8211,8212)-or$iid-le5929-or$seen.ContainsKey($iid)){throw 'Invalid fresh party loot owner/IID'}
      $seen[$iid]=$true
      $kind=if($index-eq60141-and$num-eq3){'General'}elseif($index-eq31-and$num-eq19){'Money'}else{throw 'Unexpected loot class/count'}
      $literal="$owner|$iid|$index|0|0|$num|0|0|0|0|0|0|0|0|0|0|0"
      if($row-cne$literal){throw "$Label fresh loot full metadata differs: $row"}
      $parsed+=,@{Owner=$owner;Iid=$iid;Index=$index;Num=$num;Kind=$kind;Row=$literal}
    }
    $general=@($parsed|Where-Object Kind -eq General)
    $moneyA=@($parsed|Where-Object{$_.Kind-eq'Money'-and$_.Owner-eq8211})
    $moneyB=@($parsed|Where-Object{$_.Kind-eq'Money'-and$_.Owner-eq8212})
    if($general.Count-ne1-or$moneyA.Count-ne1-or$moneyB.Count-ne1-or$general[0].Iid-ge$moneyA[0].Iid-or$moneyA[0].Iid-ge$moneyB[0].Iid){throw 'Expected one General followed by fresh Money19 in A/B slot order'}
    $audit=@(Invoke-SessionFixtureSql $Database @('-Q',@'
SET NOCOUNT ON;SELECT Kind,COALESCE(OldRow,''),COALESCE(NewRow,'') FROM dbo.PartyLootItemAudit ORDER BY IID,AuditID;
'@))
    $expectedAudit=@($parsed|Sort-Object Iid|ForEach-Object{'I||'+$_.Row})
    if(($audit-join[Environment]::NewLine)-cne($expectedAudit-join[Environment]::NewLine)){throw "$Label full17-field insert audits differ or extra writes occurred: $($audit-join', ')"}
    if($AuditDirectory){
      $raw=@(Invoke-SessionFixtureSql $Database @('-Q',"SET NOCOUNT ON;SELECT AuditID,Kind,IID,COALESCE(OldRow,''),COALESCE(NewRow,'') FROM dbo.PartyLootItemAudit ORDER BY AuditID;SELECT * FROM dbo.PartyLootSaveAudit ORDER BY AuditID;"))
      [IO.File]::WriteAllLines((Join-Path $AuditDirectory "party-loot-global-audit-$Label.txt"),[string[]]$raw,[Text.UTF8Encoding]::new($false))
    }
    $ids=($parsed.Iid-join',')
    $captured=@($parsed|ForEach-Object{"('$Label',$($_.Owner),$($_.Iid),$($_.Index),$($_.Num))"})-join','
    Invoke-SessionFixtureSql $Database @('-Q',@"
SET NOCOUNT ON;SET XACT_ABORT ON;BEGIN TRANSACTION;
INSERT dbo.PartyLootCapturedItem(PassLabel,PID,IID,[Index],Num) VALUES $captured;
DELETE dbo.Item WHERE PID IN(8211,8212) AND IID IN($ids);
IF @@ROWCOUNT<>3 THROW 51000,'Party loot reset did not remove exactly three validated fresh rows.',1;
UPDATE dbo.Player SET [Level]=2,Exp=0,PUPoint=0,SUPoint=0,CurHP=149,CurMP=157
 WHERE PID IN(8211,8212) AND [Level]=3 AND Exp=3 AND PUPoint=5 AND SUPoint=1 AND CurHP=167 AND CurMP=165 AND Rage=0 AND GRole=0;
IF @@ROWCOUNT<>2 THROW 51000,'Party loot reset did not match both promoted players.',1;
DELETE dbo.PartyLootSaveAudit;DELETE dbo.PartyLootItemAudit;COMMIT TRANSACTION;
"@)
    "PASS $Label party loot General3 winner$($general[0].Owner), fresh Money19 each, full17-field rows/three inserts, four saves, reload and foreign preservation"
}
function Get-SessionPartyLootLogs([string]$Database,[int]$Passes,[switch]$Sql){
    $captured=@(Invoke-SessionFixtureSql $Database @('-Q','SET NOCOUNT ON;SELECT PassLabel,PID,IID,[Index],Num FROM dbo.PartyLootCapturedItem ORDER BY PassLabel,IID;'))
    if($captured.Count-ne3*$Passes){throw 'Captured dynamic loot IDs do not cover every pass'}
    for($pass=0;$pass-lt$Passes;++$pass){foreach($playerId in @(8211,8212)){foreach($property in @(@(26,3),@(23,5),@(24,1))){
      $row="0|18|$playerId|0|0|$($property[0])|$($property[1])|0|0"
      if($Sql){$row}else{'normal LOG_DB('+$row.Replace('|',',')+')'}
    }}}
    foreach($line in $captured){$v=$line.Split('|');$row="2|25|$($v[1])|0|$($v[2])|$($v[3])|$($v[4])|0|0";if($Sql){$row}else{'normal LOG_DB('+$row.Replace('|',',')+')'}}
}
function Assert-SessionPartyLootLogs([string]$Database,[string]$Directory,[int]$Passes){
    $rows=@(Get-LogContents $Directory|Where-Object{$_-cmatch'^(normal|error) LOG_DB\([^,]+,[^,]+,(8211|8212|8220),'-or$_-cmatch'^(normal|error) LOG_DB\([^,]+,[^,]+,0,(8211|8212|8220),'})
    $expected=@(Get-SessionPartyLootLogs $Database $Passes)
    if((($rows|Sort-Object)-join[Environment]::NewLine)-cne(($expected|Sort-Object)-join[Environment]::NewLine)){throw "Party loot text audits differ: $($rows-join', ')"}
    'PASS nine exact party loot promotion and reason25 insertion text audits per harness'
}
function Assert-SessionPartyLootSqlLogs([string]$Database,[int]$Passes){
    $rows=@(Invoke-SessionFixtureSql $Database @('-Q',@'
SET NOCOUNT ON;SELECT MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4 FROM dbo.Log WHERE MainType<>8
 AND(ID1 IN(8211,8212,8220) OR ID2 IN(8211,8212,8220) OR IID IN(5900,5929) OR IID IN(SELECT IID FROM dbo.PartyLootCapturedItem));
'@))
    $expected=@(Get-SessionPartyLootLogs $Database $Passes -Sql)
    if((($rows|Sort-Object)-join[Environment]::NewLine)-cne(($expected|Sort-Object)-join[Environment]::NewLine)){throw "Party loot nine-field SQL audits differ: $($rows-join', ')"}
    'PASS all nine fields of nine party loot promotion and reason25 SQL audits per harness'
}
