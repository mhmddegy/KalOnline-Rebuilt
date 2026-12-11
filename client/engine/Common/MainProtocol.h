#pragma once

#define SERVER_PORT				30001
#define PROTOCOL_SEED			3793	// http://www.rsok.com/~jrm/printprimes.html
#define PROTOCOL_MAGICNUMBER	9052
#pragma warning(disable : 4200)

enum S2C_PROTOCOL
{
	S2C_SIEGEGUNSET,	//0		// 'bdd' [0][state][nHtml] : sequence, state, html number 
								// 'bb'  [1][Time] : 설치 프로그래스 바 그리기 
								// 'bddd'  [2][npcid][dwGState][dwFlagItem] : 설치 프로그래스 바 종료, 깃발 (?)										   
								// 'bb'  [3][Time] : 해체 프로그래스 바 그리기 
								// 'bdd'  [4][npcid][dwGState] : 해체 프로그래스 바 종료  
	S2C_SIEGEGUNCONTROL,		// "bdwws"   [0][MonsterID][Dir][Dir] : 탑승됨  MonsterID, 초기방향, 현재방향, 몬스터이름
								// "bd"    [1][MonsterID]      : 해체
								// "bdddb" [2][MonsterID][Point.X][Point.Y][LorR]   회전        MonsterID, Left(0) or Right(1)
								// "bdw"   [3][MonsterID][nDir]    회전정지    MonsterID, Dir
								// "bdw"   [4][MonsterID][nDir]    방향 초기화
								// "b"		[5]					   파괴
	S2C_REQGUID,		// GUID 체크요청 메세지	"m"
	S2C_REQCRC,			// CRC 체크요청 메세지	"m"
	S2C_ITEMINFO,
	S2C_PUTONITEM,
	S2C_PUTOFFITEM,
	S2C_INSERTITEM,
	S2C_TRASHITEM,
	S2C_UPDATEITEMNUM,
	S2C_SKILLADDVALUE,		// 10
	S2C_SKILLREDISTRIBUTE,	// 스킬 삭제, "bb" 스킬 인덱스, 0: 일반스킬, 1:자동습득 스킬(강제 삭제)
	S2C_PKBULLETININFO,		//  PK방정보
	S2C_GETSTALLINFO,
	S2C_MORA,				//	가위바위보 이벤트.
	S2C_NOTICE,
	S2C_SKILLINFO,
	S2C_PLAYERINFO,
	S2C_FRD,
	S2C_MAIL,
	S2C_LUCKYBLOW,			// 20
	S2C_MSTATEEX,
	S2C_MAPSTATE,
	S2C_CHANGEFACE,
	S2C_PLAYER_ANIMATION,	// 플레이어 애니메이션
	S2C_DELPLAYERINFO,		// 삭제캐릭정보 "bm" 삭제캐릭수, 관련정보
	S2C_RESTOREPLAYER,		// 복구 결과 "b" 
							// 복구성공:0(리조인),
							// 복구실패:1 (캐릭 빈 자리가 없음)
							//			2 (완전히 삭제된 캐릭)
							//			3 (문제 발생, 담당자 문의)
	S2C_ANS_LOAD,
	S2C_ANS_START,
	S2C_ANS_RESTART,
	S2C_ALIVE,				// 30
	S2C_GETMYTELPT,
	S2C_SETMYTELPT,
	S2C_MOVEBEFORE,
	S2C_MOVEPLAYER_ON,
	S2C_MOVEPLAYER_END,
	S2C_MOVEMONSTER_ON,
	S2C_MOVEMONSTER_END,
	S2C_MOVENPC_ON,
	S2C_MOVENPC_END,
	S2C_MOVEHORSE_ON_____RESERVED,	// 40
	S2C_MOVEHORSE_END_____RESERVED,
	S2C_CODE,
	S2C_ANS_LOGIN,
	S2C_ANS_NEWPLAYER,
	S2C_CLOSE,
	S2C_GSTATE,
	S2C_PET,				// bb, 0:시작/1:끝, 0:매,1:부엉이,2:까마귀    
	S2C_TOOJUN,				// "b"	[0][게임종료원인]	0:레벨,1:금전부족
							// "bbb"[1][UserCard][NPCCard]	카드번호
							// "bb"	[2][WinLose]	0:Win, 1:Lose
	S2C_KAL21,				// "b"	[0][게임종료원인]	0:레벨,1:금전부족
							// "bbb"[1][UserCard][NPCCard]	카드번호
							// "bb"	[2][UserCard]	카드번호
							// "bb"	[3][NPCCard]	카드번호
							// "bb"	[4][WinLose]	0:Win, 1:Lose
	S2C_CREATEPLAYER,		// 50
	S2C_CREATEMONSTER,
	S2C_CREATENPC,
	S2C_CREATEHORSE_____RESERVED,
	S2C_CREATEITEM,
	S2C_REMOVEPLAYER,
	S2C_REMOVEMONSTER,
	S2C_REMOVENPC,
	S2C_REMOVEHORSE_____RESERVED,
	S2C_REMOVEITEM,
	S2C_CHATTING,			// 60
	S2C_ACTION,
	S2C_ATTACK,
	S2C_SKILL,
	S2C_INFODIE,
	S2C_DEFENSE,	// not use
	S2C_PROPERTY,
	S2C_MESSAGE,
	S2C_MESSAGEV,
	S2C_UPDATEPROPERTY,
	S2C_TELEPORT,			// 70
	S2C_MSTATE,
	S2C_UPDATEMPROPERTY,
	S2C_EFFECT,
	S2C_SENDHTML,
	S2C_ASKTRADE,
	S2C_ITEMLIST,
	S2C_OPENTRADE,
	S2C_CLOSETRADE,
	S2C_SHOWOFFITEM,
	S2C_ANS_TRADEITEM,		// 80
	S2C_SKILLUP,
	S2C_ASKPARTY,
	S2C_PARTYMEMPOS,
	S2C_PARTYINFO,
	S2C_UPDATEPARTY,
	S2C_SAVEQUEST,
	S2C_QUESTINFO,
	S2C_STORAGEINFO,
	S2C_INSERT_SITEM,
	S2C_UPDATE_SITEMNUM,	// 90
	S2C_UPDATEITEMEND,
	S2C_UPDATEITEMINFO,
	S2C_ANS_GAMEEXIT,
	S2C_GUILD,
	S2C_MESSAGEPK,
	S2C_ASKPVP,
	S2C_ANS_COPYPLAYER,
	S2C_BILLINGINFO,
	S2C_BILLINGALERT,
	S2C_MLM,				// 100
	S2C_MOVEDASHPLAYER_ON,
	S2C_MOVEDASHPLAYER_END,
	S2C_SHORTCUT,
	S2C_EFFECTMIX,
	S2C_MIX,
	S2C_BATTLEFIELD,		// 시나리오3 전장
	S2C_HACKSHEILDCRC,
	S2C_TOWERCRASH,			// 시나리오 3-1 거점파괴
	S2C_NAMCHEON,		// 남천촉열매 이벤트 // "bb" 0: 친구 리스트 요청  // "bb" 1: 이동 요청

