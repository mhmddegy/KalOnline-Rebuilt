function Initialize-SessionArcherBow([string]$Database) {
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SET IDENTITY_INSERT dbo.Player ON;
INSERT dbo.Player (UID,PID,[Name],Class,Specialty,[Level],Strength,Health,Intelligence,Wisdom,Dexterity,
 CurHP,CurMP,PUPoint,SUPoint,Exp,Rage,GRole,[Map],X,Y,Z,Face,Hair)
VALUES (9110,8191,'BowFixture',2,0,2,60,1,1,1,5,149,157,0,0,0,0,0,0,34816,7168,0,0,0),
       (9111,8192,'BowOther',2,0,2,60,1,1,1,5,77,88,0,5,17,9,255,0,34816,7168,0,0,0);
SET IDENTITY_INSERT dbo.Player OFF;
INSERT dbo.Item (PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale)
VALUES (8191,5700,60110,0,1,1,100,99,197,0,0,0,0,0,0,0,0),
       (8192,5709,60110,0,136,1,13,12,145,1,2,3,4,1,6,7,8);
CREATE TABLE dbo.BowPlayerAudit(AuditID int IDENTITY PRIMARY KEY,PID int,OldHP int,NewHP int,OldMP int,NewMP int,OldRage int,NewRage int,
 [Level] int,Exp bigint,PU int,SU int,[Map] int,X int,Y int,Z int);
CREATE TABLE dbo.BowItemAudit(AuditID int IDENTITY PRIMARY KEY,IID int,OldPID int,NewPID int,OldInfo int,NewInfo int,OldNum int,NewNum int,
 OldMax int,NewMax int,OldCur int,NewCur int,OldVersion int,NewVersion int);
'@)
    Invoke-SessionFixtureSql $Database @('-Q', @'
CREATE TRIGGER dbo.AuditFixtureBowPlayer ON dbo.Player AFTER UPDATE AS
BEGIN
 SET NOCOUNT ON;
 INSERT dbo.BowPlayerAudit(PID,OldHP,NewHP,OldMP,NewMP,OldRage,NewRage,[Level],Exp,PU,SU,[Map],X,Y,Z)
 SELECT i.PID,d.CurHP,i.CurHP,d.CurMP,i.CurMP,d.Rage,i.Rage,i.[Level],i.Exp,i.PUPoint,i.SUPoint,i.[Map],i.X,i.Y,i.Z
 FROM inserted i JOIN deleted d ON i.PID=d.PID WHERE i.PID IN(8191,8192);
END;
'@)
    Invoke-SessionFixtureSql $Database @('-Q', @'
CREATE TRIGGER dbo.AuditFixtureBowItem ON dbo.Item AFTER INSERT,UPDATE,DELETE AS
BEGIN
 SET NOCOUNT ON;
 INSERT dbo.BowItemAudit(IID,OldPID,NewPID,OldInfo,NewInfo,OldNum,NewNum,OldMax,NewMax,OldCur,NewCur,OldVersion,NewVersion)
 SELECT COALESCE(i.IID,d.IID),d.PID,i.PID,d.Info,i.Info,d.Num,i.Num,d.MaxEnd,i.MaxEnd,d.CurEnd,i.CurEnd,d.SetGem,i.SetGem
 FROM inserted i FULL JOIN deleted d ON i.IID=d.IID WHERE i.IID IN(5700,5709) OR d.IID IN(5700,5709);
END;
'@)
}
function Initialize-SessionArcherBowAuth([string]$Database) {
    Invoke-SessionFixtureSql $Database @('-Q', "SET NOCOUNT ON; INSERT dbo.Login (UID,ID,PWD,Birth,[Type],ExpTime) VALUES (9110,'bowacct',0xFE1FFCB01F79,'19800101',8,0);")
}
function Assert-SessionArcherBow([string]$Database,[string]$Label) {
    $rows=@(Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SELECT PID,UID,[Name],Class,Specialty,[Level],Contribute,Exp,Strength,Health,Intelligence,Wisdom,Dexterity,
 CurHP,CurMP,PUPoint,SUPoint,Killed,Rage,GRole,[Map],X,Y,Z,Face,Hair FROM dbo.Player WHERE PID IN(8191,8192) ORDER BY PID;
SELECT PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale
 FROM dbo.Item WHERE IID IN(5700,5709) ORDER BY IID;
SELECT PID,OldHP,NewHP,OldMP,NewMP,OldRage,NewRage,[Level],Exp,PU,SU,[Map],X,Y,Z FROM dbo.BowPlayerAudit ORDER BY AuditID;
SELECT IID,OldPID,NewPID,OldInfo,NewInfo,OldNum,NewNum,OldMax,NewMax,OldCur,NewCur,OldVersion,NewVersion FROM dbo.BowItemAudit ORDER BY AuditID;
SELECT COUNT(*) FROM dbo.Skill WHERE PID IN(8191,8192);
SELECT COUNT(*) FROM dbo.Quest WHERE PID IN(8191,8192);
SELECT COUNT(*) FROM dbo.BuffRemain WHERE PID IN(8191,8192);
'@))
    $expected=@(
        '8191|9110|BowFixture|2|0|2|0|0|60|1|1|1|5|149|157|0|0|0|4|0|0|34816|7168|0|0|0'
        '8192|9111|BowOther|2|0|2|0|17|60|1|1|1|5|77|88|0|5|0|9|255|0|34816|7168|0|0|0'
        '8191|5700|60110|0|0|1|100|99|197|0|0|0|0|0|0|0|0'
        '8192|5709|60110|0|136|1|13|12|145|1|2|3|4|1|6|7|8'
        '8191|149|149|157|157|0|4|2|0|0|0|0|34816|7168|0'
        '8191|149|149|157|157|4|4|2|0|0|0|0|34816|7168|0'
        '5700|8191|8191|1|0|1|1|100|100|99|99|197|197'
        '5700|8191|8191|0|1|1|1|100|100|99|99|197|197'
        '5700|8191|8191|1|0|1|1|100|100|99|99|197|197'
        '0'
        '0'
        '0'
    )
    if(($rows-join"`n")-cne($expected-join"`n")){throw "$Label bow SQL wear, exact saves, quantity/durability or foreign metadata differed: '$($rows-join', ')'."}
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;SET XACT_ABORT ON;BEGIN TRANSACTION;
UPDATE dbo.Player SET Rage=0 WHERE PID=8191 AND UID=9110 AND CurHP=149 AND CurMP=157 AND Rage=4;
IF @@ROWCOUNT<>1 THROW 51000,'Bow player reset failed.',1;
UPDATE dbo.Item SET Info=1 WHERE IID=5700 AND PID=8191 AND Info=0 AND Num=1 AND MaxEnd=100 AND CurEnd=99 AND SetGem=197;
IF @@ROWCOUNT<>1 THROW 51000,'Bow item reset failed.',1;
DELETE dbo.BowPlayerAudit;DELETE dbo.BowItemAudit;COMMIT TRANSACTION;
'@)
    "PASS $Label bow two exact saves, three wear writes, no ammunition or durability mutations and unchanged foreign metadata"
}
function Assert-SessionArcherBowLogs([string]$Directory,[int]$Passes) {
    $rows=@(Get-LogContents $Directory|Where-Object{$_-cmatch '^(normal|error) LOG_DB\([^,]+,[^,]+,819[12],'})
    if($rows.Count){throw "Bow unexpected item/skill/persistence text audits: '$($rows-join', ')'."}
    'PASS bow neutral combat and wear produce no item/skill text audits'
}
function Assert-SessionArcherBowSqlLogs([string]$Database,[int]$Passes) {
    $rows=@(Invoke-SessionFixtureSql $Database @('-Q', 'SET NOCOUNT ON; SELECT COUNT(*) FROM dbo.Log WHERE MainType<>8 AND (ID1 IN(8191,8192) OR ID2 IN(8191,8192) OR IID IN(5700,5709));'))
    if(($rows-join"`n")-cne'0'){throw "Bow unexpected nine-field SQL audit rows: '$($rows-join', ')'."}
    'PASS bow neutral combat and wear produce no nine-field SQL audits'
}
