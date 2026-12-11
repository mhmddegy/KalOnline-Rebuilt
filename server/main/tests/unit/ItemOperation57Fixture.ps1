# Original-bound authored repair input: item-operation-57-evidence/zero-target-original.
# SQL execution is supplied by Invoke-DataSessionTests; importing this file starts nothing.
function Get-SessionItemOperation57Baseline {
    '8261|6400|60280|0|136|2|0|0|197|0|0|0|0|0|0|0|0'
    '8261|6401|60281|0|0|1|5|3|145|1|2|3|4|1|6|7|8'
    '8261|6402|60282|0|136|2|0|0|197|0|0|0|0|0|0|0|0'
    '8261|6403|60283|0|136|2|0|0|197|0|0|0|0|0|0|0|0'
    '8261|6404|60292|0|0|100|0|0|222|0|0|0|0|0|0|0|0'
    '8261|6406|60281|0|0|1|5|5|145|1|2|3|4|1|6|7|8'
    '8261|6407|60281|0|0|1|5|0|145|1|2|3|4|1|6|7|8'
    '8261|6408|60281|0|0|1|5|0|145|1|2|3|4|1|6|7|8'
    '8261|6409|60280|0|136|8|0|0|198|0|0|0|0|0|0|0|0'
    for($slot=0;$slot-lt8;++$slot){
        "8261|$(6410+$slot)|$(60284+$slot)|0|0|1|5|4|145|1|2|3|4|1|6|7|8"
    }
    '8262|6429|60281|0|136|1|5|1|145|1|2|3|4|1|6|7|8'
}