	S2C_NOTICE_2,
	
	S2C_EVENT_SNOWFALL_COUNT,	// 천하타설 갯수 요청 
	S2C_ISLAND_SNOW,	// 크리스마스 섬 눈
	S2C_ANS_BUYITEM_HONOR,		//	사용할 예정 없음.
	S2C_ANS_BUYITEM_HONOR_FAILED,
	S2C_ANS_HONOR_INFO,
	S2C_EVENT_SLEEPINGACCOUNT, // 휴면 계정 이벤트 결과 
	S2C_EVENT_NEWACCOUNT, // 신규 유저 추천 이벤트 결과   
	S2C_LEARNSKILL_HONOR_FAILED,
	S2C_ENCHANT_FAILED,
	S2C_ANS_SKILLUP_OVERRUN,
	S2C_BATTLEFIELD_3_2,	// 군주 보호 모드
	S2C_LOADPROTECT,		// 시나리오 3-2 군주 보호    
	S2C_ANS_SHOWDOWN,
	S2C_NEWYEARTHROW,		// 윷놀이 이벤트 "b" 0:실패, 1:도...5:모
	S2C_REQ_SHOWDOWN,
	
	S2C_EFFECT_EX,			// "ddb" 사용자, 대상, 이펙트 종류  
	S2C_SENDSEED,
	S2C_OVERLAPSKILL,		// "ddd" 대상 id ,스킬 번호 , 중첩된 횟수
	S2C_ANS_DUNGEON,		// npc 대화 처리 "dd" 남은 입장 가능한 시간 , 남은 무료 버프 시간 
	
