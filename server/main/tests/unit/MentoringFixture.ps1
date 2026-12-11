# Disposable mentoring SQL extension to the guild-creation fixture. Import performs no I/O.
function Initialize-SessionMentoring([string]$Database) {
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON; SET XACT_ABORT ON; BEGIN TRANSACTION;
EXEC sp_rename 'dbo.Item.Special','UpgrLevel','COLUMN';
EXEC sp_rename 'dbo.Item.Scale','UpgrRate','COLUMN';
SELECT * INTO dbo.MentoringBaselineMLM FROM dbo.MLM;
SELECT * INTO dbo.MentoringBaselineItem FROM dbo.Item;
CREATE TABLE dbo.MentoringAudit(PID int,Relation int,[Name] varchar(16),RPID int,RUID int,Class int,[Level] int);
EXEC('CREATE TRIGGER dbo.AuditMentoringInsert ON dbo.MLM AFTER INSERT AS BEGIN SET NOCOUNT ON; INSERT dbo.MentoringAudit SELECT PID,Relation,[Name],RPID,RUID,Class,[Level] FROM inserted; END');
COMMIT TRANSACTION;
'@)
}
function Assert-SessionMentoring([string]$Database,[string]$Label,[string]$Directory) {
    $rows=@(Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
IF (SELECT COUNT(*) FROM dbo.MLM WHERE PID IN (8420,8425))<>2
 OR NOT EXISTS(SELECT 1 FROM dbo.MLM WHERE PID=8425 AND Relation=2 AND [Name]='GuildTrialA' AND RPID=8420 AND RUID=9340 AND Class=0 AND [Level]=30)
 OR NOT EXISTS(SELECT 1 FROM dbo.MLM WHERE PID=8420 AND Relation=4 AND [Name]='GuildTrialF' AND RPID=8425 AND RUID=9345 AND Class=0 AND [Level]=2)
 THROW 51000,'Mentoring reciprocal rows differ.',1;
IF (SELECT COUNT(*) FROM dbo.MentoringAudit)<>2
 OR EXISTS(SELECT * FROM dbo.MentoringAudit EXCEPT SELECT * FROM dbo.MLM WHERE PID IN (8420,8425))
 OR EXISTS(SELECT * FROM dbo.MLM WHERE PID IN (8420,8425) EXCEPT SELECT * FROM dbo.MentoringAudit)
 THROW 51000,'Mentoring insert audit differs.',1;
IF EXISTS(SELECT * FROM dbo.MLM WHERE PID NOT IN (8420,8425) EXCEPT SELECT * FROM dbo.MentoringBaselineMLM)
 OR EXISTS(SELECT * FROM dbo.MentoringBaselineMLM EXCEPT SELECT * FROM dbo.MLM WHERE PID NOT IN (8420,8425))
 THROW 51000,'Foreign mentoring rows changed.',1;
IF (SELECT COUNT(*) FROM dbo.Item WHERE PID=8425)<>5
 OR (SELECT COUNT(DISTINCT [Index]) FROM dbo.Item WHERE PID=8425 AND [Index] BETWEEN 6 AND 10 AND Prefix=0 AND Info=0 AND Num=1 AND MaxEnd=0 AND CurEnd=0 AND SetGem=0 AND XAttack=0 AND XMagic=0 AND XDefense=0 AND XHit=0 AND XDodge=0 AND Protect=0 AND UpgrLevel=0 AND UpgrRate=0)<>5
 THROW 51000,'Starter item rows differ.',1;
IF EXISTS(SELECT * FROM dbo.Item WHERE PID<>8425 EXCEPT SELECT * FROM dbo.MentoringBaselineItem)
 OR EXISTS(SELECT * FROM dbo.MentoringBaselineItem EXCEPT SELECT * FROM dbo.Item WHERE PID<>8425)
 THROW 51000,'Foreign items changed.',1;
IF (SELECT COUNT(*) FROM dbo.Log l JOIN dbo.Item i ON i.IID=l.IID
    WHERE i.PID=8425 AND l.MainType=2 AND l.LogType=41 AND l.ID1=8425 AND l.ID2=0
      AND l.Val1=i.[Index] AND l.Val2=1 AND l.Val3=0 AND l.Val4=0)<>5
 OR EXISTS(SELECT 1 FROM dbo.Item i WHERE i.PID=8425 AND
    (SELECT COUNT(*) FROM dbo.Log l WHERE l.IID=i.IID AND l.MainType=2)<>1)
 THROW 51000,'Starter insert audit differs.',1;
SELECT 'mentoring|reciprocal|five-starters|foreign-preserved';
'@))
    [IO.File]::WriteAllLines((Join-Path $Directory "mentoring-$Label-sql.txt"),[string[]]$rows,[Text.UTF8Encoding]::new($false))
    if(($rows -join "`n") -cne 'mentoring|reciprocal|five-starters|foreign-preserved'){throw "$Label mentoring SQL differs."}
    $audit=@(Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SELECT 'MLM',PID,Relation,[Name],RPID,RUID,Class,[Level] FROM dbo.MLM WHERE PID IN(8420,8425) ORDER BY PID,Relation;
SELECT 'Item',* FROM dbo.Item WHERE PID=8425 ORDER BY IID;
SELECT 'Audit',MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4 FROM dbo.Log WHERE MainType=2 AND LogType=41 AND ID1=8425 ORDER BY IID;
'@))
    [IO.File]::WriteAllLines((Join-Path $Directory "mentoring-$Label-audit.txt"),[string[]]$audit,[Text.UTF8Encoding]::new($false))
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON; SET XACT_ABORT ON; BEGIN TRANSACTION;
DELETE dbo.MLM WHERE PID IN (8420,8425);
DELETE dbo.Item WHERE PID=8425;
DELETE dbo.MentoringAudit;
-- Both harnesses reconnect after the fixture items are removed, so Data's
-- maximum-IID handshake deliberately reuses the same five IDs. Reset only the
-- five already-validated disposable audit rows before the next harness.
DELETE dbo.Log WHERE MainType=2 AND LogType=41 AND ID1=8425 AND ID2=0
 AND Val1 IN (6,7,8,9,10) AND Val2=1 AND Val3=0 AND Val4=0;
COMMIT TRANSACTION;
'@)
    "PASS $Label mentoring SQL reciprocal rows and five starters"
}
