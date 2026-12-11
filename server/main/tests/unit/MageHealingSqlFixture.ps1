function Write-SessionMageHealingFailure([string]$Database,[string]$Directory,[string]$Label){
    $rows=@(Invoke-SessionFixtureSql $Database @('-Q',"SET NOCOUNT ON;SELECT 'Player',* FROM dbo.Player WHERE PID IN(8221,8222,8223) ORDER BY PID;SELECT 'Skill',* FROM dbo.Skill WHERE PID IN(8221,8222,8223) ORDER BY PID,[Index];SELECT 'Item',* FROM dbo.Item WHERE IID IN(6000,6009);SELECT 'Save',* FROM dbo.MageHealingSave;"))
    [IO.File]::WriteAllLines((Join-Path $Directory "mage-healing-$Label-failure.txt"),[string[]]$rows,[Text.UTF8Encoding]::new($false))
}
function Initialize-SessionMageHealing([string]$Database){
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;SET XACT_ABORT ON;BEGIN TRANSACTION;
IF EXISTS(SELECT 1 FROM dbo.Player WHERE PID IN(8221,8222,8223) OR UID IN(9140,9141,9142)) OR EXISTS(SELECT 1 FROM dbo.Item WHERE IID IN(6000,6009)) THROW 51000,'Mage healing fixture identity collision.',1;
SET IDENTITY_INSERT dbo.Player ON;
INSERT dbo.Player(UID,PID,[Name],Class,Specialty,[Level],GRole,Strength,Health,Intelligence,Wisdom,Dexterity,CurHP,CurMP,PUPoint,SUPoint,[Map],X,Y,Z,Face,Hair,Exp,Rage)
VALUES(9140,8221,'MagePvpA',1,1,9,0,1,1,60,1,5,200,213,0,1,0,49152,7168,0,0,0,0,0),
 (9141,8222,'MagePvpB',0,0,9,0,60,1,1,1,5,200,213,0,0,0,49184,7168,0,0,0,0,0),
 (9142,8223,'MagePvpOther',1,1,9,255,1,1,60,1,5,77,88,0,5,0,49152,7168,0,0,0,17,9);
SET IDENTITY_INSERT dbo.Player OFF;
INSERT dbo.Item(PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale)
VALUES(8221,6000,60170,0,1,1,100,99,197,0,0,0,0,0,0,0,0),(8223,6009,60170,0,136,1,13,12,145,1,2,3,4,1,6,7,8);
INSERT dbo.Skill(PID,[Index],[Level]) VALUES(8221,8,1),(8221,10,1);
SELECT * INTO dbo.MageHealingBaselinePlayer FROM dbo.Player;SELECT * INTO dbo.MageHealingBaselineItem FROM dbo.Item;SELECT * INTO dbo.MageHealingBaselineSkill FROM dbo.Skill;SELECT * INTO dbo.MageHealingBaselineBuff FROM dbo.BuffRemain;
CREATE TABLE dbo.MageHealingSave(PID int,OldHP int,NewHP int,OldMP int,NewMP int,OtherChanged bit);
COMMIT TRANSACTION;
'@)
    Invoke-SessionFixtureSql $Database @('-Q', @'
CREATE TRIGGER dbo.AuditMageHealingSave ON dbo.Player AFTER UPDATE AS BEGIN SET NOCOUNT ON;
 IF UPDATE([Level])
 INSERT dbo.MageHealingSave(PID,OldHP,NewHP,OldMP,NewMP,OtherChanged)
 SELECT i.PID,d.CurHP,i.CurHP,d.CurMP,i.CurMP,CASE WHEN EXISTS(
 SELECT i.UID,i.PID,i.Admin,i.[Name],i.Class,i.Specialty,i.[Level],i.Contribute,i.Exp,i.GID,i.GRole,i.Strength,i.Health,i.Intelligence,i.Wisdom,i.Dexterity,i.PUPoint,i.SUPoint,i.Killed,i.[Map],i.X,i.Y,i.Z,i.Face,i.Hair,i.RevivalId,i.Rage
 EXCEPT SELECT d.UID,d.PID,d.Admin,d.[Name],d.Class,d.Specialty,d.[Level],d.Contribute,d.Exp,d.GID,d.GRole,d.Strength,d.Health,d.Intelligence,d.Wisdom,d.Dexterity,d.PUPoint,d.SUPoint,d.Killed,d.[Map],d.X,d.Y,d.Z,d.Face,d.Hair,d.RevivalId,d.Rage) THEN 1 ELSE 0 END
 FROM inserted i JOIN deleted d ON i.PID=d.PID WHERE i.PID IN(8221,8222,8223);END;
'@)
}
function Assert-SessionMageHealing([string]$Database,[string]$Label,[string]$Directory){
    $rows=@(Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SELECT * INTO #ExpectedPlayer FROM dbo.MageHealingBaselinePlayer;UPDATE #ExpectedPlayer SET CurHP=271,CurMP=191 WHERE PID=8221;UPDATE #ExpectedPlayer SET CurHP=271 WHERE PID=8222;
IF EXISTS(SELECT * FROM dbo.Player WHERE PID<>4321 EXCEPT SELECT * FROM #ExpectedPlayer WHERE PID<>4321) OR EXISTS(SELECT * FROM #ExpectedPlayer WHERE PID<>4321 EXCEPT SELECT * FROM dbo.Player WHERE PID<>4321) THROW 51000,'Mage healing Player rows differ.',1;
IF EXISTS(SELECT * FROM dbo.Item WHERE IID NOT IN(4661,4662,4917) EXCEPT SELECT * FROM dbo.MageHealingBaselineItem WHERE IID NOT IN(4661,4662,4917)) OR EXISTS(SELECT * FROM dbo.MageHealingBaselineItem WHERE IID NOT IN(4661,4662,4917) EXCEPT SELECT * FROM dbo.Item WHERE IID NOT IN(4661,4662,4917)) THROW 51000,'Mage healing Item rows differ.',1;
IF EXISTS(SELECT * FROM dbo.Skill EXCEPT SELECT * FROM dbo.MageHealingBaselineSkill) OR EXISTS(SELECT * FROM dbo.MageHealingBaselineSkill EXCEPT SELECT * FROM dbo.Skill) OR EXISTS(SELECT * FROM dbo.BuffRemain EXCEPT SELECT * FROM dbo.MageHealingBaselineBuff) OR EXISTS(SELECT * FROM dbo.MageHealingBaselineBuff EXCEPT SELECT * FROM dbo.BuffRemain) THROW 51000,'Mage healing skill or state rows differ.',1;
IF (SELECT COUNT(*) FROM dbo.MageHealingSave)<>2 OR (SELECT COUNT(*) FROM dbo.MageHealingSave WHERE PID=8221 AND OldHP=200 AND NewHP=271 AND OldMP=213 AND NewMP=191 AND OtherChanged=0)<>1 OR (SELECT COUNT(*) FROM dbo.MageHealingSave WHERE PID=8222 AND OldHP=200 AND NewHP=271 AND OldMP=213 AND NewMP=213 AND OtherChanged=0)<>1 THROW 51000,'Mage healing save audit differs.',1;
IF EXISTS(SELECT 1 FROM dbo.Log WHERE MainType<>8 AND (ID1 IN(8221,8222,8223) OR ID2 IN(8221,8222,8223))) THROW 51000,'Mage healing emitted unexpected audit.',1;
SELECT 'mage-healing|self+target|HP271|MP191|2saves|foreign-preserved';
'@))
    [IO.File]::WriteAllLines((Join-Path $Directory "mage-healing-$Label-sql.txt"),[string[]]$rows,[Text.UTF8Encoding]::new($false))
    if(($rows -join "`n") -cne 'mage-healing|self+target|HP271|MP191|2saves|foreign-preserved'){throw "$Label mage healing SQL differs."}
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;SET XACT_ABORT ON;BEGIN TRANSACTION;UPDATE dbo.Player SET CurHP=200,CurMP=213 WHERE PID IN(8221,8222);DELETE dbo.MageHealingSave;COMMIT TRANSACTION;
'@)
    "PASS $Label self/target healing SQL, full rows and foreign preservation"
}