	S2C_END,
	S2C_RESULT_CODE,
	S2C_DATELIMITTIME,
	S2C_EVENT_FISHING = 130,         //TODO: Conflict with S2C_END... err.. -HighGamer.. fix later
	S2C_BATTLEFIELD_3_3 = 121,
	S2C_CREATESTRUCTURE = 133, //Guessed ? unknown -HighGamer
	S2C_REMOVESTRUCTURE = 134,
	S2C_STRUCTURE = 135,
	S2C_ARMY = 136,
	S2C_DOGGEBI_LORD_EVENT = 137,
	S2C_HAPPY_HOUR = 138,
	S2C_ISLAND_OF_BATTLEFIELD = 139,
	S2C_ARMY_MEMBER_INFO = 140,		//Unknown packet types.. can't find them
	S2C_ARMY_MEMBER_POS = 141,		//Unknown packet types.. can't find them
	S2C_ARMYCHATTING = 142,			//Unknown packet types.. can't find them
	S2C_RETURN_USER = 180,			//102 on 2021 engine, unknown for 2010.. guessed value -HighGamer
	S2C_SERVER_MOVE_REGIST = 181,   //6? on 2021 engine, unknown for 2010.. guessed value -HighGamer
	S2C_WHANIN_USER_MOVE = 182,     //7? on 2021 engine, unknown for 2010.. guessed value -HighGamer
	S2C_TAIWAN_BOKJOOMONEY = 185,   //guessed unknown ? -HighGamer
	S2C_SECOND_LOGIN = 143,
	S2C_PLAYER_SUMMON = 144,
	S2C_GSTATE_EX = 145,
	S2C_OWN_TELEPORT = 146,
	S2C_QUICK_RUNNING = 147,
	S2C_MSTATE_EX = 148,
	S2C_ASK_PLATOON = 152,
	S2C_ASK_PARTY_IN_PLATOON = 153,
	S2C_PLATOON_INFO = 154,
	S2C_ASK_COMPANY = 156,
	S2C_ASK_PARTY_IN_COMPANY = 157,
	S2C_ASK_PLATOON_IN_COMPANY = 158,
	S2C_COMPANY_INFO = 159,
	S2C_PLATOON_HEAD_LIST = 160,
	S2C_RESTORE_EXP = 163,
	S2C_MESSAGEV_EX = 164, //Guess -HighGamer
	S2C_MESSAGE_EX = 165, //Guess -HighGamer
	S2C_TOWER_OF_PRIEST_OP_EVENT_BEGIN = 167,
	S2C_TOWER_OF_PRIEST_OP_EVENT_END = 168,
	S2C_TOWER_OF_PRIEST_EN_EVENT_BEGIN = 169,
	S2C_TOWER_OF_PRIEST_EN_EVENT_END = 170,
	S2C_MOVEDASH_ON = 172,
	S2C_MOVEDASH_END = 173,
	S2C_DASHSKILL = 174,
	S2C_ATTACK_STOP = 175,
	S2C_HELL_ISLAND = 177,
	S2C_SONOFTHESKY = 178, //This whole system is missing.

};

enum C2S_PROTOCOL
{
	C2S_RESTOREPLAYER,	// 삭제 캐릭 복구	"d" PID
	C2S_ACKGUID,		// GUID 체크결과 메세지	"m"
	C2S_LOGIN,
	C2S_ACKCRC,			// CRC 체크결과 메세지	"m"
	C2S_NEWPLAYER,
	C2S_ALIVE,
	C2S_COPYPLAYER,
	C2S_DELPLAYER,
	C2S_CONNECT,
	C2S_ANS_CODE,
	C2S_LOADPLAYER,	// 10

