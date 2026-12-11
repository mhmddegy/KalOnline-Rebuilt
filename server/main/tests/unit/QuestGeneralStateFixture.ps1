function Initialize-SessionQuestGeneralState([string]$Database) {
    Invoke-SessionFixtureSql $Database @('-Q', @'
SET NOCOUNT ON;
SET IDENTITY_INSERT dbo.Player ON;
INSERT dbo.Player(UID,PID,[Name],Class,Specialty,[Level],Strength,Health,Intelligence,Wisdom,Dexterity,CurHP,CurMP,PUPoint,SUPoint,[Map],X,Y,Z,Face,Hair)
VALUES(9054,8135,'QStateFixture',0,0,2,60,1,1,1,5,149,157,0,0,0,17408,7168,0,0,0),
      (9055,8136,'QStateOther',0,0,2,60,1,1,1,5,149,157,0,0,0,17408,7168,0,0,0);
SET IDENTITY_INSERT dbo.Player OFF;
INSERT dbo.Item(PID,IID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale)
VALUES(8136,5467,60020,7,136,9,13,12,145,1,2,3,4,1,6,7,8);
CREATE TABLE dbo.QuestGeneralStatePlayerAudit(AuditID int IDENTITY PRIMARY KEY,PID int,OldHP smallint,NewHP smallint,OldMP smallint,NewMP smallint,[Level] tinyint,Experience bigint,[Map] tinyint,X int,Y int,Z int);
CREATE TABLE dbo.QuestGeneralStateItemAudit(AuditID int IDENTITY PRIMARY KEY,PID int,IID int,[Index] int,Num int);
GO
CREATE TRIGGER dbo.SessionQuestGeneralStatePlayerAudit ON dbo.Player AFTER UPDATE AS
SET NOCOUNT ON;
INSERT dbo.QuestGeneralStatePlayerAudit SELECT i.PID,d.CurHP,i.CurHP,d.CurMP,i.CurMP,i.[Level],i.Exp,i.[Map],i.X,i.Y,i.Z FROM inserted i JOIN deleted d ON i.PID=d.PID WHERE i.PID IN(8135,8136);
GO
CREATE TRIGGER dbo.SessionQuestGeneralStateItemAudit ON dbo.Item AFTER INSERT,UPDATE,DELETE AS
SET NOCOUNT ON;
INSERT dbo.QuestGeneralStateItemAudit SELECT COALESCE(i.PID,d.PID),COALESCE(i.IID,d.IID),COALESCE(i.[Index],d.[Index]),ISNULL(i.Num,0) FROM inserted i FULL JOIN deleted d ON i.IID=d.IID WHERE COALESCE(i.PID,d.PID) IN(8135,8136);
GO
'@)
}
function Initialize-SessionQuestGeneralStateAuth([string]$Database) {
    Invoke-SessionFixtureSql $Database @('-Q',"SET NOCOUNT ON; INSERT dbo.Login(UID,ID,PWD,Birth,[Type],ExpTime) VALUES(9054,'qstateacct',0xFE1FFCB01F79,'19800101',8,0);")
}
function Assert-SessionQuestGeneralState([string]$Database,[string]$Label) {
    $rows=@(Invoke-SessionFixtureSql $Database @('-Q',@'
SET NOCOUNT ON;
SELECT PID,UID,[Name],Class,Specialty,[Level],Contribute,Exp,Strength,Health,Intelligence,Wisdom,Dexterity,CurHP,CurMP,PUPoint,SUPoint,[Map],X,Y,Z,Rage,Killed,Face,Hair FROM dbo.Player WHERE PID IN(8135,8136) ORDER BY PID;
SELECT PID,[Index],Prefix,Info,Num,MaxEnd,CurEnd,SetGem,XAttack,XMagic,XDefense,XHit,XDodge,Protect,Special,Scale FROM dbo.Item WHERE PID IN(8135,8136) ORDER BY PID;
SELECT PID,OldHP,NewHP,OldMP,NewMP,[Level],Experience,[Map],X,Y,Z FROM dbo.QuestGeneralStatePlayerAudit ORDER BY AuditID;
SELECT PID,[Index],Num FROM dbo.QuestGeneralStateItemAudit ORDER BY AuditID;
SELECT (SELECT COUNT(*) FROM dbo.Skill WHERE PID IN(8135,8136)),(SELECT COUNT(*) FROM dbo.Quest WHERE PID IN(8135,8136));
'@))
    $expected=@(
        '8135|9054|QStateFixture|0|0|2|0|0|60|1|1|1|5|149|157|0|0|0|17408|7168|0|0|0|0|0'
        '8136|9055|QStateOther|0|0|2|0|0|60|1|1|1|5|149|157|0|0|0|17408|7168|0|0|0|0|0'
        '8135|237|0|0|1|0|0|0|0|0|0|0|0|0|0|0'
        '8136|60020|7|136|9|13|12|145|1|2|3|4|1|6|7|8'
        '8135|149|149|157|157|2|0|0|17408|7168|0'
        '8135|149|149|157|157|2|0|0|17408|7168|0'
        '8135|237|1'
        '0|0'
    )
    if(($rows-join "`n") -cne ($expected-join "`n")){throw "$Label GeneralState exact owner/foreign/items/two-saves/audits differ: '$($rows-join ', ')'."}
    $ids=@(Invoke-SessionFixtureSql $Database @('-Q','SET NOCOUNT ON; SELECT IID FROM dbo.Item WHERE PID=8135;'))
    if($ids.Count-ne 1){throw 'GeneralState reward did not have exactly one persistent IID.'}
    $script:questGeneralStateRewardIds+= [int]$ids[0]
    Invoke-SessionFixtureSql $Database @('-Q',@'
SET NOCOUNT ON;SET XACT_ABORT ON;BEGIN TRANSACTION;
DELETE dbo.Item WHERE PID=8135 AND [Index]=237 AND Num=1;
IF @@ROWCOUNT<>1 THROW 51000,'GeneralState owned reward reset failed',1;
DELETE dbo.QuestGeneralStatePlayerAudit;DELETE dbo.QuestGeneralStateItemAudit;
COMMIT TRANSACTION;
'@)
    "PASS $Label exact FishTrap owned reward, two full saves, state-reset normal reload and foreign raw metadata"
}
function Assert-SessionQuestGeneralStateSqlLogs([string]$Database) {
    $rows=@(Invoke-SessionFixtureSql $Database @('-Q','SET NOCOUNT ON; SELECT MainType,LogType,ID1,ID2,IID,Val1,Val2,Val3,Val4 FROM dbo.Log WHERE MainType<>8 AND ID1 IN(8135,8136);'))
    $expected=@($script:questGeneralStateRewardIds|ForEach-Object{"2|2|8135|0|$_|237|1|0|0"})
    if((($rows|Sort-Object)-join "`n") -cne (($expected|Sort-Object)-join "`n")){throw "GeneralState exact nine-column reason2 audit differs: '$($rows-join ', ')'."}
    'PASS GeneralState SQL Log contains only each exact owned FishTrap reason2 insertion'
}
