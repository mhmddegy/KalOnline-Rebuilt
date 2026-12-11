# Six independent rebuilt SQL catalogs; import defines functions only.
# Main D7 recipe behavior and fresh F5 Data prerequisites precede this fixture.
# Data21 clear reason39 is a REBUILT audit contract, not matching-F5 parity.
function Get-SessionItemEnforceMixMode([string]$Profile){if($Profile.StartsWith('mix-')){1}elseif($Profile.StartsWith('alternate-')){2}else{0}}
function Test-SessionItemEnforceMixSuccess([string]$Profile){$Profile.EndsWith('-success')}
function Get-SessionItemEnforceMixItems([ValidateSet('enforce-success','enforce-failure','mix-success','mix-failure','alternate-success','alternate-failure','enhancement')][string]$Profile){
    if($Profile-eq'enhancement'){
        '8651|850000|61040|0|0|1|100|100|0|1|0|0|0|0|0|0|0'
        '8651|850001|517|0|0|2|0|0|0|0|0|0|0|0|0|0|0'
        '8651|850005|31|0|0|5000|0|0|0|0|0|0|0|0|0|0|0'
        '8653|850039|61040|0|200|19|13|12|222|1|2|3|4|1|6|7|8'
        return
    }
    $mode=Get-SessionItemEnforceMixMode $Profile
    "8651|850000|61040|0|$(if($mode-eq2){1048576}else{0})|1|100|100|0|0|0|0|0|0|0|0|0"
    '8651|850001|906|0|0|1000|0|0|0|0|0|0|0|0|0|0|0'
    '8651|850002|61041|0|0|1|100|100|0|0|0|0|0|0|0|0|0'
    "8651|850003|$(if($mode-eq2){904}else{895})|0|0|2|0|0|0|0|0|0|0|0|0|0|0"
    if($mode-ne0){"8651|850004|$(if($mode-eq2){895}else{896})|0|0|2|0|0|0|0|0|0|0|0|0|0|0"}
    '8651|850005|31|0|0|1000000|0|0|0|0|0|0|0|0|0|0|0'
    '8653|850039|61040|0|200|19|13|12|222|1|2|3|4|1|6|7|8'
}
function Get-SessionItemEnforceMixPlayer([switch]$Foreign){
    if($Foreign){'9442|8653|0|RecipeForeign|0|0|2|0|17|0|255|60|1|1|1|5|77|88|0|5|0|0|18496|7168|0|6|8|0|9'}
    else{'9440|8651|0|RecipeOwner|0|0|2|0|0|0|0|60|1|1|1|5|149|157|0|0|0|0|18432|7168|0|4|7|0|0'}
}
function Get-SessionItemEnforceMixExpected([ValidateSet('enforce-success','enforce-failure','mix-success','mix-failure','alternate-success','alternate-failure','enhancement')][string]$Profile,[int]$Fresh=0){
    $mode=Get-SessionItemEnforceMixMode $Profile;$success=Test-SessionItemEnforceMixSuccess $Profile
    $baseline=@(Get-SessionItemEnforceMixItems $Profile);$rows=@{};foreach($row in $baseline){$rows[[int]$row.Split('|')[1]]=$row}
    $mutations=[Collections.Generic.List[object]]::new();$logs=[Collections.Generic.List[string]]::new()
    $change={param([int]$ItemId,[int]$Column,[int]$Value,[switch]$Delete)
        $old=$rows[$ItemId];$parts=$old.Split('|');$parts[$Column]=[string]$Value;$new=$parts-join'|'
        if($Delete){$rows.Remove($ItemId);$new='<NULL>';$kind='D'}else{$rows[$ItemId]=$new;$kind='U'}
        $mutations.Add([pscustomobject]@{Iid=$ItemId;Sequence=$mutations.Count;Text="$kind|$ItemId|$old|$new"})
    }
    $fee=if($mode-eq1){70000}else{30000}
    if($Profile-eq'enhancement'){
        &$change 850001 5 1
        &$change 850000 16 1
        &$change 850005 5 3500
        $old=$rows[850000];$parts=$old.Split('|');$parts[15]='1';$parts[16]='0';$new=$parts-join'|';$rows[850000]=$new
        $mutations.Add([pscustomobject]@{Iid=850000;Sequence=$mutations.Count;Text="U|850000|$old|$new"})
        $logs.Add('4|46|8651|0|850001|517|-1|0|0');$logs.Add('13|46|8651|0|850000|1|1|0|0')
        $logs.Add('4|47|8651|0|850005|31|-1500|0|0');$logs.Add('13|47|8651|0|850000|2|1|0|0')
    }elseif(!$success){
        &$change 850005 5 (1000000-$fee);&$change 850003 5 1;if($mode-ne0){&$change 850004 5 1}
        &$change 850000 7 95
        $logs.Add('9|23|8651|0|850000|95|0|0|0')
    }else{
        if($mode-ne1){
            # The first InfoAND UPDATE is real even when its old/new value agrees.
            &$change 850000 4 $(if($mode-eq2){1048576}else{0})
            $logs.Add('9|44|8651|0|850000|524032|39|0|0')
        }
        &$change 850001 5 999;&$change 850002 5 0 -Delete
        $logs.Add('1|9|8651|0|850002|61041|1|6553600|0')
        if($mode-eq1){
            &$change 850003 5 1;&$change 850004 5 1;&$change 850005 5 930000
            if($Fresh){
                $reward="8651|$Fresh|769|0|0|1|100|100|0|0|0|0|0|0|0|0|0"
                $rows[$Fresh]=$reward;$mutations.Add([pscustomobject]@{Iid=$Fresh;Sequence=$mutations.Count;Text="I|$Fresh|<NULL>|$reward"})
                $logs.Add("2|2|8651|0|$Fresh|769|1|0|0")
            }
            &$change 850000 5 0 -Delete;$logs.Add('1|9|8651|0|850000|61040|1|6553600|0')
        }else{
            &$change 850005 5 970000;&$change 850003 5 1;if($mode-eq2){&$change 850004 5 1}
            $finalInfo=if($mode-eq2){1179648}else{524544};&$change 850000 4 $finalInfo
            $logs.Add("9|44|8651|1|850000|$finalInfo|61040|6553600|0")
        }
    }
    $owner=Get-SessionItemEnforceMixPlayer
    [pscustomobject]@{Baseline=$baseline;Final=@($rows.Keys|Sort-Object|ForEach-Object{$rows[$_]});Mutations=@($mutations|Sort-Object Iid,Sequence|ForEach-Object{$_.Text});Logs=@($logs);Saves=@("8651|1|$owner|$owner");Owner=$owner;Foreign=(Get-SessionItemEnforceMixPlayer -Foreign);Fresh=$Fresh}
}
function Get-SessionItemEnforceMixLogs([string]$Profile,[int[]]$FreshIds,[switch]$Sql){
    foreach($fresh in $FreshIds){foreach($row in (Get-SessionItemEnforceMixExpected $Profile $fresh).Logs){if($Sql){$row}else{'normal LOG_DB('+$row.Replace('|',',')+')'}}}
}

