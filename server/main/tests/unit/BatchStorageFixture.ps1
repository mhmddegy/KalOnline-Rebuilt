function New-BatchFixtureItem([int]$Owner,[int]$Iid,[int]$Index,[int]$Prefix,[int]$Info,[int]$Num,[int]$MaxEnd,[int]$CurEnd,[int]$Version,[switch]$Neutral){
 $extras=if($Neutral){'0|0|0|0|0|0|0|0'}else{'1|2|3|4|1|6|7|8'}
 [pscustomobject]@{Owner=$Owner;Iid=$Iid;Index=$Index;Prefix=$Prefix;Info=$Info;Num=$Num;MaxEnd=$MaxEnd;CurEnd=$CurEnd;Version=$Version;Extras=$extras;Tail="$Index|$Prefix|$MaxEnd|$CurEnd|$Version|$extras"}
}
function Get-BatchStorageInitialItems{
 for($slot=0;$slot-lt10;++$slot){New-BatchFixtureItem 8241 (6200+$slot) (60220+$slot) 0 136 1 $(if($slot-lt4){100}else{4}) $(if($slot-lt4){99}else{3}) (197+$slot)}
 New-BatchFixtureItem 8241 6210 60230 7 136 3 13 12 210
 New-BatchFixtureItem 8241 6212 60232 7 136 10000 13 12 207
 New-BatchFixtureItem 8243 6213 60232 7 136 1000 13 12 207
 New-BatchFixtureItem 8244 6211 60231 7 8 5 13 12 211
 New-BatchFixtureItem 8244 6214 60232 7 136 1000 13 12 207
 New-BatchFixtureItem 9162 6220 60232 7 152 50 13 12 222
 New-BatchFixtureItem 9163 6221 60233 7 24 6 13 12 213
 New-BatchFixtureItem 9169 6227 60230 7 24 7 13 12 146
 New-BatchFixtureItem 9161 6228 60230 7 24 7 13 12 145
 New-BatchFixtureItem 8250 6229 60220 0 136 1 13 12 145
 New-BatchFixtureItem 8245 6215 60232 7 136 1000 13 12 207
 New-BatchFixtureItem 9164 6222 60232 7 16 20 13 12 222
}
function Format-BatchFixtureItem($Item){
 "$($Item.Owner)|$($Item.Iid)|$($Item.Index)|$($Item.Prefix)|$($Item.Info)|$($Item.Num)|$($Item.MaxEnd)|$($Item.CurEnd)|$($Item.Version)|$($Item.Extras)"
}
function Get-BatchStorageItemInsert([object[]]$Items){
 $values=@($Items|ForEach-Object{'('+(Format-BatchFixtureItem $_).Replace('|',',')+')'})-join','
 'INSERT dbo.Item(PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale) VALUES '+$values+';'
}
function Initialize-SessionBatchStorage([string]$Database){
 Invoke-SessionFixtureSql $Database @('-Q',@'
SET NOCOUNT ON;SET IDENTITY_INSERT dbo.Player ON;
INSERT dbo.Player(UID,PID,[Name],Class,Specialty,[Level],GRole,Strength,Health,Intelligence,Wisdom,Dexterity,CurHP,CurMP,PUPoint,SUPoint,[Map],X,Y,Z,Face,Hair,Exp,Rage)
VALUES(9160,8241,'BatchStoreA',0,0,2,0,60,1,1,1,5,149,157,0,0,0,57344,7168,0,0,0,0,0),
(9161,8242,'BatchPeer',0,0,2,0,60,1,1,1,5,149,157,0,0,0,57344,7168,0,0,0,0,0),
(9162,8243,'BatchMoney',0,0,2,0,60,1,1,1,5,149,157,0,0,0,57344,7168,0,0,0,0,0),
(9163,8244,'BatchStack',0,0,2,0,60,1,1,1,5,149,157,0,0,0,57344,7168,0,0,0,0,0),
(9164,8245,'BatchFlags',0,0,2,0,60,1,1,1,5,149,157,0,0,0,57344,7168,0,0,0,0,0),
(9169,8250,'BatchOther',0,0,2,255,60,1,1,1,5,77,88,0,5,0,57344,7168,0,0,0,17,9);
SET IDENTITY_INSERT dbo.Player OFF;
CREATE TABLE dbo.BatchStorageItemAudit(AuditID int IDENTITY PRIMARY KEY,Kind char(1),IID int,OldPID int,NewPID int,OldNum int,NewNum int,OldInfo int,NewInfo int,OldTail varchar(256),NewTail varchar(256));
CREATE TABLE dbo.BatchStorageSaveAudit(AuditID int IDENTITY PRIMARY KEY,PID int,OtherFieldsChanged bit);
'@)
 Invoke-SessionFixtureSql $Database @('-Q',('SET NOCOUNT ON;'+(Get-BatchStorageItemInsert @(Get-BatchStorageInitialItems))))
 Invoke-SessionFixtureSql $Database @('-Q',@'
CREATE TRIGGER dbo.AuditBatchStorageItems ON dbo.Item AFTER INSERT,UPDATE,DELETE AS BEGIN SET NOCOUNT ON;
INSERT dbo.BatchStorageItemAudit(Kind,IID,OldPID,NewPID,OldNum,NewNum,OldInfo,NewInfo,OldTail,NewTail)
SELECT CASE WHEN d.IID IS NULL THEN 'I' WHEN i.IID IS NULL THEN 'D' ELSE 'U' END,COALESCE(i.IID,d.IID),ISNULL(d.PID,0),ISNULL(i.PID,0),ISNULL(d.Num,0),ISNULL(i.Num,0),ISNULL(d.Info,0),ISNULL(i.Info,0),
CASE WHEN d.IID IS NULL THEN '' ELSE CONCAT(d.[Index],'|',d.Prefix,'|',d.MaxEnd,'|',d.CurEnd,'|',d.SetGem,'|',d.XAttack,'|',d.XMagic,'|',d.XDefense,'|',d.XHit,'|',d.XDodge,'|',d.Protect,'|',d.Special,'|',d.Scale) END,
CASE WHEN i.IID IS NULL THEN '' ELSE CONCAT(i.[Index],'|',i.Prefix,'|',i.MaxEnd,'|',i.CurEnd,'|',i.SetGem,'|',i.XAttack,'|',i.XMagic,'|',i.XDefense,'|',i.XHit,'|',i.XDodge,'|',i.Protect,'|',i.Special,'|',i.Scale) END
FROM inserted i FULL JOIN deleted d ON i.IID=d.IID WHERE COALESCE(i.PID,0) IN(8241,8242,8243,8244,8245,8250,9160,9161,9162,9163,9164,9169) OR COALESCE(d.PID,0) IN(8241,8242,8243,8244,8245,8250,9160,9161,9162,9163,9164,9169) OR COALESCE(i.IID,d.IID) BETWEEN 6200 AND 6229;
END;
'@)
 Invoke-SessionFixtureSql $Database @('-Q',@'
CREATE TRIGGER dbo.AuditBatchStorageSaves ON dbo.Player AFTER UPDATE AS BEGIN SET NOCOUNT ON;
IF NOT UPDATE([Level]) RETURN;
INSERT dbo.BatchStorageSaveAudit(PID,OtherFieldsChanged)
SELECT i.PID,CASE WHEN EXISTS(
 SELECT i.UID,i.PID,i.Admin,i.[Name],i.Class,i.Specialty,i.[Level],i.Contribute,i.Exp,i.GID,i.GRole,i.Strength,i.Health,i.Intelligence,i.Wisdom,i.Dexterity,i.CurHP,i.CurMP,i.PUPoint,i.SUPoint,i.Killed,i.[Map],i.X,i.Y,i.Z,i.Face,i.Hair,i.RevivalId,i.Rage
 EXCEPT SELECT d.UID,d.PID,d.Admin,d.[Name],d.Class,d.Specialty,d.[Level],d.Contribute,d.Exp,d.GID,d.GRole,d.Strength,d.Health,d.Intelligence,d.Wisdom,d.Dexterity,d.CurHP,d.CurMP,d.PUPoint,d.SUPoint,d.Killed,d.[Map],d.X,d.Y,d.Z,d.Face,d.Hair,d.RevivalId,d.Rage) THEN 1 ELSE 0 END
FROM inserted i JOIN deleted d ON i.PID=d.PID WHERE i.PID IN(8241,8242,8243,8244,8245,8250);END;
'@)
}
function Initialize-SessionBatchStorageAuth([string]$Database){
 Invoke-SessionFixtureSql $Database @('-Q',"SET NOCOUNT ON;INSERT dbo.Login(UID,ID,PWD,Birth,[Type],ExpTime) VALUES(9160,'bstoreaccta',0xFE1FFCB01F79,'19800101',8,0),(9162,'bstoremoney',0xFE1FFCB01F79,'19800101',8,0),(9163,'bstorestack',0xFE1FFCB01F79,'19800101',8,0),(9164,'bstoreflags',0xFE1FFCB01F79,'19800101',8,0);")
}
function Add-BatchExpectedUpdate($List,$State,[int]$Owner,[int]$Num,[int]$Info){
 $line="U|$($State.Iid)|$($State.Owner)|$Owner|$($State.Num)|$Num|$($State.Info)|$Info|$($State.Tail)|$($State.Tail)"
 $List.Add([pscustomobject]@{Iid=$State.Iid;Order=$List.Count;Line=$line})
 $State.Owner=$Owner;$State.Num=$Num;$State.Info=$Info
}
function Add-BatchExpectedDelete($List,$State){
 $List.Add([pscustomobject]@{Iid=$State.Iid;Order=$List.Count;Line="D|$($State.Iid)|$($State.Owner)|0|$($State.Num)|0|$($State.Info)|0|$($State.Tail)|"})
}
function Add-BatchExpectedInsert($List,$State){
 $List.Add([pscustomobject]@{Iid=$State.Iid;Order=$List.Count;Line="I|$($State.Iid)|0|$($State.Owner)|0|$($State.Num)|0|$($State.Info)||$($State.Tail)"})
}
function Get-BatchExpectedItemAudit($Fresh){
 $rows=@(Get-BatchStorageInitialItems);$audit=[Collections.Generic.List[object]]::new()
 foreach($row in @($rows|Where-Object{$_.Iid-ge6200-and$_.Iid-le6210})){
  if($row.Iid-eq6200){Add-BatchExpectedUpdate $audit $row 8241 1 137;Add-BatchExpectedUpdate $audit $row 8241 1 136}
  Add-BatchExpectedUpdate $audit $row 9160 $row.Num 152
  Add-BatchExpectedUpdate $audit $row 8241 $row.Num 136
  if($row.Iid-eq6200){Add-BatchExpectedUpdate $audit $row 8241 1 137;Add-BatchExpectedUpdate $audit $row 8241 1 136}
 }
 $row=$rows|Where-Object Iid -eq 6212;Add-BatchExpectedUpdate $audit $row 8241 9940 136;Add-BatchExpectedUpdate $audit $row 8241 9280 136
 $row=$rows|Where-Object Iid -eq 6213;foreach($n in @(900,840,920)){Add-BatchExpectedUpdate $audit $row 8243 $n 136};Add-BatchExpectedDelete $audit $row
 $row=$rows|Where-Object Iid -eq 6220;foreach($n in @(150,70,990,970)){Add-BatchExpectedUpdate $audit $row 9162 $n 152};Add-BatchExpectedDelete $audit $row
 $row=New-BatchFixtureItem 8243 $Fresh.Money 60232 0 136 20 0 0 0 -Neutral;Add-BatchExpectedInsert $audit $row;Add-BatchExpectedUpdate $audit $row 8243 990 136
 $row=$rows|Where-Object Iid -eq 6211;Add-BatchExpectedUpdate $audit $row 8244 3 8;Add-BatchExpectedDelete $audit $row
 $row=$rows|Where-Object Iid -eq 6214;Add-BatchExpectedUpdate $audit $row 8244 940 136;Add-BatchExpectedUpdate $audit $row 8244 880 136
 $row=$rows|Where-Object Iid -eq 6221;Add-BatchExpectedUpdate $audit $row 9163 4 24;Add-BatchExpectedDelete $audit $row
 $row=New-BatchFixtureItem 9163 $Fresh.Stored 60231 0 24 2 0 0 211 -Neutral;Add-BatchExpectedInsert $audit $row;Add-BatchExpectedUpdate $audit $row 9163 5 24
 $row=New-BatchFixtureItem 8244 $Fresh.Carried 60233 0 8 2 0 0 213 -Neutral;Add-BatchExpectedInsert $audit $row;Add-BatchExpectedUpdate $audit $row 8244 6 8
 $row=$rows|Where-Object Iid -eq 6215;Add-BatchExpectedUpdate $audit $row 8245 1020 136
 $row=$rows|Where-Object Iid -eq 6222;Add-BatchExpectedDelete $audit $row
 if($audit.Count-ne51){throw 'Batch fixture internal item-audit count differs from51'}
 $audit|Sort-Object Iid,Order|ForEach-Object{$_.Line}
}
function Assert-SessionBatchStorage([string]$Database,[string]$Label){
 $freshRows=@(Invoke-SessionFixtureSql $Database @('-Q',@'
SET NOCOUNT ON;SELECT PID,IID,[Index] FROM dbo.Item WHERE IID>6229 AND PID IN(8243,8244,9163) ORDER BY [Index];
'@))
 foreach($row in $freshRows){Write-Host "TRACE $Label batch fresh $row"}
 if($freshRows.Count-ne3){throw "$Label expected three distinct allocated batch rows, observed $($freshRows-join', ')"}
 $fresh=@{Money=0;Stored=0;Carried=0}
 foreach($row in $freshRows){
  if($row-cmatch'^8243\|(\d+)\|60232$'){$fresh.Money=[int]$Matches[1]}
  elseif($row-cmatch'^9163\|(\d+)\|60231$'){$fresh.Stored=[int]$Matches[1]}
  elseif($row-cmatch'^8244\|(\d+)\|60233$'){$fresh.Carried=[int]$Matches[1]}
  else{throw "$Label unexpected allocated batch row $row"}
 }
 if(!$fresh.Money-or!$fresh.Stored-or!$fresh.Carried-or@($fresh.Values|Sort-Object -Unique).Count-ne3){throw "$Label incomplete/duplicate allocated batch IDs"}
 $rows=@(Invoke-SessionFixtureSql $Database @('-Q',@'
SET NOCOUNT ON;
SELECT PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale FROM dbo.Item WHERE PID IN(8241,8242,8243,8244,8245,8250,9160,9161,9162,9163,9164,9169) ORDER BY IID;
SELECT Kind,IID,OldPID,NewPID,OldNum,NewNum,OldInfo,NewInfo,OldTail,NewTail FROM dbo.BatchStorageItemAudit ORDER BY IID,AuditID;
SELECT PID,OtherFieldsChanged FROM dbo.BatchStorageSaveAudit ORDER BY PID,AuditID;
SELECT UID,PID,Admin,[Name],Class,Specialty,[Level],Contribute,Exp,GID,GRole,Strength,Health,Intelligence,Wisdom,Dexterity,CurHP,CurMP,PUPoint,SUPoint,Killed,[Map],X,Y,Z,Face,Hair,RevivalId,Rage FROM dbo.Player WHERE PID IN(8241,8242,8243,8244,8245,8250) ORDER BY PID;
SELECT (SELECT COUNT(*) FROM dbo.Skill WHERE PID IN(8241,8242,8243,8244,8245,8250))+(SELECT COUNT(*) FROM dbo.Quest WHERE PID IN(8241,8242,8243,8244,8245,8250))+(SELECT COUNT(*) FROM dbo.BuffRemain WHERE PID IN(8241,8242,8243,8244,8245,8250));
'@))
 $expected=[Collections.Generic.List[string]]::new()
 $final=@(Get-BatchStorageInitialItems|Where-Object{$_.Iid-notin@(6211,6213,6220,6221,6222)})
 ($final|Where-Object Iid -eq 6212).Num=9280;($final|Where-Object Iid -eq 6214).Num=880;($final|Where-Object Iid -eq 6215).Num=1020
 $final+=New-BatchFixtureItem 8243 $fresh.Money 60232 0 136 990 0 0 0 -Neutral
 $final+=New-BatchFixtureItem 9163 $fresh.Stored 60231 0 24 5 0 0 211 -Neutral
 $final+=New-BatchFixtureItem 8244 $fresh.Carried 60233 0 8 6 0 0 213 -Neutral
 foreach($item in @($final|Sort-Object Iid)){$expected.Add((Format-BatchFixtureItem $item))}
 foreach($row in @(Get-BatchExpectedItemAudit $fresh)){$expected.Add($row)}
 foreach($row in @('8241|0','8241|0','8243|0','8244|0','8245|0',
 '9160|8241|0|BatchStoreA|0|0|2|0|0|0|0|60|1|1|1|5|149|157|0|0|0|0|57344|7168|0|0|0|0|0',
 '9161|8242|0|BatchPeer|0|0|2|0|0|0|0|60|1|1|1|5|149|157|0|0|0|0|57344|7168|0|0|0|0|0',
 '9162|8243|0|BatchMoney|0|0|2|0|0|0|0|60|1|1|1|5|149|157|0|0|0|0|57344|7168|0|0|0|0|0',
 '9163|8244|0|BatchStack|0|0|2|0|0|0|0|60|1|1|1|5|149|157|0|0|0|0|57344|7168|0|0|0|0|0',
 '9164|8245|0|BatchFlags|0|0|2|0|0|0|0|60|1|1|1|5|149|157|0|0|0|0|57344|7168|0|0|0|0|0',
 '9169|8250|0|BatchOther|0|0|2|0|17|0|255|60|1|1|1|5|77|88|0|5|0|0|57344|7168|0|0|0|0|9','0')){$expected.Add($row)}
 foreach($row in $rows){Write-Host "TRACE $Label batch SQL $row"}
 $chronology=@(Invoke-SessionFixtureSql $Database @('-Q','SET NOCOUNT ON;SELECT AuditID,Kind,IID,OldPID,NewPID,OldNum,NewNum,OldInfo,NewInfo,OldTail,NewTail FROM dbo.BatchStorageItemAudit ORDER BY AuditID;'))
 foreach($row in $chronology){Write-Host "TRACE $Label batch global chronology $row"}
 if(($rows-join"`n")-cne($expected-join"`n")){throw "$Label batch exact rows,per-IID51 operations,five saves or foreign metadata differ: $($rows-join', ')"}
 $baseline=@(Get-BatchStorageInitialItems)
 $missing=@($baseline|Where-Object{$_.Iid-in@(6211,6213,6220,6221,6222)})
 $restore=Get-BatchStorageItemInsert $missing
 Invoke-SessionFixtureSql $Database @('-Q',@"
SET NOCOUNT ON;SET XACT_ABORT ON;BEGIN TRANSACTION;
DELETE dbo.Item WHERE IID IN($($fresh.Money),$($fresh.Stored),$($fresh.Carried));
IF @@ROWCOUNT<>3 THROW 51000,'Batch allocated row reset failed',1;
UPDATE dbo.Item SET Num=CASE IID WHEN 6212 THEN 10000 ELSE 1000 END WHERE IID IN(6212,6214,6215);
IF @@ROWCOUNT<>3 THROW 51000,'Batch fee wallet reset failed',1;
$restore
DELETE dbo.BatchStorageItemAudit;DELETE dbo.BatchStorageSaveAudit;COMMIT TRANSACTION;
"@)
 Write-Host "PASS $Label batch full metadata,51 exact item operations,five unchanged saves,normal reloads and foreign account storage preserved"
 return [pscustomobject]$fresh
}
function Get-SessionBatchStorageLogs([object[]]$Allocations,[switch]$Sql){
 foreach($fresh in $Allocations){
  $rows=[Collections.Generic.List[string]]::new()
  for($slot=0;$slot-lt11;++$slot){$iid=if($slot-lt10){6200+$slot}else{6210};$n=if($slot-lt10){1}else{3};$rows.Add("5|15|8241|9160|$iid|0|0|$n|0");$rows.Add("6|15|8241|0|$iid|0|0|-$n|0")}
  $rows.Add('4|15|8241|0|6212|60232|-60|0|0');$rows.Add('4|15|8241|0|6212|60232|-660|0|0')
  foreach($row in @('5|15|8243|9162|6220|0|0|100|1','4|15|8243|0|6213|60232|-100|0|0','4|15|8243|0|6213|60232|-60|0|0',
   '4|15|8243|0|6213|60232|80|0|0','6|15|8243|0|6220|0|0|-80|1','5|15|8243|9162|6220|0|0|920|1','1|15|8243|0|6213|60232|920|0|0',
   '6|15|8243|0|6220|0|0|-20|1',"2|15|8243|0|$($fresh.Money)|60232|20|0|0","4|15|8243|0|$($fresh.Money)|60232|970|0|0",'6|15|8243|0|6220|0|0|-970|2',
   "2|15|9163|0|$($fresh.Stored)|60231|2|0|0",'4|15|8244|0|6211|60231|-2|0|0','4|15|8244|0|6214|60232|-60|0|0',
   "5|15|8244|9163|$($fresh.Stored)|0|0|3|1",'1|15|8244|0|6211|60231|3|54016|0','4|15|8244|0|6214|60232|-60|0|0',
   '6|15|8244|0|6221|0|0|-2|1',"2|15|8244|0|$($fresh.Carried)|60233|2|0|0","4|15|8244|0|$($fresh.Carried)|60233|4|0|0",'6|15|8244|0|6221|0|0|-4|2')){$rows.Add($row)}
  $rows.Add('4|15|8245|0|6215|60232|20|0|0');$rows.Add('6|15|8245|0|6222|0|0|-20|2')
  if($rows.Count-ne47){throw 'Batch fixture internal audit log count differs from47'}
  foreach($row in $rows){if($Sql){$row}else{'normal LOG_DB('+$row.Replace('|',',')+')'}}
 }
}
function Assert-SessionBatchStorageLogs([string]$Directory,[object[]]$Allocations){
 $rows=@(Get-LogContents $Directory|Where-Object{$_-cmatch'^(normal|error) LOG_DB\([^,]+,15,(8241|8242|8243|8244|8245|8250|9160|9161|9162|9163|9164|9169),'})
 $expected=@(Get-SessionBatchStorageLogs $Allocations)
 if((($rows|Sort-Object)-join"`n")-cne(($expected|Sort-Object)-join"`n")){throw "Batch exact reason15 text audits differ: $($rows-join', ')"};'PASS47 exact batch-storage ownership,quantity,fee and allocation text audits per harness'
}
function Assert-SessionBatchStorageSqlLogs([string]$Database,[object[]]$Allocations){
 $rows=@(Invoke-SessionFixtureSql $Database @('-Q','SET NOCOUNT ON;SELECT MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4 FROM dbo.Log WHERE MainType<>8 AND (ID1 IN(8241,8242,8243,8244,8245,8250,9160,9161,9162,9163,9164,9169) OR ID2 IN(8241,8242,8243,8244,8245,8250,9160,9161,9162,9163,9164,9169));'))
 $expected=@(Get-SessionBatchStorageLogs $Allocations -Sql)
 if((($rows|Sort-Object)-join"`n")-cne(($expected|Sort-Object)-join"`n")){throw "Batch nine-field SQL audits differ: $($rows-join', ')"};'PASS all nine fields of47 exact batch-storage SQL audits per harness'
}

function Write-SessionBatchStorageFailure([string]$Database,[string]$Directory,[string]$Label){
 $query=@'
SET NOCOUNT ON;
SELECT 'Item17',PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale
 FROM dbo.Item WHERE PID IN(8241,8242,8243,8244,8245,8250,9160,9161,9162,9163,9164,9169) OR IID BETWEEN 6200 AND 6229 ORDER BY IID;
SELECT 'PlayerFull',* FROM dbo.Player WHERE PID IN(8241,8242,8243,8244,8245,8250) ORDER BY PID;
SELECT 'ItemAudit',AuditID,Kind,IID,OldPID,NewPID,OldNum,NewNum,OldInfo,NewInfo,OldTail,NewTail FROM dbo.BatchStorageItemAudit ORDER BY AuditID;
SELECT 'PlayerAudit',AuditID,PID,OtherFieldsChanged FROM dbo.BatchStorageSaveAudit ORDER BY AuditID;
SELECT 'Log9',MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4 FROM dbo.Log
 WHERE ID1 IN(8241,8242,8243,8244,8245,8250,9160,9161,9162,9163,9164,9169)
 OR ID2 IN(8241,8242,8243,8244,8245,8250,9160,9161,9162,9163,9164,9169)
 OR IID BETWEEN 6200 AND 6229;
'@
 $path=Join-Path $Directory 'batch-storage-failure-sql.txt'
 [IO.File]::WriteAllText((Join-Path $Directory 'batch-storage-failure-sql-query.sql'),$query,[Text.UTF8Encoding]::new($false))
 try {
  $rows=@(Invoke-SessionFixtureSql $Database @('-Q',$query))
  [IO.File]::WriteAllLines($path,[string[]]$rows,[Text.UTF8Encoding]::new($false))
  Write-Host "DIAGNOSTIC $Label exact batch SQL rows/global audits preserved before cleanup: $path"
 } catch {
  [IO.File]::WriteAllText($path,($_|Out-String),[Text.UTF8Encoding]::new($false))
  Write-Host "DIAGNOSTIC $Label batch SQL snapshot failed; original harness failure retained. See $path"
 }
}