	C2S_START,		// 11
	C2S_EX_GEUMJUN_JAMOJUN,	// "bb" [0][교환금액] : 자모전->금전 0:1000,1:3000,2:5000,3:10000,4:50000,5:100000
							// "bb" [1][교환금액] : 금전->자모전 0:100,1:300,2:500,3:1000,4:5000,5:10000
	C2S_TOOJUN,				// "b"	[0]:게임시작
							// "bb" [1][베팅여부][베팅금액]	0:베팅+[베팅금액], 1:베팅포기
							// "b"	[2]:결과요청
	C2S_KAL21,				// "b"	[0]:게임시작
							// "bb"	[1][베팅여부][베팅금액]	0:베팅, 1:베팅포기
							// "b"	[2]:카드더받기
							// "b"	[3]:카드그만받기
							// "b"	[4]:결과요청
	C2S_ATTACK,
	C2S_SKILL,
	C2S_CHATTING,
	C2S_TELEPORT,
	C2S_RESTART,
	C2S_MOVE_ON,	// 20
	C2S_MOVE_END,
	C2S_ASKNPC,
	C2S_ITEMLIST,
	C2S_BUYITEM,
	C2S_SELLITEM,
	C2S_DROPITEM,
	C2S_GAMEEXIT,
	C2S_SHOWOFFITEM,
	C2S_ACTION,
	C2S_UPDATEPROPERTY,	// 30
	C2S_REST,
	C2S_PICKUPITEM,
	C2S_USEITEM,
	C2S_ASKTRADE,
	C2S_ANS_ASKTRADE,
	C2S_CANCELTRADE,
	C2S_REVIVAL,
	C2S_SIEGEGUN,			// 'db' [npcid][0] : NPC 클릭 
							// 'dbb' [npcid][1][index-319] : 설치 							
							// 'db' [npcid][2] : 바 그리기 취소 
	C2S_SIEGEGUNSET,		// 'db' [npcid][0] : 탑승
							// 'db' [npcid][1] : 해체
							// 'db' [npcid][2] : 해체 취소
							// 'db' [npcid][3] : 하차
	C2S_SIEGEGUNCONTROL,//40// "bd"   [1][npcid]	: 하차
							// "bddb" [2][Point.X][Point.Y][LorR] : 회전   목표좌표
							// "b"    [3]           : 회전중지
							// "bdd"  [4][Point.X][Point.Y]       : 발사    목표좌표
	C2S_LEARNSKILL,
	C2S_SKILLUP,
	C2S_PRESKILL,
	C2S_ASKPARTY,
	C2S_ANS_ASKPARTY,
	C2S_GUILD,
	C2S_LEAVEPARTY,
	C2S_EXILEPARTY,
	C2S_PUTINSTORAGE,
	C2S_PUTOUTSTORAGE,	// 50
	C2S_QUEST,
	C2S_STORAGEINFO,
	C2S_PET,
	C2S_ANNUALEVENTREST,	// 1주년 이벤트 휴면
	C2S_ANNUALEVENTNEW,		// 1주년 이벤트 신규
	C2S_SAVEREVIVALPT,
	C2S_ENCHANTITEM,
	C2S_SETSTALLINFO,
	C2S_MOD2NDJOB,			// 전직의 돌  "b" 0 : 유랑검객, 1 : 장군 2 : 달궁, 3 : 견룡군 장군 4 : 도인, 5 : 중방의장
	C2S_UPPER_CHANCE_STONE,	// 60	// 기회의 돌
	C2S_PLAYER_ANIMATION,	// 플레이어 애니메이션
	C2S_TRADEITEM,
	C2S_TRASHITEM,
	C2S_FRD,
	C2S_PUTONITEM,
	C2S_PUTOFFITEM,
	C2S_SWITCHSTALL,
	C2S_EVENT,
	C2S_QUESTJOB_END,		// 퀘스트직업 종료.
	C2S_GETSTALLINFO,		// 70
	C2S_BUYITEMATSTALL,
	C2S_MORA,				// 가위바위보이벤트.
	C2S_COOKING,			// "b"	0:요리	1:속도의 비약
							// 0:요리 + w(개수) "bwwwwwww"	
							// 고등어 생간장구이/매운 양념구이/무침 조림/훈제 연어/연어 된장찜/ 장어 구이/ 장어 보양탕
							// 1:속도의 비약 + w(개수) "bwww"
							// 혈액으로 녹인 도미/속도의 비약/속도의 비약
	C2S_ANS_REVIVALSKILL,
	C2S_SKILLREDISTRIBUTE,  // 스킬재분배 
	C2S_BOKJOOMUNY,			// "b"	0:금보따리, 1:은보따리, 2:보따리 열기
	C2S_DANJI,				// "b"	0:금단지, 1:은단지, 2:단지 열기
	C2S_INITSTAT,
	C2S_PKBULLETININFO,     // PK방정보
	C2S_ASKPVP,				// 80
	C2S_ANS_ASKPVP,
	C2S_TRANSFORM,
	C2S_BLESS,              // 축복
	C2S_TRANSFORMSKILL,     // 변신스킬
	C2S_MLM,
	C2S_MOVEDASH_ON,        // 대쉬
	C2S_MOVEDASH_END,       // 대쉬
	C2S_PKSTATUS,
	C2S_SHORTCUT,
	C2S_SETMYTELPT,			// 90
	C2S_UPGRADEITEM,
	C2S_MAIL,
	C2S_CANCELITEMMONSTER,	// 보물상자 클릭 취소
	C2S_GETITEMMONSTER,		// 보물상자 클릭
	C2S_CHANGEGUILDNAME,
	C2S_CHANGEPLAYERNAME,
	C2S_NPC,
	C2S_MIXING,				// "bddddd"	0:무기강화1:신규무기2:신비혈마석(무기강화)/조합타입/주아이템/무기/방어구/재료1/재료2
	C2S_MIXSETDEFENSE,		// Set방어구, C2S_ENCHANTITEM 과 동일한 파라메터사용.. by HWC
	C2S_BATTLEFIELD,		// "b"  0:등록 취소
							//		1:등록 확인


