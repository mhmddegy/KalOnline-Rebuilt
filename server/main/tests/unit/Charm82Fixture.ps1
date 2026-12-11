# Authored Main charm82 inputs; deterministic REBUILT Data audit contract.
# Matching F5 short-clear reason is unresolved. Importing this file starts nothing.
function Get-SessionCharm82Baseline {
    '8291|6600|60330|0|136|2|0|0|197|0|0|0|0|0|0|0|0'
    '8291|6601|60331|0|136|1|0|0|197|0|0|0|0|0|0|0|0'
    '8291|6602|60332|0|136|1|0|0|197|0|0|0|0|0|0|0|0'
    '8291|6603|60333|0|136|3|0|0|197|0|0|0|0|0|0|0|0'
    '8291|6604|60334|0|136|1|0|0|197|0|0|0|0|0|0|0|0'
    '8291|6610|60340|0|136|1|13|12|145|0|0|0|0|0|6|7|8'
    '8291|6611|60341|0|136|1|13|12|145|0|0|0|0|0|6|7|8'
    '8291|6612|60340|0|136|1|13|12|145|0|0|0|0|0|6|7|8'
    '8291|6613|60342|0|136|1|13|12|145|0|0|0|0|0|6|7|8'
    '8291|6614|60342|0|136|1|13|12|145|0|0|0|0|0|6|7|8'
    '8291|6615|60340|0|200|1|13|12|145|0|0|0|0|0|6|7|8'
    '8291|6616|60342|0|200|1|13|1|145|0|0|10|0|0|6|7|8'
    '8292|6639|60340|0|136|1|13|12|145|1|2|3|4|1|6|7|8'
}
function Initialize-SessionCharm82([string]$Database) {
    $values=@(Get-SessionCharm82Baseline|ForEach-Object{'('+ $_.Replace('|',',')+')'}) -join ",`n"
    Invoke-SessionFixtureSql $Database @('-Q', @"
SET NOCOUNT ON;SET XACT_ABORT ON;BEGIN TRANSACTION;
IF EXISTS(SELECT 1 FROM dbo.Player WHERE PID IN(8291,8292) OR UID IN(9210,9211))
 OR EXISTS(SELECT 1 FROM dbo.Item WHERE PID IN(8291,8292) OR IID BETWEEN 6600 AND 6639)
 THROW 51000,'Charm82 reserved fixture identities collide.',1;
SET IDENTITY_INSERT dbo.Player ON;
INSERT dbo.Player(UID,PID,[Name],Class,Specialty,[Level],Strength,Health,Intelligence,Wisdom,Dexterity,
 CurHP,CurMP,PUPoint,SUPoint,[Map],X,Y,Z,Face,Hair,Exp,Rage,GRole)
VALUES(9210,8291,'CharmFixture',0,0,2,60,1,1,1,5,149,157,0,0,0,90112,7168,0,0,0,0,0,0),
      (9211,8292,'CharmOther',0,0,2,60,1,1,1,5,77,88,0,5,0,90144,7168,0,0,0,17,9,255);
SET IDENTITY_INSERT dbo.Player OFF;
INSERT dbo.Item(PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale)
VALUES $values;
SELECT * INTO dbo.Charm82BaselinePlayer FROM dbo.Player WHERE PID IN(8291,8292);
SELECT * INTO dbo.Charm82BaselineItem FROM dbo.Item WHERE PID IN(8291,8292);
CREATE TABLE dbo.Charm82ItemAudit(AuditID int IDENTITY PRIMARY KEY,Kind char(1),IID int,OldRow varchar(512),NewRow varchar(512));
CREATE TABLE dbo.Charm82SaveAudit(AuditID int IDENTITY PRIMARY KEY,PID int,OtherFieldsChanged bit);
CREATE TABLE dbo.Charm82LogAudit(AuditID int IDENTITY PRIMARY KEY,MainType int,LogType int,ID1 int,ID2 int,IID int,Val1 int,Val2 int,Val3 int,Val4 int);
COMMIT TRANSACTION;
"@)
    Invoke-SessionFixtureSql $Database @('-Q', @'
CREATE TRIGGER dbo.AuditFixtureCharm82Item ON dbo.Item AFTER INSERT,UPDATE,DELETE AS
BEGIN
 SET NOCOUNT ON;
 INSERT dbo.Charm82ItemAudit(Kind,IID,OldRow,NewRow)
 SELECT CASE WHEN d.IID IS NULL THEN 'I' WHEN i.IID IS NULL THEN 'D' ELSE 'U' END,COALESCE(i.IID,d.IID),
  CASE WHEN d.IID IS NULL THEN NULL ELSE CONCAT(d.PID,'|',d.IID,'|',d.[Index],'|',d.Prefix,'|',d.Info,'|',d.Num,'|',
   d.MaxEnd,'|',d.CurEnd,'|',d.SetGem,'|',d.XAttack,'|',d.XMagic,'|',d.XDefense,'|',d.XHit,'|',d.XDodge,'|',d.Protect,'|',d.Special,'|',d.Scale) END,
  CASE WHEN i.IID IS NULL THEN NULL ELSE CONCAT(i.PID,'|',i.IID,'|',i.[Index],'|',i.Prefix,'|',i.Info,'|',i.Num,'|',
   i.MaxEnd,'|',i.CurEnd,'|',i.SetGem,'|',i.XAttack,'|',i.XMagic,'|',i.XDefense,'|',i.XHit,'|',i.XDodge,'|',i.Protect,'|',i.Special,'|',i.Scale) END
 FROM inserted i FULL OUTER JOIN deleted d ON i.IID=d.IID
 WHERE i.PID IN(8291,8292) OR d.PID IN(8291,8292) OR COALESCE(i.IID,d.IID) BETWEEN 6600 AND 6639;
END;
'@)
    Invoke-SessionFixtureSql $Database @('-Q', @'
CREATE TRIGGER dbo.AuditFixtureCharm82Save ON dbo.Player AFTER UPDATE AS
BEGIN
 SET NOCOUNT ON;
 INSERT dbo.Charm82SaveAudit(PID,OtherFieldsChanged)
 SELECT i.PID,CASE WHEN EXISTS(
  SELECT i.UID,i.PID,i.Admin,i.[Name],i.Class,i.Specialty,i.[Level],i.Contribute,i.Exp,i.GID,i.GRole,
   i.Strength,i.Health,i.Intelligence,i.Wisdom,i.Dexterity,i.CurHP,i.CurMP,i.PUPoint,i.SUPoint,i.Killed,i.[Map],i.X,i.Y,i.Z,i.Face,i.Hair,i.RevivalId,i.Rage
  EXCEPT SELECT d.UID,d.PID,d.Admin,d.[Name],d.Class,d.Specialty,d.[Level],d.Contribute,d.Exp,d.GID,d.GRole,
   d.Strength,d.Health,d.Intelligence,d.Wisdom,d.Dexterity,d.CurHP,d.CurMP,d.PUPoint,d.SUPoint,d.Killed,d.[Map],d.X,d.Y,d.Z,d.Face,d.Hair,d.RevivalId,d.Rage
 ) THEN 1 ELSE 0 END FROM inserted i JOIN deleted d ON i.PID=d.PID WHERE i.PID IN(8291,8292);
END;
'@)

}
function Initialize-SessionCharm82Auth([string]$Database) {
    Invoke-SessionFixtureSql $Database @('-Q', "SET NOCOUNT ON;IF EXISTS(SELECT 1 FROM dbo.Login WHERE UID IN(9210,9211) OR ID='charmacct') THROW 51000,'Charm82 Auth identity collision.',1;INSERT dbo.Login(UID,ID,PWD,Birth,[Type],ExpTime) VALUES(9210,'charmacct',0xFE1FFCB01F79,'19800101',8,0);")
    # Observer-only ordered receipt. Production Log's ten-column schema is unchanged.
    Invoke-SessionFixtureSql $Database @('-Q', @'
CREATE TRIGGER dbo.AuditFixtureCharm82Log ON dbo.Log AFTER INSERT AS
BEGIN
 SET NOCOUNT ON;
 INSERT dbo.Charm82LogAudit(MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4)
 SELECT MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4 FROM inserted
 WHERE MainType<>8 AND (ID1 IN(8291,8292) OR ID2 IN(8291,8292) OR IID BETWEEN 6600 AND 6639);
END;
'@)
}
function Get-SessionCharm82ExpectedState {
    $items=@{};foreach($line in Get-SessionCharm82Baseline){$row=$line.Split('|');$items[[int]$row[1]]=$row}
    $audit=[Collections.Generic.List[object]]::new();$steps=[Collections.Generic.List[object]]::new()
    $columns=@(9,10,12,11,13);$remaining=@(1,0,0,2,0)
    for($slot=0;$slot -lt 5;++$slot){
        $steps.Add(@('U',(6610+$slot),$columns[$slot],1))
        if($remaining[$slot]){$steps.Add(@('U',(6600+$slot),5,$remaining[$slot]))}else{$steps.Add(@('D',(6600+$slot)))}
    }
    $steps.Add(@('U',6615,9,1));$steps.Add(@('U',6615,4,136));$steps.Add(@('D',6600))
    $steps.Add(@('U',6616,4,136));$steps.Add(@('U',6603,5,1));$steps.Add(@('D',6616));$steps.Add(@('D',6603))
    foreach($step in $steps){
        $iid=[int]$step[1];$old=$items[$iid] -join '|';$new=''
        if($step[0] -eq 'D'){$items.Remove($iid)}else{$items[$iid][[int]$step[2]]=[string]$step[3];$new=$items[$iid] -join '|'}
        $audit.Add([pscustomobject]@{Iid=$iid;Ordinal=$audit.Count;Row="$($step[0])|$old|$new"})
    }
    if($audit.Count -ne 17 -or $items.Count -ne 7){throw 'Charm82 authored mutation/row total differs'}
    return @{Items=$items;Audit=$audit}
}
function Write-SessionCharm82Failure([string]$Database,[string]$Directory,[string]$Label) {
    $query=@'
SET NOCOUNT ON;
SELECT 'Player',* FROM dbo.Player WHERE PID IN(8291,8292) ORDER BY PID;
SELECT 'BaselinePlayer',* FROM dbo.Charm82BaselinePlayer ORDER BY PID;
SELECT 'Item',PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale
 FROM dbo.Item WHERE PID IN(8291,8292) OR IID BETWEEN 6600 AND 6639 ORDER BY IID;
SELECT 'ItemMutation',AuditID,IID,Kind,OldRow,NewRow FROM dbo.Charm82ItemAudit ORDER BY AuditID;
SELECT 'Save',AuditID,PID,OtherFieldsChanged FROM dbo.Charm82SaveAudit ORDER BY AuditID;
SELECT 'OrderedLog',AuditID,MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4 FROM dbo.Charm82LogAudit ORDER BY AuditID;
SELECT 'Log',MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4 FROM dbo.Log
 WHERE MainType<>8 AND (ID1 IN(8291,8292) OR ID2 IN(8291,8292) OR IID BETWEEN 6600 AND 6639);
SELECT 'Skill',* FROM dbo.Skill WHERE PID IN(8291,8292);
SELECT 'Quest',* FROM dbo.Quest WHERE PID IN(8291,8292);
SELECT 'Buff',* FROM dbo.BuffRemain WHERE PID IN(8291,8292);
'@
    [IO.File]::WriteAllText((Join-Path $Directory 'charm82-failure-query.sql'),$query,[Text.UTF8Encoding]::new($false))
    try {
        $rows=@(Invoke-SessionFixtureSql $Database @('-Q',$query))
        [IO.File]::WriteAllLines((Join-Path $Directory 'charm82-failure-sql.txt'),[string[]]$rows,[Text.UTF8Encoding]::new($false))
    } catch {
        [IO.File]::WriteAllText((Join-Path $Directory 'charm82-failure-sql-error.txt'),"$Label diagnostic query failed: $_",[Text.UTF8Encoding]::new($false))
    }
}
function Assert-SessionCharm82([string]$Database,[string]$Label,[string]$Directory='') {
    $rows=@(Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SELECT PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale
 FROM dbo.Item WHERE PID IN(8291,8292) OR IID BETWEEN 6600 AND 6639 ORDER BY IID;
SELECT Kind,COALESCE(OldRow,''),COALESCE(NewRow,'') FROM dbo.Charm82ItemAudit ORDER BY IID,AuditID;
SELECT PID,OtherFieldsChanged FROM dbo.Charm82SaveAudit ORDER BY PID,AuditID;
SELECT (SELECT COUNT(*) FROM dbo.Skill WHERE PID IN(8291,8292))+
 (SELECT COUNT(*) FROM dbo.Quest WHERE PID IN(8291,8292))+(SELECT COUNT(*) FROM dbo.BuffRemain WHERE PID IN(8291,8292));
IF EXISTS(SELECT * FROM dbo.Player WHERE PID IN(8291,8292) EXCEPT SELECT * FROM dbo.Charm82BaselinePlayer)
 OR EXISTS(SELECT * FROM dbo.Charm82BaselinePlayer EXCEPT SELECT * FROM dbo.Player WHERE PID IN(8291,8292))
 THROW 51000,'Charm82 full29 player fields differ.',1;
'@))
    if($Directory){
        $global=@(Invoke-SessionFixtureSql $Database @('-Q','SET NOCOUNT ON;SELECT AuditID,IID,Kind,OldRow,NewRow FROM dbo.Charm82ItemAudit ORDER BY AuditID;'))
        [IO.File]::WriteAllLines((Join-Path $Directory ("charm82-global-audit-$Label.txt")),[string[]]$global,[Text.UTF8Encoding]::new($false))
        [IO.File]::WriteAllLines((Join-Path $Directory ("charm82-sql-$Label.txt")),[string[]]$rows,[Text.UTF8Encoding]::new($false))
    }
    $state=Get-SessionCharm82ExpectedState;$expected=[Collections.Generic.List[string]]::new()
    foreach($iid in @($state.Items.Keys|Sort-Object)){$expected.Add($state.Items[$iid] -join '|')}
    $expected.AddRange([string[]]@($state.Audit|Sort-Object Iid,Ordinal|Select-Object -ExpandProperty Row))
    $expected.Add('8291|0');$expected.Add('0')
    if(($rows -join "`n") -cne ($expected -join "`n")){throw "$Label charm82 full17 rows,17 mutations,one save or foreign preservation differ: $($rows -join ', ')"}
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;SET XACT_ABORT ON;BEGIN TRANSACTION;
DELETE dbo.Item WHERE PID IN(8291,8292) OR IID BETWEEN 6600 AND 6639;
INSERT dbo.Item(PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale)
 SELECT PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale FROM dbo.Charm82BaselineItem;
DELETE dbo.Charm82ItemAudit;DELETE dbo.Charm82SaveAudit;COMMIT TRANSACTION;
'@)
    "PASS $Label charm82;17 exact mutations,17 complete audits,one save,full metadata and foreign preservation"
}
function Get-SessionCharm82Logs([int]$Passes,[switch]$Sql) {
    $selectors=@(27,28,9,15,10);$remaining=@(1,0,0,2,0)
    for($pass=0;$pass -lt $Passes;++$pass){
        $lines=[Collections.Generic.List[string]]::new()
        for($slot=0;$slot -lt 5;++$slot){
            $iid=6610+$slot;$source=6600+$slot;$index=60330+$slot;$selector=$selectors[$slot]
            $lines.Add("9|21|8291|0|$iid|$selector|1|0|0")
            if($remaining[$slot]){$lines.Add("4|21|8291|0|$source|$index|-1|0|0")}
            else{$lines.Add("1|21|8291|0|$source|$index|1|50432|0")}
        }
        $lines.Add('9|21|8291|0|6615|27|1|0|0');$lines.Add('9|44|8291|0|6615|64|27|0|0')
        $lines.Add('1|21|8291|0|6600|60330|1|50432|0')
        $lines.Add('9|44|8291|0|6616|64|15|0|0');$lines.Add('4|21|8291|0|6603|60333|-1|0|0')
        # Data3's final metadata DWORD becomes Log.ID2,not a tenth value column.
        $lines.Add('1|21|8291|100663296|6616|60342|1|889088|655360');$lines.Add('1|21|8291|0|6603|60333|1|50432|0')
        if($lines.Count -ne 17){throw 'Charm82 authored audit total differs'}
        foreach($line in $lines){if($Sql){$line}else{'normal LOG_DB('+$line.Replace('|',',')+')'}}
    }
}
function Assert-SessionCharm82Logs([string]$Directory,[int]$Passes) {
    $rows=@(Get-LogContents $Directory|Where-Object{$_ -cmatch '^(normal|error) LOG_DB\('}|Where-Object{
        $parts=$_.Substring($_.IndexOf('(')+1).TrimEnd(')').Split(',')
        if($parts.Count -ne 9){throw 'Malformed charm82 LOG_DB shape'}
        $parts[2] -in @('8291','8292') -or $parts[3] -in @('8291','8292') -or ([long]$parts[4] -ge 6600 -and [long]$parts[4] -le 6639)
    })
    $expected=@(Get-SessionCharm82Logs $Passes)
    if((($rows|Sort-Object) -join "`n") -cne (($expected|Sort-Object) -join "`n")){throw "Charm82 exact nine-field text audits differ: $($rows -join ', ')"}
    'PASS17 exact charm82 target/source text audits per harness'
}
function Assert-SessionCharm82SqlLogs([string]$Database,[int]$Passes) {
    $rows=@(Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;SELECT MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4 FROM dbo.Log
 WHERE MainType<>8 AND (ID1 IN(8291,8292) OR ID2 IN(8291,8292) OR IID BETWEEN 6600 AND 6639);
'@))
    $expected=@(Get-SessionCharm82Logs $Passes -Sql)
    if((($rows|Sort-Object) -join "`n") -cne (($expected|Sort-Object) -join "`n")){throw "Charm82 exact nine-field SQL audits differ: $($rows -join ', ')"}
    $ordered=@(Invoke-SessionFixtureSql $Database @('-Q','SET NOCOUNT ON;SELECT MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4 FROM dbo.Charm82LogAudit ORDER BY IID,AuditID;'))
    $indexed=[Collections.Generic.List[object]]::new()
    for($n=0;$n -lt $expected.Count;++$n){$indexed.Add([pscustomobject]@{Iid=[long]$expected[$n].Split('|')[4];Ordinal=$n;Row=$expected[$n]})}
    $expectedOrdered=@($indexed|Sort-Object Iid,Ordinal|Select-Object -ExpandProperty Row)
    if(($ordered -join "`n") -cne ($expectedOrdered -join "`n")){throw 'Charm82 same-IID9/21 then9/44 or complete audit sequence differs'}
    'PASS all nine fields and per-IID ordering of17 charm82 SQL audits per harness'
}