function Initialize-SessionItemOperation57([string]$Database){
    $values=@(Get-SessionItemOperation57Baseline|ForEach-Object{'('+($_.Replace('|',','))+')'})-join",`n"
    Invoke-SessionFixtureSql $Database @('-Q',@"
SET NOCOUNT ON;SET XACT_ABORT ON;BEGIN TRANSACTION;
SET IDENTITY_INSERT dbo.Player ON;
INSERT dbo.Player(UID,PID,[Name],Class,Specialty,[Level],Strength,Health,Intelligence,Wisdom,Dexterity,
 CurHP,CurMP,PUPoint,SUPoint,[Map],X,Y,Z,Face,Hair,Exp,Rage,GRole)
VALUES(9180,8261,'Op57Fixture',0,0,2,60,1,1,1,5,149,157,0,0,0,73792,7168,0,0,0,0,0,0),
      (9181,8262,'Op57Other',0,0,2,60,1,1,1,5,77,88,0,5,0,73792,7168,0,0,0,17,9,255);
SET IDENTITY_INSERT dbo.Player OFF;
INSERT dbo.Item(PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale)
VALUES $values;
SELECT * INTO dbo.ItemOperation57BaselinePlayer FROM dbo.Player WHERE PID IN(8261,8262);
SELECT * INTO dbo.ItemOperation57BaselineItem FROM dbo.Item WHERE PID IN(8261,8262);
CREATE TABLE dbo.ItemOperation57ItemAudit(AuditID int IDENTITY PRIMARY KEY,Kind char(1),IID int,OldRow varchar(512),NewRow varchar(512));
CREATE TABLE dbo.ItemOperation57SaveAudit(AuditID int IDENTITY PRIMARY KEY,PID int,OtherFieldsChanged bit);
COMMIT TRANSACTION;
"@)
    Invoke-SessionFixtureSql $Database @('-Q',@'
CREATE TRIGGER dbo.AuditFixtureItemOperation57Item ON dbo.Item AFTER INSERT,UPDATE,DELETE AS
BEGIN
 SET NOCOUNT ON;
 INSERT dbo.ItemOperation57ItemAudit(Kind,IID,OldRow,NewRow)
 SELECT CASE WHEN d.IID IS NULL THEN 'I' WHEN i.IID IS NULL THEN 'D' ELSE 'U' END,COALESCE(i.IID,d.IID),
  CASE WHEN d.IID IS NULL THEN NULL ELSE CONCAT(d.PID,'|',d.IID,'|',d.[Index],'|',d.Prefix,'|',d.Info,'|',d.Num,'|',
   d.MaxEnd,'|',d.CurEnd,'|',d.SetGem,'|',d.XAttack,'|',d.XMagic,'|',d.XDefense,'|',d.XHit,'|',d.XDodge,'|',d.Protect,'|',d.Special,'|',d.Scale) END,
  CASE WHEN i.IID IS NULL THEN NULL ELSE CONCAT(i.PID,'|',i.IID,'|',i.[Index],'|',i.Prefix,'|',i.Info,'|',i.Num,'|',
   i.MaxEnd,'|',i.CurEnd,'|',i.SetGem,'|',i.XAttack,'|',i.XMagic,'|',i.XDefense,'|',i.XHit,'|',i.XDodge,'|',i.Protect,'|',i.Special,'|',i.Scale) END
 FROM inserted i FULL OUTER JOIN deleted d ON i.IID=d.IID
 WHERE i.PID IN(8261,8262) OR d.PID IN(8261,8262) OR COALESCE(i.IID,d.IID) BETWEEN 6400 AND 6429;
END;
'@)
    Invoke-SessionFixtureSql $Database @('-Q',@'
CREATE TRIGGER dbo.AuditFixtureItemOperation57Save ON dbo.Player AFTER UPDATE AS
BEGIN
 SET NOCOUNT ON;
 INSERT dbo.ItemOperation57SaveAudit(PID,OtherFieldsChanged)
 SELECT i.PID,CASE WHEN EXISTS(
  SELECT i.UID,i.PID,i.Admin,i.[Name],i.Class,i.Specialty,i.[Level],i.Contribute,i.Exp,i.GID,i.GRole,
   i.Strength,i.Health,i.Intelligence,i.Wisdom,i.Dexterity,i.CurHP,i.CurMP,i.PUPoint,i.SUPoint,i.Killed,i.[Map],i.X,i.Y,i.Z,i.Face,i.Hair,i.RevivalId,i.Rage
  EXCEPT SELECT d.UID,d.PID,d.Admin,d.[Name],d.Class,d.Specialty,d.[Level],d.Contribute,d.Exp,d.GID,d.GRole,
   d.Strength,d.Health,d.Intelligence,d.Wisdom,d.Dexterity,d.CurHP,d.CurMP,d.PUPoint,d.SUPoint,d.Killed,d.[Map],d.X,d.Y,d.Z,d.Face,d.Hair,d.RevivalId,d.Rage
 ) THEN 1 ELSE 0 END FROM inserted i JOIN deleted d ON i.PID=d.PID WHERE i.PID IN(8261,8262);
END;
'@)
}

function Initialize-SessionItemOperation57Auth([string]$Database){
    Invoke-SessionFixtureSql $Database @('-Q',"SET NOCOUNT ON;INSERT dbo.Login(UID,ID,PWD,Birth,[Type],ExpTime) VALUES(9180,'op57acct',0xFE1FFCB01F79,'19800101',8,0);")
}

function Get-SessionItemOperation57ExpectedState {
    $items=@{};foreach($line in Get-SessionItemOperation57Baseline){$row=$line.Split('|');$items[[int]$row[1]]=$row}
    $audit=[Collections.Generic.List[object]]::new();$steps=[Collections.Generic.List[object]]::new()
    # Target write precedes each successful source debit in the captured Main stream.
    $steps.Add(@('U',6401,7,4));$steps.Add(@('U',6400,5,1));$steps.Add(@('U',6401,7,5));$steps.Add(@('D',6400))
    $steps.Add(@('U',6408,7,1));$steps.Add(@('U',6403,5,1));$steps.Add(@('U',6408,7,2));$steps.Add(@('D',6403))
    for($slot=0;$slot-lt8;++$slot){
        $steps.Add(@('U',(6410+$slot),7,5))
        if($slot-eq7){$steps.Add(@('D',6409))}else{$steps.Add(@('U',6409,5,(7-$slot)))}
    }
    foreach($step in $steps){
        $iid=[int]$step[1];$old=$items[$iid]-join'|';$new=''
        if($step[0]-eq'D'){$items.Remove($iid)}else{$items[$iid][[int]$step[2]]=[string]$step[3];$new=$items[$iid]-join'|'}
        $audit.Add([pscustomobject]@{Iid=$iid;Ordinal=$audit.Count;Row="$($step[0])|$old|$new"})
    }
    return @{Items=$items;Audit=$audit}
}

function Assert-SessionItemOperation57([string]$Database,[string]$Label,[string]$Directory=''){
    $rows=@(Invoke-SessionFixtureSql $Database @('-Q',@'
SET NOCOUNT ON;
SELECT PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale
 FROM dbo.Item WHERE PID IN(8261,8262) OR IID BETWEEN 6400 AND 6429 ORDER BY IID;
SELECT Kind,COALESCE(OldRow,''),COALESCE(NewRow,'') FROM dbo.ItemOperation57ItemAudit ORDER BY IID,AuditID;
SELECT PID,OtherFieldsChanged FROM dbo.ItemOperation57SaveAudit ORDER BY PID,AuditID;
SELECT (SELECT COUNT(*) FROM dbo.Skill WHERE PID IN(8261,8262))+
 (SELECT COUNT(*) FROM dbo.Quest WHERE PID IN(8261,8262))+(SELECT COUNT(*) FROM dbo.BuffRemain WHERE PID IN(8261,8262));
IF EXISTS(SELECT * FROM dbo.Player WHERE PID IN(8261,8262) EXCEPT SELECT * FROM dbo.ItemOperation57BaselinePlayer)
 OR EXISTS(SELECT * FROM dbo.ItemOperation57BaselinePlayer EXCEPT SELECT * FROM dbo.Player WHERE PID IN(8261,8262))
 THROW 51000,'Item operation57 full29 player fields differ.',1;
'@))
    if($Directory){
        $global=@(Invoke-SessionFixtureSql $Database @('-Q','SET NOCOUNT ON;SELECT AuditID,IID,Kind,OldRow,NewRow FROM dbo.ItemOperation57ItemAudit ORDER BY AuditID;'))
        [IO.File]::WriteAllLines((Join-Path $Directory ("item-operation57-global-audit-$Label.txt")),[string[]]$global,[Text.UTF8Encoding]::new($false))
    }
    $state=Get-SessionItemOperation57ExpectedState;$expected=[Collections.Generic.List[string]]::new()
    foreach($iid in @($state.Items.Keys|Sort-Object)){$expected.Add($state.Items[$iid]-join'|')}
    $expected.AddRange([string[]]@($state.Audit|Sort-Object Iid,Ordinal|Select-Object -ExpandProperty Row))
    $expected.Add('8261|0');$expected.Add('0')
    if(($rows-join"`n")-cne($expected-join"`n")){throw "$Label repair full17 item rows,24 mutations,one save or foreign preservation differ: $($rows-join', ')"}
    # Runtime-only unlink of6407 must never become a persistence deletion. Reload checks it again.
    Invoke-SessionFixtureSql $Database @('-Q',@'
SET NOCOUNT ON;SET XACT_ABORT ON;BEGIN TRANSACTION;
DELETE dbo.Item WHERE PID IN(8261,8262) OR IID BETWEEN 6400 AND 6429;
INSERT dbo.Item(PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale)
 SELECT PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale FROM dbo.ItemOperation57BaselineItem;
DELETE dbo.ItemOperation57ItemAudit;DELETE dbo.ItemOperation57SaveAudit;COMMIT TRANSACTION;
'@)
    "PASS $Label item operation57 repair;12 endurance writes,nine debits,three deletions,one save and full foreign preservation"
}

function Get-SessionItemOperation57Logs([int]$Passes,[switch]$Sql){
    $initial=@{};foreach($line in Get-SessionItemOperation57Baseline){$row=$line.Split('|');$initial[[int]$row[1]]=$row}
    $state=Get-SessionItemOperation57ExpectedState
    for($pass=0;$pass-lt$Passes;++$pass){foreach($entry in $state.Audit){
        $row=$initial[$entry.Iid];$index=$row[2]
        if($entry.Iid-in@(6400,6403,6409)){
            if($entry.Row.StartsWith('D|')){$line="1|21|8261|0|$($entry.Iid)|$index|1|$([int]$row[8]-shl8)|0"}
            else{$line="4|21|8261|0|$($entry.Iid)|$index|-1|0|0"}
        }else{
            $new=$entry.Row.Split('|');$cur=$new[25] # U +17 old fields +7 fields before CurEnd.
            $line="9|23|8261|0|$($entry.Iid)|$cur|0|0|0"
        }
        if($Sql){$line}else{'normal LOG_DB('+$line.Replace('|',',')+')'}
    }}
}

function Assert-SessionItemOperation57Logs([string]$Directory,[int]$Passes){
    $rows=@(Get-LogContents $Directory|Where-Object {$_-cmatch'^(normal|error) LOG_DB\('}|Where-Object{
        $parts=$_.Substring($_.IndexOf('(')+1).TrimEnd(')').Split(',')
        if($parts.Count-ne9){throw 'Malformed item-operation57 LOG_DB shape'}
        $parts[2]-in@('8261','8262')-or$parts[3]-in@('8261','8262')-or([long]$parts[4]-ge6400-and[long]$parts[4]-le6429)
    })
    $expected=@(Get-SessionItemOperation57Logs $Passes)
    if((($rows|Sort-Object)-join"`n")-cne(($expected|Sort-Object)-join"`n")){throw "Item operation57 exact nine-field text audits differ: $($rows-join', ')"}
    'PASS24 exact repair/debit/deletion text audits per harness'
}

function Assert-SessionItemOperation57SqlLogs([string]$Database,[int]$Passes){
    $rows=@(Invoke-SessionFixtureSql $Database @('-Q',@'
SET NOCOUNT ON;SELECT MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4 FROM dbo.Log
WHERE MainType<>8 AND (ID1 IN(8261,8262) OR ID2 IN(8261,8262) OR IID BETWEEN 6400 AND 6429);
'@))
    $expected=@(Get-SessionItemOperation57Logs $Passes -Sql)
    if((($rows|Sort-Object)-join"`n")-cne(($expected|Sort-Object)-join"`n")){throw "Item operation57 exact nine-field SQL audits differ: $($rows-join', ')"}
    'PASS all nine fields of24 repair/debit/deletion SQL audits per harness'
}
