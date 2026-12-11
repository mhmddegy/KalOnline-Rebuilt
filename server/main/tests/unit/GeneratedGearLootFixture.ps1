# Strict disposable generated-gear loot catalog. Import defines functions only.
# Both profiles have the same durable prefixBYTE0; their live pointer identity
# differs before the ordinary persistence/reload boundary.
function Get-SessionGeneratedGearLootBaseline {
    '8541|950000|60540|99|1|1|100|100|0|0|0|0|0|0|0|0|0'
    '8542|950039|60540|7|200|1|13|12|222|1|2|3|4|1|6|7|8'
}

function Get-SessionGeneratedGearLootConfiguration([ValidateSet('zero','missing')][string]$Profile) {
    $prefix=if($Profile-eq'zero'){0}else{99}
    $terrain=[byte[]]::new(4+256*256*4);$terrain[0]=1
    for($offset=4;$offset-lt$terrain.Length;$offset+=4){[BitConverter]::GetBytes([uint32]0x2ffff).CopyTo($terrain,$offset)}
    for($tileX=1;$tileX-le4;++$tileX){
        $attributes=if($tileX-lt3){0xfff0}else{0xfffe}
        [BitConverter]::GetBytes([uint32]$attributes).CopyTo($terrain,4+(4*256+$tileX)*4)
    }
    return @{
        Fixture="1 Fixture monster`n2 Gear loot combat`n3 Gear loot target`n"
        InitMap='(initmap (index 0) (kind 0) (xy 0 0))'
        InitNPC=''
        Prefix="(prefix (index 0) (level 1) (sell 0) (str 5))`n(prefix (index 7) (level 1) (sell 0))"
        InitItem=@(
            '(item (name 2) (index 60540) (class weapon sword) (range 1) (specialty (hit 1000) (attack 160 160) (aspeed 1000)) (country 1))'
            '(item (name 3) (index 60541) (class weapon sword) (level 1) (limit knight 1) (range 1) (endurance 12) (country 1) (specialty (hit 3) (attack 7 11) (magic 2 4) (aspeed 500)))'
        )-join"`n"
        InitMonster='(monster (name 1) (index 60542) (race 1) (ai 1) (level 1) (hp 1) (exp 8) (range 0) (sight 0 0) (itemgroup 22 1) (country 1))'
        GenMonster='(genmonster (index 60542) (map 0) (area 1) (max 1) (cycle 60) (rect 4 4 4 4))'
        ItemGroup="(group (index 21) (item (1000 60541 $prefix 2)))`n(itemgroup (index 22) (group (1000 21)))"
        Terrain=$terrain
    }
}

