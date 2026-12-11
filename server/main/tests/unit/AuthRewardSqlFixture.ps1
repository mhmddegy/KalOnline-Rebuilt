# Disposable paid-stack fixture. The scripted relay supplies Auth14; this does
# not claim that the production Auth service implements the reward protocol.
function Initialize-SessionAuthReward([string]$Database) {
    Initialize-SessionPaidEpochPotion $Database 30
    Invoke-SessionFixtureSql $Database @('-Q',@'
SET NOCOUNT ON;
UPDATE dbo.Item SET Info=128 WHERE IID=981060;
UPDATE dbo.PaidEpochBaselineItem SET Info=128 WHERE IID=981060;
DELETE dbo.PaidEpochItemAudit;
'@)
}
function Assert-SessionAuthReward([string]$Database,[string]$Label,[string]$Directory) {
    $rows=@(Invoke-SessionFixtureSql $Database @('-Q',@'
SET NOCOUNT ON;
SELECT * INTO #ExpectedItem FROM dbo.PaidEpochBaselineItem;UPDATE #ExpectedItem SET Num=3 WHERE IID=981060;
IF EXISTS(SELECT * FROM dbo.Player WHERE PID<>4321 EXCEPT SELECT * FROM dbo.PaidEpochBaselinePlayer WHERE PID<>4321)
 OR EXISTS(SELECT * FROM dbo.PaidEpochBaselinePlayer WHERE PID<>4321 EXCEPT SELECT * FROM dbo.Player WHERE PID<>4321)
 OR EXISTS(SELECT * FROM dbo.Item WHERE IID NOT IN(4661,4662,4917) EXCEPT SELECT * FROM #ExpectedItem WHERE IID NOT IN(4661,4662,4917))
 OR EXISTS(SELECT * FROM #ExpectedItem WHERE IID NOT IN(4661,4662,4917) EXCEPT SELECT * FROM dbo.Item WHERE IID NOT IN(4661,4662,4917))
 OR EXISTS(SELECT * FROM dbo.BuffRemain EXCEPT SELECT * FROM dbo.PaidEpochBaselineBuff)
 OR EXISTS(SELECT * FROM dbo.PaidEpochBaselineBuff EXCEPT SELECT * FROM dbo.BuffRemain)
 THROW 51000,'Auth reward full rows or foreign sentinel differ.',1;
SELECT IID,OldNum,NewNum FROM dbo.PaidEpochItemAudit;
SELECT MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4 FROM dbo.Log WHERE MainType<>8 AND (ID1 IN(8645,8646) OR IID IN(981060,981061));
'@))
    [IO.File]::WriteAllLines((Join-Path $Directory "auth-reward-$Label-sql.txt"),[string[]]$rows,[Text.UTF8Encoding]::new($false))
    $expected="981060|2|3`n4|3|8645|0|981060|469|1|0|0"
    if(($rows -join "`n") -cne $expected){throw "$Label Auth reward SQL/audit differs: $($rows -join ', ')"}
    Invoke-SessionFixtureSql $Database @('-Q',@'
SET NOCOUNT ON;BEGIN TRANSACTION;
UPDATE dbo.Item SET Num=2 WHERE IID=981060;DELETE dbo.PaidEpochItemAudit;
DELETE dbo.Log WHERE MainType<>8 AND (ID1 IN(8645,8646) OR IID IN(981060,981061));COMMIT TRANSACTION;
'@)
    "PASS $Label Auth14 paid stack reason3, full rows and foreign preservation"
}
