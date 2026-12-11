function Initialize-SessionMagePlayerFire([string]$Database){
 Invoke-SessionFixtureSql $Database @('-Q',@'
SET NOCOUNT ON;SET IDENTITY_INSERT dbo.Player ON;
INSERT dbo.Player(UID,PID,[Name],Class,Specialty,[Level],GRole,Strength,Health,Intelligence,Wisdom,Dexterity,CurHP,CurMP,PUPoint,SUPoint,[Map],X,Y,Z,Face,Hair,Exp,Rage)
VALUES(9140,8221,'MagePvpA',1,1,9,0,1,1,60,1,5,271,213,0,3,0,49152,7168,0,0,0,0,0),
(9141,8222,'MagePvpB',0,0,9,0,60,1,1,1,5,271,213,0,0,0,49184,7168,0,0,0,0,0),
(9142,8223,'MagePvpOther',1,1,9,255,1,1,60,1,5,77,88,0,5,0,49152,7168,0,0,0,17,9);
SET IDENTITY_INSERT dbo.Player OFF;
INSERT dbo.Item(PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale)
VALUES(8221,6000,60170,0,1,1,100,99,197,0,0,0,0,0,0,0,0),(8222,6001,60171,0,0,3,0,0,197,0,0,0,0,0,0,0,0),(8223,6009,60170,0,136,1,13,12,145,1,2,3,4,1,6,7,8);
CREATE TABLE dbo.MagePvpSave(AuditID int IDENTITY PRIMARY KEY,PID int,OldHP int,NewHP int,OldMP int,NewMP int,OldRole int,NewRole int,OldSU int,NewSU int,X int,Y int,Z int,OtherChanged bit);
CREATE TABLE dbo.MagePvpMarker(AuditID int IDENTITY PRIMARY KEY,Kind char(1),PID int,[Type] int,OldRemain int,NewRemain int);
CREATE TABLE dbo.MagePvpSkill(AuditID int IDENTITY PRIMARY KEY,PID int,FieldName varchar(8),SkillIndex int,OldValue int,NewValue int);
CREATE TABLE dbo.MagePvpItem(AuditID int IDENTITY PRIMARY KEY,IID int);
'@)
 Invoke-SessionFixtureSql $Database @('-Q',@'
CREATE TRIGGER dbo.AuditMagePvpPlayer ON dbo.Player AFTER UPDATE AS BEGIN SET NOCOUNT ON;
IF UPDATE([Level])
 INSERT dbo.MagePvpSave(PID,OldHP,NewHP,OldMP,NewMP,OldRole,NewRole,OldSU,NewSU,X,Y,Z,OtherChanged)
 SELECT i.PID,d.CurHP,i.CurHP,d.CurMP,i.CurMP,d.GRole,i.GRole,d.SUPoint,i.SUPoint,i.X,i.Y,i.Z,
 CASE WHEN EXISTS(SELECT i.UID,i.PID,i.Admin,i.[Name],i.Class,i.Specialty,i.[Level],i.Contribute,i.Exp,i.GID,i.Strength,i.Health,i.Intelligence,i.Wisdom,i.Dexterity,i.PUPoint,i.Killed,i.[Map],i.Face,i.Hair,i.RevivalId,i.Rage
 EXCEPT SELECT d.UID,d.PID,d.Admin,d.[Name],d.Class,d.Specialty,d.[Level],d.Contribute,d.Exp,d.GID,d.Strength,d.Health,d.Intelligence,d.Wisdom,d.Dexterity,d.PUPoint,d.Killed,d.[Map],d.Face,d.Hair,d.RevivalId,d.Rage) THEN 1 ELSE 0 END
 FROM inserted i JOIN deleted d ON i.PID=d.PID WHERE i.PID IN(8221,8222,8223);
ELSE IF UPDATE(SUPoint)
 INSERT dbo.MagePvpSkill(PID,FieldName,SkillIndex,OldValue,NewValue) SELECT i.PID,'SU',-1,d.SUPoint,i.SUPoint FROM inserted i JOIN deleted d ON i.PID=d.PID WHERE i.PID IN(8221,8222,8223);
END;
'@)
 Invoke-SessionFixtureSql $Database @('-Q',@'
CREATE TRIGGER dbo.AuditMagePvpSkill ON dbo.Skill AFTER INSERT,UPDATE,DELETE AS BEGIN SET NOCOUNT ON;
INSERT dbo.MagePvpSkill(PID,FieldName,SkillIndex,OldValue,NewValue)
SELECT COALESCE(i.PID,d.PID),'Skill',COALESCE(i.[Index],d.[Index]),ISNULL(d.[Level],-1),ISNULL(i.[Level],-1)
FROM inserted i FULL JOIN deleted d ON i.PID=d.PID AND i.[Index]=d.[Index] WHERE COALESCE(i.PID,d.PID) IN(8221,8222,8223);END;
'@)
 Invoke-SessionFixtureSql $Database @('-Q',@'
CREATE TRIGGER dbo.AuditMagePvpMarkers ON dbo.BuffRemain AFTER INSERT,UPDATE,DELETE AS BEGIN SET NOCOUNT ON;
INSERT dbo.MagePvpMarker(Kind,PID,[Type],OldRemain,NewRemain)
SELECT CASE WHEN d.PID IS NULL THEN 'I' WHEN i.PID IS NULL THEN 'D' ELSE 'U' END,COALESCE(i.PID,d.PID),COALESCE(i.[Type],d.[Type]),d.Remain,i.Remain
FROM inserted i FULL JOIN deleted d ON i.PID=d.PID AND i.[Type]=d.[Type] WHERE COALESCE(i.PID,d.PID) IN(8221,8222,8223);END;
'@)
 Invoke-SessionFixtureSql $Database @('-Q',@'
CREATE TRIGGER dbo.AuditMagePvpItems ON dbo.Item AFTER INSERT,UPDATE,DELETE AS BEGIN SET NOCOUNT ON;
INSERT dbo.MagePvpItem(IID) SELECT IID FROM inserted WHERE IID IN(6000,6001,6009) UNION SELECT IID FROM deleted WHERE IID IN(6000,6001,6009);END;
'@)
}
function Initialize-SessionMagePlayerFireAuth([string]$Database){
 Invoke-SessionFixtureSql $Database @('-Q',"SET NOCOUNT ON;INSERT dbo.Login(UID,ID,PWD,Birth,[Type],ExpTime) VALUES(9140,'mpvpaccta',0xFE1FFCB01F79,'19800101',8,0),(9141,'mpvpacctb',0xFE1FFCB01F79,'19800101',8,0);")
}
function Assert-SessionMagePlayerFire([string]$Database,[string]$Label){
 $destination=@(Invoke-SessionFixtureSql $Database @('-Q','SET NOCOUNT ON;SELECT X,Y,Z FROM dbo.Player WHERE PID=8222 AND UID=9141;'))
 if($destination.Count-ne1-or$destination[0]-notmatch'^(\d+)\|(\d+)\|23$'){throw "$Label Fire revival destination missing"}
 $x=[uint32]$Matches[1];$y=[uint32]$Matches[2]
 if($x-lt257298-or$x-gt257362-or$y-lt259358-or$y-gt259422){throw "$Label Fire revival coordinates outside proven bounds"}
 $rows=@(Invoke-SessionFixtureSql $Database @('-Q',@'
SET NOCOUNT ON;
SELECT UID,PID,Admin,[Name],Class,Specialty,[Level],Contribute,Exp,GID,GRole,Strength,Health,Intelligence,Wisdom,Dexterity,CurHP,CurMP,PUPoint,SUPoint,Killed,[Map],X,Y,Z,Face,Hair,RevivalId,Rage FROM dbo.Player WHERE PID IN(8221,8222,8223) ORDER BY PID;
SELECT PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale FROM dbo.Item WHERE PID IN(8221,8222,8223) OR IID IN(6000,6001,6009) ORDER BY IID;
SELECT PID,[Index],[Level] FROM dbo.Skill WHERE PID IN(8221,8222,8223) ORDER BY PID,[Index];
SELECT PID,FieldName,SkillIndex,OldValue,NewValue FROM dbo.MagePvpSkill ORDER BY AuditID;
SELECT PID,OldHP,NewHP,OldMP,NewMP,OldRole,NewRole,OldSU,NewSU,X,Y,Z,OtherChanged FROM dbo.MagePvpSave ORDER BY PID,AuditID;
SELECT Kind,PID,[Type],ISNULL(OldRemain,0),ISNULL(NewRemain,0) FROM dbo.MagePvpMarker ORDER BY AuditID;
SELECT (SELECT COUNT(*) FROM dbo.MagePvpItem)+(SELECT COUNT(*) FROM dbo.Quest WHERE PID IN(8221,8222,8223))+(SELECT COUNT(*) FROM dbo.BuffRemain WHERE PID IN(8221,8222,8223));
'@))
 $expected=@(
 '9140|8221|0|MagePvpA|1|1|9|0|0|0|3|1|1|60|1|5|271|192|0|1|0|0|49152|7168|0|0|0|0|0',
 "9141|8222|0|MagePvpB|0|0|9|0|0|0|0|60|1|1|1|5|271|213|0|0|0|0|$x|$y|23|0|0|0|0",
 '9142|8223|0|MagePvpOther|1|1|9|0|17|0|255|1|1|60|1|5|77|88|0|5|0|0|49152|7168|0|0|0|0|9',
 '8221|6000|60170|0|1|1|100|99|197|0|0|0|0|0|0|0|0',
 '8222|6001|60171|0|0|3|0|0|197|0|0|0|0|0|0|0|0',
 '8223|6009|60170|0|136|1|13|12|145|1|2|3|4|1|6|7|8',
 '8221|2|2',
 '8221|Skill|2|-1|1','8221|SU|-1|3|2','8221|Skill|2|1|2','8221|SU|-1|2|1',
 '8221|271|271|213|192|0|3|1|1|49152|7168|0|0',
 '8222|271|0|213|213|0|0|0|0|49184|7168|0|0',
 "8222|0|271|213|213|0|0|0|0|$x|$y|23|0",
 'I|8222|65|0|600','I|8222|67|0|600','U|8222|67|600|600','U|8222|65|600|600','D|8222|67|600|0','D|8222|65|600|0','0')
 foreach($row in $rows){"TRACE $Label player Fire SQL $row"}
 if(($rows-join"`n")-cne($expected-join"`n")){throw "$Label Fire SQL fields, exact saves, progression or marker order differed: $($rows-join', ')"}
 Invoke-SessionFixtureSql $Database @('-Q',@'
SET NOCOUNT ON;SET XACT_ABORT ON;BEGIN TRANSACTION;
UPDATE dbo.Player SET GRole=0,CurMP=213,SUPoint=3 WHERE UID=9140 AND PID=8221 AND GRole=3 AND CurMP=192 AND SUPoint=1;
IF @@ROWCOUNT<>1 THROW 51000,'Fire caster reset failed',1;
UPDATE dbo.Player SET X=49184,Y=7168,Z=0 WHERE UID=9141 AND PID=8222 AND CurHP=271 AND Killed=0;
IF @@ROWCOUNT<>1 THROW 51000,'Fire victim reset failed',1;
DELETE dbo.Skill WHERE PID=8221 AND [Index]=2 AND [Level]=2;
IF @@ROWCOUNT<>1 THROW 51000,'Fire skill reset failed',1;
DELETE dbo.MagePvpSave;DELETE dbo.MagePvpSkill;DELETE dbo.MagePvpMarker;DELETE dbo.MagePvpItem;COMMIT TRANSACTION;
'@)
 "PASS $Label player Fire rank2/SU1 before save, MP192 role3, three exact saves, ordered KO markers, revival reload and untouched items/foreign fields"
}
function Get-SessionMagePlayerFireLogs([int]$Passes,[switch]$Sql){
 for($i=0;$i-lt$Passes;++$i){foreach($row in @('0|14|8221|0|0|2|1|0|0','0|18|8221|0|0|24|2|0|0','0|14|8221|0|0|2|2|0|0','0|18|8221|0|0|24|1|0|0')){if($Sql){$row}else{'normal LOG_DB('+$row.Replace('|',',')+')'}}}
}
function Assert-SessionMagePlayerFireLogs([string]$Directory,[int]$Passes){
 $rows=@(Get-LogContents $Directory|Where-Object{$_-cmatch'^(normal|error) LOG_DB\([^,]+,[^,]+,822[123],'})
 $expected=@(Get-SessionMagePlayerFireLogs $Passes)
 if((($rows|Sort-Object)-join"`n")-cne(($expected|Sort-Object)-join"`n")){throw "Fire text audit mismatch: $($rows-join', ')"};'PASS exact four skill/point text audits per player Fire flow'
}
function Assert-SessionMagePlayerFireSqlLogs([string]$Database,[int]$Passes){
 $rows=@(Invoke-SessionFixtureSql $Database @('-Q','SET NOCOUNT ON;SELECT MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4 FROM dbo.Log WHERE MainType<>8 AND (ID1 IN(8221,8222,8223) OR ID2 IN(8221,8222,8223));'))
 $expected=@(Get-SessionMagePlayerFireLogs $Passes -Sql)
 if((($rows|Sort-Object)-join"`n")-cne(($expected|Sort-Object)-join"`n")){throw "Fire SQL nine-field audit mismatch: $($rows-join', ')"};'PASS exact four nine-field skill/point SQL audits per player Fire flow'
}
