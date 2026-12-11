# Uses the PartyLoot fixture's disposable players, item and save triggers.
function Initialize-SessionMentoringSettlement([string]$Database) {
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
INSERT dbo.MLM VALUES (8220,0,'',77,0,0,0);
SELECT * INTO dbo.MentoringSettlementForeign FROM dbo.MLM;
CREATE TABLE dbo.MentoringSettlementAudit(Action char(1),PID int,Relation int,OldRPID int,NewRPID int);
EXEC('CREATE TRIGGER dbo.AuditMentoringSettlement ON dbo.MLM AFTER INSERT, UPDATE AS BEGIN SET NOCOUNT ON;
 INSERT dbo.MentoringSettlementAudit SELECT CASE WHEN d.PID IS NULL THEN ''I'' ELSE ''U'' END,i.PID,i.Relation,d.RPID,i.RPID
 FROM inserted i LEFT JOIN deleted d ON i.PID=d.PID AND i.Relation=d.Relation; END');
'@)
}

function Assert-SessionMentoringSettlement([string]$Database,[string]$Label,[string]$Directory) {
    $rows=@(Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
IF (SELECT COUNT(*) FROM dbo.MLM WHERE PID IN(8211,8212))<>3
 OR NOT EXISTS(SELECT 1 FROM dbo.MLM WHERE PID=8211 AND Relation=2 AND [Name]='PartyLootB' AND RPID=8212 AND RUID=9131 AND Class=0 AND [Level]=3)
 OR NOT EXISTS(SELECT 1 FROM dbo.MLM WHERE PID=8212 AND Relation=4 AND [Name]='PartyLootA' AND RPID=8211 AND RUID=9130 AND Class=0 AND [Level]=3)
 OR NOT EXISTS(SELECT 1 FROM dbo.MLM WHERE PID=8212 AND Relation=0 AND [Name]='' AND RPID=5 AND RUID=0 AND Class=0 AND [Level]=0)
 THROW 51000,'Mentoring settlement rows differ.',1;
IF EXISTS(SELECT * FROM dbo.MLM WHERE PID NOT IN(8211,8212) EXCEPT SELECT * FROM dbo.MentoringSettlementForeign)
 OR EXISTS(SELECT * FROM dbo.MentoringSettlementForeign EXCEPT SELECT * FROM dbo.MLM WHERE PID NOT IN(8211,8212))
 THROW 51000,'Foreign mentoring row changed.',1;
IF (SELECT COUNT(*) FROM dbo.Item WHERE PID=8211 AND [Index]=31 AND Num=100)<>1
 OR (SELECT COUNT(*) FROM dbo.Item WHERE PID=8212 AND [Index]=31 AND Num=105)<>1
 OR (SELECT COUNT(*) FROM dbo.Item WHERE PID IN(8211,8212) AND [Index]=60141 AND Num=3)<>1
 OR (SELECT COUNT(*) FROM dbo.Item WHERE PID IN(8211,8212))<>4
 THROW 51000,'Mentoring settlement inventory differs.',1;
IF EXISTS(SELECT 1 FROM dbo.Item WHERE PID IN(8211,8212) AND [Index] IN(31,60141)
 AND (Prefix<>0 OR Info<>0 OR MaxEnd<>0 OR CurEnd<>0 OR SetGem<>0 OR XAttack<>0 OR XMagic<>0 OR
 XDefense<>0 OR XHit<>0 OR XDodge<>0 OR Protect<>0 OR Special<>0 OR Scale<>0))
 OR NOT EXISTS(SELECT 1 FROM dbo.Item WHERE PID=8220 AND IID=5929 AND [Index]=60140 AND Prefix=0 AND Info=136 AND Num=1
 AND MaxEnd=13 AND CurEnd=12 AND SetGem=145 AND XAttack=1 AND XMagic=2 AND XDefense=3 AND XHit=4 AND XDodge=1 AND Protect=6 AND Special=7 AND Scale=8)
 THROW 51000,'Fresh item metadata or foreign item differs.',1;
IF (SELECT COUNT(*) FROM dbo.MentoringSettlementAudit WHERE PID=8212 AND Relation=0 AND Action='I' AND NewRPID=5)<>1
 OR (SELECT COUNT(*) FROM dbo.MentoringSettlementAudit WHERE PID IN(8211,8212) AND Relation IN(2,4) AND Action='I')<>2
 OR (SELECT COUNT(*) FROM dbo.MentoringSettlementAudit WHERE PID IN(8211,8212) AND Relation IN(2,4) AND Action='U')<>2
 OR (SELECT COUNT(*) FROM dbo.MentoringSettlementAudit)<>5
 THROW 51000,'Mentoring settlement inserts differ.',1;
IF (SELECT COUNT(*) FROM dbo.PartyLootItemAudit WHERE Kind='I' AND IID NOT IN(5900,5929))<>3
 OR (SELECT COUNT(*) FROM dbo.PartyLootItemAudit WHERE Kind='U' AND IID IN(SELECT IID FROM dbo.Item WHERE PID=8212 AND [Index]=31))<>1
 OR (SELECT COUNT(*) FROM dbo.PartyLootItemAudit)<>4
 THROW 51000,'Mentoring settlement item mutations differ.',1;
IF (SELECT COUNT(*) FROM dbo.PartyLootItemAudit a JOIN dbo.Item i ON i.IID=a.IID
 WHERE i.PID=8212 AND i.[Index]=31 AND a.Kind='U'
 AND a.OldRow=CONCAT('8212|',i.IID,'|31|0|0|100|0|0|0|0|0|0|0|0|0|0|0')
 AND a.NewRow=CONCAT('8212|',i.IID,'|31|0|0|105|0|0|0|0|0|0|0|0|0|0|0'))<>1
 OR EXISTS(SELECT 1 FROM dbo.Item i WHERE i.PID IN(8211,8212) AND i.[Index] IN(31,60141)
 AND NOT EXISTS(SELECT 1 FROM dbo.PartyLootItemAudit a WHERE a.IID=i.IID AND a.Kind='I'
 AND a.OldRow IS NULL AND a.NewRow=CONCAT(i.PID,'|',i.IID,'|',i.[Index],'|0|0|',CASE WHEN i.[Index]=31 THEN 100 ELSE 3 END,'|0|0|0|0|0|0|0|0|0|0|0')))
 THROW 51000,'Mentoring settlement full item transitions differ.',1;
IF (SELECT COUNT(*) FROM dbo.Player WHERE PID IN(8211,8212) AND [Level]=3 AND Exp=3 AND PUPoint=5 AND SUPoint=1
 AND CurHP=167 AND CurMP=165 AND Rage=0 AND GRole=0 AND [Map]=0 AND Y=7168 AND Z=0)<>2
 OR NOT EXISTS(SELECT 1 FROM dbo.Player WHERE PID=8220 AND UID=9139 AND [Name]='PartyLootOther' AND [Level]=2 AND Exp=17
 AND CurHP=77 AND CurMP=88 AND SUPoint=5 AND Rage=9 AND GRole=255 AND X=45056 AND Y=7168)
 THROW 51000,'Promoted players or foreign player differ.',1;
IF (SELECT COUNT(*) FROM dbo.Log l JOIN dbo.Item i ON l.IID=i.IID
 WHERE i.PID IN(8211,8212) AND i.[Index] IN(31,60141) AND l.MainType=2 AND l.LogType=25 AND l.ID1=i.PID AND l.ID2=0
 AND l.Val1=i.[Index] AND l.Val2=CASE WHEN i.[Index]=31 THEN 100 ELSE 3 END AND l.Val3=0 AND l.Val4=0)<>3
 OR (SELECT COUNT(*) FROM dbo.Log WHERE ID1 IN(8211,8212) AND MainType=0 AND LogType=18 AND IID=0 AND ID2=0
 AND ((Val1=26 AND Val2=3) OR (Val1=23 AND Val2=5) OR (Val1=24 AND Val2=1)) AND Val3=0 AND Val4=0)<>6
 OR (SELECT COUNT(*) FROM dbo.Log WHERE ID1 IN(8211,8212,8220) OR ID2 IN(8211,8212,8220))<>9
 THROW 51000,'Mentoring settlement nine-field SQL logs differ.',1;
SELECT 'mentoring|settlement|balance5|money100-105|foreign-preserved';
'@))
    if (($rows -join "`n") -cne 'mentoring|settlement|balance5|money100-105|foreign-preserved') { throw "$Label mentoring settlement SQL mismatch: $($rows -join ', ')." }
    $audit=@(Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SELECT 'MLM',PID,Relation,[Name],RPID,RUID,Class,[Level] FROM dbo.MLM ORDER BY PID,Relation;
SELECT 'MLMAudit',Action,PID,Relation,COALESCE(OldRPID,-1),NewRPID FROM dbo.MentoringSettlementAudit ORDER BY PID,Relation;
SELECT 'Item',* FROM dbo.Item WHERE PID IN(8211,8212,8220) ORDER BY IID;
SELECT 'ItemAudit',Kind,IID,COALESCE(OldRow,''),COALESCE(NewRow,'') FROM dbo.PartyLootItemAudit ORDER BY AuditID;
SELECT 'SaveAudit',PID,OldLevel,NewLevel,OldExp,NewExp,PU,SU,HP,MP,Rage,OtherFieldsChanged FROM dbo.PartyLootSaveAudit ORDER BY AuditID;
SELECT 'Log',MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4 FROM dbo.Log WHERE ID1 IN(8211,8212,8220) OR ID2 IN(8211,8212,8220) ORDER BY LoggedAt;
'@))
    [IO.File]::WriteAllLines((Join-Path $Directory "mentoring-settlement-$Label-sql.txt"),[string[]]$audit,[Text.UTF8Encoding]::new($false))
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;SET XACT_ABORT ON;BEGIN TRANSACTION;
DELETE dbo.MLM WHERE PID IN(8211,8212);
DELETE dbo.Item WHERE PID IN(8211,8212) AND IID<>5900;
UPDATE dbo.Player SET [Level]=2,Exp=0,PUPoint=0,SUPoint=0,CurHP=149,CurMP=157 WHERE PID IN(8211,8212);
DELETE dbo.PartyLootSaveAudit;DELETE dbo.PartyLootItemAudit;DELETE dbo.MentoringSettlementAudit;
DELETE dbo.Log WHERE ID1 IN(8211,8212,8220) OR ID2 IN(8211,8212,8220);
COMMIT TRANSACTION;
'@)
    "PASS $Label mentoring settlement SQL balance and cold reload"
}
