# Authored positive inputs are bound to the matching Original protection99 profiles.
# SQL execution is supplied by Invoke-DataSessionTests; importing this file starts nothing.
function Get-SessionProtection99Baseline {
    '8271|6430|60300|0|136|4|0|0|197|0|0|0|0|0|0|0|0'
    '8271|6431|60301|0|136|1|13|12|145|1|2|3|4|1|0|7|8'
    '8271|6432|60308|0|136|1|13|12|145|1|2|3|4|1|1|7|8'
    '8271|6433|60302|0|136|1|13|12|145|1|2|3|4|1|0|7|8'
    '8271|6434|60309|0|136|1|13|12|145|1|2|3|4|1|1|7|8'
    '8271|6449|60303|0|136|2|0|0|197|0|0|0|0|0|0|0|0'
    '8272|6469|60301|0|136|1|13|12|145|1|2|3|4|1|1|7|8'
}

function Initialize-SessionProtection99([string]$Database) {
    $values = @(Get-SessionProtection99Baseline | ForEach-Object { '(' + $_.Replace('|', ',') + ')' }) -join ",`n"
    Invoke-SessionFixtureSql $Database @('-Q', @"
SET NOCOUNT ON;SET XACT_ABORT ON;BEGIN TRANSACTION;
SET IDENTITY_INSERT dbo.Player ON;
INSERT dbo.Player(UID,PID,[Name],Class,Specialty,[Level],Strength,Health,Intelligence,Wisdom,Dexterity,
 CurHP,CurMP,PUPoint,SUPoint,[Map],X,Y,Z,Face,Hair,Exp,Rage,GRole)
VALUES(9190,8271,'ProtectFixture',0,0,2,60,1,1,1,5,149,157,0,0,0,81920,7168,0,0,0,0,0,0),
      (9191,8272,'ProtectOther',0,0,2,60,1,1,1,5,77,88,0,5,0,81952,7168,0,0,0,17,9,255);
SET IDENTITY_INSERT dbo.Player OFF;
INSERT dbo.Item(PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale)
VALUES $values;
SELECT * INTO dbo.Protection99BaselinePlayer FROM dbo.Player WHERE PID IN(8271,8272);
SELECT * INTO dbo.Protection99BaselineItem FROM dbo.Item WHERE PID IN(8271,8272);
CREATE TABLE dbo.Protection99ItemAudit(AuditID int IDENTITY PRIMARY KEY,Kind char(1),IID int,OldRow varchar(512),NewRow varchar(512));
CREATE TABLE dbo.Protection99SaveAudit(AuditID int IDENTITY PRIMARY KEY,PID int,OtherFieldsChanged bit);
COMMIT TRANSACTION;
"@)
    Invoke-SessionFixtureSql $Database @('-Q', @'
CREATE TRIGGER dbo.AuditFixtureProtection99Item ON dbo.Item AFTER INSERT,UPDATE,DELETE AS
BEGIN
 SET NOCOUNT ON;
 INSERT dbo.Protection99ItemAudit(Kind,IID,OldRow,NewRow)
 SELECT CASE WHEN d.IID IS NULL THEN 'I' WHEN i.IID IS NULL THEN 'D' ELSE 'U' END,COALESCE(i.IID,d.IID),
  CASE WHEN d.IID IS NULL THEN NULL ELSE CONCAT(d.PID,'|',d.IID,'|',d.[Index],'|',d.Prefix,'|',d.Info,'|',d.Num,'|',
   d.MaxEnd,'|',d.CurEnd,'|',d.SetGem,'|',d.XAttack,'|',d.XMagic,'|',d.XDefense,'|',d.XHit,'|',d.XDodge,'|',d.Protect,'|',d.Special,'|',d.Scale) END,
  CASE WHEN i.IID IS NULL THEN NULL ELSE CONCAT(i.PID,'|',i.IID,'|',i.[Index],'|',i.Prefix,'|',i.Info,'|',i.Num,'|',
   i.MaxEnd,'|',i.CurEnd,'|',i.SetGem,'|',i.XAttack,'|',i.XMagic,'|',i.XDefense,'|',i.XHit,'|',i.XDodge,'|',i.Protect,'|',i.Special,'|',i.Scale) END
 FROM inserted i FULL OUTER JOIN deleted d ON i.IID=d.IID
 WHERE i.PID IN(8271,8272) OR d.PID IN(8271,8272) OR COALESCE(i.IID,d.IID) BETWEEN 6430 AND 6469;
END;
'@)
    Invoke-SessionFixtureSql $Database @('-Q', @'
CREATE TRIGGER dbo.AuditFixtureProtection99Save ON dbo.Player AFTER UPDATE AS
BEGIN
 SET NOCOUNT ON;
 INSERT dbo.Protection99SaveAudit(PID,OtherFieldsChanged)
 SELECT i.PID,CASE WHEN EXISTS(
  SELECT i.UID,i.PID,i.Admin,i.[Name],i.Class,i.Specialty,i.[Level],i.Contribute,i.Exp,i.GID,i.GRole,
   i.Strength,i.Health,i.Intelligence,i.Wisdom,i.Dexterity,i.CurHP,i.CurMP,i.PUPoint,i.SUPoint,i.Killed,i.[Map],i.X,i.Y,i.Z,i.Face,i.Hair,i.RevivalId,i.Rage
  EXCEPT SELECT d.UID,d.PID,d.Admin,d.[Name],d.Class,d.Specialty,d.[Level],d.Contribute,d.Exp,d.GID,d.GRole,
   d.Strength,d.Health,d.Intelligence,d.Wisdom,d.Dexterity,d.CurHP,d.CurMP,d.PUPoint,d.SUPoint,d.Killed,d.[Map],d.X,d.Y,d.Z,d.Face,d.Hair,d.RevivalId,d.Rage
 ) THEN 1 ELSE 0 END FROM inserted i JOIN deleted d ON i.PID=d.PID WHERE i.PID IN(8271,8272);
END;
'@)
}

function Initialize-SessionProtection99Auth([string]$Database) {
    Invoke-SessionFixtureSql $Database @('-Q', "SET NOCOUNT ON;INSERT dbo.Login(UID,ID,PWD,Birth,[Type],ExpTime) VALUES(9190,'protectacct',0xFE1FFCB01F79,'19800101',8,0);")
}

function Get-SessionProtection99ExpectedState {
    $items = @{}
    foreach ($line in Get-SessionProtection99Baseline) { $row = $line.Split('|'); $items[[int]$row[1]] = $row }
    $audit = [Collections.Generic.List[object]]::new()
    $steps = [Collections.Generic.List[object]]::new()
    for ($slot = 0; $slot -lt 4; ++$slot) {
        $iid = 6431 + $slot
        # Data21 performs two statements on its one IID queue, not one combined update.
        $steps.Add(@('U', $iid, 4, 200))
        $steps.Add(@('U', $iid, 14, ([int]$items[$iid][14] + 1)))
        if ($slot -eq 3) { $steps.Add(@('D', 6430)) } else { $steps.Add(@('U', 6430, 5, (3 - $slot))) }
    }
    foreach ($step in $steps) {
        $iid = [int]$step[1]; $old = $items[$iid] -join '|'; $new = ''
        if ($step[0] -eq 'D') { $items.Remove($iid) }
        else { $items[$iid][[int]$step[2]] = [string]$step[3]; $new = $items[$iid] -join '|' }
        $audit.Add([pscustomobject]@{Iid=$iid; Ordinal=$audit.Count; Row="$($step[0])|$old|$new"})
    }
    return @{Items=$items; Audit=$audit}
}

function Assert-SessionProtection99([string]$Database, [string]$Label, [string]$Directory='') {
    $rows = @(Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SELECT PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale
 FROM dbo.Item WHERE PID IN(8271,8272) OR IID BETWEEN 6430 AND 6469 ORDER BY IID;
SELECT Kind,COALESCE(OldRow,''),COALESCE(NewRow,'') FROM dbo.Protection99ItemAudit ORDER BY IID,AuditID;
SELECT PID,OtherFieldsChanged FROM dbo.Protection99SaveAudit ORDER BY PID,AuditID;
SELECT (SELECT COUNT(*) FROM dbo.Skill WHERE PID IN(8271,8272))+
 (SELECT COUNT(*) FROM dbo.Quest WHERE PID IN(8271,8272))+(SELECT COUNT(*) FROM dbo.BuffRemain WHERE PID IN(8271,8272));
IF EXISTS(SELECT * FROM dbo.Player WHERE PID IN(8271,8272) EXCEPT SELECT * FROM dbo.Protection99BaselinePlayer)
 OR EXISTS(SELECT * FROM dbo.Protection99BaselinePlayer EXCEPT SELECT * FROM dbo.Player WHERE PID IN(8271,8272))
 THROW 51000,'Protection99 full29 player fields differ.',1;
'@))
    if ($Directory) {
        $global = @(Invoke-SessionFixtureSql $Database @('-Q', 'SET NOCOUNT ON;SELECT AuditID,IID,Kind,OldRow,NewRow FROM dbo.Protection99ItemAudit ORDER BY AuditID;'))
        [IO.File]::WriteAllLines((Join-Path $Directory ("protection99-global-audit-$Label.txt")), [string[]]$global, [Text.UTF8Encoding]::new($false))
        [IO.File]::WriteAllLines((Join-Path $Directory ("protection99-sql-$Label.txt")), [string[]]$rows, [Text.UTF8Encoding]::new($false))
    }
    $state = Get-SessionProtection99ExpectedState
    $expected = [Collections.Generic.List[string]]::new()
    foreach ($iid in @($state.Items.Keys | Sort-Object)) { $expected.Add($state.Items[$iid] -join '|') }
    $expected.AddRange([string[]]@($state.Audit | Sort-Object Iid,Ordinal | Select-Object -ExpandProperty Row))
    $expected.Add('8271|0'); $expected.Add('0')
    if (($rows -join "`n") -cne ($expected -join "`n")) { throw "$Label protection full17 rows,12 mutations,one save or foreign preservation differ: $($rows -join ', ')" }
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;SET XACT_ABORT ON;BEGIN TRANSACTION;
DELETE dbo.Item WHERE PID IN(8271,8272) OR IID BETWEEN 6430 AND 6469;
INSERT dbo.Item(PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale)
 SELECT PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale FROM dbo.Protection99BaselineItem;
DELETE dbo.Protection99ItemAudit;DELETE dbo.Protection99SaveAudit;COMMIT TRANSACTION;
'@)
    "PASS $Label protection99;12 exact mutations,eight complete audits,one save,full metadata and foreign preservation"
}

function Get-SessionProtection99Logs([int]$Passes, [switch]$Sql) {
    $baseline = @{}
    foreach ($line in Get-SessionProtection99Baseline) { $row = $line.Split('|'); $baseline[[int]$row[1]] = $row }
    for ($pass = 0; $pass -lt $Passes; ++$pass) {
        for ($slot = 0; $slot -lt 4; ++$slot) {
            $iid = 6431 + $slot; $index = $baseline[$iid][2]
            $packedA = if ($slot -lt 2) { 889089 } else { 889088 }
            $packedB = if ($slot -lt 2) { 33555456 } else { 196609 }
            $lines = @("9|44|8271|1|$iid|64|$index|$packedA|$packedB")
            $lines += if ($slot -eq 3) { '1|21|8271|0|6430|60300|1|50432|0' } else { '4|21|8271|0|6430|60300|-1|0|0' }
            foreach ($line in $lines) { if ($Sql) { $line } else { 'normal LOG_DB(' + $line.Replace('|', ',') + ')' } }
        }
    }
}

function Assert-SessionProtection99Logs([string]$Directory, [int]$Passes) {
    $rows = @(Get-LogContents $Directory | Where-Object { $_ -cmatch '^(normal|error) LOG_DB\(' } | Where-Object {
        $parts = $_.Substring($_.IndexOf('(') + 1).TrimEnd(')').Split(',')
        if ($parts.Count -ne 9) { throw 'Malformed protection99 LOG_DB shape' }
        $parts[2] -in @('8271','8272') -or $parts[3] -in @('8271','8272') -or ([long]$parts[4] -ge 6430 -and [long]$parts[4] -le 6469)
    })
    $expected = @(Get-SessionProtection99Logs $Passes)
    if ((($rows | Sort-Object) -join "`n") -cne (($expected | Sort-Object) -join "`n")) { throw "Protection99 exact nine-field text audits differ: $($rows -join ', ')" }
    'PASS eight exact protection99 target/source text audits per harness'
}

function Assert-SessionProtection99SqlLogs([string]$Database, [int]$Passes) {
    $rows = @(Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;SELECT MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4 FROM dbo.Log
WHERE MainType<>8 AND (ID1 IN(8271,8272) OR ID2 IN(8271,8272) OR IID BETWEEN 6430 AND 6469);
'@))
    $expected = @(Get-SessionProtection99Logs $Passes -Sql)
    if ((($rows | Sort-Object) -join "`n") -cne (($expected | Sort-Object) -join "`n")) { throw "Protection99 exact nine-field SQL audits differ: $($rows -join ', ')" }
    'PASS all nine fields of eight protection99 target/source SQL audits per harness'
}