function Get-SessionItemEnforceMixRowExpression([string]$Alias,[ValidateSet('Player','Item')][string]$Kind,[switch]$UpgradeColumns){
    $columns=if($Kind-eq'Player'){@('UID','PID','Admin','Name','Class','Specialty','Level','Contribute','Exp','GID','GRole','Strength','Health','Intelligence','Wisdom','Dexterity','CurHP','CurMP','PUPoint','SUPoint','Killed','Map','X','Y','Z','Face','Hair','RevivalId','Rage')}
        else{@('PID','IID','Index','Prefix','Info','Num','MaxEnd','CurEnd','SetGem','XAttack','XMagic','XDefense','XHit','XDodge','Protect','Special','Scale')}
    if($Kind-eq'Item'-and$UpgradeColumns){$columns[15]='UpgrLevel';$columns[16]='UpgrRate'}
    'CONCAT('+ (($columns|ForEach-Object{"$Alias.[$_]"})-join",'|',")+')'
}
function Initialize-SessionItemEnforceMix([string]$Database,[ValidateSet('enforce-success','enforce-failure','mix-success','mix-failure','alternate-success','alternate-failure','enhancement')][string]$Profile){
    if($Profile-eq'enhancement'){
        # Isolated disposable catalog adopts the actual live Item column names
        # at the same 16/17 ordinal positions used by original SELECT *.
        Invoke-SessionFixtureSql $Database @('-Q',"EXEC sp_rename 'dbo.Item.Special','UpgrLevel','COLUMN';EXEC sp_rename 'dbo.Item.Scale','UpgrRate','COLUMN';")
    }
    $itemColumns=if($Profile-eq'enhancement'){'UpgrLevel,UpgrRate'}else{'Special,Scale'}
    $items=@(Get-SessionItemEnforceMixItems $Profile|ForEach-Object{'('+ $_.Replace('|',',')+')'})-join','
    Invoke-SessionFixtureSql $Database @('-Q',@"
SET NOCOUNT ON;SET XACT_ABORT ON;BEGIN TRANSACTION;
IF EXISTS(SELECT 1 FROM dbo.Player WHERE UID IN(9440,9442) OR PID IN(8651,8653) OR [Name] IN('RecipeOwner','RecipeForeign'))
 OR EXISTS(SELECT 1 FROM dbo.Item WHERE IID BETWEEN 850000 AND 850039 OR PID IN(8651,8653))
 THROW 51000,'Item recipe fixture identities collide.',1;
SET IDENTITY_INSERT dbo.Player ON;
INSERT dbo.Player(UID,PID,[Name],Class,Specialty,[Level],GRole,Strength,Health,Intelligence,Wisdom,Dexterity,
 CurHP,CurMP,PUPoint,SUPoint,[Map],X,Y,Z,Face,Hair,Exp,Rage)
VALUES(9440,8651,'RecipeOwner',0,0,2,0,60,1,1,1,5,149,157,0,0,0,18432,7168,0,4,7,0,0),
 (9442,8653,'RecipeForeign',0,0,2,255,60,1,1,1,5,77,88,0,5,0,18496,7168,0,6,8,17,9);
SET IDENTITY_INSERT dbo.Player OFF;
INSERT dbo.Item(PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,$itemColumns) VALUES $items;
SELECT * INTO dbo.ItemEnforceMixBaselinePlayer FROM dbo.Player;SELECT * INTO dbo.ItemEnforceMixExpectedPlayer FROM dbo.Player;

SELECT * INTO dbo.ItemEnforceMixBaselineItem FROM dbo.Item;SELECT * INTO dbo.ItemEnforceMixExpectedItem FROM dbo.Item;
SELECT * INTO dbo.ItemEnforceMixBaselineSkill FROM dbo.Skill;SELECT * INTO dbo.ItemEnforceMixBaselineQuest FROM dbo.Quest;SELECT * INTO dbo.ItemEnforceMixBaselineBuffRemain FROM dbo.BuffRemain;SELECT * INTO dbo.ItemEnforceMixBaselineMLM FROM dbo.MLM;

CREATE TABLE dbo.ItemEnforceMixSettings([Profile] varchar(32));INSERT dbo.ItemEnforceMixSettings VALUES('$Profile');
CREATE TABLE dbo.ItemEnforceMixSaveAudit(AuditID int IDENTITY PRIMARY KEY,PID int,IsFullSave bit,OldRow varchar(1024),NewRow varchar(1024));
CREATE TABLE dbo.ItemEnforceMixItemAudit(AuditID int IDENTITY PRIMARY KEY,Kind char(1),IID int,OldRow varchar(512),NewRow varchar(512));
CREATE TABLE dbo.ItemEnforceMixOtherAudit(AuditID int IDENTITY PRIMARY KEY,TableName varchar(16),InsertedRows int,DeletedRows int);
CREATE TABLE dbo.ItemEnforceMixLogAudit(AuditID int IDENTITY PRIMARY KEY,MainType int,LogType int,ID1 int,ID2 int,IID int,Val1 int,Val2 int,Val3 int,Val4 int);
COMMIT TRANSACTION;
"@)
    $oldPlayer=Get-SessionItemEnforceMixRowExpression d Player;$newPlayer=Get-SessionItemEnforceMixRowExpression i Player
    Invoke-SessionFixtureSql $Database @('-Q',@"
CREATE TRIGGER dbo.AuditItemEnforceMixPlayer ON dbo.Player AFTER INSERT,UPDATE,DELETE AS
BEGIN SET NOCOUNT ON;DECLARE @full bit=0;IF UPDATE([Level]) SET @full=1;
 INSERT dbo.ItemEnforceMixSaveAudit(PID,IsFullSave,OldRow,NewRow)
 SELECT COALESCE(i.PID,d.PID),@full,CASE WHEN d.PID IS NULL THEN NULL ELSE $oldPlayer END,CASE WHEN i.PID IS NULL THEN NULL ELSE $newPlayer END
 FROM inserted i FULL OUTER JOIN deleted d ON i.PID=d.PID WHERE COALESCE(i.PID,d.PID) IN(8651,8653);
END;
"@)
    $oldItem=Get-SessionItemEnforceMixRowExpression d Item -UpgradeColumns:($Profile-eq'enhancement');$newItem=Get-SessionItemEnforceMixRowExpression i Item -UpgradeColumns:($Profile-eq'enhancement')
    # Generic baseline's unrelated three item mutations remain covered by the
    # unchanged harness validator/reset before this catalog's global gate.
    Invoke-SessionFixtureSql $Database @('-Q',@"
CREATE TRIGGER dbo.AuditItemEnforceMixItem ON dbo.Item AFTER INSERT,UPDATE,DELETE AS
BEGIN SET NOCOUNT ON;
 INSERT dbo.ItemEnforceMixItemAudit(Kind,IID,OldRow,NewRow)
 SELECT CASE WHEN d.IID IS NULL THEN 'I' WHEN i.IID IS NULL THEN 'D' ELSE 'U' END,COALESCE(i.IID,d.IID),
 CASE WHEN d.IID IS NULL THEN NULL ELSE $oldItem END,CASE WHEN i.IID IS NULL THEN NULL ELSE $newItem END
 FROM inserted i FULL OUTER JOIN deleted d ON i.IID=d.IID
 WHERE COALESCE(i.IID,d.IID) IN(850000,850039) OR i.PID IN(8651,8653) OR d.PID IN(8651,8653);
END;
"@)
    foreach($table in @('Skill','Quest','BuffRemain','MLM')){
        Invoke-SessionFixtureSql $Database @('-Q',"CREATE TRIGGER dbo.AuditItemEnforceMix$table ON dbo.[$table] AFTER INSERT,UPDATE,DELETE AS BEGIN SET NOCOUNT ON;INSERT dbo.ItemEnforceMixOtherAudit(TableName,InsertedRows,DeletedRows) SELECT '$table',(SELECT COUNT(*) FROM inserted),(SELECT COUNT(*) FROM deleted) WHERE EXISTS(SELECT 1 FROM inserted WHERE PID IN(8651,8653)) OR EXISTS(SELECT 1 FROM deleted WHERE PID IN(8651,8653));END;")
    }
}
function Initialize-SessionItemEnforceMixAuth([string]$Database){
    Invoke-SessionFixtureSql $Database @('-Q',"SET NOCOUNT ON;IF EXISTS(SELECT 1 FROM dbo.Login WHERE UID IN(9440,9442) OR ID='recipeacct') THROW 51000,'Item recipe Auth identity collision.',1;INSERT dbo.Login(UID,ID,PWD,Birth,[Type],ExpTime) VALUES(9440,'recipeacct',0xFE1FFCB01F79,'19800101',8,0);")
    Invoke-SessionFixtureSql $Database @('-Q',@'
CREATE TRIGGER dbo.AuditItemEnforceMixLog ON dbo.Log AFTER INSERT AS
BEGIN SET NOCOUNT ON;INSERT dbo.ItemEnforceMixLogAudit(MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4)
 SELECT MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4 FROM inserted WHERE MainType<>8 AND (ID1 IN(8651,8653) OR ID2 IN(8651,8653) OR IID IN(850000,850039));END;
'@)
}
function Write-SessionItemEnforceMixFailure([string]$Database,[string]$Directory,[string]$Label){
    $query=@'
SET NOCOUNT ON;
SELECT 'Player',* FROM dbo.Player ORDER BY PID;SELECT 'ExpectedPlayer',* FROM dbo.ItemEnforceMixExpectedPlayer ORDER BY PID;
SELECT 'Item',* FROM dbo.Item ORDER BY IID;SELECT 'ExpectedItem',* FROM dbo.ItemEnforceMixExpectedItem ORDER BY IID;
SELECT 'SaveAudit',* FROM dbo.ItemEnforceMixSaveAudit ORDER BY AuditID;SELECT 'ItemAudit',* FROM dbo.ItemEnforceMixItemAudit ORDER BY AuditID;
SELECT 'OtherAudit',* FROM dbo.ItemEnforceMixOtherAudit ORDER BY AuditID;SELECT 'LogAudit',* FROM dbo.ItemEnforceMixLogAudit ORDER BY AuditID;
SELECT 'Log',MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4 FROM dbo.Log WHERE MainType<>8 AND (ID1 IN(8651,8653) OR ID2 IN(8651,8653) OR IID IN(850000,850039));
SELECT 'Skill',* FROM dbo.Skill WHERE PID IN(8651,8653);SELECT 'Quest',* FROM dbo.Quest WHERE PID IN(8651,8653);
SELECT 'Buff',* FROM dbo.BuffRemain WHERE PID IN(8651,8653);SELECT 'MLM',* FROM dbo.MLM WHERE PID IN(8651,8653);
'@
    [IO.File]::WriteAllText((Join-Path $Directory 'item-enforce-mix-failure-query.sql'),$query,[Text.UTF8Encoding]::new($false))
    try{$rows=@(Invoke-SessionFixtureSql $Database @('-Q',$query));[IO.File]::WriteAllLines((Join-Path $Directory 'item-enforce-mix-failure-sql.txt'),[string[]]$rows,[Text.UTF8Encoding]::new($false))}catch{
        [IO.File]::WriteAllText((Join-Path $Directory 'item-enforce-mix-failure-sql-error.txt'),"$Label : $_",[Text.UTF8Encoding]::new($false))
    }
}
function Assert-SessionItemEnforceMix([string]$Database,[string]$Label,[ValidateSet('enforce-success','enforce-failure','mix-success','mix-failure','alternate-success','alternate-failure','enhancement')][string]$Profile,[string]$Directory){
    $fresh=0
    if($Profile-eq'mix-success'){
        $ids=@(Invoke-SessionFixtureSql $Database @('-Q','SET NOCOUNT ON;SELECT i.IID FROM dbo.Item i WHERE i.PID=8651 AND i.[Index]=769 AND NOT EXISTS(SELECT 1 FROM dbo.ItemEnforceMixBaselineItem b WHERE b.IID=i.IID);'))
        if($ids.Count-ne1-or![int]::TryParse([string]$ids[0],[ref]$fresh)-or$fresh-le850039){throw 'Bind exactly one newly allocated mixed weapon IID before any reset'}
    }
    $expected=Get-SessionItemEnforceMixExpected $Profile $fresh
    $finalRows=@($expected.Final|Where-Object{$_.StartsWith('8651|')}|ForEach-Object{'('+ $_.Replace('|',',')+')'})-join','
    # Only the expectation table changes here; live rows remain untouched until
    # full own/foreign/global fields, all mutations, saves and other effects pass.
    Invoke-SessionFixtureSql $Database @('-Q',"SET NOCOUNT ON;DELETE dbo.ItemEnforceMixExpectedItem WHERE PID=8651;INSERT dbo.ItemEnforceMixExpectedItem VALUES $finalRows;")
    Invoke-SessionFixtureSql $Database @('-Q',@"
SET NOCOUNT ON;
IF (SELECT [Profile] FROM dbo.ItemEnforceMixSettings)<>'$Profile' THROW 51000,'Recipe profile differs.',1;
IF EXISTS(SELECT * FROM dbo.Player WHERE PID<>4321 EXCEPT SELECT * FROM dbo.ItemEnforceMixExpectedPlayer WHERE PID<>4321) OR EXISTS(SELECT * FROM dbo.ItemEnforceMixExpectedPlayer WHERE PID<>4321 EXCEPT SELECT * FROM dbo.Player WHERE PID<>4321) OR (SELECT COUNT(*) FROM dbo.Player WHERE PID<>4321)<>(SELECT COUNT(*) FROM dbo.ItemEnforceMixExpectedPlayer WHERE PID<>4321) THROW 51000,'Recipe global full29 Player differs.',1;
IF EXISTS(SELECT * FROM dbo.Item WHERE IID NOT IN(4661,4662,4917) EXCEPT SELECT * FROM dbo.ItemEnforceMixExpectedItem WHERE IID NOT IN(4661,4662,4917)) OR EXISTS(SELECT * FROM dbo.ItemEnforceMixExpectedItem WHERE IID NOT IN(4661,4662,4917) EXCEPT SELECT * FROM dbo.Item WHERE IID NOT IN(4661,4662,4917)) OR (SELECT COUNT(*) FROM dbo.Item WHERE IID NOT IN(4661,4662,4917))<>(SELECT COUNT(*) FROM dbo.ItemEnforceMixExpectedItem WHERE IID NOT IN(4661,4662,4917)) THROW 51000,'Recipe global full17 Item differs.',1;
IF EXISTS(SELECT 1 FROM dbo.ItemEnforceMixOtherAudit) THROW 51000,'Recipe changed owned or foreign Skill/Quest/Buff/MLM.',1;
"@)
    $mutations=@(Invoke-SessionFixtureSql $Database @('-Q',"SET NOCOUNT ON;SELECT Kind,IID,COALESCE(OldRow,'<NULL>'),COALESCE(NewRow,'<NULL>') FROM dbo.ItemEnforceMixItemAudit ORDER BY IID,AuditID;"))
    $saves=@(Invoke-SessionFixtureSql $Database @('-Q',"SET NOCOUNT ON;SELECT PID,IsFullSave,COALESCE(OldRow,'<NULL>'),COALESCE(NewRow,'<NULL>') FROM dbo.ItemEnforceMixSaveAudit ORDER BY PID,AuditID;"))
    [IO.File]::WriteAllLines((Join-Path $Directory "item-enforce-mix-$Profile-$Label-mutations.txt"),[string[]]$mutations,[Text.UTF8Encoding]::new($false))
    [IO.File]::WriteAllLines((Join-Path $Directory "item-enforce-mix-$Profile-$Label-saves.txt"),[string[]]$saves,[Text.UTF8Encoding]::new($false))
    if(($mutations-join[char]10)-cne($expected.Mutations-join[char]10)){throw "$Label exact full17 target/source/wallet/reward per-IID old/new differs"}
    if(($saves-join[char]10)-cne($expected.Saves-join[char]10)){throw "$Label exact one full29 entered retirement save differs"}
    Invoke-SessionFixtureSql $Database @('-Q',@'
SET NOCOUNT ON;SET XACT_ABORT ON;BEGIN TRANSACTION;
DELETE dbo.Item WHERE PID=8651;INSERT dbo.Item SELECT * FROM dbo.ItemEnforceMixBaselineItem WHERE PID=8651;
DELETE dbo.ItemEnforceMixSaveAudit;DELETE dbo.ItemEnforceMixItemAudit;DELETE dbo.ItemEnforceMixOtherAudit;
COMMIT TRANSACTION;
'@)
    return $fresh
}
function Assert-SessionItemEnforceMixLogs([string]$Directory,[string]$Profile,[int[]]$FreshIds){
    $rows=@(Get-LogContents $Directory|Where-Object{$_-cmatch'^(normal|error) LOG_DB\('}|Where-Object{
        $parts=$_.Substring($_.IndexOf('(')+1).TrimEnd(')').Split(',');if($parts.Count-ne9){throw 'Malformed recipe nine-field audit'}
        $parts[0]-ne'8'-and($parts[2]-in@('8651','8653')-or$parts[3]-in@('8651','8653')-or([int]$parts[4]-ge850000-and[int]$parts[4]-le850039))
    })
    # Cross-IID buckets are independent; exact multiset plus per-IID SQL audit
    # chronology, not an invented global item/source/fee completion order.
    $expected=@(Get-SessionItemEnforceMixLogs $Profile $FreshIds)
    if((($rows|Sort-Object)-join[char]10)-cne(($expected|Sort-Object)-join[char]10)){throw 'Recipe exact nine-field text audit multiset differs; partial reason9 must remain silent'}
    'PASS recipe exact nine-field text audits (Data21 reason39 rebuilt-only)'
}
function Assert-SessionItemEnforceMixSqlLogs([string]$Database,[string]$Profile,[int[]]$FreshIds){
    $expected=@(Get-SessionItemEnforceMixLogs $Profile $FreshIds -Sql)
    $rows=@(Invoke-SessionFixtureSql $Database @('-Q','SET NOCOUNT ON;SELECT MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4 FROM dbo.Log WHERE MainType<>8 AND (ID1 IN(8651,8653) OR ID2 IN(8651,8653) OR IID BETWEEN 850000 AND 850039);'))
    $ordered=@(Invoke-SessionFixtureSql $Database @('-Q','SET NOCOUNT ON;SELECT MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4 FROM dbo.ItemEnforceMixLogAudit ORDER BY IID,AuditID;'))
    $sequence=0
    $wanted=@($expected|ForEach-Object{[pscustomobject]@{Iid=[int]$_.Split('|')[4];Sequence=$sequence++;Row=$_}}|Sort-Object Iid,Sequence|ForEach-Object{$_.Row})
    if((($rows|Sort-Object)-join[char]10)-cne(($expected|Sort-Object)-join[char]10)-or($ordered-join[char]10)-cne($wanted-join[char]10)){throw 'Recipe exact complete nine-field SQL multiset or per-IID audit sequence differs'}
    'PASS recipe exact nine-field SQL audits (short-clear reason39 is rebuilt contract only)'
}

function Assert-SessionItemEnforceMixGlobalBaseline([string]$Database,[string]$Label){
    # Runs after own actual-state checks/reset and the unchanged generic full17
    # and position validators/reset. There are no remaining row exclusions.
    Invoke-SessionFixtureSql $Database @('-Q',@'
SET NOCOUNT ON;
IF EXISTS(SELECT * FROM dbo.Item EXCEPT SELECT * FROM dbo.ItemEnforceMixBaselineItem) OR EXISTS(SELECT * FROM dbo.ItemEnforceMixBaselineItem EXCEPT SELECT * FROM dbo.Item) THROW 51000,'ItemEnforceMix final global full17 baseline differs.',1;
IF EXISTS(SELECT * FROM dbo.Player EXCEPT SELECT * FROM dbo.ItemEnforceMixBaselinePlayer) OR EXISTS(SELECT * FROM dbo.ItemEnforceMixBaselinePlayer EXCEPT SELECT * FROM dbo.Player) THROW 51000,'ItemEnforceMix final global full29 baseline differs.',1;
'@)
    foreach($table in @('Skill','Quest','BuffRemain','MLM')){
        Invoke-SessionFixtureSql $Database @('-Q',"SET NOCOUNT ON;IF EXISTS(SELECT * FROM dbo.[$table] EXCEPT SELECT * FROM dbo.[ItemEnforceMixBaseline$table]) OR EXISTS(SELECT * FROM dbo.[ItemEnforceMixBaseline$table] EXCEPT SELECT * FROM dbo.[$table]) OR (SELECT COUNT(*) FROM dbo.[$table])<>(SELECT COUNT(*) FROM dbo.[ItemEnforceMixBaseline$table]) THROW 51000,'Recipe unrelated whole table differs.',1;")
    }
    "PASS $Label ItemEnforceMix final global17/29/Skill/Quest/Buff/MLM baseline after exact generic reset"
}
