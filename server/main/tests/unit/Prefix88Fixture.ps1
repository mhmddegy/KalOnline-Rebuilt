# Authored Main prefix88 inputs; deterministic REBUILT Data audit contract.
# Matching F5 short-clear reason is unresolved. Importing this file starts nothing.
function Get-SessionPrefix88Baseline {
    '8311|7200|60370|0|136|1|0|0|197|0|0|0|0|0|0|0|0'
    '8311|7201|60371|0|136|1|0|0|197|0|0|0|0|0|0|0|0'
    '8311|7202|60376|0|136|1|0|0|197|0|0|0|0|0|0|0|0'
    '8311|7203|60376|0|136|1|0|0|197|0|0|0|0|0|0|0|0'
    '8311|7204|60376|0|136|1|0|0|197|0|0|0|0|0|0|0|0'
    '8311|7205|60378|0|136|2|0|0|197|0|0|0|0|0|0|0|0'
    '8311|7206|60379|0|136|2|0|0|197|0|0|0|0|0|0|0|0'
    '8311|7210|60380|0|136|1|13|12|145|0|0|0|0|0|6|7|8'
    '8311|7211|60381|0|200|1|13|12|145|0|0|0|0|0|6|7|8'
    '8311|7212|60380|7|200|1|13|12|145|0|0|0|0|0|6|7|8'
    '8311|7213|60380|7|136|1|13|12|145|0|0|0|0|0|6|7|8'
    '8311|7214|60380|7|136|1|13|5|145|0|0|0|0|0|6|7|8'
    '8311|7215|60380|0|136|1|13|12|145|0|0|0|0|0|6|7|8'
    '8311|7216|60381|0|136|1|13|12|145|0|0|0|0|0|6|7|8'
    '8312|7239|60380|7|136|1|13|12|145|1|2|3|4|1|6|7|8'
}

