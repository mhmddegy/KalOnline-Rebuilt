# Independent mode7 SQL fixture. All artifacts are disposable test data.
function Initialize-SessionEventExchange([string]$Database){
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;SET XACT_ABORT ON;BEGIN TRANSACTION;
IF EXISTS(SELECT 1 FROM dbo.Player WHERE PID IN(8647,8648) OR UID IN(9480,9481)) OR EXISTS(SELECT 1 FROM dbo.Item WHERE IID BETWEEN 981080 AND 981089)
 THROW 51000,'Event exchange identity collision.',1;
SET IDENTITY_INSERT dbo.Player ON;
INSERT dbo.Player(UID,PID,[Name],Class,Specialty,[Level],GRole,Strength,Health,Intelligence,Wisdom,Dexterity,CurHP,CurMP,PUPoint,SUPoint,[Map],X,Y,Z,Face,Hair,Exp,Rage)
VALUES(9480,8647,'EventFixture',0,0,2,0,60,1,1,1,5,149,157,0,0,0,19456,7168,0,4,7,0,0),
 (9481,8648,'EventForeign',0,0,2,255,60,1,1,1,5,77,88,0,5,0,19488,7168,0,6,8,17,9);
SET IDENTITY_INSERT dbo.Player OFF;
INSERT dbo.Item(PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale)
VALUES(8647,981080,653,0,0,30,0,0,197,0,0,0,0,0,0,0,0),(8647,981081,31,0,0,100,0,0,197,0,0,0,0,0,0,0,0),
 (8647,981082,654,0,0,1,0,0,197,0,0,0,0,0,0,0,0),(8647,981083,655,0,0,1,0,0,197,0,0,0,0,0,0,0,0),
 (8647,981084,656,0,0,1,0,0,197,0,0,0,0,0,0,0,0),(8648,981089,653,7,200,19,13,12,222,1,2,3,4,1,6,7,8);
SELECT * INTO dbo.EventExchangeBaselinePlayer FROM dbo.Player;SELECT * INTO dbo.EventExchangeBaselineItem FROM dbo.Item;
CREATE TABLE dbo.EventExchangeItemAudit(AuditID int IDENTITY PRIMARY KEY,IID int,OldNum int,NewNum int);
CREATE TABLE dbo.EventExchangeBuffAudit(AuditID int IDENTITY PRIMARY KEY,Kind char(1),PID int,[Type] int,Remain int);
CREATE TABLE dbo.EventExchangeSaveAudit(AuditID int IDENTITY PRIMARY KEY,PID int);
COMMIT TRANSACTION;
'@)
    Invoke-SessionFixtureSql $Database @('-Q', @'
CREATE TRIGGER dbo.AuditEventExchangeItem ON dbo.Item AFTER UPDATE AS BEGIN SET NOCOUNT ON;
 INSERT dbo.EventExchangeItemAudit(IID,OldNum,NewNum) SELECT i.IID,d.Num,i.Num FROM inserted i JOIN deleted d ON i.IID=d.IID WHERE i.IID BETWEEN 981080 AND 981089;
END;
'@)
    Invoke-SessionFixtureSql $Database @('-Q', @'
CREATE TRIGGER dbo.AuditEventExchangeBuff ON dbo.BuffRemain AFTER INSERT,UPDATE,DELETE AS BEGIN SET NOCOUNT ON;
 INSERT dbo.EventExchangeBuffAudit(Kind,PID,[Type],Remain) SELECT CASE WHEN d.PID IS NULL THEN 'I' WHEN i.PID IS NULL THEN 'D' ELSE 'U' END,
 COALESCE(i.PID,d.PID),COALESCE(i.[Type],d.[Type]),COALESCE(i.Remain,d.Remain) FROM inserted i FULL JOIN deleted d ON i.PID=d.PID AND i.[Type]=d.[Type]
 WHERE COALESCE(i.PID,d.PID) IN(8647,8648);
END;
'@)
    Invoke-SessionFixtureSql $Database @('-Q', @'
CREATE TRIGGER dbo.AuditEventExchangePlayer ON dbo.Player AFTER UPDATE AS BEGIN SET NOCOUNT ON;
 INSERT dbo.EventExchangeSaveAudit(PID) SELECT PID FROM inserted WHERE PID IN(8647,8648);
END;
'@)
}
function Initialize-SessionEventExchangeAuth([string]$Database){
    Invoke-SessionFixtureSql $Database @('-Q',"SET NOCOUNT ON;IF EXISTS(SELECT 1 FROM dbo.Login WHERE UID IN(9480,9481) OR ID='respecacct') THROW 51000,'Event exchange login collision.',1;INSERT dbo.Login(UID,ID,PWD,Birth,[Type],ExpTime) VALUES(9480,'respecacct',0xFE1FFCB01F79,'19800101',8,0);")
}
function Assert-SessionEventExchange([string]$Database,[string]$Label,[string]$Work,[string]$Directory){
    $path=Join-Path $Work 'event-exchange-sql-result.txt';$line=[IO.File]::ReadAllText($path).Trim();$parts=$line.Split('|')
    if($parts.Count -ne 6 -or @($parts|Where-Object{$_ -cnotmatch '^\d+$'}).Count){throw 'Invalid bounded event exchange result.'}
    $numbers=@($parts|ForEach-Object{[int]$_});$attempts=$numbers[0];$amounts=$numbers[1..5]
    if($attempts -lt 3 -or $attempts -gt 23 -or $amounts[0] -ne 30-$attempts -or $amounts[1] -lt 600 -or (($amounts[1]-100)%500) -ne 0 -or ($amounts[2]+$amounts[3]+$amounts[4]) -lt 4){throw "Invalid event exchange bounds: $line"}
    $deadline=[DateTime]::UtcNow.AddSeconds(10)
    do {$updates=@(Invoke-SessionFixtureSql $Database @('-Q',"SET NOCOUNT ON;SELECT COUNT(*) FROM dbo.EventExchangeBuffAudit WHERE Kind='U' AND PID=8647 AND [Type]=17;"));if($updates.Count -eq 1 -and [int]$updates[0] -eq 1){break};Start-Sleep -Milliseconds 100}while([DateTime]::UtcNow -lt $deadline)
    if($updates.Count -ne 1 -or [int]$updates[0] -ne 1){throw 'Event exchange retirement Data25 update not observed.'}
    $rows=@(Invoke-SessionFixtureSql $Database @('-Q',@"
SET NOCOUNT ON;
SELECT * INTO #ExpectedItem FROM dbo.EventExchangeBaselineItem;
UPDATE #ExpectedItem SET Num=CASE IID WHEN 981080 THEN $($amounts[0]) WHEN 981081 THEN $($amounts[1]) WHEN 981082 THEN $($amounts[2]) WHEN 981083 THEN $($amounts[3]) WHEN 981084 THEN $($amounts[4]) ELSE Num END;
IF EXISTS(SELECT * FROM dbo.Player WHERE PID<>4321 EXCEPT SELECT * FROM dbo.EventExchangeBaselinePlayer WHERE PID<>4321)
 OR EXISTS(SELECT * FROM dbo.EventExchangeBaselinePlayer WHERE PID<>4321 EXCEPT SELECT * FROM dbo.Player WHERE PID<>4321)
 OR EXISTS(SELECT * FROM dbo.Item WHERE IID NOT IN(4661,4662,4917) EXCEPT SELECT * FROM #ExpectedItem WHERE IID NOT IN(4661,4662,4917))
 OR EXISTS(SELECT * FROM #ExpectedItem WHERE IID NOT IN(4661,4662,4917) EXCEPT SELECT * FROM dbo.Item WHERE IID NOT IN(4661,4662,4917))
 THROW 51000,'Event exchange full Player/Item rows differ.',1;
IF (SELECT COUNT(*) FROM dbo.BuffRemain WHERE PID=8647 AND [Type]=17 AND Remain BETWEEN 3590 AND 3600)<>1 OR EXISTS(SELECT 1 FROM dbo.BuffRemain WHERE PID=8648 OR (PID=8647 AND [Type]<>17)) THROW 51000,'Event type17 row differs.',1;
SELECT IID,OldNum,NewNum FROM dbo.EventExchangeItemAudit ORDER BY AuditID;
SELECT Kind,PID,[Type] FROM dbo.EventExchangeBuffAudit ORDER BY AuditID;
SELECT PID FROM dbo.EventExchangeSaveAudit ORDER BY AuditID;
SELECT CONCAT('Log|',MainType,'|',LogType,'|',ID1,'|',ID2,'|',IID,'|',Val1,'|',Val2,'|',Val3,'|',Val4) FROM dbo.Log WHERE MainType<>8 AND (ID1 IN(8647,8648) OR IID BETWEEN 981080 AND 981089);
"@))
    [IO.File]::WriteAllLines((Join-Path $Directory "event-exchange-sql-$Label.txt"),[string[]]@("Result|$line")+[string[]]$rows,[Text.UTF8Encoding]::new($false))
    $itemRows=@($rows|Where-Object{$_ -match '^98108\d\|'});$buffRows=@($rows|Where-Object{$_ -match '^[IUD]\|'});$saves=@($rows|Where-Object{$_ -eq '8647'})
    $counts=@{981080=30;981081=100;981082=1;981083=1;981084=1}
    foreach($row in $itemRows){$f=$row.Split('|');$iid=[int]$f[0];$old=[int]$f[1];$new=[int]$f[2];if(!$counts.ContainsKey($iid) -or $counts[$iid] -ne $old){throw "Event item mutation chain differs: $row"};$delta=$new-$old;if(($iid -eq 981080 -and $delta -ne -1) -or ($iid -eq 981081 -and $delta -ne 500) -or ($iid -ge 981082 -and $delta -ne 1)){throw "Event item delta differs: $row"};$counts[$iid]=$new}
    for($i=0;$i -lt 5;++$i){if($counts[981080+$i] -ne $amounts[$i]){throw 'Event SQL mutation totals differ from client-observed totals.'}}
    $indexById=@{981080=653;981081=31;981082=654;981083=655;981084=656}
    $expectedLogs=@(@(foreach($row in $itemRows){$f=$row.Split('|');$iid=[int]$f[0];$delta=[int]$f[2]-[int]$f[1];"Log|4|24|8647|0|$iid|$($indexById[$iid])|$delta|0|0"})|Sort-Object)
    $actualLogs=@($rows|Where-Object{$_ -like 'Log|*'}|Sort-Object)
    if(($actualLogs -join "`n") -cne ($expectedLogs -join "`n")){throw 'Event exchange exact nine-field audit tuples differ.'}
    if(($buffRows -join ',') -cne 'I|8647|17,U|8647|17' -or $saves.Count -ne 1){throw 'Event buff insert/update or retirement saves differ.'}
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;SET XACT_ABORT ON;BEGIN TRANSACTION;
UPDATE i SET Num=b.Num FROM dbo.Item i JOIN dbo.EventExchangeBaselineItem b ON b.IID=i.IID WHERE i.IID BETWEEN 981080 AND 981084;
DELETE dbo.BuffRemain WHERE PID=8647 AND [Type]=17;
DELETE dbo.EventExchangeItemAudit;DELETE dbo.EventExchangeBuffAudit;DELETE dbo.EventExchangeSaveAudit;
DELETE dbo.Log WHERE MainType<>8 AND (ID1 IN(8647,8648) OR IID BETWEEN 981080 AND 981089);
COMMIT TRANSACTION;
'@)
    "PASS $Label bounded event reward/token chains and persisted type17"
}
