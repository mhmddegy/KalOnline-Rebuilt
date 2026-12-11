function Initialize-SessionCocoonTransform([string]$Database) {
    Invoke-SessionFixtureSql $Database @('-Q',@'
SET NOCOUNT ON;SET XACT_ABORT ON;BEGIN TRANSACTION;
IF EXISTS(SELECT 1 FROM dbo.Player WHERE PID IN(8221,8223) OR UID IN(9140,9142)) OR EXISTS(SELECT 1 FROM dbo.Item WHERE IID IN(6000,6009)) THROW 51000,'Cocoon fixture identity collision.',1;
SET IDENTITY_INSERT dbo.Player ON;
INSERT dbo.Player(UID,PID,[Name],Class,Specialty,[Level],Strength,Health,Intelligence,Wisdom,Dexterity,CurHP,CurMP,PUPoint,SUPoint,[Map],X,Y,Z,Face,Hair,Exp,Rage)
VALUES(9140,8221,'MagePvpA',0,1,40,60,1,1,1,5,808,461,0,0,0,49152,7168,0,4,7,0,200000),
      (9142,8223,'MagePvpOther',0,1,40,60,1,1,1,5,77,88,0,5,0,49152,7168,0,4,7,17,9);
SET IDENTITY_INSERT dbo.Player OFF;
INSERT dbo.Item(PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale)
VALUES(8221,6000,60190,0,0,1234,11,0,0,0,0,0,0,0,0,0,0),
      (8223,6009,60190,0,0,5678,31,0,145,1,2,3,4,1,6,7,8);
SELECT * INTO dbo.CocoonBaselinePlayer FROM dbo.Player;
SELECT * INTO dbo.CocoonBaselineItem FROM dbo.Item;
SELECT * INTO dbo.CocoonBaselineSkill FROM dbo.Skill;
SELECT * INTO dbo.CocoonBaselineBuff FROM dbo.BuffRemain;
CREATE TABLE dbo.CocoonItemAudit(AuditID int IDENTITY PRIMARY KEY,IID int,OldInfo int,NewInfo int,OldNum int,NewNum int,OtherChanged bit);
CREATE TABLE dbo.CocoonSaveAudit(PID int,OldRage int,NewRage int,OtherChanged bit);
COMMIT TRANSACTION;
'@)
    Invoke-SessionFixtureSql $Database @('-Q',@'
CREATE TRIGGER dbo.AuditCocoonItem ON dbo.Item AFTER UPDATE AS BEGIN SET NOCOUNT ON;
 INSERT dbo.CocoonItemAudit(IID,OldInfo,NewInfo,OldNum,NewNum,OtherChanged)
 SELECT i.IID,d.Info,i.Info,d.Num,i.Num,CASE WHEN EXISTS(
 SELECT i.PID,i.IID,i.[Index],i.Prefix,i.MaxEnd,i.CurEnd,i.SetGem,i.XAttack,i.XMagic,i.XDefense,i.XHit,i.XDodge,i.Protect,i.Special,i.Scale
 EXCEPT SELECT d.PID,d.IID,d.[Index],d.Prefix,d.MaxEnd,d.CurEnd,d.SetGem,d.XAttack,d.XMagic,d.XDefense,d.XHit,d.XDodge,d.Protect,d.Special,d.Scale) THEN 1 ELSE 0 END
 FROM inserted i JOIN deleted d ON i.IID=d.IID WHERE i.IID IN(6000,6009);END;
'@)
    Invoke-SessionFixtureSql $Database @('-Q',@'
CREATE TRIGGER dbo.AuditCocoonSave ON dbo.Player AFTER UPDATE AS BEGIN SET NOCOUNT ON;
 IF UPDATE([Level]) INSERT dbo.CocoonSaveAudit(PID,OldRage,NewRage,OtherChanged)
 SELECT i.PID,d.Rage,i.Rage,CASE WHEN EXISTS(
 SELECT i.UID,i.PID,i.Admin,i.[Name],i.Class,i.Specialty,i.[Level],i.Contribute,i.Exp,i.GID,i.GRole,i.Strength,i.Health,i.Intelligence,i.Wisdom,i.Dexterity,i.CurHP,i.CurMP,i.PUPoint,i.SUPoint,i.Killed,i.[Map],i.X,i.Y,i.Z,i.Face,i.Hair,i.RevivalId
 EXCEPT SELECT d.UID,d.PID,d.Admin,d.[Name],d.Class,d.Specialty,d.[Level],d.Contribute,d.Exp,d.GID,d.GRole,d.Strength,d.Health,d.Intelligence,d.Wisdom,d.Dexterity,d.CurHP,d.CurMP,d.PUPoint,d.SUPoint,d.Killed,d.[Map],d.X,d.Y,d.Z,d.Face,d.Hair,d.RevivalId) THEN 1 ELSE 0 END
 FROM inserted i JOIN deleted d ON i.PID=d.PID WHERE i.PID IN(8221,8223);END;
'@)
}

function Initialize-SessionCocoonTransformAuth([string]$Database) {
    Invoke-SessionFixtureSql $Database @('-Q',"SET NOCOUNT ON; INSERT dbo.Login(UID,ID,PWD,Birth,[Type],ExpTime) VALUES(9140,'mpvpaccta',0xFE1FFCB01F79,'19800101',8,0);")
}

function Write-SessionCocoonTransformFailure([string]$Database,[string]$Directory,[string]$Label) {
    $rows=@(Invoke-SessionFixtureSql $Database @('-Q',"SET NOCOUNT ON;SELECT 'Player',* FROM dbo.Player WHERE PID IN(8221,8223);SELECT 'Item',* FROM dbo.Item WHERE IID IN(6000,6009);SELECT 'ItemAudit',* FROM dbo.CocoonItemAudit ORDER BY AuditID;SELECT 'SaveAudit',* FROM dbo.CocoonSaveAudit;"))
    [IO.File]::WriteAllLines((Join-Path $Directory "cocoon-$Label-failure.txt"),[string[]]$rows,[Text.UTF8Encoding]::new($false))
}

function Assert-SessionCocoonTransform([string]$Database,[string]$Label,[string]$Directory) {
    $rows=@(Invoke-SessionFixtureSql $Database @('-Q',@'
SET NOCOUNT ON;
SELECT * INTO #Player FROM dbo.CocoonBaselinePlayer;
SELECT * INTO #Item FROM dbo.CocoonBaselineItem; UPDATE #Item SET Info=1 WHERE IID=6000;
IF EXISTS(SELECT * FROM dbo.Player WHERE PID<>4321 EXCEPT SELECT * FROM #Player WHERE PID<>4321) OR EXISTS(SELECT * FROM #Player WHERE PID<>4321 EXCEPT SELECT * FROM dbo.Player WHERE PID<>4321) THROW 51000,'Cocoon Player rows differ.',1;
IF EXISTS(SELECT * FROM dbo.Item WHERE IID NOT IN(4661,4662,4917) EXCEPT SELECT * FROM #Item WHERE IID NOT IN(4661,4662,4917)) OR EXISTS(SELECT * FROM #Item WHERE IID NOT IN(4661,4662,4917) EXCEPT SELECT * FROM dbo.Item WHERE IID NOT IN(4661,4662,4917)) THROW 51000,'Cocoon Item rows differ.',1;
IF EXISTS(SELECT * FROM dbo.Skill EXCEPT SELECT * FROM dbo.CocoonBaselineSkill) OR EXISTS(SELECT * FROM dbo.CocoonBaselineSkill EXCEPT SELECT * FROM dbo.Skill) OR EXISTS(SELECT * FROM dbo.BuffRemain EXCEPT SELECT * FROM dbo.CocoonBaselineBuff) OR EXISTS(SELECT * FROM dbo.CocoonBaselineBuff EXCEPT SELECT * FROM dbo.BuffRemain) THROW 51000,'Cocoon skill or state rows differ.',1;
IF (SELECT COUNT(*) FROM dbo.CocoonItemAudit)<>2 OR (SELECT COUNT(*) FROM dbo.CocoonItemAudit WHERE IID=6000 AND OldInfo=0 AND NewInfo=1 AND OldNum=1234 AND NewNum=1234 AND OtherChanged=0)<>1 OR (SELECT COUNT(*) FROM dbo.CocoonItemAudit WHERE IID=6000 AND OldInfo=1 AND NewInfo=1 AND OldNum=1234 AND NewNum=1234 AND OtherChanged=0)<>1 THROW 51000,'Cocoon wear/progress audit differs.',1;
IF (SELECT COUNT(*) FROM dbo.CocoonSaveAudit)<>1 OR (SELECT COUNT(*) FROM dbo.CocoonSaveAudit WHERE PID=8221 AND OldRage=200000 AND NewRage=200000 AND OtherChanged=0)<>1 THROW 51000,'Cocoon player save differs.',1;
SELECT 'cocoon|worn|exp1234|grade11|rage200000|foreign-preserved';
'@))
    [IO.File]::WriteAllLines((Join-Path $Directory "cocoon-$Label-sql.txt"),[string[]]$rows,[Text.UTF8Encoding]::new($false))
    if(($rows -join [Environment]::NewLine) -cne 'cocoon|worn|exp1234|grade11|rage200000|foreign-preserved'){throw "$Label cocoon SQL differs."}
    Invoke-SessionFixtureSql $Database @('-Q',@'
SET NOCOUNT ON;SET XACT_ABORT ON;BEGIN TRANSACTION;
UPDATE dbo.Item SET Info=0 WHERE IID=6000 AND PID=8221;
UPDATE dbo.Player SET Rage=200000 WHERE PID=8221;
DELETE dbo.CocoonItemAudit;DELETE dbo.CocoonSaveAudit;COMMIT TRANSACTION;
'@)
    "PASS $Label cocoon wear, form, save and foreign rows"
}