function Initialize-SessionGeneratedGearLoot([string]$Database,[ValidateSet('zero','missing')][string]$Profile) {
    $values=@(Get-SessionGeneratedGearLootBaseline|ForEach-Object{'('+ $_.Replace('|',',')+')'})-join','
    Invoke-SessionFixtureSql $Database @('-Q', @"
SET NOCOUNT ON;SET XACT_ABORT ON;BEGIN TRANSACTION;
IF EXISTS(SELECT 1 FROM dbo.Player WHERE PID IN(8541,8542) OR UID IN(9460,9461) OR [Name] IN('GearLootFixture','GearLootForeign'))
 OR EXISTS(SELECT 1 FROM dbo.Item WHERE PID IN(8541,8542) OR IID IN(950000,950039))
 THROW 51000,'GeneratedGearLoot reserved identities collide.',1;
SET IDENTITY_INSERT dbo.Player ON;
INSERT dbo.Player(UID,PID,[Name],Class,Specialty,[Level],Strength,Health,Intelligence,Wisdom,Dexterity,
 CurHP,CurMP,PUPoint,SUPoint,[Map],X,Y,Z,Face,Hair,Exp,Rage,GRole)
VALUES(9460,8541,'GearLootFixture',0,0,2,60,1,1,1,5,149,157,0,0,0,96,128,0,4,7,0,0,0),
 (9461,8542,'GearLootForeign',0,0,2,60,1,1,1,5,77,88,0,5,0,160,128,0,4,7,17,9,255);
SET IDENTITY_INSERT dbo.Player OFF;
INSERT dbo.Item(PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale) VALUES $values;
SELECT * INTO dbo.GenGearLootBaselinePlayer FROM dbo.Player WHERE PID IN(8541,8542);
SELECT * INTO dbo.GenGearLootExpectedPlayer FROM dbo.Player WHERE PID IN(8541,8542);
UPDATE dbo.GenGearLootExpectedPlayer SET Exp=6 WHERE PID=8541;
SELECT * INTO dbo.GenGearLootBaselineItem FROM dbo.Item WHERE PID IN(8541,8542);
CREATE TABLE dbo.GenGearLootSettings([Profile] varchar(10),MaxBaselineIID int);
INSERT dbo.GenGearLootSettings SELECT '$Profile',ISNULL(MAX(IID),0) FROM dbo.Item;
CREATE TABLE dbo.GenGearLootItemAudit(AuditID int IDENTITY PRIMARY KEY,Kind char(1),IID int,OldRow varchar(512),NewRow varchar(512));
CREATE TABLE dbo.GenGearLootSaveAudit(AuditID int IDENTITY PRIMARY KEY,PID int,OldExp bigint,NewExp bigint,OtherFieldsChanged bit);
CREATE TABLE dbo.GenGearLootLogAudit(AuditID int IDENTITY PRIMARY KEY,MainType int,LogType int,ID1 int,ID2 int,IID int,Val1 int,Val2 int,Val3 int,Val4 int);
COMMIT TRANSACTION;
"@)
    Invoke-SessionFixtureSql $Database @('-Q', @'
CREATE TRIGGER dbo.AuditGenGearLootItem ON dbo.Item AFTER INSERT,UPDATE,DELETE AS
BEGIN SET NOCOUNT ON;
INSERT dbo.GenGearLootItemAudit(Kind,IID,OldRow,NewRow)
SELECT CASE WHEN d.IID IS NULL THEN 'I' WHEN i.IID IS NULL THEN 'D' ELSE 'U' END,COALESCE(i.IID,d.IID),
 CASE WHEN d.IID IS NULL THEN NULL ELSE CONCAT(d.PID,'|',d.IID,'|',d.[Index],'|',d.Prefix,'|',d.Info,'|',d.Num,'|',d.MaxEnd,'|',d.CurEnd,'|',d.SetGem,'|',d.XAttack,'|',d.XMagic,'|',d.XDefense,'|',d.XHit,'|',d.XDodge,'|',d.Protect,'|',d.Special,'|',d.Scale) END,
 CASE WHEN i.IID IS NULL THEN NULL ELSE CONCAT(i.PID,'|',i.IID,'|',i.[Index],'|',i.Prefix,'|',i.Info,'|',i.Num,'|',i.MaxEnd,'|',i.CurEnd,'|',i.SetGem,'|',i.XAttack,'|',i.XMagic,'|',i.XDefense,'|',i.XHit,'|',i.XDodge,'|',i.Protect,'|',i.Special,'|',i.Scale) END
 FROM inserted i FULL OUTER JOIN deleted d ON i.IID=d.IID WHERE i.PID IN(8541,8542) OR d.PID IN(8541,8542) OR COALESCE(i.IID,d.IID) IN(950000,950039);
END;
'@)
    Invoke-SessionFixtureSql $Database @('-Q', @'
CREATE TRIGGER dbo.AuditGenGearLootSave ON dbo.Player AFTER UPDATE AS
BEGIN SET NOCOUNT ON;
INSERT dbo.GenGearLootSaveAudit(PID,OldExp,NewExp,OtherFieldsChanged)
SELECT i.PID,d.Exp,i.Exp,CASE WHEN EXISTS(
 SELECT i.UID,i.PID,i.Admin,i.[Name],i.Class,i.Specialty,i.[Level],i.Contribute,i.GID,i.GRole,i.Strength,i.Health,i.Intelligence,i.Wisdom,i.Dexterity,i.CurHP,i.CurMP,i.PUPoint,i.SUPoint,i.Killed,i.[Map],i.X,i.Y,i.Z,i.Face,i.Hair,i.RevivalId,i.Rage
 EXCEPT SELECT d.UID,d.PID,d.Admin,d.[Name],d.Class,d.Specialty,d.[Level],d.Contribute,d.GID,d.GRole,d.Strength,d.Health,d.Intelligence,d.Wisdom,d.Dexterity,d.CurHP,d.CurMP,d.PUPoint,d.SUPoint,d.Killed,d.[Map],d.X,d.Y,d.Z,d.Face,d.Hair,d.RevivalId,d.Rage
) THEN 1 ELSE 0 END FROM inserted i JOIN deleted d ON i.PID=d.PID WHERE i.PID IN(8541,8542);
END;
'@)
}

function Initialize-SessionGeneratedGearLootAuth([string]$Database) {
    Invoke-SessionFixtureSql $Database @('-Q', "SET NOCOUNT ON;IF EXISTS(SELECT 1 FROM dbo.Login WHERE UID IN(9460,9461) OR ID='gearlootacct') THROW 51000,'GeneratedGearLoot Auth collision.',1;INSERT dbo.Login(UID,ID,PWD,Birth,[Type],ExpTime) VALUES(9460,'gearlootacct',0xFE1FFCB01F79,'19800101',8,0);")
    Invoke-SessionFixtureSql $Database @('-Q', @'
CREATE TRIGGER dbo.AuditGenGearLootLog ON dbo.Log AFTER INSERT AS
BEGIN SET NOCOUNT ON;
INSERT dbo.GenGearLootLogAudit(MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4)
 SELECT MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4 FROM inserted
 WHERE MainType<>8 AND (ID1 IN(8541,8542) OR ID2 IN(8541,8542));
END;
'@)
}

function Get-SessionGeneratedGearLootRow([int]$RewardId) {
    if($RewardId-le950039){throw 'Generated gear loot IID must be newly allocated above fixture rows.'}
    "8541|$RewardId|60541|0|0|1|12|12|0|0|0|0|0|0|0|0|0"
}

function Get-SessionGeneratedGearLootExpectedState([int]$RewardId) {
    $baseline=@(Get-SessionGeneratedGearLootBaseline)
    $combat=$baseline[0].Split('|');$combat[4]='0';$combat=$combat-join'|'
    $reward=Get-SessionGeneratedGearLootRow $RewardId
    $worn=$reward.Split('|');$worn[4]='1';$worn=$worn-join'|'
    return @{
        Items=@($combat,$baseline[1],$reward)
        Audit=@("U|$($baseline[0])|$combat","I||$reward","U|$reward|$worn","U|$worn|$reward")
        Save='8541|0|6|0'
    }
}

function Write-SessionGeneratedGearLootFailure([string]$Database,[string]$Directory,[string]$Label) {
    $query=@'
SET NOCOUNT ON;
SELECT 'Player',* FROM dbo.Player WHERE PID IN(8541,8542) ORDER BY PID;
SELECT 'BaselinePlayer',* FROM dbo.GenGearLootBaselinePlayer ORDER BY PID;
SELECT 'ExpectedPlayer',* FROM dbo.GenGearLootExpectedPlayer ORDER BY PID;
SELECT 'Item',* FROM dbo.Item WHERE PID IN(8541,8542) OR IID IN(950000,950039) ORDER BY IID;
SELECT 'Mutation',* FROM dbo.GenGearLootItemAudit ORDER BY AuditID;
SELECT 'Save',* FROM dbo.GenGearLootSaveAudit ORDER BY AuditID;
SELECT 'LogAudit',* FROM dbo.GenGearLootLogAudit ORDER BY AuditID;
SELECT 'Log',MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4 FROM dbo.Log WHERE MainType<>8 AND (ID1 IN(8541,8542) OR ID2 IN(8541,8542));
SELECT 'Skill',* FROM dbo.Skill WHERE PID IN(8541,8542);
SELECT 'Quest',* FROM dbo.Quest WHERE PID IN(8541,8542);
SELECT 'Buff',* FROM dbo.BuffRemain WHERE PID IN(8541,8542);
SELECT 'MLM',* FROM dbo.MLM WHERE PID IN(8541,8542);
'@
    [IO.File]::WriteAllText((Join-Path $Directory 'generated-gear-loot-failure-query.sql'),$query,[Text.UTF8Encoding]::new($false))
    try{$rows=@(Invoke-SessionFixtureSql $Database @('-Q',$query));[IO.File]::WriteAllLines((Join-Path $Directory 'generated-gear-loot-failure-sql.txt'),[string[]]$rows,[Text.UTF8Encoding]::new($false))}catch{
        [IO.File]::WriteAllText((Join-Path $Directory 'generated-gear-loot-failure-sql-error.txt'),"$Label : $_",[Text.UTF8Encoding]::new($false))
    }
}

function Assert-SessionGeneratedGearLoot([string]$Database,[string]$Label,[ValidateSet('zero','missing')][string]$Profile,[string]$Directory) {
    $freshRows=@(Invoke-SessionFixtureSql $Database @('-Q','SET NOCOUNT ON;SELECT IID FROM dbo.Item WHERE PID=8541 AND IID<>950000;'))
    $rewardId=0
    if($freshRows.Count-ne1-or![int]::TryParse($freshRows[0],[ref]$rewardId)-or$rewardId-le950039){throw 'Expected one newly allocated owned gear loot item.'}
    $state=Get-SessionGeneratedGearLootExpectedState $rewardId
    $query=@"
SET NOCOUNT ON;
IF (SELECT [Profile] FROM dbo.GenGearLootSettings)<>'$Profile' OR $rewardId<=(SELECT MaxBaselineIID FROM dbo.GenGearLootSettings)
 THROW 51000,'Generated gear loot profile or fresh IID differs.',1;
IF EXISTS(SELECT * FROM dbo.Player WHERE PID IN(8541,8542) EXCEPT SELECT * FROM dbo.GenGearLootExpectedPlayer)
 OR EXISTS(SELECT * FROM dbo.GenGearLootExpectedPlayer EXCEPT SELECT * FROM dbo.Player WHERE PID IN(8541,8542))
 THROW 51000,'Generated gear loot full29 Player fields differ.',1;
SELECT PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale
 FROM dbo.Item WHERE PID IN(8541,8542) OR IID IN(950000,950039) ORDER BY IID;
SELECT Kind,COALESCE(OldRow,''),COALESCE(NewRow,'') FROM dbo.GenGearLootItemAudit ORDER BY IID,AuditID;
SELECT PID,OldExp,NewExp,OtherFieldsChanged FROM dbo.GenGearLootSaveAudit ORDER BY AuditID;
SELECT (SELECT COUNT(*) FROM dbo.Skill WHERE PID IN(8541,8542))+(SELECT COUNT(*) FROM dbo.Quest WHERE PID IN(8541,8542))+
 (SELECT COUNT(*) FROM dbo.BuffRemain WHERE PID IN(8541,8542))+(SELECT COUNT(*) FROM dbo.MLM WHERE PID IN(8541,8542));
"@
    $rows=@(Invoke-SessionFixtureSql $Database @('-Q',$query))
    $global=@(Invoke-SessionFixtureSql $Database @('-Q','SET NOCOUNT ON;SELECT AuditID,IID,Kind,OldRow,NewRow FROM dbo.GenGearLootItemAudit ORDER BY AuditID;'))
    [IO.File]::WriteAllLines((Join-Path $Directory ("generated-gear-loot-$Profile-$Label-sql.txt")),[string[]]$rows,[Text.UTF8Encoding]::new($false))
    [IO.File]::WriteAllLines((Join-Path $Directory ("generated-gear-loot-$Profile-$Label-global-audit.txt")),[string[]]$global,[Text.UTF8Encoding]::new($false))
    # Distinct IID queues may interleave. Check full old/new rows and each IID's
    # exact sequence, while retaining the actual global audit order above.
    $expected=@($state.Items)+@($state.Audit)+@($state.Save,'0')
    if(($rows-join"`n")-cne($expected-join"`n")){throw "$Label generated gear loot full17 rows/four mutations/save/foreign mismatch: $($rows-join', ')"}
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;SET XACT_ABORT ON;BEGIN TRANSACTION;
DELETE dbo.Item WHERE PID=8541;
INSERT dbo.Item(PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale)
 SELECT PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale FROM dbo.GenGearLootBaselineItem WHERE PID=8541;
UPDATE dbo.Player SET Exp=0 WHERE PID=8541 AND Exp=6;
IF @@ROWCOUNT<>1 THROW 51000,'Generated gear loot baseline restore failed.',1;
DELETE dbo.GenGearLootItemAudit;DELETE dbo.GenGearLootSaveAudit;COMMIT TRANSACTION;
'@)
    return $rewardId
}

function Get-SessionGeneratedGearLootLogs([int[]]$RewardIds,[switch]$Sql) {
    foreach($rewardId in $RewardIds){
        [void](Get-SessionGeneratedGearLootRow $rewardId)
        $row="2|12|8541|0|$rewardId|60541|1|0|0"
        if($Sql){$row}else{'normal LOG_DB('+$row.Replace('|',',')+')'}
    }
}

function Assert-SessionGeneratedGearLootLogs([string]$Directory,[int[]]$RewardIds) {
    $rows=@(Get-LogContents $Directory|Where-Object{$_-cmatch'^(normal|error) LOG_DB\('}|Where-Object{
        $parts=$_.Substring($_.IndexOf('(')+1).TrimEnd(')').Split(',');if($parts.Count-ne9){throw 'Malformed generated gear loot audit'}
        $parts[0]-ne'8'-and($parts[2]-in@('8541','8542')-or$parts[3]-in@('8541','8542'))
    })
    $expected=@(Get-SessionGeneratedGearLootLogs $RewardIds)
    if((($rows|Sort-Object)-join"`n")-cne(($expected|Sort-Object)-join"`n")){throw 'Generated gear loot all-nine-field text audits differ.'}
    'PASS one exact generated gear loot insertion text audit per harness'
}

function Assert-SessionGeneratedGearLootSqlLogs([string]$Database,[int[]]$RewardIds) {
    $rows=@(Invoke-SessionFixtureSql $Database @('-Q','SET NOCOUNT ON;SELECT MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4 FROM dbo.Log WHERE MainType<>8 AND (ID1 IN(8541,8542) OR ID2 IN(8541,8542));'))
    $receipt=@(Invoke-SessionFixtureSql $Database @('-Q','SET NOCOUNT ON;SELECT MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4 FROM dbo.GenGearLootLogAudit ORDER BY AuditID;'))
    $expected=@(Get-SessionGeneratedGearLootLogs $RewardIds -Sql)
    if((($rows|Sort-Object)-join"`n")-cne(($expected|Sort-Object)-join"`n")-or
       (($receipt|Sort-Object)-join"`n")-cne(($expected|Sort-Object)-join"`n")){throw 'Generated gear loot exact SQL audit rows/receipt differ.'}
    'PASS one exact generated gear loot SQL insertion audit per harness'
}
