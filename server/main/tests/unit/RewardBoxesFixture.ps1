# Four independent rebuilt SQL catalogs. Import defines functions only.
# Literal rewards below come from PE-verified REWARD-TABLES.json and the
# independently calculated shared RNG words, never the production classifier.
function Get-SessionRewardBoxesCase([ValidateSet('small-regular','small-alternate','large-regular','large-alternate')][string]$Profile){
    switch($Profile){
        small-regular {[pscustomobject]@{Opcode=76;Selector=0;Source=663;Quantity=2;Seed=12;Raw=4103119378L;Roll=19379;Band='4451..19450';Reward=517;Amount=1;Fresh=$true;Money=$false}}
        small-alternate {[pscustomobject]@{Opcode=76;Selector=1;Source=664;Quantity=1;Seed=2;Raw=2689855336L;Roll=55337;Band='39451..74450';Reward=31;Amount=1000;Fresh=$true;Money=$true}}
        large-regular {[pscustomobject]@{Opcode=77;Selector=0;Source=689;Quantity=2;Seed=0;Raw=4125189446L;Roll=447;Band='201..550';Reward=31;Amount=20000;Fresh=$false;Money=$true}}
        large-alternate {[pscustomobject]@{Opcode=77;Selector=1;Source=690;Quantity=1;Seed=10;Raw=1243486192L;Roll=193;Band='1..200';Reward=48;Amount=100;Fresh=$false;Money=$false}}
    }
}
function Get-SessionRewardBoxesItems([ValidateSet('small-regular','small-alternate','large-regular','large-alternate')][string]$Profile){
    $case=Get-SessionRewardBoxesCase $Profile
    "8621|980000|$($case.Source)|0|136|$($case.Quantity)|0|0|197|0|0|0|0|0|0|0|0"
    if(!$case.Fresh){
        if($case.Money){'8621|980010|31|0|200|500|13|12|222|1|2|3|4|1|6|7|8'}
        else{'8621|980010|48|7|0|7|13|12|222|1|2|3|4|1|6|7|8'}
    }
    '8622|980099|638|7|200|19|13|12|222|1|2|3|4|1|6|7|8'
}
function Get-SessionRewardBoxesPlayer([switch]$Foreign){
    if($Foreign){'9541|8622|0|RewardOther|0|0|2|0|17|0|255|60|1|1|1|5|77|88|0|5|0|0|19488|7168|0|6|8|0|9'}
    else{'9540|8621|0|RewardBoxA|0|0|2|0|0|0|0|60|1|1|1|5|149|157|17|7|0|0|19456|7168|0|4|7|0|0'}
}
function Get-SessionRewardBoxesExpected([ValidateSet('small-regular','small-alternate','large-regular','large-alternate')][string]$Profile,[int]$Fresh=0){
    $case=Get-SessionRewardBoxesCase $Profile;$baseline=@(Get-SessionRewardBoxesItems $Profile)
    $rows=@{};foreach($row in $baseline){$rows[[int]$row.Split('|')[1]]=$row}
    $mutations=[Collections.Generic.List[object]]::new();$logs=[Collections.Generic.List[string]]::new()
    $old=$rows[980000]
    if($case.Quantity-eq1){
        $rows.Remove(980000);$mutations.Add([pscustomobject]@{Iid=980000;Text="D|980000|$old|<NULL>"})
        $logs.Add("1|9|8621|0|980000|$($case.Source)|1|50432|0")
    }else{
        $parts=$old.Split('|');$parts[5]='1';$new=$parts-join'|';$rows[980000]=$new
        $mutations.Add([pscustomobject]@{Iid=980000;Text="U|980000|$old|$new"})
        # Fresh F5 414246/41424A suppresses partial quantity reason9 audits.
    }
    if($case.Fresh){
        if($Fresh){
            $reward="8621|$Fresh|$($case.Reward)|0|0|$($case.Amount)|0|0|0|0|0|0|0|0|0|0|0"
            $rows[$Fresh]=$reward;$mutations.Add([pscustomobject]@{Iid=$Fresh;Text="I|$Fresh|<NULL>|$reward"})
            $logs.Add("2|2|8621|0|$Fresh|$($case.Reward)|$($case.Amount)|0|0")
        }
    }else{
        if($Fresh){throw 'Merged reward must not allocate a fresh IID'}
        $old=$rows[980010];$parts=$old.Split('|');$parts[5]=[string]([int]$parts[5]+$case.Amount);$new=$parts-join'|';$rows[980010]=$new
        $mutations.Add([pscustomobject]@{Iid=980010;Text="U|980010|$old|$new"})
        $logs.Add("4|2|8621|0|980010|$($case.Reward)|$($case.Amount)|0|0")
    }
    $owner=Get-SessionRewardBoxesPlayer
    [pscustomobject]@{Case=$case;Baseline=$baseline;Final=@($rows.Keys|Sort-Object|ForEach-Object{$rows[$_]});Mutations=@($mutations|Sort-Object Iid|ForEach-Object{$_.Text});Logs=$logs.ToArray();Saves=@("8621|1|$owner|$owner");Owner=$owner;Foreign=(Get-SessionRewardBoxesPlayer -Foreign);Fresh=$Fresh}
}
function Get-SessionRewardBoxesLogs([string]$Profile,[int[]]$FreshIds,[switch]$Sql){
    foreach($fresh in $FreshIds){foreach($row in (Get-SessionRewardBoxesExpected $Profile $fresh).Logs){if($Sql){$row}else{'normal LOG_DB('+$row.Replace('|',',')+')'}}}
}