function Initialize-SessionPrefix88([string]$Database) {
    $values=@(Get-SessionPrefix88Baseline|ForEach-Object{'('+ $_.Replace('|',',')+')'}) -join ",`n"
    Invoke-SessionFixtureSql $Database @('-Q', @"
SET NOCOUNT ON;SET XACT_ABORT ON;BEGIN TRANSACTION;
IF EXISTS(SELECT 1 FROM dbo.Player WHERE PID IN(8311,8312) OR UID IN(9230,9231))
 OR EXISTS(SELECT 1 FROM dbo.Item WHERE PID IN(8311,8312) OR IID BETWEEN 7200 AND 7239)
 THROW 51000,'Prefix88 reserved fixture identities collide.',1;
SET IDENTITY_INSERT dbo.Player ON;
INSERT dbo.Player(UID,PID,[Name],Class,Specialty,[Level],Strength,Health,Intelligence,Wisdom,Dexterity,
 CurHP,CurMP,PUPoint,SUPoint,[Map],X,Y,Z,Face,Hair,Exp,Rage,GRole)
VALUES(9230,8311,'PrefixFixture',0,0,2,60,1,1,1,5,149,157,0,0,0,98304,7168,0,0,0,0,0,0),
      (9231,8312,'PrefixOther',0,0,2,60,1,1,1,5,77,88,0,5,0,98336,7168,0,0,0,17,9,255);
SET IDENTITY_INSERT dbo.Player OFF;
INSERT dbo.Item(PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale)
VALUES $values;
SELECT * INTO dbo.Prefix88BaselinePlayer FROM dbo.Player WHERE PID IN(8311,8312);
SELECT * INTO dbo.Prefix88BaselineItem FROM dbo.Item WHERE PID IN(8311,8312);
CREATE TABLE dbo.Prefix88ItemAudit(AuditID int IDENTITY PRIMARY KEY,Kind char(1),IID int,OldRow varchar(512),NewRow varchar(512));
CREATE TABLE dbo.Prefix88SaveAudit(AuditID int IDENTITY PRIMARY KEY,PID int,OtherFieldsChanged bit);
CREATE TABLE dbo.Prefix88LogAudit(AuditID int IDENTITY PRIMARY KEY,MainType int,LogType int,ID1 int,ID2 int,IID int,Val1 int,Val2 int,Val3 int,Val4 int);
COMMIT TRANSACTION;
"@)
    Invoke-SessionFixtureSql $Database @('-Q', @'
CREATE TRIGGER dbo.AuditFixturePrefix88Item ON dbo.Item AFTER INSERT,UPDATE,DELETE AS
BEGIN
 SET NOCOUNT ON;
 INSERT dbo.Prefix88ItemAudit(Kind,IID,OldRow,NewRow)
 SELECT CASE WHEN d.IID IS NULL THEN 'I' WHEN i.IID IS NULL THEN 'D' ELSE 'U' END,COALESCE(i.IID,d.IID),
  CASE WHEN d.IID IS NULL THEN NULL ELSE CONCAT(d.PID,'|',d.IID,'|',d.[Index],'|',d.Prefix,'|',d.Info,'|',d.Num,'|',
   d.MaxEnd,'|',d.CurEnd,'|',d.SetGem,'|',d.XAttack,'|',d.XMagic,'|',d.XDefense,'|',d.XHit,'|',d.XDodge,'|',d.Protect,'|',d.Special,'|',d.Scale) END,
  CASE WHEN i.IID IS NULL THEN NULL ELSE CONCAT(i.PID,'|',i.IID,'|',i.[Index],'|',i.Prefix,'|',i.Info,'|',i.Num,'|',
   i.MaxEnd,'|',i.CurEnd,'|',i.SetGem,'|',i.XAttack,'|',i.XMagic,'|',i.XDefense,'|',i.XHit,'|',i.XDodge,'|',i.Protect,'|',i.Special,'|',i.Scale) END
 FROM inserted i FULL OUTER JOIN deleted d ON i.IID=d.IID
 WHERE i.PID IN(8311,8312) OR d.PID IN(8311,8312) OR COALESCE(i.IID,d.IID) BETWEEN 7200 AND 7239;
END;
'@)
    Invoke-SessionFixtureSql $Database @('-Q', @'
CREATE TRIGGER dbo.AuditFixturePrefix88Save ON dbo.Player AFTER UPDATE AS
BEGIN
 SET NOCOUNT ON;
 INSERT dbo.Prefix88SaveAudit(PID,OtherFieldsChanged)
 SELECT i.PID,CASE WHEN EXISTS(
  SELECT i.UID,i.PID,i.Admin,i.[Name],i.Class,i.Specialty,i.[Level],i.Contribute,i.Exp,i.GID,i.GRole,
   i.Strength,i.Health,i.Intelligence,i.Wisdom,i.Dexterity,i.CurHP,i.CurMP,i.PUPoint,i.SUPoint,i.Killed,i.[Map],i.X,i.Y,i.Z,i.Face,i.Hair,i.RevivalId,i.Rage
  EXCEPT SELECT d.UID,d.PID,d.Admin,d.[Name],d.Class,d.Specialty,d.[Level],d.Contribute,d.Exp,d.GID,d.GRole,
   d.Strength,d.Health,d.Intelligence,d.Wisdom,d.Dexterity,d.CurHP,d.CurMP,d.PUPoint,d.SUPoint,d.Killed,d.[Map],d.X,d.Y,d.Z,d.Face,d.Hair,d.RevivalId,d.Rage
 ) THEN 1 ELSE 0 END FROM inserted i JOIN deleted d ON i.PID=d.PID WHERE i.PID IN(8311,8312);
END;
'@)

}
function Initialize-SessionPrefix88Auth([string]$Database) {
    Invoke-SessionFixtureSql $Database @('-Q', "SET NOCOUNT ON;IF EXISTS(SELECT 1 FROM dbo.Login WHERE UID IN(9230,9231) OR ID='prefixacct') THROW 51000,'Prefix88 Auth identity collision.',1;INSERT dbo.Login(UID,ID,PWD,Birth,[Type],ExpTime) VALUES(9230,'prefixacct',0xFE1FFCB01F79,'19800101',8,0);")
    # Observer-only ordered receipt. Production Log's ten-column schema is unchanged.
    Invoke-SessionFixtureSql $Database @('-Q', @'
CREATE TRIGGER dbo.AuditFixturePrefix88Log ON dbo.Log AFTER INSERT AS
BEGIN
 SET NOCOUNT ON;
 INSERT dbo.Prefix88LogAudit(MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4)
 SELECT MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4 FROM inserted
 WHERE MainType<>8 AND (ID1 IN(8311,8312) OR ID2 IN(8311,8312) OR IID BETWEEN 7200 AND 7239);
END;
'@)
}
function Get-SessionPrefix88ExpectedState {
    $items=@{};foreach($line in Get-SessionPrefix88Baseline){$row=$line.Split('|');$items[[int]$row[1]]=$row}
    $audit=[Collections.Generic.List[object]]::new()
    $steps=@(
        @('U',7210,3,7),@('D',7200),
        @('U',7211,3,7),@('U',7211,4,136),@('D',7201),
        @('U',7212,4,136),@('D',7202),
        @('U',7213,7,7),@('D',7203),
        @('D',7214),@('D',7204),
        @('U',7215,3,0),@('U',7205,5,1),@('U',7215,7,7),@('D',7205),
        @('U',7216,3,255),@('U',7206,5,1),@('U',7216,7,7),@('D',7206)
    )
    foreach($step in $steps){
        $iid=[int]$step[1];$old=$items[$iid] -join '|';$new=''
        if($step[0] -eq 'D'){$items.Remove($iid)}else{$items[$iid][[int]$step[2]]=[string]$step[3];$new=$items[$iid] -join '|'}
        $audit.Add([pscustomobject]@{Iid=$iid;Ordinal=$audit.Count;Row="$($step[0])|$old|$new"})
    }
    if($audit.Count -ne 19 -or $items.Count -ne 7){throw 'Prefix88 authored mutation/row total differs'}
    # Raw SQL255 is retained; only Main's loaded client item resolves it to prefix0.
    if($items[7216][3] -ne '255'){throw 'Prefix88 negative full identity was not retained as SQL255'}
    return @{Items=$items;Audit=$audit}
}

function Write-SessionPrefix88Failure([string]$Database,[string]$Directory,[string]$Label) {
    $query=@'
SET NOCOUNT ON;
SELECT 'Player',* FROM dbo.Player WHERE PID IN(8311,8312) ORDER BY PID;
SELECT 'BaselinePlayer',* FROM dbo.Prefix88BaselinePlayer ORDER BY PID;
SELECT 'Item',PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale
 FROM dbo.Item WHERE PID IN(8311,8312) OR IID BETWEEN 7200 AND 7239 ORDER BY IID;
SELECT 'ItemMutation',AuditID,IID,Kind,OldRow,NewRow FROM dbo.Prefix88ItemAudit ORDER BY AuditID;
SELECT 'Save',AuditID,PID,OtherFieldsChanged FROM dbo.Prefix88SaveAudit ORDER BY AuditID;
SELECT 'OrderedLog',AuditID,MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4 FROM dbo.Prefix88LogAudit ORDER BY AuditID;
SELECT 'Log',MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4 FROM dbo.Log
 WHERE MainType<>8 AND (ID1 IN(8311,8312) OR ID2 IN(8311,8312) OR IID BETWEEN 7200 AND 7239);
SELECT 'Skill',* FROM dbo.Skill WHERE PID IN(8311,8312);
SELECT 'Quest',* FROM dbo.Quest WHERE PID IN(8311,8312);
SELECT 'Buff',* FROM dbo.BuffRemain WHERE PID IN(8311,8312);
'@
    [IO.File]::WriteAllText((Join-Path $Directory 'prefix88-failure-query.sql'),$query,[Text.UTF8Encoding]::new($false))
    try {
        $rows=@(Invoke-SessionFixtureSql $Database @('-Q',$query))
        [IO.File]::WriteAllLines((Join-Path $Directory 'prefix88-failure-sql.txt'),[string[]]$rows,[Text.UTF8Encoding]::new($false))
    } catch {
        [IO.File]::WriteAllText((Join-Path $Directory 'prefix88-failure-sql-error.txt'),"$Label diagnostic query failed: $_",[Text.UTF8Encoding]::new($false))
    }
}
function Assert-SessionPrefix88([string]$Database,[string]$Label,[string]$Directory='') {
    $rows=@(Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SELECT PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale
 FROM dbo.Item WHERE PID IN(8311,8312) OR IID BETWEEN 7200 AND 7239 ORDER BY IID;
SELECT Kind,COALESCE(OldRow,''),COALESCE(NewRow,'') FROM dbo.Prefix88ItemAudit ORDER BY IID,AuditID;
SELECT PID,OtherFieldsChanged FROM dbo.Prefix88SaveAudit ORDER BY PID,AuditID;
SELECT (SELECT COUNT(*) FROM dbo.Skill WHERE PID IN(8311,8312))+
 (SELECT COUNT(*) FROM dbo.Quest WHERE PID IN(8311,8312))+(SELECT COUNT(*) FROM dbo.BuffRemain WHERE PID IN(8311,8312));
IF EXISTS(SELECT * FROM dbo.Player WHERE PID IN(8311,8312) EXCEPT SELECT * FROM dbo.Prefix88BaselinePlayer)
 OR EXISTS(SELECT * FROM dbo.Prefix88BaselinePlayer EXCEPT SELECT * FROM dbo.Player WHERE PID IN(8311,8312))
 THROW 51000,'Prefix88 full29 player fields differ.',1;
'@))
    if($Directory){
        $global=@(Invoke-SessionFixtureSql $Database @('-Q','SET NOCOUNT ON;SELECT AuditID,IID,Kind,OldRow,NewRow FROM dbo.Prefix88ItemAudit ORDER BY AuditID;'))
        [IO.File]::WriteAllLines((Join-Path $Directory ("prefix88-global-audit-$Label.txt")),[string[]]$global,[Text.UTF8Encoding]::new($false))
        [IO.File]::WriteAllLines((Join-Path $Directory ("prefix88-sql-$Label.txt")),[string[]]$rows,[Text.UTF8Encoding]::new($false))
    }
    $state=Get-SessionPrefix88ExpectedState;$expected=[Collections.Generic.List[string]]::new()
    foreach($iid in @($state.Items.Keys|Sort-Object)){$expected.Add($state.Items[$iid] -join '|')}
    $expected.AddRange([string[]]@($state.Audit|Sort-Object Iid,Ordinal|Select-Object -ExpandProperty Row))
    $expected.Add('8311|0');$expected.Add('0')
    if(($rows -join "`n") -cne ($expected -join "`n")){throw "$Label prefix88 full17 rows,19 mutations,one save or foreign preservation differ: $($rows -join ', ')"}
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;SET XACT_ABORT ON;BEGIN TRANSACTION;
DELETE dbo.Item WHERE PID IN(8311,8312) OR IID BETWEEN 7200 AND 7239;
INSERT dbo.Item(PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale)
 SELECT PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale FROM dbo.Prefix88BaselineItem;
DELETE dbo.Prefix88ItemAudit;DELETE dbo.Prefix88SaveAudit;COMMIT TRANSACTION;
'@)
    "PASS $Label prefix88;19 exact mutations,19 complete audits,one save,full metadata and foreign preservation"
}
function Get-SessionPrefix88Logs([int]$Passes,[switch]$Sql) {
    for($pass=0;$pass -lt $Passes;++$pass){
        $lines=@(
            '9|27|8311|0|7210|7|0|0|0','1|21|8311|0|7200|60370|1|50432|0',
            '9|27|8311|0|7211|7|0|0|0','9|44|8311|0|7211|64|255|0|0','1|21|8311|0|7201|60371|1|50432|0',
            '9|44|8311|0|7212|64|255|0|0','1|21|8311|0|7202|60376|1|50432|0',
            '9|23|8311|0|7213|7|0|0|0','1|21|8311|0|7203|60376|1|50432|0',
            '1|27|8311|101124096|7214|60380|1|118329600|0','1|21|8311|0|7204|60376|1|50432|0',
            '9|27|8311|0|7215|0|0|0|0','4|21|8311|0|7205|60378|-1|0|0',
            '9|23|8311|0|7215|7|0|0|0','1|21|8311|0|7205|60378|1|50432|0',
            '9|27|8311|0|7216|255|0|0|0','4|21|8311|0|7206|60379|-1|0|0',
            '9|23|8311|0|7216|7|0|0|0','1|21|8311|0|7206|60379|1|50432|0'
        )
        if($lines.Count -ne 19){throw 'Prefix88 authored audit total differs'}
        foreach($line in $lines){if($Sql){$line}else{'normal LOG_DB('+$line.Replace('|',',')+')'}}
    }
}

function Assert-SessionPrefix88Logs([string]$Directory,[int]$Passes) {
    $rows=@(Get-LogContents $Directory|Where-Object{$_ -cmatch '^(normal|error) LOG_DB\('}|Where-Object{
        $parts=$_.Substring($_.IndexOf('(')+1).TrimEnd(')').Split(',')
        if($parts.Count -ne 9){throw 'Malformed prefix88 LOG_DB shape'}
        $parts[2] -in @('8311','8312') -or $parts[3] -in @('8311','8312') -or ([long]$parts[4] -ge 7200 -and [long]$parts[4] -le 7239)
    })
    $expected=@(Get-SessionPrefix88Logs $Passes)
    if((($rows|Sort-Object) -join "`n") -cne (($expected|Sort-Object) -join "`n")){throw "Prefix88 exact nine-field text audits differ: $($rows -join ', ')"}
    'PASS19 exact prefix88 target/source text audits per harness'
}
function Assert-SessionPrefix88SqlLogs([string]$Database,[int]$Passes) {
    $rows=@(Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;SELECT MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4 FROM dbo.Log
 WHERE MainType<>8 AND (ID1 IN(8311,8312) OR ID2 IN(8311,8312) OR IID BETWEEN 7200 AND 7239);
'@))
    $expected=@(Get-SessionPrefix88Logs $Passes -Sql)
    if((($rows|Sort-Object) -join "`n") -cne (($expected|Sort-Object) -join "`n")){throw "Prefix88 exact nine-field SQL audits differ: $($rows -join ', ')"}
    $ordered=@(Invoke-SessionFixtureSql $Database @('-Q','SET NOCOUNT ON;SELECT MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4 FROM dbo.Prefix88LogAudit ORDER BY IID,AuditID;'))
    $indexed=[Collections.Generic.List[object]]::new()
    for($n=0;$n -lt $expected.Count;++$n){$indexed.Add([pscustomobject]@{Iid=[long]$expected[$n].Split('|')[4];Ordinal=$n;Row=$expected[$n]})}
    $expectedOrdered=@($indexed|Sort-Object Iid,Ordinal|Select-Object -ExpandProperty Row)
    if(($ordered -join "`n") -cne ($expectedOrdered -join "`n")){throw 'Prefix88 same-IID9/27 then9/44 or endurance9/23 or complete audit sequence differs'}
    'PASS all nine fields and per-IID ordering of19 prefix88 SQL audits per harness'
}