	// 신서버 오픈 이벤트 관련
	C2S_EVENT_NEWSERVER_NPC, 
    
	// 100
	C2S_HSCLIENTERRCODE,	// "d" 클라이언트측 핵실드 에러로그
	C2S_TOWERCRASH,

	C2S_NAMCHEON,	// "b" 0: 친구 리스트 요청  // "b" 1: 이동 요청
	C2S_EVENT_NAMCHEONITEM, // 남천촉의 열매 사용시...리스트 요청용 패킷...  // 105
	C2S_EVENT_SNOWFALL, // 천하타설 열매 이벤트 

	C2S_WRITE_CLIENT_MSG,
	C2S_REQ_HONOR_INFO,
	C2S_EVENT_SNOWFALL_COUNT,
	C2S_REQ_BUYITEM_HONOR,	
	C2S_EVENT_NEWACCOUNT,	// 신규 유저 추천 이벤트`	 추천 요청 "bs" b : 0 | s : 케릭명  아이템 받기 요청 "b" 1    
	C2S_EVENT_SLEEPINGACCOUNT, // 휴먼 계정 복귀 이벤트	 아이템 받기 요청 "b" 1  

	C2S_LEARNSKILL_HONOR,
	C2S_REQ_SKILLUP_OVERRUN,
	C2S_DAMAGE,	
	C2S_REQ_SHOWDOWN,
	C2S_LOADPROTECT,
	C2S_UPDATE_HONOR_SHOW_OPTION,
	C2S_NEWYEARTHROW,		//윷놀이 이벤트
	C2S_VALENTINE,			//발렌타인데이, 아이템 선택 코드 1~10 "b"
	C2S_ANS_SHOWDOWN,
	C2S_ITEM_BOMB,		// "bdd" [b](Type) 0 : 사용, 1 : 사용 취소, 2 : 폭탄 투척 
						//        [dd](XY) 투척하는 곳의 좌표 ( 투척하지 않을 때는 빈 값 )
	C2S_ITEM_TELEPORT,	// "d"	0 : Index 1123일때, 1 : Index 1117일때 
	C2S_ITEM_INVINCIBILITY,	// "d"  0 : Index 1122 일때, 1 : Index 1176 일때
	
