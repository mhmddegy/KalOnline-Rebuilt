# Strict disposable generated-quest catalog; import starts no SQL/process.
function Get-SessionGeneratedQuestBaseline {
    '8391|900300|60020|0|0|2|0|0|0|0|0|0|0|0|0|0|0'
    '8392|900339|60020|0|136|7|41|37|222|5|6|7|8|9|10|11|12'
}
function Initialize-SessionGeneratedQuest([string]$Database,[ValidateSet('weapon','armor','general','questcommon','questcommon-paid-country2','money-new','money-merge','nonplural-chain')][string]$Profile) {
    $script:GeneratedQuestChainIds=@{}
    $baseline=@(Get-SessionGeneratedQuestBaseline)
    if($Profile-eq'money-merge'){$baseline+= '8391|900301|31|0|0|5|0|0|0|0|0|0|0|0|0|0|0'}
    $values=@($baseline|ForEach-Object{'('+ $_.Replace('|',',')+')'}) -join ','
    Invoke-SessionFixtureSql $Database @('-Q', @"
SET NOCOUNT ON;SET XACT_ABORT ON;BEGIN TRANSACTION;
IF EXISTS(SELECT 1 FROM dbo.Player WHERE PID IN(8391,8392) OR UID IN(9310,9311))
 OR EXISTS(SELECT 1 FROM dbo.Item WHERE PID IN(8391,8392) OR IID IN(900300,900301,900339))
 THROW 51000,'GeneratedQuest reserved identities collide.',1;
SET IDENTITY_INSERT dbo.Player ON;
INSERT dbo.Player(UID,PID,[Name],Class,Specialty,[Level],Strength,Health,Intelligence,Wisdom,Dexterity,
 CurHP,CurMP,PUPoint,SUPoint,[Map],X,Y,Z,Face,Hair,Exp,Rage,GRole)
VALUES(9310,8391,'GenQuestFixture',0,0,2,60,1,1,1,5,149,157,0,0,0,7168,7168,0,0,0,0,0,0),
 (9311,8392,'GenQuestForeign',0,0,2,60,1,1,1,5,77,88,0,5,0,7232,7168,0,0,0,17,9,255);
SET IDENTITY_INSERT dbo.Player OFF;
INSERT dbo.Item(PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale) VALUES $values;
SELECT * INTO dbo.GenQuestBaselinePlayer FROM dbo.Player WHERE PID IN(8391,8392);
SELECT * INTO dbo.GenQuestBaselineItem FROM dbo.Item WHERE PID IN(8391,8392);
CREATE TABLE dbo.GenQuestItemAudit(AuditID int IDENTITY PRIMARY KEY,Kind char(1),IID int,OldRow varchar(512),NewRow varchar(512));
CREATE TABLE dbo.GenQuestSaveAudit(AuditID int IDENTITY PRIMARY KEY,PID int,OtherFieldsChanged bit);
CREATE TABLE dbo.GenQuestFlagAudit(AuditID int IDENTITY PRIMARY KEY,Kind char(1),PID int,Quest int,OldFlag int,NewFlag int,OldClear int,NewClear int);
CREATE TABLE dbo.GenQuestLogAudit(AuditID int IDENTITY PRIMARY KEY,MainType int,LogType int,ID1 int,ID2 int,IID int,Val1 int,Val2 int,Val3 int,Val4 int);
COMMIT TRANSACTION;
"@)
    Invoke-SessionFixtureSql $Database @('-Q', @'
CREATE TRIGGER dbo.AuditGenQuestItem ON dbo.Item AFTER INSERT,UPDATE,DELETE AS
BEGIN SET NOCOUNT ON;
INSERT dbo.GenQuestItemAudit(Kind,IID,OldRow,NewRow)
SELECT CASE WHEN d.IID IS NULL THEN 'I' WHEN i.IID IS NULL THEN 'D' ELSE 'U' END,COALESCE(i.IID,d.IID),
 CASE WHEN d.IID IS NULL THEN NULL ELSE CONCAT(d.PID,'|',d.IID,'|',d.[Index],'|',d.Prefix,'|',d.Info,'|',d.Num,'|',d.MaxEnd,'|',d.CurEnd,'|',d.SetGem,'|',d.XAttack,'|',d.XMagic,'|',d.XDefense,'|',d.XHit,'|',d.XDodge,'|',d.Protect,'|',d.Special,'|',d.Scale) END,
 CASE WHEN i.IID IS NULL THEN NULL ELSE CONCAT(i.PID,'|',i.IID,'|',i.[Index],'|',i.Prefix,'|',i.Info,'|',i.Num,'|',i.MaxEnd,'|',i.CurEnd,'|',i.SetGem,'|',i.XAttack,'|',i.XMagic,'|',i.XDefense,'|',i.XHit,'|',i.XDodge,'|',i.Protect,'|',i.Special,'|',i.Scale) END
FROM inserted i FULL OUTER JOIN deleted d ON i.IID=d.IID WHERE i.PID IN(8391,8392) OR d.PID IN(8391,8392);
END;
'@)
    Invoke-SessionFixtureSql $Database @('-Q', @'
CREATE TRIGGER dbo.AuditGenQuestSave ON dbo.Player AFTER UPDATE AS
BEGIN SET NOCOUNT ON;
INSERT dbo.GenQuestSaveAudit(PID,OtherFieldsChanged)
SELECT i.PID,CASE WHEN EXISTS(
 SELECT i.UID,i.PID,i.Admin,i.[Name],i.Class,i.Specialty,i.[Level],i.Contribute,i.Exp,i.GID,i.GRole,i.Strength,i.Health,i.Intelligence,i.Wisdom,i.Dexterity,i.CurHP,i.CurMP,i.PUPoint,i.SUPoint,i.Killed,i.[Map],i.X,i.Y,i.Z,i.Face,i.Hair,i.RevivalId,i.Rage
 EXCEPT SELECT d.UID,d.PID,d.Admin,d.[Name],d.Class,d.Specialty,d.[Level],d.Contribute,d.Exp,d.GID,d.GRole,d.Strength,d.Health,d.Intelligence,d.Wisdom,d.Dexterity,d.CurHP,d.CurMP,d.PUPoint,d.SUPoint,d.Killed,d.[Map],d.X,d.Y,d.Z,d.Face,d.Hair,d.RevivalId,d.Rage
) THEN 1 ELSE 0 END FROM inserted i JOIN deleted d ON i.PID=d.PID WHERE i.PID IN(8391,8392);
END;
'@)
    Invoke-SessionFixtureSql $Database @('-Q', @'
CREATE TRIGGER dbo.AuditGenQuestFlag ON dbo.Quest AFTER INSERT,UPDATE,DELETE AS
BEGIN SET NOCOUNT ON;
INSERT dbo.GenQuestFlagAudit(Kind,PID,Quest,OldFlag,NewFlag,OldClear,NewClear)
SELECT CASE WHEN d.PID IS NULL THEN 'I' WHEN i.PID IS NULL THEN 'D' ELSE 'U' END,COALESCE(i.PID,d.PID),COALESCE(i.Quest,d.Quest),d.Flag,i.Flag,d.[Clear],i.[Clear]
 FROM inserted i FULL OUTER JOIN deleted d ON i.PID=d.PID AND i.Quest=d.Quest WHERE i.PID IN(8391,8392) OR d.PID IN(8391,8392);
END;
'@)
}
function Initialize-SessionGeneratedQuestAuth([string]$Database) {
    Invoke-SessionFixtureSql $Database @('-Q', "SET NOCOUNT ON;IF EXISTS(SELECT 1 FROM dbo.Login WHERE UID IN(9310,9311) OR ID='genquestacct') THROW 51000,'GeneratedQuest Auth collision.',1;INSERT dbo.Login(UID,ID,PWD,Birth,[Type],ExpTime) VALUES(9310,'genquestacct',0xFE1FFCB01F79,'19800101',8,0);")
    Invoke-SessionFixtureSql $Database @('-Q', @'
CREATE TRIGGER dbo.AuditGenQuestLog ON dbo.Log AFTER INSERT AS
BEGIN SET NOCOUNT ON;
INSERT dbo.GenQuestLogAudit(MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4)
 SELECT MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4 FROM inserted WHERE MainType<>8 AND (ID1 IN(8391,8392) OR ID2 IN(8391,8392));
END;
'@)
}
function Get-SessionGeneratedQuestRow([int]$RewardId,[string]$Profile) {
    if($Profile-eq'money-merge'){if($RewardId-ne900301){throw 'Merged currency must retain its existing IID.'};return '8391|900301|31|0|0|8|0|0|0|0|0|0|0|0|0|0|0'}
    if($RewardId -le 900339){throw 'Generated reward IID must bind a newly allocated positive item.'}
    if($Profile-eq'money-new'){return "8391|$RewardId|31|0|0|3|0|0|0|0|0|0|0|0|0|0|0"}
    if($Profile -in @('general','questcommon','questcommon-paid-country2','nonplural-chain')){
        $setGem = if ($Profile -ceq 'questcommon-paid-country2') { 197 } else { 0 }
        return "8391|$RewardId|60021|0|0|3|0|0|$setGem|0|0|0|0|0|0|0|0"
    }
    if($Profile -notin @('weapon','armor')){throw 'Unknown generated reward family.'}
    "8391|$RewardId|60021|0|0|1|13|13|0|0|0|0|0|0|0|0|0"
}
function Write-SessionGeneratedQuestFailure([string]$Database,[string]$Directory,[string]$Label) {
    $query=@'
SET NOCOUNT ON;
SELECT 'Player',* FROM dbo.Player WHERE PID IN(8391,8392) ORDER BY PID;
SELECT 'BaselinePlayer',* FROM dbo.GenQuestBaselinePlayer ORDER BY PID;
SELECT 'Item',* FROM dbo.Item WHERE PID IN(8391,8392) OR IID IN(900300,900339) ORDER BY IID;
SELECT 'Mutation',* FROM dbo.GenQuestItemAudit ORDER BY AuditID;
SELECT 'Save',* FROM dbo.GenQuestSaveAudit ORDER BY AuditID;
SELECT 'Quest',* FROM dbo.Quest WHERE PID IN(8391,8392) ORDER BY PID,Quest;
SELECT 'FlagAudit',* FROM dbo.GenQuestFlagAudit ORDER BY AuditID;
SELECT 'LogAudit',* FROM dbo.GenQuestLogAudit ORDER BY AuditID;
SELECT 'Log',MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4 FROM dbo.Log WHERE MainType<>8 AND (ID1 IN(8391,8392) OR ID2 IN(8391,8392));
SELECT 'Skill',* FROM dbo.Skill WHERE PID IN(8391,8392);
SELECT 'Buff',* FROM dbo.BuffRemain WHERE PID IN(8391,8392);
SELECT 'MLM',* FROM dbo.MLM WHERE PID IN(8391,8392);
'@
    [IO.File]::WriteAllText((Join-Path $Directory 'generated-quest-failure-query.sql'),$query,[Text.UTF8Encoding]::new($false))
    try {$rows=@(Invoke-SessionFixtureSql $Database @('-Q',$query));[IO.File]::WriteAllLines((Join-Path $Directory 'generated-quest-failure-sql.txt'),[string[]]$rows,[Text.UTF8Encoding]::new($false))}catch{}
}
function Assert-SessionGeneratedQuest([string]$Database,[string]$Label,[string]$Profile,[string]$Directory) {
    $freshRows=@(Invoke-SessionFixtureSql $Database @('-Q','SET NOCOUNT ON;SELECT IID FROM dbo.Item WHERE PID=8391 AND [Index] IN(31,60021);'))
    $rewardId=0
    if($freshRows.Count -ne 1 -or ![int]::TryParse($freshRows[0],[ref]$rewardId) -or ($Profile-ne'money-merge' -and $rewardId -le 900339)){throw 'Generated quest did not leave exactly one expected reward.'}
    $reward=Get-SessionGeneratedQuestRow $rewardId $Profile
    if($Profile-eq'nonplural-chain'){
        $ids=@(Invoke-SessionFixtureSql $Database @('-Q',"SET NOCOUNT ON;SELECT IID FROM dbo.GenQuestItemAudit WHERE Kind='I' AND NewRow LIKE '8391|%|132|%' ORDER BY AuditID;SELECT IID FROM dbo.GenQuestItemAudit WHERE Kind='I' AND NewRow LIKE '8391|%|142|%' ORDER BY AuditID;"))
        $first=0;$second=0
        if($ids.Count-ne2 -or ![int]::TryParse($ids[0],[ref]$first) -or ![int]::TryParse($ids[1],[ref]$second) -or $first-le$rewardId -or $second-le$first){throw 'Expected distinct ordered nonplural quest item insertions.'}
        $script:GeneratedQuestChainIds["$rewardId"]=@($first,$second)
    }
    $baseline=@(Get-SessionGeneratedQuestBaseline)
    $expected=[Collections.Generic.List[string]]::new()
    if($Profile-eq'money-merge'){$expected.Add($reward);$expected.Add($baseline[1])}else{$expected.Add($baseline[1]);$expected.Add($reward)}
    if($Profile-eq'nonplural-chain'){$expected.Add("8391|$second|142|0|0|1|0|0|0|0|0|0|0|0|0|0|0")}
    $expected.Add("D|$($baseline[0])|")
    if($Profile-eq'money-merge'){$expected.Add("U|8391|900301|31|0|0|5|0|0|0|0|0|0|0|0|0|0|0|$reward")}else{$expected.Add("I||$reward")}
    if($Profile-eq'nonplural-chain'){
        $firstRow="8391|$first|132|0|0|1|0|0|0|0|0|0|0|0|0|0|0"
        $secondRow="8391|$second|142|0|0|1|0|0|0|0|0|0|0|0|0|0|0"
        $expected.Add("I||$firstRow");$expected.Add("D|$firstRow|");$expected.Add("I||$secondRow")
    }
    if($Profile -in @('weapon','armor')){$worn=$reward.Split('|');$worn[4]='1';$worn=$worn -join '|';$expected.Add("U|$reward|$worn");$expected.Add("U|$worn|$reward")}
    $expected.Add('8391|0');$expected.Add('8391|15020|3|1')
    $expected.Add('I|8391|15020|-1|1|-1|0');$expected.Add('U|8391|15020|1|2|0|0');$expected.Add('U|8391|15020|2|3|0|1');$expected.Add('0')
    $rows=@(Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
IF EXISTS(SELECT * FROM dbo.Player WHERE PID IN(8391,8392) EXCEPT SELECT * FROM dbo.GenQuestBaselinePlayer)
 OR EXISTS(SELECT * FROM dbo.GenQuestBaselinePlayer EXCEPT SELECT * FROM dbo.Player WHERE PID IN(8391,8392)) THROW 51000,'Generated quest full29 Player changed.',1;
SELECT PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale FROM dbo.Item WHERE PID IN(8391,8392) ORDER BY IID;
SELECT Kind,COALESCE(OldRow,''),COALESCE(NewRow,'') FROM dbo.GenQuestItemAudit ORDER BY IID,AuditID;
SELECT PID,OtherFieldsChanged FROM dbo.GenQuestSaveAudit ORDER BY AuditID;
SELECT PID,Quest,Flag,[Clear] FROM dbo.Quest WHERE PID IN(8391,8392) ORDER BY PID,Quest;
SELECT Kind,PID,Quest,COALESCE(OldFlag,-1),COALESCE(NewFlag,-1),COALESCE(OldClear,-1),COALESCE(NewClear,-1) FROM dbo.GenQuestFlagAudit ORDER BY AuditID;
SELECT (SELECT COUNT(*) FROM dbo.Skill WHERE PID IN(8391,8392))+(SELECT COUNT(*) FROM dbo.BuffRemain WHERE PID IN(8391,8392))+(SELECT COUNT(*) FROM dbo.MLM WHERE PID IN(8391,8392));
'@))
    [IO.File]::WriteAllLines((Join-Path $Directory ("generated-quest-$Profile-$Label-sql.txt")),[string[]]$rows,[Text.UTF8Encoding]::new($false))
    if(($rows -join "`n") -cne ($expected -join "`n")){throw "$Label generated $Profile full17 mutations/quest progress/save/foreign checks differ: $($rows -join ', ')"}
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;SET XACT_ABORT ON;BEGIN TRANSACTION;
DELETE dbo.Item WHERE PID IN(8391,8392);
INSERT dbo.Item(PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale) SELECT * FROM dbo.GenQuestBaselineItem;
DELETE dbo.Quest WHERE PID IN(8391,8392);
DELETE dbo.GenQuestItemAudit;DELETE dbo.GenQuestSaveAudit;DELETE dbo.GenQuestFlagAudit;COMMIT TRANSACTION;
'@)
    return $rewardId
}
function Get-SessionGeneratedQuestLogs([int[]]$RewardIds,[string]$Profile,[switch]$Sql) {
    foreach($rewardId in $RewardIds){
        $quantity=if($Profile -in @('general','questcommon','questcommon-paid-country2','money-new','money-merge','nonplural-chain')){3}else{1}
        $rewardIndex=if($Profile -in @('money-new','money-merge')){31}else{60021}
        $rewardType=if($Profile-eq'money-merge'){4}else{2}
        $rows=@('7|16|8391|0|0|15020|1|0|0','1|16|8391|0|900300|60020|2|0|0','7|16|8391|0|0|15020|2|0|0',"$rewardType|16|8391|0|$rewardId|$rewardIndex|$quantity|0|0",'7|16|8391|0|0|15020|3|1|0')
        if($Profile-eq'nonplural-chain'){
            $ids=$script:GeneratedQuestChainIds["$rewardId"]
            if(!$ids -or $ids.Count-ne2){throw "Missing chain IID binding for reward $rewardId."}
            $rows+=@("2|16|8391|0|$($ids[0])|132|1|0|0","1|16|8391|0|$($ids[0])|132|1|0|0","2|16|8391|0|$($ids[1])|142|1|0|0")
        }
        foreach($row in $rows){if($Sql){$row}else{'normal LOG_DB('+$row.Replace('|',',')+')'}}
    }
}
function Assert-SessionGeneratedQuestLogs([string]$Directory,[int[]]$RewardIds,[string]$Profile) {
    $rows=@(Get-LogContents $Directory|Where-Object{$_ -cmatch '^(normal|error) LOG_DB\('}|Where-Object{$parts=$_.Substring($_.IndexOf('(')+1).TrimEnd(')').Split(',');if($parts.Count -ne 9){throw 'Malformed generated quest audit'};$parts[2] -in @('8391','8392') -or $parts[3] -in @('8391','8392')})
    $expected=@(Get-SessionGeneratedQuestLogs $RewardIds $Profile)
    if((($rows|Sort-Object) -join "`n") -cne (($expected|Sort-Object) -join "`n")){throw 'Generated quest all-nine-field text audits differ.'}
    'PASS five exact generated quest item/flag text audits per harness'
}
function Assert-SessionGeneratedQuestSqlLogs([string]$Database,[int[]]$RewardIds,[string]$Profile) {
    $rows=@(Invoke-SessionFixtureSql $Database @('-Q','SET NOCOUNT ON;SELECT MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4 FROM dbo.Log WHERE MainType<>8 AND (ID1 IN(8391,8392) OR ID2 IN(8391,8392));'))
    $expected=@(Get-SessionGeneratedQuestLogs $RewardIds $Profile -Sql)
    if((($rows|Sort-Object) -join "`n") -cne (($expected|Sort-Object) -join "`n")){throw 'Generated quest all-nine-field SQL audits differ.'}
    $ordered=@(Invoke-SessionFixtureSql $Database @('-Q','SET NOCOUNT ON;SELECT MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4 FROM dbo.GenQuestLogAudit ORDER BY IID,AuditID;'))
    $indexed=for($n=0;$n -lt $expected.Count;++$n){[pscustomobject]@{Iid=[int]$expected[$n].Split('|')[4];Ordinal=$n;Row=$expected[$n]}}
    $sorted=@($indexed|Sort-Object Iid,Ordinal|Select-Object -ExpandProperty Row)
    if(($ordered -join "`n") -cne ($sorted -join "`n")){throw 'Generated quest per-key audit order differs.'}
    'PASS five exact generated quest SQL audits and per-key order per harness'
}
