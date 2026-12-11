# Authored ornament inputs backed by five Original process profiles.
# Strict rebuilt SQL audit contract; importing this file starts nothing.
# SQL raw extras are preserved even though Main's ornament client rows contain only15 bytes.
function Get-SessionOrnamentBaseline {
    for($n=0;$n -lt 6;++$n){"8341|$(900100+$n)|$(60450+$n%3)|0|$(if($n -lt 3){137}else{200})|1|13|12|145|1|2|3|4|1|6|7|8"}
    '8341|900110|60460|0|136|6|0|0|197|0|0|0|0|0|0|0|0'
    '8343|900139|60450|7|201|1|99|98|222|31|32|33|34|35|36|37|38'
}

function Initialize-SessionOrnament([string]$Database) {
    $values=@(Get-SessionOrnamentBaseline|ForEach-Object{'('+ $_.Replace('|',',')+')'}) -join ",`n"
    Invoke-SessionFixtureSql $Database @('-Q', @"
SET NOCOUNT ON;SET XACT_ABORT ON;BEGIN TRANSACTION;
IF EXISTS(SELECT 1 FROM dbo.Player WHERE PID IN(8341,8342,8343) OR UID IN(9260,9261,9262))
 OR EXISTS(SELECT 1 FROM dbo.Item WHERE PID IN(8341,8342,8343) OR IID BETWEEN 900100 AND 900139)
 THROW 51000,'Ornament reserved fixture identities collide.',1;
SET IDENTITY_INSERT dbo.Player ON;
INSERT dbo.Player(UID,PID,[Name],Class,Specialty,[Level],Strength,Health,Intelligence,Wisdom,Dexterity,
 CurHP,CurMP,PUPoint,SUPoint,[Map],X,Y,Z,Face,Hair,Exp,Rage,GRole)
VALUES(9260,8341,'OrnamentFixture',0,0,2,60,1,1,1,5,149,157,0,0,0,106496,7168,0,0,0,0,0,0),
      (9261,8342,'OrnamentOther',0,0,2,60,1,1,1,5,149,157,0,0,0,106528,7168,0,0,0,0,0,0),
      (9262,8343,'OrnamentForeign',0,0,2,60,1,1,1,5,77,88,0,5,0,106560,7168,0,0,0,17,9,255);
SET IDENTITY_INSERT dbo.Player OFF;
INSERT dbo.Item(PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale)
VALUES $values;
SELECT * INTO dbo.OrnamentBaselinePlayer FROM dbo.Player WHERE PID IN(8341,8342,8343);
SELECT * INTO dbo.OrnamentBaselineItem FROM dbo.Item WHERE PID IN(8341,8342,8343);
CREATE TABLE dbo.OrnamentItemAudit(AuditID int IDENTITY PRIMARY KEY,Kind char(1),IID int,OldRow varchar(512),NewRow varchar(512));
CREATE TABLE dbo.OrnamentSaveAudit(AuditID int IDENTITY PRIMARY KEY,PID int,OtherFieldsChanged bit);
CREATE TABLE dbo.OrnamentLogAudit(AuditID int IDENTITY PRIMARY KEY,MainType int,LogType int,ID1 int,ID2 int,IID int,Val1 int,Val2 int,Val3 int,Val4 int);
COMMIT TRANSACTION;
"@)
    Invoke-SessionFixtureSql $Database @('-Q', @'
CREATE TRIGGER dbo.AuditFixtureOrnamentItem ON dbo.Item AFTER INSERT,UPDATE,DELETE AS
BEGIN
 SET NOCOUNT ON;
 INSERT dbo.OrnamentItemAudit(Kind,IID,OldRow,NewRow)
 SELECT CASE WHEN d.IID IS NULL THEN 'I' WHEN i.IID IS NULL THEN 'D' ELSE 'U' END,COALESCE(i.IID,d.IID),
  CASE WHEN d.IID IS NULL THEN NULL ELSE CONCAT(d.PID,'|',d.IID,'|',d.[Index],'|',d.Prefix,'|',d.Info,'|',d.Num,'|',
   d.MaxEnd,'|',d.CurEnd,'|',d.SetGem,'|',d.XAttack,'|',d.XMagic,'|',d.XDefense,'|',d.XHit,'|',d.XDodge,'|',d.Protect,'|',d.Special,'|',d.Scale) END,
  CASE WHEN i.IID IS NULL THEN NULL ELSE CONCAT(i.PID,'|',i.IID,'|',i.[Index],'|',i.Prefix,'|',i.Info,'|',i.Num,'|',
   i.MaxEnd,'|',i.CurEnd,'|',i.SetGem,'|',i.XAttack,'|',i.XMagic,'|',i.XDefense,'|',i.XHit,'|',i.XDodge,'|',i.Protect,'|',i.Special,'|',i.Scale) END
 FROM inserted i FULL OUTER JOIN deleted d ON i.IID=d.IID
 WHERE i.PID IN(8341,8342,8343) OR d.PID IN(8341,8342,8343) OR COALESCE(i.IID,d.IID) BETWEEN 900100 AND 900139;
END;
'@)
    Invoke-SessionFixtureSql $Database @('-Q', @'
CREATE TRIGGER dbo.AuditFixtureOrnamentSave ON dbo.Player AFTER UPDATE AS
BEGIN
 SET NOCOUNT ON;
 INSERT dbo.OrnamentSaveAudit(PID,OtherFieldsChanged)
 SELECT i.PID,CASE WHEN EXISTS(
  SELECT i.UID,i.PID,i.Admin,i.[Name],i.Class,i.Specialty,i.[Level],i.Contribute,i.Exp,i.GID,i.GRole,
   i.Strength,i.Health,i.Intelligence,i.Wisdom,i.Dexterity,i.CurHP,i.CurMP,i.PUPoint,i.SUPoint,i.Killed,i.[Map],i.X,i.Y,i.Z,i.Face,i.Hair,i.RevivalId,i.Rage
  EXCEPT SELECT d.UID,d.PID,d.Admin,d.[Name],d.Class,d.Specialty,d.[Level],d.Contribute,d.Exp,d.GID,d.GRole,
   d.Strength,d.Health,d.Intelligence,d.Wisdom,d.Dexterity,d.CurHP,d.CurMP,d.PUPoint,d.SUPoint,d.Killed,d.[Map],d.X,d.Y,d.Z,d.Face,d.Hair,d.RevivalId,d.Rage
 ) THEN 1 ELSE 0 END FROM inserted i JOIN deleted d ON i.PID=d.PID WHERE i.PID IN(8341,8342,8343);
END;
'@)

}
function Initialize-SessionOrnamentAuth([string]$Database) {
    Invoke-SessionFixtureSql $Database @('-Q', "SET NOCOUNT ON;IF EXISTS(SELECT 1 FROM dbo.Login WHERE UID IN(9260,9261,9262) OR ID IN('ornamentacct','ornamentpeer')) THROW 51000,'Ornament Auth identity collision.',1;INSERT dbo.Login(UID,ID,PWD,Birth,[Type],ExpTime) VALUES(9260,'ornamentacct',0xFE1FFCB01F79,'19800101',8,0),(9261,'ornamentpeer',0xFE1FFCB01F79,'19800101',8,0);")
    # Observer-only ordered receipt. Production Log's ten-column schema is unchanged.
    Invoke-SessionFixtureSql $Database @('-Q', @'
CREATE TRIGGER dbo.AuditFixtureOrnamentLog ON dbo.Log AFTER INSERT AS
BEGIN
 SET NOCOUNT ON;
 INSERT dbo.OrnamentLogAudit(MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4)
 SELECT MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4 FROM inserted
 WHERE MainType<>8 AND (ID1 IN(8341,8342,8343) OR ID2 IN(8341,8342,8343) OR IID BETWEEN 900100 AND 900139);
END;
'@)
}
function Get-SessionOrnamentExpectedState {
    $items=@{};foreach($line in Get-SessionOrnamentBaseline){$row=$line.Split('|');$items[[int]$row[1]]=$row}
    $audit=[Collections.Generic.List[object]]::new()
    $steps=@(
        @('U',900100,4,136),@('U',900100,4,137),
        @('U',900101,4,136),@('U',900101,4,137),
        @('U',900102,4,136),@('U',900102,4,137),
        @('U',900103,3,7),@('U',900110,5,5),@('U',900110,5,4),
        @('U',900104,3,7),@('U',900110,5,3),@('U',900110,5,2),
        @('U',900105,3,7),@('U',900110,5,1),@('D',900110)
    )
    foreach($step in $steps){
        $iid=[int]$step[1];$old=$items[$iid] -join '|';$new=''
        if($step[0] -eq 'D'){$items.Remove($iid)}else{$items[$iid][[int]$step[2]]=[string]$step[3];$new=$items[$iid] -join '|'}
        $audit.Add([pscustomobject]@{Iid=$iid;Ordinal=$audit.Count;Row="$($step[0])|$old|$new"})
    }
    if($audit.Count -ne 15 -or $items.Count -ne 7){throw 'Ornament authored mutation/row total differs'}
    return @{Items=$items;Audit=$audit}
}

function Write-SessionOrnamentFailure([string]$Database,[string]$Directory,[string]$Label) {
    $query=@'
SET NOCOUNT ON;
SELECT 'Player',* FROM dbo.Player WHERE PID IN(8341,8342,8343) ORDER BY PID;
SELECT 'BaselinePlayer',* FROM dbo.OrnamentBaselinePlayer ORDER BY PID;
SELECT 'Item',PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale
 FROM dbo.Item WHERE PID IN(8341,8342,8343) OR IID BETWEEN 900100 AND 900139 ORDER BY IID;
SELECT 'ItemMutation',AuditID,IID,Kind,OldRow,NewRow FROM dbo.OrnamentItemAudit ORDER BY AuditID;
SELECT 'Save',AuditID,PID,OtherFieldsChanged FROM dbo.OrnamentSaveAudit ORDER BY AuditID;
SELECT 'OrderedLog',AuditID,MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4 FROM dbo.OrnamentLogAudit ORDER BY AuditID;
SELECT 'Log',MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4 FROM dbo.Log
 WHERE MainType<>8 AND (ID1 IN(8341,8342,8343) OR ID2 IN(8341,8342,8343) OR IID BETWEEN 900100 AND 900139);
SELECT 'Skill',* FROM dbo.Skill WHERE PID IN(8341,8342,8343);
SELECT 'Quest',* FROM dbo.Quest WHERE PID IN(8341,8342,8343);
SELECT 'Buff',* FROM dbo.BuffRemain WHERE PID IN(8341,8342,8343);
'@
    [IO.File]::WriteAllText((Join-Path $Directory 'ornament-failure-query.sql'),$query,[Text.UTF8Encoding]::new($false))
    try {
        $rows=@(Invoke-SessionFixtureSql $Database @('-Q',$query))
        [IO.File]::WriteAllLines((Join-Path $Directory 'ornament-failure-sql.txt'),[string[]]$rows,[Text.UTF8Encoding]::new($false))
    } catch {
        [IO.File]::WriteAllText((Join-Path $Directory 'ornament-failure-sql-error.txt'),"$Label diagnostic query failed: $_",[Text.UTF8Encoding]::new($false))
    }
}
function Assert-SessionOrnament([string]$Database,[string]$Label,[string]$Directory='') {
    $rows=@(Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SELECT PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale
 FROM dbo.Item WHERE PID IN(8341,8342,8343) OR IID BETWEEN 900100 AND 900139 ORDER BY IID;
SELECT Kind,COALESCE(OldRow,''),COALESCE(NewRow,'') FROM dbo.OrnamentItemAudit ORDER BY IID,AuditID;
SELECT PID,OtherFieldsChanged FROM dbo.OrnamentSaveAudit ORDER BY PID,AuditID;
SELECT (SELECT COUNT(*) FROM dbo.Skill WHERE PID IN(8341,8342,8343))+
 (SELECT COUNT(*) FROM dbo.Quest WHERE PID IN(8341,8342,8343))+(SELECT COUNT(*) FROM dbo.BuffRemain WHERE PID IN(8341,8342,8343));
IF EXISTS(SELECT * FROM dbo.Player WHERE PID IN(8341,8342,8343) EXCEPT SELECT * FROM dbo.OrnamentBaselinePlayer)
 OR EXISTS(SELECT * FROM dbo.OrnamentBaselinePlayer EXCEPT SELECT * FROM dbo.Player WHERE PID IN(8341,8342,8343))
 THROW 51000,'Ornament full29 player fields differ.',1;
'@))
    if($Directory){
        $global=@(Invoke-SessionFixtureSql $Database @('-Q','SET NOCOUNT ON;SELECT AuditID,IID,Kind,OldRow,NewRow FROM dbo.OrnamentItemAudit ORDER BY AuditID;'))
        [IO.File]::WriteAllLines((Join-Path $Directory ("ornament-global-audit-$Label.txt")),[string[]]$global,[Text.UTF8Encoding]::new($false))
        [IO.File]::WriteAllLines((Join-Path $Directory ("ornament-sql-$Label.txt")),[string[]]$rows,[Text.UTF8Encoding]::new($false))
    }
    $state=Get-SessionOrnamentExpectedState;$expected=[Collections.Generic.List[string]]::new()
    foreach($iid in @($state.Items.Keys|Sort-Object)){$expected.Add($state.Items[$iid] -join '|')}
    $expected.AddRange([string[]]@($state.Audit|Sort-Object Iid,Ordinal|Select-Object -ExpandProperty Row))
    $expected.Add('8341|0');$expected.Add('8342|0');$expected.Add('0')
    if(($rows -join "`n") -cne ($expected -join "`n")){throw "$Label ornament full17 rows,15 mutations,two saves or foreign preservation differ: $($rows -join ', ')"}
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;SET XACT_ABORT ON;BEGIN TRANSACTION;
DELETE dbo.Item WHERE PID IN(8341,8342,8343) OR IID BETWEEN 900100 AND 900139;
INSERT dbo.Item(PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale)
 SELECT PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale FROM dbo.OrnamentBaselineItem;
DELETE dbo.OrnamentItemAudit;DELETE dbo.OrnamentSaveAudit;COMMIT TRANSACTION;
'@)
    "PASS $Label ornament;15 exact mutations,9 complete audits,two saves,full metadata and foreign preservation"
}
function Get-SessionOrnamentLogs([int]$Passes,[switch]$Sql) {
    for($pass=0;$pass -lt $Passes;++$pass){
        $lines=@(
            '9|27|8341|0|900103|7|0|0|0','4|21|8341|0|900110|60460|-1|0|0','4|21|8341|0|900110|60460|-1|0|0',
            '9|27|8341|0|900104|7|0|0|0','4|21|8341|0|900110|60460|-1|0|0','4|21|8341|0|900110|60460|-1|0|0',
            '9|27|8341|0|900105|7|0|0|0','4|21|8341|0|900110|60460|-1|0|0','1|21|8341|0|900110|60460|1|50432|0'
        )
        if($lines.Count -ne 9){throw 'Ornament authored audit total differs'}
        foreach($line in $lines){if($Sql){$line}else{'normal LOG_DB('+$line.Replace('|',',')+')'}}
    }
}

function Assert-SessionOrnamentLogs([string]$Directory,[int]$Passes) {
    $rows=@(Get-LogContents $Directory|Where-Object{$_ -cmatch '^(normal|error) LOG_DB\('}|Where-Object{
        $parts=$_.Substring($_.IndexOf('(')+1).TrimEnd(')').Split(',')
        if($parts.Count -ne 9){throw 'Malformed ornament LOG_DB shape'}
        $parts[2] -in @('8341','8342','8343') -or $parts[3] -in @('8341','8342','8343') -or ([long]$parts[4] -ge 900100 -and [long]$parts[4] -le 900139)
    })
    $expected=@(Get-SessionOrnamentLogs $Passes)
    if((($rows|Sort-Object) -join "`n") -cne (($expected|Sort-Object) -join "`n")){throw "Ornament exact nine-field text audits differ: $($rows -join ', ')"}
    'PASS9 exact ornament target/source text audits per harness'
}
function Assert-SessionOrnamentSqlLogs([string]$Database,[int]$Passes) {
    $rows=@(Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;SELECT MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4 FROM dbo.Log
 WHERE MainType<>8 AND (ID1 IN(8341,8342,8343) OR ID2 IN(8341,8342,8343) OR IID BETWEEN 900100 AND 900139);
'@))
    $expected=@(Get-SessionOrnamentLogs $Passes -Sql)
    if((($rows|Sort-Object) -join "`n") -cne (($expected|Sort-Object) -join "`n")){throw "Ornament exact nine-field SQL audits differ: $($rows -join ', ')"}
    $ordered=@(Invoke-SessionFixtureSql $Database @('-Q','SET NOCOUNT ON;SELECT MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4 FROM dbo.OrnamentLogAudit ORDER BY IID,AuditID;'))
    $indexed=[Collections.Generic.List[object]]::new()
    for($n=0;$n -lt $expected.Count;++$n){$indexed.Add([pscustomobject]@{Iid=[long]$expected[$n].Split('|')[4];Ordinal=$n;Row=$expected[$n]})}
    $expectedOrdered=@($indexed|Sort-Object Iid,Ordinal|Select-Object -ExpandProperty Row)
    if(($ordered -join "`n") -cne ($expectedOrdered -join "`n")){throw 'Ornament same-IID target prefix or source debit audit sequence differs'}
    'PASS all nine fields and per-IID ordering of9 ornament SQL audits per harness'
}