	C2S_REQUESTSEED,
	C2S_SENDSEED,
	C2S_ANS_DUNGEON,
	C2S_REQ_DUNGEON,
	C2S_LOCKITEM,
	C2S_UNLOCKITEM_LEVEL1,
	C2S_UNLOCKITEM_LEVEL2,

	C2S_END,
	C2S_BATTLEFIELD_3_3,              //Wrong should be 113.. but o well can't do it.
	C2S_ISLAND_OF_BATTLEFIELD,        //Wrong should be 116.. but o well can't do it.
	C2S_SECOND_LOGIN,                 //Wrong should be 117.. but o well can't do it.
	C2S_PLAYER_SUMMON,                //Wrong should be 118.. but o well can't do it.
	C2S_OWN_TELEPORT,                 //Wrong should be 119.. but o well can't do it.
	C2S_ASK_PLATOON,                  //Wrong should be 121.. but o well can't do it.
	C2S_ASK_PARTY_IN_PLATOON,         //Wrong should be 122.. but o well can't do it.
	C2S_ASK_PARTY_IN_COMPANY,         //Wrong should be ? guessed -HighGamer
	C2S_ASK_PLATOON_IN_COMPANY,       //Wrong should be ? guessed -HighGamer
	C2S_ANS_ASK_PLATOON,              //Wrong should be 124.. but o well can't do it.
	C2S_UPGRADE_PARTY_BY_PLATOON,     //Wrong should be 127.. but o well can't do it.
	C2S_ASK_COMPANY,                  //Wrong should be 129.. but o well can't do it.
	C2S_ANS_ASK_COMPANY,              //Wrong should be 132.. but o well can't do it.
	C2S_ANS_ASK_PARTY_IN_PLATOON,     //Wrong should be 134.. but o well can't do it.
	C2S_ANS_ASK_PARTY_IN_COMPANY,     //Wrong should be 134??.. but o well can't do it.
	C2S_ANS_ASK_PLATOON_IN_COMPANY,   //Wrrong should be ??? guesed -HighGamer
	C2S_LEAVE_PLATOON,                //Wrong should be 135? 125?.. but o well can't do it. (COMPANY AND PLATOON SAME PACKET)
	C2S_EXILE_PLATOON,                //Wrong should be 136? 126?.. but o well can't do it. (COMPANY AND PLATOON SAME PACKET)
	C2S_ELEMENT_CHANGE,               //Wrong should be 137.. but o well can't do it. 
	C2S_LEAVE_ALL_PLATOON,            //Wrong should be 139? 128?.. but o well can't do it. (COMPANY AND PLATOON SAME PACKET)
	C2S_ASK_PLATOON_HEAD_LIST,        //Wrong should be 140.. but o well can't do it.
	C2S_LEAVE_COMPANY,                //Wrong should be 135.. but o well can't do it. (COMPANY AND PLATOON SAME PACKET)
	C2S_EXILE_COMPANY,                //Wrong should be 136.. but o well can't do it. (COMPANY AND PLATOON SAME PACKET)
	C2S_UPGRADE_PLATOON_BY_COMPANY,   //Wrong should be 138.. but o well can't do it.
	C2S_LEAVE_ALL_COMPANY,            //Wrong should be 139.. but o well can't do it. (COMPANY AND PLATOON SAME PACKET)
	C2S_RESTORE_EXP,                  //Wrong should be 141.. but o well can't do it.
	C2S_MONSTER_SPAWN,                //Wrong should be 142.. but o well can't do it.
};

#pragma pack( push, 1)

struct PACKET
{
	WORD wSize;
	BYTE byType;
	char data[0];
};

#pragma pack( pop)
