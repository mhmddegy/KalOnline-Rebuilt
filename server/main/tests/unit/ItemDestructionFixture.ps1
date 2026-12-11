function Get-SessionItemDestructionBaseline {
    for($slot=0;$slot-lt9;++$slot) {
        $info=if($slot-eq3){0}else{136};$max=if($slot-lt3){100}else{4};$cur=if($slot-lt3){99}else{3}
        "8201|$(5800+$slot)|$(60120+$slot)|0|$info|1|$max|$cur|$(197+$slot)|1|2|3|4|1|6|7|8"
    }
    '8201|5809|60129|7|0|3|13|12|206|1|2|3|4|1|6|7|8'
    '8201|5810|60130|7|136|1000|13|12|207|1|2|3|4|1|6|7|8'
    '8201|5811|60130|7|136|200|13|12|222|1|2|3|4|1|6|7|8'
    '8202|5813|60129|7|136|2|13|12|145|1|2|3|4|1|6|7|8'
    '8202|5814|60129|7|0|1|13|12|145|1|2|3|4|1|6|7|8'
    '8202|5815|60130|7|136|100|13|12|146|1|2|3|4|1|6|7|8'
    '8203|5829|60120|0|136|1|13|12|145|1|2|3|4|1|6|7|8'
}
function Initialize-SessionItemDestruction([string]$Database) {
    $values=@(Get-SessionItemDestructionBaseline|ForEach-Object{'('+($_.Replace('|',','))+')'})-join",`n"
    Invoke-SessionFixtureSql $Database @('-Q',@"
SET NOCOUNT ON;
SET IDENTITY_INSERT dbo.Player ON;
INSERT dbo.Player(UID,PID,[Name],Class,Specialty,[Level],Strength,Health,Intelligence,Wisdom,Dexterity,
 CurHP,CurMP,PUPoint,SUPoint,[Map],X,Y,Z,Face,Hair,Exp,Rage,GRole)
VALUES(9120,8201,'TrashOwner',0,0,2,60,1,1,1,5,149,157,0,0,0,40960,7168,0,0,0,0,0,0),
      (9121,8202,'TrashPeer',0,0,2,60,1,1,1,5,149,157,0,0,0,40992,7168,0,0,0,0,0,0),
      (9122,8203,'TrashOther',0,0,2,60,1,1,1,5,77,88,0,5,0,40960,7168,0,0,0,17,9,255);
SET IDENTITY_INSERT dbo.Player OFF;
INSERT dbo.Item(PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale)
VALUES $values;
SELECT PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale
 INTO dbo.ItemDestructionBaselineItem FROM dbo.Item WHERE PID IN(8201,8202,8203);
CREATE TABLE dbo.ItemDestructionItemAudit(AuditID int IDENTITY PRIMARY KEY,Kind char(1),IID int,
 OldRow varchar(512),NewRow varchar(512));
CREATE TABLE dbo.ItemDestructionSaveAudit(AuditID int IDENTITY PRIMARY KEY,PID int,OtherFieldsChanged bit);
"@)
    Invoke-SessionFixtureSql $Database @('-Q',@'
CREATE TRIGGER dbo.AuditFixtureItemDestructionItem ON dbo.Item AFTER INSERT,UPDATE,DELETE AS
BEGIN
 SET NOCOUNT ON;
 INSERT dbo.ItemDestructionItemAudit(Kind,IID,OldRow,NewRow)
 SELECT CASE WHEN d.IID IS NULL THEN 'I' WHEN i.IID IS NULL THEN 'D' ELSE 'U' END,COALESCE(i.IID,d.IID),
  CASE WHEN d.IID IS NULL THEN NULL ELSE CONCAT(d.PID,'|',d.IID,'|',d.[Index],'|',d.Prefix,'|',d.Info,'|',d.Num,'|',
   d.MaxEnd,'|',d.CurEnd,'|',d.SetGem,'|',d.XAttack,'|',d.XMagic,'|',d.XDefense,'|',d.XHit,'|',d.XDodge,'|',d.Protect,'|',d.Special,'|',d.Scale) END,
  CASE WHEN i.IID IS NULL THEN NULL ELSE CONCAT(i.PID,'|',i.IID,'|',i.[Index],'|',i.Prefix,'|',i.Info,'|',i.Num,'|',
   i.MaxEnd,'|',i.CurEnd,'|',i.SetGem,'|',i.XAttack,'|',i.XMagic,'|',i.XDefense,'|',i.XHit,'|',i.XDodge,'|',i.Protect,'|',i.Special,'|',i.Scale) END
 FROM inserted i FULL OUTER JOIN deleted d ON i.IID=d.IID
 WHERE i.PID IN(8201,8202,8203) OR d.PID IN(8201,8202,8203) OR COALESCE(i.IID,d.IID) BETWEEN 5800 AND 5829;
END;
'@)
    Invoke-SessionFixtureSql $Database @('-Q',@'
CREATE TRIGGER dbo.AuditFixtureItemDestructionSave ON dbo.Player AFTER UPDATE AS
BEGIN
 SET NOCOUNT ON;
 INSERT dbo.ItemDestructionSaveAudit(PID,OtherFieldsChanged)
 SELECT i.PID,CASE WHEN EXISTS(
  SELECT i.UID,i.PID,i.Admin,i.[Name],i.Class,i.Specialty,i.[Level],i.Contribute,i.Exp,i.GID,i.GRole,
   i.Strength,i.Health,i.Intelligence,i.Wisdom,i.Dexterity,i.CurHP,i.CurMP,i.PUPoint,i.SUPoint,i.Killed,i.[Map],i.X,i.Y,i.Z,i.Face,i.Hair,i.RevivalId,i.Rage
  EXCEPT SELECT d.UID,d.PID,d.Admin,d.[Name],d.Class,d.Specialty,d.[Level],d.Contribute,d.Exp,d.GID,d.GRole,
   d.Strength,d.Health,d.Intelligence,d.Wisdom,d.Dexterity,d.CurHP,d.CurMP,d.PUPoint,d.SUPoint,d.Killed,d.[Map],d.X,d.Y,d.Z,d.Face,d.Hair,d.RevivalId,d.Rage
 ) THEN 1 ELSE 0 END FROM inserted i JOIN deleted d ON i.PID=d.PID WHERE i.PID IN(8201,8202,8203);
END;
'@)
}
function Initialize-SessionItemDestructionAuth([string]$Database) {
    Invoke-SessionFixtureSql $Database @('-Q',@'
SET NOCOUNT ON;
INSERT dbo.Login(UID,ID,PWD,Birth,[Type],ExpTime)
VALUES(9120,'trashown',0xFE1FFCB01F79,'19800101',8,0),(9121,'trashpeer',0xFE1FFCB01F79,'19800101',8,0);
'@)
}
function Get-SessionItemDestructionExpectedState {
    $items=@{};foreach($line in (Get-SessionItemDestructionBaseline)){$row=$line.Split('|');$items[[int]$row[1]]=$row}
    $audit=[Collections.Generic.List[string]]::new()
    # These ordered mutations are the recorded normal Original input, independent of the implementation.
    $steps=@(@('U',5800,4,137),@('D',5813),@('U',5800,4,136),@('U',5803,4,1),@('U',5803,4,0),
        @('D',5809),@('D',5803),@('D',5800),@('D',5801),@('D',5802),@('D',5804),@('D',5805),@('D',5806),@('D',5807),@('D',5808),
        @('D',5810),@('U',5814,0,0),@('U',5814,0,8201),@('U',5811,5,190),@('U',5815,5,110),@('D',5814))
    foreach($step in $steps) {
        $iid=[int]$step[1];$old=$items[$iid]-join'|';$new=''
        if($step[0]-eq'D'){$items.Remove($iid)}else{$items[$iid][[int]$step[2]]=[string]$step[3];$new=$items[$iid]-join'|'}
        $audit.Add("$($step[0])|$old|$new")
    }
    return @{Items=$items;Audit=$audit}
}
function Assert-SessionItemDestruction([string]$Database,[string]$Label) {
    $rows=@(Invoke-SessionFixtureSql $Database @('-Q',@'
SET NOCOUNT ON;
SELECT PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale
 FROM dbo.Item WHERE PID IN(8201,8202,8203) OR IID BETWEEN 5800 AND 5829 ORDER BY IID;
SELECT Kind,COALESCE(OldRow,''),COALESCE(NewRow,'') FROM dbo.ItemDestructionItemAudit ORDER BY IID,AuditID;
SELECT PID,OtherFieldsChanged FROM dbo.ItemDestructionSaveAudit ORDER BY PID,AuditID;
SELECT UID,PID,Admin,[Name],Class,Specialty,[Level],Contribute,Exp,GID,GRole,Strength,Health,Intelligence,Wisdom,Dexterity,
 CurHP,CurMP,PUPoint,SUPoint,Killed,[Map],X,Y,Z,Face,Hair,RevivalId,Rage FROM dbo.Player WHERE PID IN(8201,8202,8203) ORDER BY PID;
SELECT (SELECT COUNT(*) FROM dbo.Skill WHERE PID IN(8201,8202,8203))+
 (SELECT COUNT(*) FROM dbo.Quest WHERE PID IN(8201,8202,8203))+(SELECT COUNT(*) FROM dbo.BuffRemain WHERE PID IN(8201,8202,8203));
'@))
    $globalAudit=@(Invoke-SessionFixtureSql $Database @('-Q','SET NOCOUNT ON;SELECT AuditID,IID,Kind,OldRow,NewRow FROM dbo.ItemDestructionItemAudit ORDER BY AuditID;'))
    [IO.File]::WriteAllLines((Join-Path $dataDirectory ("destruction-global-audit-"+$Label+".txt")),[string[]]$globalAudit,[Text.UTF8Encoding]::new($false))
    $state=Get-SessionItemDestructionExpectedState;$expected=[Collections.Generic.List[string]]::new()
    foreach($iid in @($state.Items.Keys|Sort-Object)){$expected.Add($state.Items[$iid]-join'|')}
    # Data serializes each IID queue independently. Preserve every raw row and per-IID transition,
    # while retaining the global trigger chronology in the disposable trace for inspection.
    $auditRows=for($i=0;$i-lt$state.Audit.Count;++$i){
        [pscustomobject]@{Iid=[int]($state.Audit[$i].Split('|')[2]);Ordinal=$i;Row=$state.Audit[$i]}
    }
    $expected.AddRange([string[]]@($auditRows|Sort-Object Iid,Ordinal|Select-Object -ExpandProperty Row))
    foreach($line in @('8201|0','8201|0','8202|0',
        '9120|8201|0|TrashOwner|0|0|2|0|0|0|0|60|1|1|1|5|149|157|0|0|0|0|40960|7168|0|0|0|0|0',
        '9121|8202|0|TrashPeer|0|0|2|0|0|0|0|60|1|1|1|5|149|157|0|0|0|0|40992|7168|0|0|0|0|0',
        '9122|8203|0|TrashOther|0|0|2|0|17|0|255|60|1|1|1|5|77|88|0|5|0|0|40960|7168|0|0|0|0|9','0')){$expected.Add($line)}
    if(($rows-join"`n")-cne($expected-join"`n")){throw "$Label destruction final rows,21 exact raw item audits,three saves or foreign fields differ: $($rows-join', ')"}
    Invoke-SessionFixtureSql $Database @('-Q',@'
SET NOCOUNT ON;SET XACT_ABORT ON;BEGIN TRANSACTION;
DELETE dbo.Item WHERE PID IN(8201,8202,8203) OR IID BETWEEN 5800 AND 5829;
INSERT dbo.Item(PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale)
 SELECT PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale FROM dbo.ItemDestructionBaselineItem;
DELETE dbo.ItemDestructionItemAudit;DELETE dbo.ItemDestructionSaveAudit;COMMIT TRANSACTION;
'@)
    "PASS $Label eleven-class destruction, stale listing and wallet reload;13 deletes,eight updates,three exact saves and raw foreign preservation"
}
function Get-SessionItemDestructionLogs([int]$Passes,[switch]$Sql) {
    $initial=@{};foreach($line in (Get-SessionItemDestructionBaseline)){$parts=$line.Split('|');$initial[[int]$parts[1]]=$parts}
    for($pass=0;$pass-lt$Passes;++$pass) {
        foreach($iid in @(5813,5809,5803,5800,5801,5802,5804,5805,5806,5807,5808,5810,5814)) {
            $p=$initial[$iid];$ownerPid=if($iid-eq5814){8201}else{[int]$p[0]};$index=[int]$p[2];$one=0;$two=0;$three=0
            if($iid-ge5800-and$iid-le5808) {
                $one=([int]$p[8]-shl8)-bor([int]$p[6]-shl16)
                if($iid-lt5803){$one=$one-bor1;$two=(4-shl8)-bor(2-shl24);$three=(8-shl8)-bor(7-shl16)-bor(6-shl24)}
                else{$two=1-bor(3-shl16);$three=6-shl24}
            }elseif($index-ne60130){$one=[int]$p[8]-shl8}
            $row="1|4|$ownerPid|$three|$iid|$index|$($p[5])|$one|$two"
            if($Sql){$row}else{'normal LOG_DB('+$row.Replace('|',',')+')'}
        }
        foreach($row in @('3|26|8202|0|5814|60129|1|0|0','3|26|0|8201|5814|60129|1|0|0',
            '4|26|8201|0|5811|60130|-10|0|0','4|26|8202|0|5815|60130|10|0|0')) {
            if($Sql){$row}else{'normal LOG_DB('+$row.Replace('|',',')+')'}
        }
    }
}
function Assert-SessionItemDestructionLogs([string]$Directory,[int]$Passes) {
    $rows=@(Get-LogContents $Directory|Where-Object{$_-cmatch'^(normal|error) LOG_DB\('}|Where-Object{
        $values=$_.Substring($_.IndexOf('(')+1).TrimEnd(')').Split(',')
        if($values.Count-ne9){throw 'Malformed item destruction LOG_DB shape'}
        $values[2]-in@('8201','8202','8203')-or$values[3]-in@('8201','8202','8203')-or([long]$values[4]-ge5800-and[long]$values[4]-le5829)
    })
    $expected=@(Get-SessionItemDestructionLogs $Passes)
    if((($rows|Sort-Object)-join"`n")-cne(($expected|Sort-Object)-join"`n")){throw "Destruction17 nine-field text audits differ: $($rows-join', ')"}
    'PASS 17 exact destruction and sale text audit records per harness'
}
function Assert-SessionItemDestructionSqlLogs([string]$Database,[int]$Passes) {
    $rows=@(Invoke-SessionFixtureSql $Database @('-Q',@'
SET NOCOUNT ON;SELECT MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4 FROM dbo.Log
WHERE MainType<>8 AND (ID1 IN(8201,8202,8203) OR ID2 IN(8201,8202,8203) OR IID BETWEEN 5800 AND 5829);
'@))
    $expected=@(Get-SessionItemDestructionLogs $Passes -Sql)
    if((($rows|Sort-Object)-join"`n")-cne(($expected|Sort-Object)-join"`n")){throw "Destruction17 nine-field SQL audits differ: $($rows-join', ')"}
    'PASS all nine fields of 17 destruction and sale SQL audit records per harness'
}
