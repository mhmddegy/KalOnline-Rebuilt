function Initialize-SessionDiceEvent([string]$Database){
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;SET XACT_ABORT ON;BEGIN TRANSACTION;
IF EXISTS(SELECT 1 FROM dbo.Player WHERE PID IN(8649,8650) OR UID IN(9480,9481)) OR EXISTS(SELECT 1 FROM dbo.Item WHERE IID IN(981090,981091,981099)) THROW 51000,'Dice fixture identity collision.',1;
SET IDENTITY_INSERT dbo.Player ON;
INSERT dbo.Player(UID,PID,[Name],Class,Specialty,[Level],GRole,Strength,Health,Intelligence,Wisdom,Dexterity,CurHP,CurMP,PUPoint,SUPoint,[Map],X,Y,Z,Face,Hair,Exp,Rage)
VALUES(9480,8649,'DiceFixture',0,0,10,0,60,1,1,1,5,288,221,0,0,0,19456,7168,0,4,7,0,0),
 (9481,8650,'DiceForeign',0,0,2,255,60,1,1,1,5,77,88,0,5,0,19488,7168,0,6,8,17,9);
SET IDENTITY_INSERT dbo.Player OFF;
INSERT dbo.Item(PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale)
VALUES(8649,981090,649,0,0,100,0,0,197,0,0,0,0,0,0,0,0),(8649,981091,31,0,0,100,0,0,197,0,0,0,0,0,0,0,0),
 (8650,981099,649,7,200,19,13,12,222,1,2,3,4,1,6,7,8);
SELECT * INTO dbo.DiceBaselinePlayer FROM dbo.Player;SELECT * INTO dbo.DiceBaselineItem FROM dbo.Item;
CREATE TABLE dbo.DiceItemAudit(AuditID int IDENTITY PRIMARY KEY,IID int,OldNum int,NewNum int);
CREATE TABLE dbo.DicePlayerAudit(AuditID int IDENTITY PRIMARY KEY,PID int);
COMMIT TRANSACTION;
'@)
    Invoke-SessionFixtureSql $Database @('-Q', @'
CREATE TRIGGER dbo.AuditDiceItem ON dbo.Item AFTER UPDATE AS BEGIN SET NOCOUNT ON;
 INSERT dbo.DiceItemAudit(IID,OldNum,NewNum) SELECT i.IID,d.Num,i.Num FROM inserted i JOIN deleted d ON i.IID=d.IID WHERE i.IID IN(981090,981091,981099);
END;
'@)
    Invoke-SessionFixtureSql $Database @('-Q', @'
CREATE TRIGGER dbo.AuditDicePlayer ON dbo.Player AFTER UPDATE AS BEGIN SET NOCOUNT ON;
 INSERT dbo.DicePlayerAudit(PID) SELECT PID FROM inserted WHERE PID IN(8649,8650);
END;
'@)
}
function Initialize-SessionDiceEventAuth([string]$Database){Invoke-SessionFixtureSql $Database @('-Q',"SET NOCOUNT ON;IF EXISTS(SELECT 1 FROM dbo.Login WHERE UID IN(9480,9481) OR ID='respecacct') THROW 51000,'Dice login collision.',1;INSERT dbo.Login(UID,ID,PWD,Birth,[Type],ExpTime) VALUES(9480,'respecacct',0xFE1FFCB01F79,'19800101',8,0);")}
function Assert-SessionDiceEvent([string]$Database,[string]$Label,[string]$Work,[string]$Directory){
    $lines=@([IO.File]::ReadAllLines((Join-Path $Work 'dice-event-sql-result.txt')));if(!$lines.Count){throw 'Missing bounded dice result.'}
    $head=$lines[0].Split('|');if($head.Count -ne 4 -or @($head|Where-Object{$_ -cnotmatch '^\d+$'}).Count){throw 'Malformed dice result header.'}
    $rounds=[int]$head[0];$wins=[int]$head[1];$tokens=[int]$head[2];$money=[int]$head[3]
    if($rounds -lt 4 -or $rounds -gt 20 -or $lines.Count -ne $rounds+1 -or $tokens -ne 100-2*$rounds -or !$wins -or $wins -ge $rounds){throw 'Dice result bounds differ.'}
    $payouts=[Collections.Generic.List[int]]::new()
    for($i=0;$i -lt $rounds;++$i){$f=$lines[$i+1].Split('|');if($f.Count -ne 5 -or @($f|Where-Object{$_ -cnotmatch '^\d+$'}).Count){throw 'Malformed dice round.'};$choice=[int]$f[0];$stake=[int]$f[1];$a=[int]$f[2];$b=[int]$f[3];$payout=[int]$f[4];$sum=$a+$b
        if($choice -ne $i%4 -or $stake -ne 2 -or $a -lt 1 -or $a -gt 6 -or $b -lt 1 -or $b -gt 6){throw 'Invalid dice round inputs.'}
        $multiplier=switch($choice){0 {if($sum -le 6){500}else{0}} 1 {if($sum -ge 7){500}else{0}} 2 {if($sum -eq 7){3000}else{0}} 3 {if($sum -in @(2,12)){10000}else{0}}}
        if($payout -ne 2*$multiplier){throw 'Dice payout does not match observed dice.'};if($payout){$payouts.Add($payout)}
    }
    if($payouts.Count -ne $wins -or (100+($payouts|Measure-Object -Sum).Sum) -ne $money){throw 'Dice payout totals differ.'}
    $rows=@(Invoke-SessionFixtureSql $Database @('-Q',@"
SET NOCOUNT ON;SELECT * INTO #ExpectedItem FROM dbo.DiceBaselineItem;UPDATE #ExpectedItem SET Num=$tokens WHERE IID=981090;UPDATE #ExpectedItem SET Num=$money WHERE IID=981091;
IF EXISTS(SELECT * FROM dbo.Player WHERE PID<>4321 EXCEPT SELECT * FROM dbo.DiceBaselinePlayer WHERE PID<>4321) OR EXISTS(SELECT * FROM dbo.DiceBaselinePlayer WHERE PID<>4321 EXCEPT SELECT * FROM dbo.Player WHERE PID<>4321)
 OR EXISTS(SELECT * FROM dbo.Item WHERE IID NOT IN(4661,4662,4917) EXCEPT SELECT * FROM #ExpectedItem WHERE IID NOT IN(4661,4662,4917)) OR EXISTS(SELECT * FROM #ExpectedItem WHERE IID NOT IN(4661,4662,4917) EXCEPT SELECT * FROM dbo.Item WHERE IID NOT IN(4661,4662,4917))
 OR EXISTS(SELECT 1 FROM dbo.BuffRemain WHERE PID IN(8649,8650)) THROW 51000,'Dice Player/Item/marker rows differ.',1;
SELECT IID,OldNum,NewNum FROM dbo.DiceItemAudit ORDER BY AuditID;SELECT PID FROM dbo.DicePlayerAudit ORDER BY AuditID;
SELECT MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4 FROM dbo.Log WHERE MainType<>8 AND (ID1 IN(8649,8650) OR IID IN(981090,981091,981099));
"@))
    [IO.File]::WriteAllLines((Join-Path $Directory "dice-event-sql-$Label.txt"),[string[]](@($lines)+$rows),[Text.UTF8Encoding]::new($false))
    $itemRows=@($rows|Where-Object{$_ -match '^98109\d\|'});$counts=@{981090=100;981091=100};$paid=[Collections.Generic.List[int]]::new();$debits=0
    foreach($row in $itemRows){$f=$row.Split('|');$iid=[int]$f[0];$old=[int]$f[1];$new=[int]$f[2];if(!$counts.ContainsKey($iid) -or $counts[$iid] -ne $old){throw "Dice mutation chain differs: $row"};$delta=$new-$old;if($iid -eq 981090){if($delta -ne -2){throw 'Dice stake debit differs.'};++$debits}else{if($delta -le 0){throw 'Dice money payout differs.'};$paid.Add($delta)};$counts[$iid]=$new}
    if($debits -ne $rounds -or $counts[981090] -ne $tokens -or $counts[981091] -ne $money -or (($paid|Sort-Object) -join ',') -cne (($payouts|Sort-Object) -join ',')){throw 'Dice SQL mutation totals differ from observed results.'}
    $logs=@($rows|Where-Object{$_ -like '4|*'}|Sort-Object);$expectedLogs=@(@(foreach($payout in $payouts){"4|24|8649|0|981091|31|$payout|0|0"})|Sort-Object)
    if(($logs -join "`n") -cne ($expectedLogs -join "`n") -or @($rows|Where-Object{$_ -eq '8649'}).Count -ne 1){throw 'Dice payout audits or retirement save differ.'}
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;SET XACT_ABORT ON;BEGIN TRANSACTION;
UPDATE i SET Num=b.Num FROM dbo.Item i JOIN dbo.DiceBaselineItem b ON b.IID=i.IID WHERE i.IID IN(981090,981091);
DELETE dbo.DiceItemAudit;DELETE dbo.DicePlayerAudit;DELETE dbo.Log WHERE MainType<>8 AND (ID1 IN(8649,8650) OR IID IN(981090,981091,981099));
COMMIT TRANSACTION;
'@)
    "PASS $Label bounded dice payouts, reason9 wagers and full SQL rows"
}
