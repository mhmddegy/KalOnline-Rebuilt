# Authored gear-prefix inputs backed by four Original process profiles.
# Importing defines functions only; no SQL or process operation is automatic.
# Armor wire Special/Scale are zero while all17 SQL fields remain unchanged.
function Get-SessionGearPrefixBaseline {
    '8381|900200|60480|7|136|1|13|12|145|1|2|3|4|1|6|7|8'
    '8381|900201|60481|7|136|1|13|12|145|1|2|3|4|1|6|7|8'
    '8383|900239|60480|7|200|1|13|12|222|1|2|3|4|1|6|7|8'
}

function Initialize-SessionGearPrefixes([string]$Database) {
    $values=@(Get-SessionGearPrefixBaseline|ForEach-Object{'('+ $_.Replace('|',',')+')'}) -join ",`n"
    Invoke-SessionFixtureSql $Database @('-Q', @"
SET NOCOUNT ON;SET XACT_ABORT ON;BEGIN TRANSACTION;
IF EXISTS(SELECT 1 FROM dbo.Player WHERE PID IN(8381,8382,8383) OR UID IN(9300,9301,9302))
 OR EXISTS(SELECT 1 FROM dbo.Item WHERE PID IN(8381,8382,8383) OR IID BETWEEN 900200 AND 900239)
 THROW 51000,'GearPrefix reserved fixture identities collide.',1;
SET IDENTITY_INSERT dbo.Player ON;
INSERT dbo.Player(UID,PID,[Name],Class,Specialty,[Level],Strength,Health,Intelligence,Wisdom,Dexterity,
 CurHP,CurMP,PUPoint,SUPoint,[Map],X,Y,Z,Face,Hair,Exp,Rage,GRole)
VALUES(9300,8381,'GearPfxFixture',0,0,2,60,1,1,1,5,149,157,0,0,0,106496,7168,0,0,0,0,0,0),
      (9301,8382,'GearPfxOther',0,0,2,60,1,1,1,5,149,157,0,0,0,106528,7168,0,0,0,0,0,0),
      (9302,8383,'GearPfxForeign',0,0,2,60,1,1,1,5,77,88,0,5,0,106560,7168,0,0,0,17,9,255);
SET IDENTITY_INSERT dbo.Player OFF;
INSERT dbo.Item(PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale)
VALUES $values;
SELECT * INTO dbo.GearPrefixBaselinePlayer FROM dbo.Player WHERE PID IN(8381,8382,8383);
SELECT * INTO dbo.GearPrefixBaselineItem FROM dbo.Item WHERE PID IN(8381,8382,8383);
CREATE TABLE dbo.GearPrefixItemAudit(AuditID int IDENTITY PRIMARY KEY,Kind char(1),IID int,OldRow varchar(512),NewRow varchar(512));
CREATE TABLE dbo.GearPrefixSaveAudit(AuditID int IDENTITY PRIMARY KEY,PID int,OtherFieldsChanged bit);
CREATE TABLE dbo.GearPrefixLogAudit(AuditID int IDENTITY PRIMARY KEY,MainType int,LogType int,ID1 int,ID2 int,IID int,Val1 int,Val2 int,Val3 int,Val4 int);
COMMIT TRANSACTION;
"@)
    Invoke-SessionFixtureSql $Database @('-Q', @'
CREATE TRIGGER dbo.AuditFixtureGearPrefixItem ON dbo.Item AFTER INSERT,UPDATE,DELETE AS
BEGIN
 SET NOCOUNT ON;
 INSERT dbo.GearPrefixItemAudit(Kind,IID,OldRow,NewRow)
 SELECT CASE WHEN d.IID IS NULL THEN 'I' WHEN i.IID IS NULL THEN 'D' ELSE 'U' END,COALESCE(i.IID,d.IID),
  CASE WHEN d.IID IS NULL THEN NULL ELSE CONCAT(d.PID,'|',d.IID,'|',d.[Index],'|',d.Prefix,'|',d.Info,'|',d.Num,'|',
   d.MaxEnd,'|',d.CurEnd,'|',d.SetGem,'|',d.XAttack,'|',d.XMagic,'|',d.XDefense,'|',d.XHit,'|',d.XDodge,'|',d.Protect,'|',d.Special,'|',d.Scale) END,
  CASE WHEN i.IID IS NULL THEN NULL ELSE CONCAT(i.PID,'|',i.IID,'|',i.[Index],'|',i.Prefix,'|',i.Info,'|',i.Num,'|',
   i.MaxEnd,'|',i.CurEnd,'|',i.SetGem,'|',i.XAttack,'|',i.XMagic,'|',i.XDefense,'|',i.XHit,'|',i.XDodge,'|',i.Protect,'|',i.Special,'|',i.Scale) END
 FROM inserted i FULL OUTER JOIN deleted d ON i.IID=d.IID
 WHERE i.PID IN(8381,8382,8383) OR d.PID IN(8381,8382,8383) OR COALESCE(i.IID,d.IID) BETWEEN 900200 AND 900239;
END;
'@)
    Invoke-SessionFixtureSql $Database @('-Q', @'
CREATE TRIGGER dbo.AuditFixtureGearPrefixSave ON dbo.Player AFTER UPDATE AS
BEGIN
 SET NOCOUNT ON;
 INSERT dbo.GearPrefixSaveAudit(PID,OtherFieldsChanged)
 SELECT i.PID,CASE WHEN EXISTS(
  SELECT i.UID,i.PID,i.Admin,i.[Name],i.Class,i.Specialty,i.[Level],i.Contribute,i.Exp,i.GID,i.GRole,
   i.Strength,i.Health,i.Intelligence,i.Wisdom,i.Dexterity,i.CurHP,i.CurMP,i.PUPoint,i.SUPoint,i.Killed,i.[Map],i.X,i.Y,i.Z,i.Face,i.Hair,i.RevivalId,i.Rage
  EXCEPT SELECT d.UID,d.PID,d.Admin,d.[Name],d.Class,d.Specialty,d.[Level],d.Contribute,d.Exp,d.GID,d.GRole,
   d.Strength,d.Health,d.Intelligence,d.Wisdom,d.Dexterity,d.CurHP,d.CurMP,d.PUPoint,d.SUPoint,d.Killed,d.[Map],d.X,d.Y,d.Z,d.Face,d.Hair,d.RevivalId,d.Rage
 ) THEN 1 ELSE 0 END FROM inserted i JOIN deleted d ON i.PID=d.PID WHERE i.PID IN(8381,8382,8383);
END;
'@)

}
function Initialize-SessionGearPrefixAuth([string]$Database) {
    Invoke-SessionFixtureSql $Database @('-Q', "SET NOCOUNT ON;IF EXISTS(SELECT 1 FROM dbo.Login WHERE UID IN(9300,9301,9302) OR ID IN('gearpfxacct','gearpfxpeer')) THROW 51000,'GearPrefix Auth identity collision.',1;INSERT dbo.Login(UID,ID,PWD,Birth,[Type],ExpTime) VALUES(9300,'gearpfxacct',0xFE1FFCB01F79,'19800101',8,0),(9301,'gearpfxpeer',0xFE1FFCB01F79,'19800101',8,0);")
    # Observer-only ordered receipt. Production Log's ten-column schema is unchanged.
    Invoke-SessionFixtureSql $Database @('-Q', @'
CREATE TRIGGER dbo.AuditFixtureGearPrefixLog ON dbo.Log AFTER INSERT AS
BEGIN
 SET NOCOUNT ON;
 INSERT dbo.GearPrefixLogAudit(MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4)
 SELECT MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4 FROM inserted
 WHERE MainType<>8 AND (ID1 IN(8381,8382,8383) OR ID2 IN(8381,8382,8383) OR IID BETWEEN 900200 AND 900239);
END;
'@)
}
function Get-SessionGearPrefixExpectedState {
    $items=@{};foreach($line in Get-SessionGearPrefixBaseline){$row=$line.Split('|');$items[[int]$row[1]]=$row}
    $audit=[Collections.Generic.List[object]]::new()
    for($n=0;$n -lt 8;++$n){
        $iid=if($n -lt 4){900200}else{900201}
        $old=$items[$iid] -join '|'
        $items[$iid][4]=if($n%2 -eq 0){'137'}else{'136'}
        $new=$items[$iid] -join '|'
        $audit.Add([pscustomobject]@{Iid=$iid;Ordinal=$n;Row="U|$old|$new"})
    }
    if($audit.Count -ne 8 -or $items.Count -ne 3){throw 'Gear prefix authored mutation/row total differs'}
    return @{Items=$items;Audit=$audit}
}

function Write-SessionGearPrefixFailure([string]$Database,[string]$Directory,[string]$Label) {
    $query=@'
SET NOCOUNT ON;
SELECT 'Player',* FROM dbo.Player WHERE PID IN(8381,8382,8383) ORDER BY PID;
SELECT 'BaselinePlayer',* FROM dbo.GearPrefixBaselinePlayer ORDER BY PID;
SELECT 'Item',PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale
 FROM dbo.Item WHERE PID IN(8381,8382,8383) OR IID BETWEEN 900200 AND 900239 ORDER BY IID;
SELECT 'ItemMutation',AuditID,IID,Kind,OldRow,NewRow FROM dbo.GearPrefixItemAudit ORDER BY AuditID;
SELECT 'Save',AuditID,PID,OtherFieldsChanged FROM dbo.GearPrefixSaveAudit ORDER BY AuditID;
SELECT 'OrderedLog',AuditID,MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4 FROM dbo.GearPrefixLogAudit ORDER BY AuditID;
SELECT 'Log',MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4 FROM dbo.Log
 WHERE MainType<>8 AND (ID1 IN(8381,8382,8383) OR ID2 IN(8381,8382,8383) OR IID BETWEEN 900200 AND 900239);
SELECT 'Skill',* FROM dbo.Skill WHERE PID IN(8381,8382,8383);
SELECT 'Quest',* FROM dbo.Quest WHERE PID IN(8381,8382,8383);
SELECT 'Buff',* FROM dbo.BuffRemain WHERE PID IN(8381,8382,8383);
'@
    [IO.File]::WriteAllText((Join-Path $Directory 'gear-prefix-failure-query.sql'),$query,[Text.UTF8Encoding]::new($false))
    try {
        $rows=@(Invoke-SessionFixtureSql $Database @('-Q',$query))
        [IO.File]::WriteAllLines((Join-Path $Directory 'gear-prefix-failure-sql.txt'),[string[]]$rows,[Text.UTF8Encoding]::new($false))
    } catch {
        [IO.File]::WriteAllText((Join-Path $Directory 'gear-prefix-failure-sql-error.txt'),"$Label diagnostic query failed: $_",[Text.UTF8Encoding]::new($false))
    }
}
function Assert-SessionGearPrefixes([string]$Database,[string]$Label,[string]$Directory='') {
    $rows=@(Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SELECT PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale
 FROM dbo.Item WHERE PID IN(8381,8382,8383) OR IID BETWEEN 900200 AND 900239 ORDER BY IID;
SELECT Kind,COALESCE(OldRow,''),COALESCE(NewRow,'') FROM dbo.GearPrefixItemAudit ORDER BY IID,AuditID;
SELECT PID,OtherFieldsChanged FROM dbo.GearPrefixSaveAudit ORDER BY PID,AuditID;
SELECT (SELECT COUNT(*) FROM dbo.Skill WHERE PID IN(8381,8382,8383))+
 (SELECT COUNT(*) FROM dbo.Quest WHERE PID IN(8381,8382,8383))+(SELECT COUNT(*) FROM dbo.BuffRemain WHERE PID IN(8381,8382,8383));
IF EXISTS(SELECT * FROM dbo.Player WHERE PID IN(8381,8382,8383) EXCEPT SELECT * FROM dbo.GearPrefixBaselinePlayer)
 OR EXISTS(SELECT * FROM dbo.GearPrefixBaselinePlayer EXCEPT SELECT * FROM dbo.Player WHERE PID IN(8381,8382,8383))
 THROW 51000,'GearPrefix full29 player fields differ.',1;
'@))
    if($Directory){
        $global=@(Invoke-SessionFixtureSql $Database @('-Q','SET NOCOUNT ON;SELECT AuditID,IID,Kind,OldRow,NewRow FROM dbo.GearPrefixItemAudit ORDER BY AuditID;'))
        [IO.File]::WriteAllLines((Join-Path $Directory ("gear-prefix-global-audit-$Label.txt")),[string[]]$global,[Text.UTF8Encoding]::new($false))
        [IO.File]::WriteAllLines((Join-Path $Directory ("gear-prefix-sql-$Label.txt")),[string[]]$rows,[Text.UTF8Encoding]::new($false))
    }
    $state=Get-SessionGearPrefixExpectedState
    # Data owns independent IID queues; preserve global receipt above, assert full per-IID order below.
    $expected=[Collections.Generic.List[string]]::new()
    foreach($iid in @($state.Items.Keys|Sort-Object)){$expected.Add($state.Items[$iid] -join '|')}
    $expected.AddRange([string[]]@($state.Audit|Sort-Object Iid,Ordinal|Select-Object -ExpandProperty Row))
    $expected.Add('8381|0');$expected.Add('8382|0');$expected.Add('0')
    if(($rows -join "`n") -cne ($expected -join "`n")){throw "$Label gear-prefix full17 rows,8 mutations,two saves or foreign preservation differ: $($rows -join ', ')"}
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;SET XACT_ABORT ON;BEGIN TRANSACTION;
DELETE dbo.Item WHERE PID IN(8381,8382,8383) OR IID BETWEEN 900200 AND 900239;
INSERT dbo.Item(PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale)
 SELECT PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale FROM dbo.GearPrefixBaselineItem;
DELETE dbo.GearPrefixItemAudit;DELETE dbo.GearPrefixSaveAudit;COMMIT TRANSACTION;
'@)
    "PASS $Label gear-prefix;8 exact Info mutations,zero item logs,two saves,full metadata and foreign preservation"
}
function Assert-SessionGearPrefixLogs([string]$Directory,[int]$Passes) {
    if($Passes -lt 0){throw 'Invalid gear prefix pass count'}
    $rows=@(Get-LogContents $Directory|Where-Object{$_ -cmatch '^(normal|error) LOG_DB\('}|Where-Object{
        $parts=$_.Substring($_.IndexOf('(')+1).TrimEnd(')').Split(',')
        if($parts.Count -ne 9){throw 'Malformed gear prefix LOG_DB shape'}
        $parts[0] -ne '8' -and ($parts[2] -in @('8381','8382','8383') -or $parts[3] -in @('8381','8382','8383') -or
            ([long]$parts[4] -ge 900200 -and [long]$parts[4] -le 900239))
    })
    if($rows.Count){throw "Unexpected gear prefix item text audits: $($rows -join ', ')"}
    'PASS no unexpected gear prefix item text audits'
}
function Assert-SessionGearPrefixSqlLogs([string]$Database,[int]$Passes) {
    if($Passes -lt 0){throw 'Invalid gear prefix pass count'}
    $rows=@(Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SELECT MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4 FROM dbo.Log
 WHERE MainType<>8 AND (ID1 IN(8381,8382,8383) OR ID2 IN(8381,8382,8383) OR IID BETWEEN 900200 AND 900239);
SELECT MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4 FROM dbo.GearPrefixLogAudit ORDER BY AuditID;
'@))
    if($rows.Count){throw "Unexpected gear prefix item SQL audits: $($rows -join ', ')"}
    'PASS no unexpected gear prefix item SQL audits'
}