function Get-SessionRewardBoxesRowExpression([string]$Alias,[ValidateSet('Player','Item')][string]$Kind){
    $columns=if($Kind-eq'Player'){@('UID','PID','Admin','Name','Class','Specialty','Level','Contribute','Exp','GID','GRole','Strength','Health','Intelligence','Wisdom','Dexterity','CurHP','CurMP','PUPoint','SUPoint','Killed','Map','X','Y','Z','Face','Hair','RevivalId','Rage')}
        else{@('PID','IID','Index','Prefix','Info','Num','MaxEnd','CurEnd','SetGem','XAttack','XMagic','XDefense','XHit','XDodge','Protect','Special','Scale')}
    'CONCAT('+ (($columns|ForEach-Object{"$Alias.[$_]"})-join",'|',")+')'
}
function Initialize-SessionRewardBoxes([string]$Database,[ValidateSet('small-regular','small-alternate','large-regular','large-alternate')][string]$Profile){
    $items=@(Get-SessionRewardBoxesItems $Profile|ForEach-Object{'('+ $_.Replace('|',',')+')'})-join','
    Invoke-SessionFixtureSql $Database @('-Q',@"
SET NOCOUNT ON;SET XACT_ABORT ON;BEGIN TRANSACTION;
IF EXISTS(SELECT 1 FROM dbo.Player WHERE UID IN(9540,9541) OR PID IN(8621,8622) OR [Name] IN('RewardBoxA','RewardOther'))
 OR EXISTS(SELECT 1 FROM dbo.Item WHERE IID BETWEEN 980000 AND 980099 OR PID IN(8621,8622))
 THROW 51000,'Reward box fixture identities collide.',1;
SET IDENTITY_INSERT dbo.Player ON;
INSERT dbo.Player(UID,PID,[Name],Class,Specialty,[Level],GRole,Strength,Health,Intelligence,Wisdom,Dexterity,
 CurHP,CurMP,PUPoint,SUPoint,[Map],X,Y,Z,Face,Hair,Exp,Rage)
VALUES(9540,8621,'RewardBoxA',0,0,2,0,60,1,1,1,5,149,157,17,7,0,19456,7168,0,4,7,0,0),
 (9541,8622,'RewardOther',0,0,2,255,60,1,1,1,5,77,88,0,5,0,19488,7168,0,6,8,17,9);
SET IDENTITY_INSERT dbo.Player OFF;
INSERT dbo.Item(PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale) VALUES $items;
SELECT * INTO dbo.RewardBoxesBaselinePlayer FROM dbo.Player;SELECT * INTO dbo.RewardBoxesExpectedPlayer FROM dbo.Player;

SELECT * INTO dbo.RewardBoxesBaselineItem FROM dbo.Item;SELECT * INTO dbo.RewardBoxesExpectedItem FROM dbo.Item;
SELECT * INTO dbo.RewardBoxesBaselineSkill FROM dbo.Skill;SELECT * INTO dbo.RewardBoxesBaselineQuest FROM dbo.Quest;SELECT * INTO dbo.RewardBoxesBaselineBuffRemain FROM dbo.BuffRemain;SELECT * INTO dbo.RewardBoxesBaselineMLM FROM dbo.MLM;

CREATE TABLE dbo.RewardBoxesSettings([Profile] varchar(32));INSERT dbo.RewardBoxesSettings VALUES('$Profile');
CREATE TABLE dbo.RewardBoxesSaveAudit(AuditID int IDENTITY PRIMARY KEY,PID int,IsFullSave bit,OldRow varchar(1024),NewRow varchar(1024));
CREATE TABLE dbo.RewardBoxesItemAudit(AuditID int IDENTITY PRIMARY KEY,Kind char(1),IID int,OldRow varchar(512),NewRow varchar(512));
CREATE TABLE dbo.RewardBoxesOtherAudit(AuditID int IDENTITY PRIMARY KEY,TableName varchar(16),InsertedRows int,DeletedRows int);
CREATE TABLE dbo.RewardBoxesLogAudit(AuditID int IDENTITY PRIMARY KEY,MainType int,LogType int,ID1 int,ID2 int,IID int,Val1 int,Val2 int,Val3 int,Val4 int);
COMMIT TRANSACTION;
"@)
    $oldPlayer=Get-SessionRewardBoxesRowExpression d Player;$newPlayer=Get-SessionRewardBoxesRowExpression i Player
    Invoke-SessionFixtureSql $Database @('-Q',@"
CREATE TRIGGER dbo.AuditRewardBoxesPlayer ON dbo.Player AFTER INSERT,UPDATE,DELETE AS
BEGIN SET NOCOUNT ON;DECLARE @full bit=0;IF UPDATE([Level]) SET @full=1;
 INSERT dbo.RewardBoxesSaveAudit(PID,IsFullSave,OldRow,NewRow)
 SELECT COALESCE(i.PID,d.PID),@full,CASE WHEN d.PID IS NULL THEN NULL ELSE $oldPlayer END,CASE WHEN i.PID IS NULL THEN NULL ELSE $newPlayer END
 FROM inserted i FULL OUTER JOIN deleted d ON i.PID=d.PID WHERE COALESCE(i.PID,d.PID) IN(8621,8622);
END;
"@)
    $oldItem=Get-SessionRewardBoxesRowExpression d Item;$newItem=Get-SessionRewardBoxesRowExpression i Item
    # Generic baseline's unrelated three item mutations remain covered by the
    # unchanged harness validator/reset before this catalog's global gate.
    Invoke-SessionFixtureSql $Database @('-Q',@"
CREATE TRIGGER dbo.AuditRewardBoxesItem ON dbo.Item AFTER INSERT,UPDATE,DELETE AS
BEGIN SET NOCOUNT ON;
 INSERT dbo.RewardBoxesItemAudit(Kind,IID,OldRow,NewRow)
 SELECT CASE WHEN d.IID IS NULL THEN 'I' WHEN i.IID IS NULL THEN 'D' ELSE 'U' END,COALESCE(i.IID,d.IID),
 CASE WHEN d.IID IS NULL THEN NULL ELSE $oldItem END,CASE WHEN i.IID IS NULL THEN NULL ELSE $newItem END
 FROM inserted i FULL OUTER JOIN deleted d ON i.IID=d.IID
 WHERE COALESCE(i.IID,d.IID) IN(980000,980099) OR i.PID IN(8621,8622) OR d.PID IN(8621,8622);
END;
"@)
    foreach($table in @('Skill','Quest','BuffRemain','MLM')){
        Invoke-SessionFixtureSql $Database @('-Q',"CREATE TRIGGER dbo.AuditRewardBoxes$table ON dbo.[$table] AFTER INSERT,UPDATE,DELETE AS BEGIN SET NOCOUNT ON;INSERT dbo.RewardBoxesOtherAudit(TableName,InsertedRows,DeletedRows) SELECT '$table',(SELECT COUNT(*) FROM inserted),(SELECT COUNT(*) FROM deleted) WHERE EXISTS(SELECT 1 FROM inserted WHERE PID IN(8621,8622)) OR EXISTS(SELECT 1 FROM deleted WHERE PID IN(8621,8622));END;")
    }
}
function Initialize-SessionRewardBoxesAuth([string]$Database){
    Invoke-SessionFixtureSql $Database @('-Q',"SET NOCOUNT ON;IF EXISTS(SELECT 1 FROM dbo.Login WHERE UID IN(9540,9541) OR ID='rewardboxa') THROW 51000,'Reward box Auth identity collision.',1;INSERT dbo.Login(UID,ID,PWD,Birth,[Type],ExpTime) VALUES(9540,'rewardboxa',0xFE1FFCB01F79,'19800101',8,0);")
    Invoke-SessionFixtureSql $Database @('-Q',@'
CREATE TRIGGER dbo.AuditRewardBoxesLog ON dbo.Log AFTER INSERT AS
BEGIN SET NOCOUNT ON;INSERT dbo.RewardBoxesLogAudit(MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4)
 SELECT MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4 FROM inserted WHERE MainType<>8 AND (ID1 IN(8621,8622) OR ID2 IN(8621,8622) OR IID IN(980000,980099));END;
'@)
}
function Write-SessionRewardBoxesFailure([string]$Database,[string]$Directory,[string]$Label){
    $query=@'
SET NOCOUNT ON;
SELECT 'Player',* FROM dbo.Player ORDER BY PID;SELECT 'ExpectedPlayer',* FROM dbo.RewardBoxesExpectedPlayer ORDER BY PID;
SELECT 'Item',* FROM dbo.Item ORDER BY IID;SELECT 'ExpectedItem',* FROM dbo.RewardBoxesExpectedItem ORDER BY IID;
SELECT 'SaveAudit',* FROM dbo.RewardBoxesSaveAudit ORDER BY AuditID;SELECT 'ItemAudit',* FROM dbo.RewardBoxesItemAudit ORDER BY AuditID;
SELECT 'OtherAudit',* FROM dbo.RewardBoxesOtherAudit ORDER BY AuditID;SELECT 'LogAudit',* FROM dbo.RewardBoxesLogAudit ORDER BY AuditID;
SELECT 'Log',MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4 FROM dbo.Log WHERE MainType<>8 AND (ID1 IN(8621,8622) OR ID2 IN(8621,8622) OR IID IN(980000,980099));
SELECT 'Skill',* FROM dbo.Skill WHERE PID IN(8621,8622);SELECT 'Quest',* FROM dbo.Quest WHERE PID IN(8621,8622);
SELECT 'Buff',* FROM dbo.BuffRemain WHERE PID IN(8621,8622);SELECT 'MLM',* FROM dbo.MLM WHERE PID IN(8621,8622);
'@
    [IO.File]::WriteAllText((Join-Path $Directory 'reward-boxes-failure-query.sql'),$query,[Text.UTF8Encoding]::new($false))
    try{$rows=@(Invoke-SessionFixtureSql $Database @('-Q',$query));[IO.File]::WriteAllLines((Join-Path $Directory 'reward-boxes-failure-sql.txt'),[string[]]$rows,[Text.UTF8Encoding]::new($false))}catch{
        [IO.File]::WriteAllText((Join-Path $Directory 'reward-boxes-failure-sql-error.txt'),"$Label : $_",[Text.UTF8Encoding]::new($false))
    }
}
function Assert-SessionRewardBoxes([string]$Database,[string]$Label,[ValidateSet('small-regular','small-alternate','large-regular','large-alternate')][string]$Profile,[string]$Directory){
    $fresh=0
    $case=Get-SessionRewardBoxesCase $Profile
    if($case.Fresh){
        $ids=@(Invoke-SessionFixtureSql $Database @('-Q',"SET NOCOUNT ON;SELECT i.IID FROM dbo.Item i WHERE i.PID=8621 AND i.[Index]=$($case.Reward) AND NOT EXISTS(SELECT 1 FROM dbo.RewardBoxesBaselineItem b WHERE b.IID=i.IID);"))
        if($ids.Count-ne1-or![int]::TryParse([string]$ids[0],[ref]$fresh)-or$fresh-le980099){throw 'Bind exactly one newly allocated box reward IID before any reset'}
    }
    $expected=Get-SessionRewardBoxesExpected $Profile $fresh
    $finalRows=@($expected.Final|Where-Object{$_.StartsWith('8621|')}|ForEach-Object{'('+ $_.Replace('|',',')+')'})-join','
    # Only the expectation table changes here; live rows remain untouched until
    # full own/foreign/global fields, all mutations, saves and other effects pass.
    Invoke-SessionFixtureSql $Database @('-Q',"SET NOCOUNT ON;DELETE dbo.RewardBoxesExpectedItem WHERE PID=8621;INSERT dbo.RewardBoxesExpectedItem VALUES $finalRows;")
    Invoke-SessionFixtureSql $Database @('-Q',@"
SET NOCOUNT ON;
IF (SELECT [Profile] FROM dbo.RewardBoxesSettings)<>'$Profile' THROW 51000,'Reward box profile differs.',1;
IF EXISTS(SELECT * FROM dbo.Player WHERE PID<>4321 EXCEPT SELECT * FROM dbo.RewardBoxesExpectedPlayer WHERE PID<>4321) OR EXISTS(SELECT * FROM dbo.RewardBoxesExpectedPlayer WHERE PID<>4321 EXCEPT SELECT * FROM dbo.Player WHERE PID<>4321) OR (SELECT COUNT(*) FROM dbo.Player WHERE PID<>4321)<>(SELECT COUNT(*) FROM dbo.RewardBoxesExpectedPlayer WHERE PID<>4321) THROW 51000,'Reward box global full29 Player differs.',1;
IF EXISTS(SELECT * FROM dbo.Item WHERE IID NOT IN(4661,4662,4917) EXCEPT SELECT * FROM dbo.RewardBoxesExpectedItem WHERE IID NOT IN(4661,4662,4917)) OR EXISTS(SELECT * FROM dbo.RewardBoxesExpectedItem WHERE IID NOT IN(4661,4662,4917) EXCEPT SELECT * FROM dbo.Item WHERE IID NOT IN(4661,4662,4917)) OR (SELECT COUNT(*) FROM dbo.Item WHERE IID NOT IN(4661,4662,4917))<>(SELECT COUNT(*) FROM dbo.RewardBoxesExpectedItem WHERE IID NOT IN(4661,4662,4917)) THROW 51000,'Reward box global full17 Item differs.',1;
IF EXISTS(SELECT 1 FROM dbo.RewardBoxesOtherAudit) THROW 51000,'Reward box changed owned or foreign Skill/Quest/Buff/MLM.',1;
"@)
    $mutations=@(Invoke-SessionFixtureSql $Database @('-Q',"SET NOCOUNT ON;SELECT Kind,IID,COALESCE(OldRow,'<NULL>'),COALESCE(NewRow,'<NULL>') FROM dbo.RewardBoxesItemAudit ORDER BY IID,AuditID;"))
    $saves=@(Invoke-SessionFixtureSql $Database @('-Q',"SET NOCOUNT ON;SELECT PID,IsFullSave,COALESCE(OldRow,'<NULL>'),COALESCE(NewRow,'<NULL>') FROM dbo.RewardBoxesSaveAudit ORDER BY PID,AuditID;"))
    [IO.File]::WriteAllLines((Join-Path $Directory "reward-boxes-$Profile-$Label-mutations.txt"),[string[]]$mutations,[Text.UTF8Encoding]::new($false))
    [IO.File]::WriteAllLines((Join-Path $Directory "reward-boxes-$Profile-$Label-saves.txt"),[string[]]$saves,[Text.UTF8Encoding]::new($false))
    if(($mutations-join[char]10)-cne($expected.Mutations-join[char]10)){throw "$Label exact full17 source/reward/merge target per-IID old/new differs"}
    if(($saves-join[char]10)-cne($expected.Saves-join[char]10)){throw "$Label exact one full29 entered retirement save differs"}
    Invoke-SessionFixtureSql $Database @('-Q',@'
SET NOCOUNT ON;SET XACT_ABORT ON;BEGIN TRANSACTION;
DELETE dbo.Item WHERE PID=8621;INSERT dbo.Item SELECT * FROM dbo.RewardBoxesBaselineItem WHERE PID=8621;
DELETE dbo.RewardBoxesSaveAudit;DELETE dbo.RewardBoxesItemAudit;DELETE dbo.RewardBoxesOtherAudit;
COMMIT TRANSACTION;
'@)
    return $fresh
}
function Assert-SessionRewardBoxesLogs([string]$Directory,[string]$Profile,[int[]]$FreshIds){
    $rows=@(Get-LogContents $Directory|Where-Object{$_-cmatch'^(normal|error) LOG_DB\('}|Where-Object{
        $parts=$_.Substring($_.IndexOf('(')+1).TrimEnd(')').Split(',');if($parts.Count-ne9){throw 'Malformed reward box nine-field audit'}
        $parts[0]-ne'8'-and($parts[2]-in@('8621','8622')-or$parts[3]-in@('8621','8622')-or([int]$parts[4]-ge980000-and[int]$parts[4]-le980099))
    })
    # Cross-IID buckets are independent; exact multiset plus per-IID SQL audit
    # chronology, not an invented global item/source/fee completion order.
    $expected=@(Get-SessionRewardBoxesLogs $Profile $FreshIds)
    if((($rows|Sort-Object)-join[char]10)-cne(($expected|Sort-Object)-join[char]10)){throw 'Reward box exact nine-field text audit multiset differs; partial reason9 must remain silent'}
    'PASS reward box exact nine-field text audits'
}
function Assert-SessionRewardBoxesSqlLogs([string]$Database,[string]$Profile,[int[]]$FreshIds){
    $expected=@(Get-SessionRewardBoxesLogs $Profile $FreshIds -Sql)
    $rows=@(Invoke-SessionFixtureSql $Database @('-Q','SET NOCOUNT ON;SELECT MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4 FROM dbo.Log WHERE MainType<>8 AND (ID1 IN(8621,8622) OR ID2 IN(8621,8622) OR IID BETWEEN 980000 AND 980099);'))
    $ordered=@(Invoke-SessionFixtureSql $Database @('-Q','SET NOCOUNT ON;SELECT MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4 FROM dbo.RewardBoxesLogAudit ORDER BY IID,AuditID;'))
    $sequence=0
    $wanted=@($expected|ForEach-Object{[pscustomobject]@{Iid=[int]$_.Split('|')[4];Sequence=$sequence++;Row=$_}}|Sort-Object Iid,Sequence|ForEach-Object{$_.Row})
    if((($rows|Sort-Object)-join[char]10)-cne(($expected|Sort-Object)-join[char]10)-or($ordered-join[char]10)-cne($wanted-join[char]10)){throw 'Reward box exact complete nine-field SQL multiset or per-IID audit sequence differs'}
    'PASS reward box exact nine-field SQL audits'
}

function Assert-SessionRewardBoxesGlobalBaseline([string]$Database,[string]$Label){
    # Runs after own actual-state checks/reset and the unchanged generic full17
    # and position validators/reset. There are no remaining row exclusions.
    Invoke-SessionFixtureSql $Database @('-Q',@'
SET NOCOUNT ON;
IF EXISTS(SELECT * FROM dbo.Item EXCEPT SELECT * FROM dbo.RewardBoxesBaselineItem) OR EXISTS(SELECT * FROM dbo.RewardBoxesBaselineItem EXCEPT SELECT * FROM dbo.Item) THROW 51000,'RewardBoxes final global full17 baseline differs.',1;
IF EXISTS(SELECT * FROM dbo.Player EXCEPT SELECT * FROM dbo.RewardBoxesBaselinePlayer) OR EXISTS(SELECT * FROM dbo.RewardBoxesBaselinePlayer EXCEPT SELECT * FROM dbo.Player) THROW 51000,'RewardBoxes final global full29 baseline differs.',1;
'@)
    foreach($table in @('Skill','Quest','BuffRemain','MLM')){
        Invoke-SessionFixtureSql $Database @('-Q',"SET NOCOUNT ON;IF EXISTS(SELECT * FROM dbo.[$table] EXCEPT SELECT * FROM dbo.[RewardBoxesBaseline$table]) OR EXISTS(SELECT * FROM dbo.[RewardBoxesBaseline$table] EXCEPT SELECT * FROM dbo.[$table]) OR (SELECT COUNT(*) FROM dbo.[$table])<>(SELECT COUNT(*) FROM dbo.[RewardBoxesBaseline$table]) THROW 51000,'Reward box unrelated whole table differs.',1;")
    }
    "PASS $Label RewardBoxes final global17/29/Skill/Quest/Buff/MLM baseline after exact generic reset"
}
