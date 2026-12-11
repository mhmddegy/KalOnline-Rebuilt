

////////////////////////////////////////////////////////////////////////////////
// PROCESSORS -!
////////////////////////////////////////////////////////////////////////////////

struct ViewTable {
	char	*pString;
	KHyperView *(*pfnCreateObject)();
	int operator - (const char *str) const { return stricmp(pString, str); }
};

// 알파벳 순서로 정렬해서 삽입해주세요.
// 알파벳 정렬의 이유는 퀵 정렬을 사용하므로 반드시 정렬되어 있다는 가정이 필요하다.!!
static ViewTable g_vView[] = {
	{ "bazaa", View_Bazaa::CreateObject}, 
	{ "bazaatitle", View_BazaaTitle::CreateObject},
	{ "billinginfo", View_BillingInfo::CreateObject},
	{ "BJ21_system", View_BlackJack::CreateObject }, 
	{ "blessing", View_Blessing::CreateObject},
	{ "cannonbutton", View_Cannon::CreateObject},
	{ "cannonready", View_CannonReadyBar::CreateObject},
	{ "castleinfo", View_CastleInfo::CreateObject},	
	{ "castlewarbar", View_CastleWarBar::CreateObject},
	{ "changeface", View_ChangeFace::CreateObject},
	{ "changegrade_select_ver2", View_ChangeGrade_Select::CreateObject},
	{ "changegrade_ver2", View_ChangeGrade::CreateObject},
	{ "changename", View_ChangeName::CreateObject},
	{ "changename_msg", View_ChangeName_MSG::CreateObject},
	{ "char_move", View_Char_Move::CreateObject},
	{ "chargen", View_Chargen::CreateObject},	
	{ "charsel_create", View_Charsel_Create::CreateObject},
	{ "charsel_delete", View_Charsel_Delete::CreateObject},
	{ "charsel_info", View_Charsel_Info::CreateObject},
	{ "charsel_select", View_Charsel_Select::CreateObject},
	{ "chatting", View_Chatting::CreateObject},
	{ "chatting_setup", View_Chatting_Setup::CreateObject},
	{ "chattingmacro", View_ChattingMacro::CreateObject},	
	{ "cookinglist", View_CookingList::CreateObject},
	{ "createflag", View_CreateFlag::CreateObject},	
	{ "cub", View_CookUpBoard::CreateObject},
	{ "diceevent_result", View_DiceEvent_Result::CreateObject},
	{ "diceevent_select", View_DiceEvent_Select::CreateObject},
	{ "enchantitem", View_EnchantItem::CreateObject},
	{ "enchantitem_ex", View_EnchantItem::CreateObject},
	{ "exchange_ctom", View_ExchangeofMoney::CreateObject},
	{ "exchange_mtoc", View_ExchangeofMoney::CreateObject},
	{ "fallsnow", View_Event_FallSnow::CreateObject},
	{ "fishbar", View_FishBar::CreateObject},
	{ "friend_post", View_Friend_Post::CreateObject},
	{ "friend_post_Add", View_Friend_Post_ADD::CreateObject},
	{ "friend_post_keep", View_Friend_Post_Keep::CreateObject},
	{ "friend_post_Msg", View_Friend_Post_Msg::CreateObject},
	{ "friend_post_read", View_Friend_Post_Read::CreateObject},
	{ "friend_post_selectitem", View_Friend_Post_SelectItem::CreateObject},
	{ "friend_post_send", View_Friend_Post_Send::CreateObject},
	{ "gameetc_option", View_GameEtcOption::CreateObject},
	{ "gatekeeper", View_Gatekeeper::CreateObject},	
	{ "GC_system", View_Gamblingcard::CreateObject},
	{ "graphics_option", View_GraphicsOption::CreateObject},
	{ "guide_book", View_GuideBook::CreateObject},
	{ "guildalliance", View_GuildAlliance::CreateObject},		// 부 - 동맹탭
	{ "guildcommission", View_GuildCommission::CreateObject},	// 부 - 위임탭
	{ "guildexp", View_GuildExp::CreateObject},
	{ "guildmain", View_GuildMain::CreateObject},				// 부 - 메인
	{ "guildmsgbox", View_GuildMsgBox::CreateObject},
	{ "guildmsgbox2", View_GuildMsgBox2::CreateObject},
	{ "guildname", View_GuildName::CreateObject},	
	{ "guildnotice", View_GuildNotice::CreateObject},			// 부 - 공지탭
	{ "guildpeople", View_GuildPeople::CreateObject},			// 부 - 구성원탭
	{ "info", View_Info::CreateObject},
	{ "inventory", View_Inventory::CreateObject},
	{ "kawibawibo_event", View_Event_Kawibawibo::CreateObject},
	{ "kawibawiboend_event", View_Event_Kawibawibo_End::CreateObject},
	{ "kawibawiboresult_event", View_Event_Kawibawibo_Result::CreateObject},
	{ "kawibawibostart_event", View_Event_Kawibawibo_Start::CreateObject},
	{ "learnskill", View_LearnSkill::CreateObject},
	{ "limit15", View_Limit15::CreateObject},
	{ "limit18warning", View_Limit18Warning::CreateObject},
	{ "loading", View_Loading::CreateObject},
	{ "login", View_Login::CreateObject},
	{ "logo", View_Logo::CreateObject},	
	{ "logo_center", View_LogoCenter::CreateObject},
	{ "management", View_Management::CreateObject},
	{ "map", View_Map::CreateObject},
	{ "map2", View_Map::CreateObject},
	{ "map_small", View_Map::CreateObject},
	{ "map_world", View_WorldMap::CreateObject},
	{ "map_zoom_a", View_Map::CreateObject},
	{ "map_zoom_b", View_Map::CreateObject},
	{ "masterkick", View_MasterKick::CreateObject},
	{ "mastername_event", View_Event_MasterName::CreateObject},
	{ "masternotice", View_MasterNotice::CreateObject},
	{ "masterpeople", View_MasterPeople::CreateObject},
	{ "mbok", View_MBOK::CreateObject},


	{ "mbyesno", View_MBOK::CreateObject},
	{ "mbyesno_trade", View_MBYESNO_TRADE::CreateObject},
	{ "mbyesnored", View_MBOK::CreateObject},
	{ "mix", View_ItemMixing::CreateObject},
	{ "mix_system", View_ItemMixing::CreateObject},
	{ "mix_table", View_ItemMixing_Table::CreateObject},
	{ "moveitem", View_MoveItem::CreateObject},
	{ "notice_window", View_Notice_Window::CreateObject},
	{ "optionmain", View_OptionMain::CreateObject},
	{ "party", View_Party::CreateObject},
	{ "partysmall", View_PartySmall::CreateObject},
	{ "pcroom_event", View_Pcroom_Event::CreateObject},
	{ "pkbulletin", View_PKBulletin::CreateObject},
	{ "productionbar", View_Production_Bar::CreateObject},
	{ "putinstorage", View_PutInStorage::CreateObject},
	{ "putoutstorage", View_PutOutStorage::CreateObject},
	{ "quest", View_Quest::CreateObject},
	{ "recommended_event", View_Recommended_Event::CreateObject},
	{ "redistribution", View_Redistribution::CreateObject},
	{ "redistributionbar", View_RedistributionBar::CreateObject},
	{ "resetskill", View_ReSetSkill::CreateObject},
	{ "resetskill_select", View_ReSetSkill_Select::CreateObject},
	{ "resetskillbar", View_ReSetSkillBar::CreateObject},
	{ "revive", View_Revive::CreateObject},
	{ "rss_higher", View_ResetSkillofHighergrade::CreateObject},
	{ "saveposition", View_SavePosition::CreateObject},
	{ "saveposition_rename", View_SavePosition_Rename::CreateObject},
	{ "screeninfo", View_ScreenInfo::CreateObject},
	{ "script", View_Script::CreateObject},
	{ "selcountnormal", View_SelCountNormal::CreateObject},
	{ "selcountnormal2", View_SelCountNormal::CreateObject},
	{ "selcountsimple2", View_SelCountSimple::CreateObject},
	{ "selcountstore", View_SelCountSimple::CreateObject},
	{ "selserver", View_SelServer::CreateObject},
	{ "skill", View_Skill::CreateObject},
	{ "sound_option", View_SoundOption::CreateObject},
	{ "store2", View_Store2::CreateObject},
	{ "storehouse", View_Storehouse::CreateObject},
	{ "taxchange", View_TaxChange::CreateObject},
	{ "testserver_warning", View_Testserver_Warning::CreateObject},
	{ "testwindow", View_TestWindow::CreateObject},
	{ "trade", View_Trade::CreateObject},
	{ "transform", View_Transform::CreateObject},
	{ "weaponupgrade", View_WeaponUpGrade::CreateObject},
};

void KHyperView::OnLink(LPCSTR szName, lisp::var varParameter)
{
	if( stricmp( szName, "close") == 0)
		Close();

	LPCTSTR pParam = varParameter.pop();



	if( stricmp( pParam , "load") == 0)
	{
		pParam = varParameter.pop();

		SavePosition();
		Close();

		if( stricmp( pParam, "store") == 0)
		{
			if( !KWindowCollector::Find( "bazaa"))
			{
				View_Store2::m_nStore = varParameter.pop();	
				KWindowCollector::Load( "store2", FALSE);
			}
		}

		//diob 스트립트 서버요청
		else if( stricmp( pParam, "storehonor") == 0)
		{
			if( !KWindowCollector::Find( "bazaa"))
			{
				View_Store2::m_nStore = varParameter.pop();
				KWindowCollector::Load( "storehonor", FALSE);
			}
		}		
		else if( stricmp( pParam, "skillteacher") == 0)
		{
			View_LearnSkill::m_nSkillTeacher = varParameter.pop();
			KWindowCollector::Load( "learnskill", FALSE);
		}
		else if( stricmp( pParam, "storehouse") == 0)
		{
			// KSocket::WritePacket( "C2S_STOREHOUSE", "");
		}
		else if( stricmp( pParam, "putinstorage") == 0)
		{
			if( !KWindowCollector::Find( "bazaa"))			
				KWindowCollector::Load( pParam);
		}
		else if( stricmp( pParam, "putoutstorage") == 0)
		{
			if( !KWindowCollector::Find( "bazaa"))			
				KWindowCollector::Load( pParam);
		}
		else if( stricmp( pParam, "pcroom_event") == 0)
		{
			KWindowCollector::Load( pParam);
		}
		else if( stricmp( pParam, "cookinglist") == 0)
		{
			KHyperView* pView = (KHyperView*) KWindowCollector::Load( pParam);
			pView->OnSetType( 0);
		}
		else if( stricmp( pParam, "kawibawibostart_event") == 0)
		{
			KWindowCollector::Load( pParam);	
		}
		else if( stricmp( pParam, "GC_system") == 0)
		{
			KWindowCollector::Load( pParam);	
		}
		else if( stricmp( pParam, "recommended_event") == 0)
		{
			KWindowCollector::Load( pParam);		
		}
		else if( stricmp( pParam, "guildmsgbox") == 0)
		{
			KWindowCollector::Load( pParam);
		}
		else if( stricmp( pParam, "guildexp") == 0)
		{
			KWindowCollector::Load( pParam);	
		}
		else if( stricmp( pParam, "redistribution") == 0)
		{
			KWindowCollector::Load( pParam);
		}
		else if( stricmp( pParam, "resetskill") == 0)
		{
			KWindowCollector::Load( pParam);
		}
		else if( stricmp( pParam, "changegrade_ver2") == 0)
		{
			KWindowCollector::Load (pParam);
		}
		else if( stricmp( pParam, "changegrade_select_ver2") == 0)
		{
			KWindowCollector::Load (pParam);
		}
		else if( stricmp( pParam, "rss_higher") == 0)
		{
			KWindowCollector::Load (pParam);
		}
		else if( stricmp( pParam, "mix") == 0)
		{
			KHyperView* pView = (KHyperView*) KWindowCollector::Load (pParam);
			pView->OnSetType( 0);
		}
		else if( stricmp( pParam, "mix_system") == 0)
		{
			KHyperView* pView = (KHyperView*) KWindowCollector::Load ("mix");
			pView->OnSetType( 1);
		}
		else if( stricmp( pParam, "mix_table") == 0)
		{
			KWindowCollector::Load (pParam);
		}
		else if( stricmp( pParam, "siegegun_install") == 0)
		{		// 공성 병기 설치 						
			int Siegegun_num = varParameter.pop();
            KSocket::WritePacketAutoCrc(C2S_SIEGEGUN, "dbb", View_Script::m_nNpcID, 1, Siegegun_num);
		}
		else if( stricmp( pParam, "siegegun_controll") == 0)
		{	
            // 공성 병기 탑승
            KSocket::WritePacketAutoCrc(C2S_SIEGEGUNSET, "db", View_Script::m_nNpcID, 0);
		}
		else if( stricmp( pParam, "siegegun_uninstall") == 0)
		{
            //공성 병기 해체 수치 수정
            KSocket::WritePacketAutoCrc(C2S_SIEGEGUNSET, "db", View_Script::m_nNpcID, 0);
		}
		else if( stricmp( pParam, "exchange_mtoc") == 0)
		{	
			KHyperView* pView = (KHyperView*) KWindowCollector::Load( pParam);
			pView->OnSetType(0);						
		}
		else if( stricmp( pParam, "exchange_ctom") == 0)
		{	
			KHyperView* pView = (KHyperView*) KWindowCollector::Load( pParam);
			pView->OnSetType(1);	
		}
		else if( stricmp( pParam, "BJ21_system") == 0)
		{
			KWindowCollector::Load (pParam);
		}

		else if( stricmp( pParam, "newyeargame") == 0)
		{
			KHyperView* pView = (KHyperView*) KWindowCollector::Find( pParam);
			if(!pView)
				KWindowCollector::Load( pParam);
		}
		else if( stricmp( pParam, "pkbulletin") == 0)
		{
			KWindowCollector::Load( pParam);
		}
		else if( stricmp( pParam, "castleinfo") == 0)
		{
			KWindowCollector::Load( pParam);
		}
		else if( stricmp( pParam, "gatekeeper") == 0)
		{
			KWindowCollector::Load( pParam);
		}
		else if( stricmp( pParam, "management") == 0)
		{
			KWindowCollector::Load( pParam);			
		}
		else if( stricmp( pParam, "blessing") == 0)
		{
			KHyperView* pView = (KHyperView*) KWindowCollector::Load( pParam);
			pView->OnSetType( 0);
		}
		else if( stricmp( pParam, "blessing2") == 0) {
			KHyperView* pView = (KHyperView*) KWindowCollector::Load( "blessing");
			pView->OnSetType( 1);
		}
		else if( stricmp( pParam, "mastername_event") == 0)
		{
			KWindowCollector::Load( pParam);
		}
		else if( stricmp( pParam, "masterpeople") == 0)
		{
			KMasterSystem::GetMasterList();
			KHyperView* pView = (KHyperView*) KWindowCollector::Load( pParam);
			pView->OnSetType( 4);			
		}
		else if( stricmp( pParam, "potionslist") == 0)
		{
			KHyperView* pView = (KHyperView*) KWindowCollector::Load( "cookinglist");
			pView->OnSetType( KGameSys::POTIONS);
		}


		else if( stricmp( pParam, "createflag") == 0)
		{
			KWindowCollector::Load( pParam);
		}

		else if( stricmp( pParam, "weaponupgrade1") == 0)
		{
			KHyperView* pView = (KHyperView*) KWindowCollector::Load( "weaponupgrade");
			pView->OnSetType( 0 );
		}
		else if( stricmp( pParam, "weaponupgrade2") == 0)
		{
			KHyperView* pView = (KHyperView*) KWindowCollector::Load( "weaponupgrade");
			pView->OnSetType( 1 );
		}
		else if( stricmp( pParam, "weaponupgrade3") == 0)
		{
			KHyperView* pView = (KHyperView*) KWindowCollector::Load( "weaponupgrade");
			pView->OnSetType( 2 );
		}
		else if( stricmp( pParam, "dt09") == 0)
		{
            KSocket::WritePacketAutoCrc(C2S_NPC , "dbb", View_Script::m_nNpcID, 0, 1);
		}
		else if( stricmp( pParam, "cave_key") == 0)
		{
            KSocket::WritePacketAutoCrc(C2S_NPC , "dbb", View_Script::m_nNpcID, 0, 1);
		}
		else if( stricmp( pParam, "changename") == 0)
		{
			KGameSys::OpenChangeNameWindow( 0);
		}
		else if( stricmp( pParam, "changeguildname") == 0)
		{
			KGameSys::OpenChangeNameWindow( 1);
		}
		else if( stricmp( pParam, "diceevent_select") == 0)
		{
			KGameSys::OpenDiceEvent_SelectWindow();
		}
		else if( !stricmp( pParam, "teleportNPC1") || 
			!stricmp( pParam, "teleportNPC2") || 
			!stricmp( pParam, "teleportNPC3")) 
		{
            KSocket::WritePacketAutoCrc(C2S_NPC , "dbb", View_Script::m_nNpcID, 0, 1);
endline:{}
		}
		else if( !stricmp( pParam, "teleportNPC5"))
		{
            KSocket::WritePacketAutoCrc(C2S_NPC , "dbb", View_Script::m_nNpcID, 0, 2);
		}
		else if( !stricmp( pParam, "takepet"))
		{
			if (KMainCharInfo::m_byLevel < 10)
			{
				KGameSys::AddInfoMessage( KMsg::Get(1088), TEXTCOLOR_INFOMSG);
			}
			else if (CGame_Character::m_Master->m_petModel)
			{
				KGameSys::AddInfoMessage( KMsg::Make(1089, KMsg::Get(1093 + CGame_Character::m_Master->m_petKind)).c_str(), TEXTCOLOR_INFOMSG);
			}			
			else
			{
                KSocket::WritePacketAutoCrc(C2S_PET, "" );
			}
		}
		else if( !stricmp( pParam, "comebacks_system"))
		{
            KSocket::WritePacketAutoCrc(C2S_ANNUALEVENTREST, "");

		}
		else if( !stricmp( pParam, "recommendevent_item"))
		{		// 신규 유저 추천하고 받는 아이템 
			KSocket::WritePacket2(C2S_EVENT_NEWACCOUNT, "b", 1);
		}
		else if( !stricmp( pParam, "beginner_system"))
		{
            KSocket::WritePacketAutoCrc(C2S_ANNUALEVENTNEW, "");
		}
		else if( stricmp( pParam, "changeface") == 0)
		{

			BOOL b_chkitem = KGameSys::ChkItem_Index(1112, 1);

			if( !b_chkitem )
			{
				KGameSys::AddInfoMessage( KMsg::Make( 1275).c_str(), TEXTCOLOR_RED);
			}
			else
			{
				if( !KWindowCollector::Find( pParam))			
					KWindowCollector::Load( pParam);
			}
		}
		else if ( stricmp( pParam, "NewLevelUser") == 0)
		{	// 중국 신규 유저 레벨 이벤트 (우선 중국에만 들어가닌 국가 버젼 체크)
			//			if (KGameSys::GetClientCountryCode() == KGameSys::CHI)
			KSocket::WritePacket2(C2S_EVENT_NEWSERVER_NPC, "");
		}
		else if ( stricmp( pParam, "SnowFall") == 0)
		{	// 천하타설 이벤트 			
			KSocket::WritePacket2(C2S_EVENT_SNOWFALL, "");
		}
		else if( stricmp( pParam, "present") == 0)
		{
			BYTE nPresen_Num = 0;
			nPresen_Num = (BYTE)((int)(varParameter.pop())-1);
			KSocket::WritePacket2( C2S_VALENTINE , "b", nPresen_Num);

		}
		else if ( stricmp( pParam, "SF_GetCount") == 0)
		{	// 천하타설 이벤트 	갯수를 얻어오는 부분 		
			KSocket::WritePacket2(C2S_EVENT_SNOWFALL_COUNT, "");
		}
		else if( stricmp( pParam, "thxgiving") == 0)
		{
            KSocket::WritePacketAutoCrc(C2S_EVENT , "b", EVENT_THXGIVING);
		}
		else
		{
			int iP2 = (int)varParameter.pop();


			if (iP2 == 1)
				KWindowCollector::Load(pParam, FALSE);
			else
				KWindowCollector::Load(pParam, TRUE);
		}
	}
	else if( stricmp( pParam, "send") == 0)
	{
		pParam = varParameter.pop();	

		SavePosition();
		Close();

		if( stricmp( pParam, "quest") == 0)
		{
			DWORD dwEvent = varParameter.pop();
			DWORD dwStage = varParameter.pop();

            KSocket::WritePacketAutoCrc(C2S_QUEST, "d", dwEvent << 16 | dwStage);
		}

		else if( stricmp( pParam, "savedrevivalpt") == 0)
		{
			BYTE bPoint = (BYTE)(int)varParameter.pop();
            KSocket::WritePacketAutoCrc(C2S_SAVEREVIVALPT, "bd", bPoint, View_Script::m_nNpcID);
		}
	}

	CHyperView::OnLink( szName, varParameter);
}

KHyperView* KHyperView::CreateView( LPCSTR name) 
{
#ifdef _DEBUG
	for( int i = 0; i < ( sizeof(g_vView)/sizeof(ViewTable) - 1); ++i)
		ASSERT( stricmp( g_vView[ i].pString, g_vView[ i+1].pString) < 0);
#endif    

	ViewTable *pTable = equal(&g_vView[0], &g_vView[sizeof(g_vView)/sizeof(ViewTable)], name);

	if (pTable != &g_vView[sizeof(g_vView)/sizeof(ViewTable)])
	{
		return (pTable->pfnCreateObject)();
	}

	return KHyperView::CreateObject();
}

void KHyperView::Close() 
{
	char* chTemp = (char*)this->m_szName.c_str();


	if(strcmp(chTemp, "cannonbutton") == 0)
	{
		return;
	}

	KWindowCollector::CloseReservation( this );
}


HyperElement::CElement* KHyperView::FindBackground()
{
	if( !m_pRoot)
		return NULL;

	return m_pRoot->FindBackground();
}

BOOL KHyperView::Load( LPCSTR szFileName, CControl* pParent, BOOL bReadText_, char* extension_)
{


		{
			if(!CHyperView::Load( szFileName))
				return FALSE;
		}

		m_szName = szFileName;

		if( strcmp( szFileName, "mbok"))
		{
			HyperElement::CFileChk* pFileChk = ( HyperElement::CFileChk*) FindElement( "file_ver");
			if( pFileChk)
			{
				if( KGameSys::GetClientCountryCode() != pFileChk->m_nCountryType)
				{
					KWindowCollector::MBox( KMsg::Make(1069, szFileName).c_str(), MB_OK, KWindowCollector::ACTION_GAMEEXIT);
					return FALSE;
				}
				if (KGameSys::GetClientCountryCode() != KGameSys::CHI)
				{
					if (stricmp(pFileChk->m_strFilename.c_str(), szFileName))
					{
						KWindowCollector::MBox( KMsg::Make(1069, szFileName).c_str(), MB_OK, KWindowCollector::ACTION_GAMEEXIT);
						return FALSE;
					}
				}
			}
			else
			{
				KWindowCollector::MBox( KMsg::Make(1069, szFileName).c_str(), MB_OK, KWindowCollector::ACTION_GAMEEXIT);
				return FALSE;
			}
		}

		lisp::var system = GetParameter("system");

		int nX = 0;
		int nY = 0;
		int nWidth = 150;
		int nHeight = 100;

		BOOL bDefinedPos = FALSE;
		BOOL bLogIn = FALSE;
		BOOL bCenter = FALSE;
		BOOL bVCenter = FALSE;

		std::string szLayout;

		m_dwStyle |= CHyperView::KWS_OVERLAPPED;

		// 이미 만들어져 있는 백그라운드를 찾는다.
		CBackground* pBackground = (CBackground*) FindBackground();

		CPage* pSystemPage = NULL;
		if( pBackground)
		{
			pSystemPage = new CPage( this);
			pSystemPage->Reset();
			pBackground->AddChild( pSystemPage);
		}

		for ( ; system.consp() ; ) {
			lisp::var list = system.pop();
			LPCSTR attrib = list.pop();
			if (stricmp("x", attrib) == 0) {
				nX = (int) list.pop();
				bDefinedPos = TRUE;
			}
			else if (stricmp("y", attrib) == 0) {
				nY = (int) list.pop();
				bDefinedPos = TRUE;
			}
			else if( stricmp( "center", attrib) == 0) {
				bCenter = TRUE;
				bDefinedPos = TRUE;
			}
			else if( stricmp( "vcenter", attrib) == 0) {
				bVCenter = TRUE;
				bDefinedPos = TRUE;
			}
			else if (stricmp("width", attrib) == 0)	{
				nWidth = (int) list.pop();
			}
			else if (stricmp("height", attrib) == 0) {
				nHeight = (int) list.pop();
			}
			else if(stricmp("fullscreen", attrib) == 0) {
				nWidth = KWindowCollector::GetViewWidth();
				nHeight = KWindowCollector::GetViewHeight();
			}
			else if( stricmp("style", attrib) == 0) {
				for ( ; list.consp() ; ) {
					LPCSTR style = list.pop();

					if( stricmp( style, "edge") == 0)
						m_dwStyle |= CHyperView::KWS_EDGE;
					else if( stricmp( style, "title") == 0 && pSystemPage)
						m_dwStyle |= CHyperView::KWS_TITLE;
					else if( stricmp( style, "vscroll") == 0)
						m_dwStyle |= CHyperView::KWS_VSCROLL;
					else if( stricmp( style, "system") == 0)
					{
						m_dwStyle |= CHyperView::KWS_SYSTEM;
						CPosition* pPos = new CPosition( this);
						pPos->Reset();
						pSystemPage->AddChild( pPos);

						int offset = ( KControlDecorator::GetTitleHeight() - 15) / 2;

						pPos->m_ptPosition.x = nWidth - offset - 15;
						pPos->m_ptPosition.y = - offset - 15 - KW_BORDER;


						HyperElement::CButton* pButton = new HyperElement::CButton( this);
						pButton->Reset();
						pSystemPage->AddChild( pButton);
						pButton->m_strBitmap = "close";
						pButton->m_strName = "close";
						pButton->m_strTip = KMsg::Get( 101);
						pButton->m_nColorKey = 0;
					}
					else if( stricmp( style, "center") == 0)
						m_dwStyle |= CHyperView::KWS_CENTER;
					else if( stricmp( style, "login") == 0)
						bLogIn = TRUE;
					else if( stricmp( style, "transparent") == 0)
						m_dwBackgroundColor = 0;
					else if( stricmp( style, "disabled") == 0)
						m_bDisabled = TRUE;
				}
			} else if( stricmp( "bgcolor", attrib) == 0) {
				int a = list.pop();
				int r = list.pop();
				int g = list.pop();
				int b = list.pop();
				m_dwBackgroundColor = D3DCOLOR_ARGB( a, r, g, b);
			} else if( stricmp( "caption", attrib) == 0) 
			{
				LPCTSTR pCaption = list.pop();

				int x = 4;
				int y = - ( ( KControlDecorator::GetTitleHeight() - 14) / 2 + 14);

				if( m_dwStyle & CHyperView::KWS_EDGE)
					y -= KW_BORDER;

				// 총 3개의 캡션을 만든다. 
				// 3차원 처럼 보일려고 앞 중 뒤 3개를 만든다.
				CPosition* pPos = new CPosition( this);
				pPos->Reset();
				pSystemPage->AddChild( pPos);
				pPos->m_ptPosition.x = x+2;
				pPos->m_ptPosition.y = y+1;
				CWord* pWord = new CWord( this);
				pWord->Reset();
				pSystemPage->AddChild( pWord);
				pWord->m_nColor = RGB( 0, 0, 0);
				pWord->m_strText = pCaption;


				pPos = new CPosition( this);
				pPos->Reset();
				pSystemPage->AddChild( pPos);
				pPos->m_ptPosition.x = x+1;
				pPos->m_ptPosition.y = y;
				pWord = new CWord( this);
				pWord->Reset();
				pSystemPage->AddChild( pWord);
				pWord->m_nColor = RGB( 255, 255, 255);
				pWord->m_strText = pCaption;			

				pPos = new CPosition( this);
				pPos->Reset();
				pSystemPage->AddChild( pPos);
				pPos->m_ptPosition.x = x;
				pPos->m_ptPosition.y = y;
				pWord = new CWord( this);
				pWord->Reset();
				pSystemPage->AddChild( pWord);
				pWord->m_nColor = RGB( 255, 255, 255);
				pWord->m_strText = pCaption;

			} else if( stricmp( "layout", attrib) == 0) {
				LPCSTR layout = list.pop();
				szLayout = layout;
			}		
		}


		if( stricmp( szFileName, "guide_book") == 0){
			SetPosition( "guide_book", 0, 0);
			nX = m_ptWindow.x;
			nY = m_ptWindow.y;
		}
		else if( !( m_dwStyle & KWS_CENTER) && !bDefinedPos)
		{
			SetPosition( szLayout.empty() ? szFileName : szLayout.c_str() , 100, 100);
			nX = m_ptWindow.x;
			nY = m_ptWindow.y;
		}

		RECT rect;

		if( bCenter)
			nX = ( KWindowCollector::GetViewWidth() - nWidth) / 2;
		if( bVCenter)
			nY = ( KWindowCollector::GetViewHeight() - nHeight) / 2;

		if( nX >= 0) {
			rect.left = nX;
			rect.right = nX + nWidth;
		} else {
			rect.left = KWindowCollector::GetViewWidth() - nWidth + nX;
			rect.right = KWindowCollector::GetViewWidth() + nX;
		}

		if( nY >= 0) {
			rect.top= nY;
			rect.bottom = nY + nHeight;
		} else {
			rect.top = KWindowCollector::GetViewHeight() - nHeight + nY;
			rect.bottom = KWindowCollector::GetViewHeight() + nY;
		}

		if( bLogIn)
		{
			OffsetRect( 
				&rect,
				KWindowCollector::GetViewWidth()/2-nWidth/2,
				KWindowCollector::GetViewHeight()/2 + KWindowCollector::GetViewHeight()/4-nHeight/2);
		}
		else if( m_dwStyle & CHyperView::KWS_CENTER)
			OffsetRect( 
			&rect,
			KWindowCollector::GetViewWidth()/2-nWidth/2,
			KWindowCollector::GetViewHeight()/2-nHeight/2);

		PresetFont(XSystem::m_hFont, XSystem::CHAR_HEIGHT);

		PreCreate();

		Create( pParent ? pParent : CContext::GetRoot(), &rect);

		OnInit(); // DEF_THIEF_DIOB_081002

		// 해당 위치로 이동
		OnSize( KWindowCollector::GetViewWidth(), KWindowCollector::GetViewHeight() - ANGERHEIGHT);

		// 실제 윈도우 영역 보다 타이틀 및 역영을 크게 하여 잡아준다.
		RECT rcUpdate = { m_ptWindow.x, m_ptWindow.y, m_ptWindow.x + m_sizeWindow.cx, m_ptWindow.y + m_sizeWindow.cy};

			if( m_dwStyle & CHyperView::KWS_EDGE)
				InflateRect( &rcUpdate, KW_BORDER, KW_BORDER);

			if( m_dwStyle & CHyperView::KWS_TITLE)
				rcUpdate.top -= KControlDecorator::GetTitleHeight();

			// 처음 1번만 모든 영역(타이틀, 에지 포함)을 갱신한다. ( 차 후는 윈도우 영역만 갱신한다. )
			UpdateRect(&rcUpdate);

		return TRUE;
}



/// Window Collector
namespace KWindowCollector
{
	t_ctrlptrvec m_ctrlptrvec;
	t_ctrlptrvec m_ctrlptrvecDestroyQueue;

	BOOL m_bExit = FALSE;


	int m_nScreenWidth = 0;
	int m_nScreenHeight = 0;
}

CHyperView* KWindowCollector::Load( LPCTSTR name, BOOL bScript, CControl* pParent, BOOL bReadText_, CHAR* extension_)
{
	WRITE_LOG_SCRIPT( "로딩 스크립트 %s\n", name );

	if( name )
		WRITELOG( "KWindowCollector::Load( %s)\n", name );

	KHyperView* p = NULL;

	if( bScript)
		p = KHyperView::CreateView( "script");
	else
		p = KHyperView::CreateView( name);

	if( !p) 
		return NULL;

		{
			p->PresetDirectory("Data\\HyperText");
			if (!p->Load(name, pParent))
			{
				delete p;
				return NULL;
			}
		}

		p->m_szName = name;

		if( pParent == NULL)
			m_ctrlptrvec.push_back( p);

		return p;
}

void KWindowCollector::CloseScript()
{
	for( t_ctrlptrvec::iterator it = m_ctrlptrvec.begin(); it != m_ctrlptrvec.end(); ++it)
	{
		KHyperView* pView = (KHyperView*) ( *it);
		if( pView->IsScript())
			CloseReservation( *it);
	}
}

void KWindowCollector::CloseAll()
{
	for( t_ctrlptrvec::iterator it = m_ctrlptrvec.begin(); it != m_ctrlptrvec.end(); ++it)
		CloseReservation( *it);
}

void KWindowCollector::HideAll( BOOL bShow, LPCTSTR szName)
{
	for( t_ctrlptrvec::iterator it = m_ctrlptrvec.begin(); it != m_ctrlptrvec.end(); ++it)
	{
		CControl* pControl = *it;
		KHyperView* pView = (KHyperView*) ( *it);
		if( szName == NULL)
		{
			if( pView)			
				pControl->m_bHide = !bShow;			
		}
		else
		{
			if( pView && strcmp( pView->m_szName.c_str(), szName))			
				pControl->m_bHide = !bShow;			
		}
	}
}


/**
*  열려 있는 박스중에 몇몇 박스들은 닫을 수 없으며 나머지 중에 빠른 순서(링크순으로)의 창을 닫아 버린다.
*  추가 esc 키로 닫지 못하도록 봉인한다.
* \return 닫힘 성공시 TRUE 닫힘 실패시 FALSE
*/
BOOL KWindowCollector::CloseTop()
{
	for (::CLink *pLink = Control::CContext::m_ctrRoot.m_linkChild.m_pPrev; pLink != &Control::CContext::m_ctrRoot.m_linkChild; pLink = pLink->m_pPrev)
	{
		CControl *pControl = LINK_POINTER(pLink, CControl, m_linkParent);

		if (m_ctrlptrvec.end() != std::find( m_ctrlptrvec.begin(), m_ctrlptrvec.end(), pControl))
		{
			// 대만 떔에..
			bool bCheck = false;


			if ( bCheck )
			{
				CloseReservation(pControl);
				return TRUE;
			}
			else if
				(
				((KHyperView*)pControl)->m_szName != "chatting" && 
				((KHyperView*)pControl)->m_szName != "partysmall" &&
				((KHyperView*)pControl)->m_szName != "fishbar" && 
				((KHyperView*)pControl)->m_szName != "productionbar" &&			
				((KHyperView*)pControl)->m_szName != "guildmsgbox" && 
				((KHyperView*)pControl)->m_szName != "guildmsgbox2"&&



				((KHyperView*)pControl)->m_szName != "guildname" &&	
				((KHyperView*)pControl)->m_szName != "screeninfo" &&
				((KHyperView*)pControl)->m_szName != "cannonbutton" && 
				((KHyperView*)pControl)->m_szName != "revive"
				)
			{


				CloseReservation(pControl);
				return TRUE;
			} // end if
		} // end if (m_ctrlp...
	} // end for

	return FALSE;
}

void KWindowCollector::SetViewPort( int nWidth, int nHeight)
{
	const int previousWidth = m_nScreenWidth;
	const int previousHeight = m_nScreenHeight;
	m_nScreenWidth = nWidth;
	m_nScreenHeight = nHeight;

	KGameSys::ValidateLayout(previousWidth, previousHeight);
}

void KWindowCollector::InitDevice( PDIRECT3DDEVICE9 device)
{
	CContext::m_pd3dDevice = device;
}

void KWindowCollector::DeleteDevice()
{
	for( t_ctrlptrvec::iterator it = m_ctrlptrvec.begin(); it != m_ctrlptrvec.end(); ++it)
	{
		CControl* pControl = (*it);
		if ( pControl == NULL )
		{
			continue;
		}

		pControl->Destroy();
		SAFE_DELETE( pControl );
	}
	m_ctrlptrvec.clear();

	CContext::m_pd3dDevice = NULL;
}

void KWindowCollector::CloseReservation( LPCSTR name)
{
	for( t_ctrlptrvec::iterator it = m_ctrlptrvec.begin(); it != m_ctrlptrvec.end(); ++it)
	{
		KHyperView* pView = ( KHyperView*)(*it);
		if( pView && stricmp( name, pView->m_szName.c_str()) == 0) 
		{
			CloseReservation( pView);
		}
	}
}

CHyperView* KWindowCollector::Find( LPCSTR name)
{
	for( t_ctrlptrvec::iterator it = m_ctrlptrvec.begin(); it != m_ctrlptrvec.end(); ++it)
	{
		KHyperView* pView = ( KHyperView*)(*it);
		if( pView && stricmp( name, pView->m_szName.c_str()) == 0)
			return pView;
	}

	return NULL;
}

KHyperView* KWindowCollector::LoadAndFind(LPCSTR name, BOOL bScript, CControl* pParent, BOOL bReadText_, CHAR* extension_)
{
	KHyperView* pView = (KHyperView*)Find(name);

	if (!pView) 
		pView = (KHyperView*) KWindowCollector::Load(name, bScript, pParent, bReadText_, extension_);

	return pView;
}

void KWindowCollector::CloseReservation( CControl* p)
{
	m_ctrlptrvecDestroyQueue.push_back( p);

	int size = m_ctrlptrvecDestroyQueue.size();
}

void KWindowCollector::ProcessDestroy( void)
{
	int size = m_ctrlptrvecDestroyQueue.size();

	if( size > 0) {
		t_ctrlptrvec copyq( m_ctrlptrvecDestroyQueue);

		for( t_ctrlptrvec::iterator it = copyq.begin(); it != copyq.end(); ++it )
		{
			CControl* p = (*it);
			t_ctrlptrvec::iterator dest = find( m_ctrlptrvec.begin(), m_ctrlptrvec.end(), p);
			if( dest != m_ctrlptrvec.end()) {
				m_ctrlptrvec.erase( dest);
				delete p;
			}
		}

		if( copyq.size() == m_ctrlptrvecDestroyQueue.size())
			m_ctrlptrvecDestroyQueue.clear();
	}

	if( m_bExit)
	{
		DeleteDevice();
		m_bExit = FALSE;

		SendMessage( CContext::m_hWnd, WM_COMMAND, IDM_EXIT, 0);
	}
}

void KWindowCollector::GameExit( void)
{

	m_bExit = TRUE;
}

void KWindowCollector::MoveItemDlg( int nType, int nIID, int nItemIndex, int nMaxCount)
{
	KWindowCollector::CloseReservation( "moveitem");

	View_MoveItem* p = (View_MoveItem*) KWindowCollector::Load( "moveitem");
	if( p) {
		p->Set( nType, nIID, nItemIndex, nMaxCount);
	}
}

void KWindowCollector::MBox(int nMessageID, int nType, int nAction, int nDest, int nDest2, char* yesStr_, char* noStr_)
{
	MBox( KMsg::Get( nMessageID), nType, nAction, nDest, nDest2, yesStr_, noStr_);
}

void KWindowCollector::MBox(LPCTSTR pText, int nType, int nAction, int nDest, int nDest2, char* yesStr_, char* noStr_)
{
	LPCTSTR pPage = NULL;

	switch (nType & MB_TYPEMASK)
	{
	case MB_OK:
		pPage = "mbok";
		break;			
	case MB_YESNO:
		pPage = "mbyesno";
		break;
	default:
		return;
	}

	switch (nType & MB_ICONMASK)
	{
	case MB_ICONWARNING:
		pPage = "mbyesnored";
		break;
	}

	if ( KWindowCollector::Find(pPage) )
	{
		View_MBOK* pMBOK = (View_MBOK*)KWindowCollector::Find(pPage);
		pMBOK->OnCancel();
	}

	KHyperView* p = ( KHyperView*) Load( pPage);

	// message 에디트의 요소를 삽입한다.
	if (p)
	{
		HyperElement::CEdit *pEdit = ( HyperElement::CEdit*)p->FindElement("Message");
		if (pEdit)
		{
			pEdit->SetText(pText);
		}

		View_MBOK* pMBOK = (View_MBOK*) p;

		pMBOK->m_nType = nType;
		pMBOK->m_nDest = nDest;
		pMBOK->m_nDest2 = nDest2;
		pMBOK->m_nAction = nAction;
		pMBOK->UpdateData();
	}
}




/**
*  화면 전체 넓이를 출력
*  ex) 800 x 600 이면 800
* \date 2008-05-14
* \author oen
* \return 넓이
*/
int KWindowCollector::GetViewWidth() { return m_nScreenWidth;}
/**
*  화면 전체 높이를 출력
*  ex) 800 x 600 이면 600
* \date 2008-05-14
* \author oen
* \return 높이
*/
int KWindowCollector::GetViewHeight(){ return m_nScreenHeight;}

namespace KGameSys
{


	CStatus*	m_pStatusControl =		NULL;


	CDestInfo*	m_pDestInfoControl =	NULL;
	CQuickSlot* m_pQuickSlotControl =	NULL;
//#ifndef DEF_UI_CONTENTS_KUMADORI_090227
	CMainBar*	m_pMainBarControl =		NULL;
//#else
//	MainBar*	m_pMainBarControl =		NULL;
//#endif
#ifdef _PARTY_CHATTING
	CChatting*	m_pChattingControl	=	NULL;
#endif
	CAnger*		m_pAngerControl = NULL;
	CMapSubMenu* m_pMapSubMenu = NULL;

	CCharBuff*	m_pCharBuff = NULL;
	CHelpTip*	m_pHelpTip = NULL;
	CPileSkillBar* m_pPileSkillBar = NULL;

	CToolTip*		m_pToolTip =		NULL;
	CDragControl*	m_pDragControl =	NULL;

	CTexture*	m_pLogo0 =		NULL;
	CTexture*	m_pLogo1 =		NULL;
	CTexture*	m_pLogo2 =		NULL;
	CTexture*	m_pLogo3 =		NULL;
	CControl*	m_pLogoView0 =	NULL;
	CControl*	m_pLogoView1 =	NULL;

	std::string		m_szLocale;

	Secure<int> m_nHP = 0;
	int m_nMP = 0;
	int m_nMaxHP = 0;
	int m_nMaxMP = 0;
	int m_nSelUID = -1;
	int m_nSelKind = SK_NONE;
	int m_nSelAction = SK_NONE;
	int m_nMoveLock = 0;
	int m_nDelayDamageTime = 0;
	int m_nSaveDamege = 0;
	BOOL m_bDelayDamege = FALSE;

	DWORD m_dwSystem;
	DWORD m_dwEvent;
	BYTE m_byPCBang = FALSE;

	//#ifdef DEF_CANNON_ANGLE_KENSHIN_2006_01_24 // 대포 시스템
	P3CVERTEX		m_LineVert[2];
	//#endif


	//#ifdef DEF_CANNON_TEST02_KENSHIN_2006_01_06 // 대포 시스템 추가 연습
	BOOL m_bMoveLockCannon = FALSE;  //대포를 쏘기위한 지점 표시(처음 설치때와 대포사거리를 벋어났을때는 FALSE이다.
	BOOL m_bCannonReady = FALSE;  //대포의 포를 장전 하는 딜레이 시간을 체크하는 변수
	BYTE m_bCannonContinue = 0;

	BYTE m_byCannonRtating = 0;  //대포의 현재 상태가 포탄투하 지점으로 회전중인지 회전 완료 인지 체크하는 변수

	float m_fCannonFirstRotate = 0.0f;
	float m_fCannonTransperRotate = 0.0f;

	BOOL m_bCannonRangeCheck = FALSE;
	//#endif



	BOOL m_bGamePlay = FALSE;
	BOOL m_bLoginEffect = FALSE;

	__int64 m_nXP = 0;
	__int64 m_nMaxXP = 0;

	int m_nAnger = 0;
	int m_nMaxAnger[4]={ 34280, 137140, 308571, 617142};

	int	m_nAge = 18;
	BYTE m_byMortal=0;

	BYTE m_byTestClient = 0;
	BOOL m_bDebugClient = FALSE;
	int  m_nACP = 949; // 기본값을 한국어로

	BOOL m_bShowMsg[9]={TRUE,};
	BYTE m_byTaxRate = 100;
	BYTE m_byPileSkill_TypeB_Cast = 0;

	int	 m_nChattingMacro_KeyTime = GetTickCount();
	int	 m_nChattingMacro_KeyTotalTime = GetTickCount();
	int  m_nChattingMacro_DelayTime = GetTickCount();
	int	 m_nChattingMacro_Count = 0;
	BOOL m_bChattingMacro_Delay = FALSE;

	int  m_nButtonClickTime=0;
	int  m_nTempMoveSpeed=300;
	int  m_nFriendListUpdateTime=0;
	int  m_nMailListUpdateTime=0;
	int  m_nChkCRCTime=GetTickCount();
	BOOL m_bChkCRC_GameExit=FALSE;	
	BOOL m_bHyperText_TXT = FALSE;
	BYTE m_byCountry=0;
	int  m_nClientCountry=0;
	std::string m_strSendMailItemName;




#ifdef DEF_ITEMMIXING_CHANGECODE_2006_SEA_04_13
	BOOL	bItemMixing = FALSE;
#endif 

	D3DCOLOR m_flagColorMap[16] = {
		D3DCOLOR_XRGB(158,11,14),
			D3DCOLOR_XRGB(160,65,13),
			D3DCOLOR_XRGB(163,98,9),
			D3DCOLOR_XRGB(171,160,0),
			D3DCOLOR_XRGB(89,133,39),
			D3DCOLOR_XRGB(25,123,48),
			D3DCOLOR_XRGB(0,114,54),
			D3DCOLOR_XRGB(0,116,107),
			D3DCOLOR_XRGB(0,118,163),
			D3DCOLOR_XRGB(0,74,128),
			D3DCOLOR_XRGB(0,52,113),
			D3DCOLOR_XRGB(27,20,100),
			D3DCOLOR_XRGB(68,14,98),
			D3DCOLOR_XRGB(99,4,96),
			D3DCOLOR_XRGB(158,0,93),
			D3DCOLOR_XRGB(198,156,106)
	};

	enum INFO_COLOR {
		INFOCOLOR_NORMAL = RGB( 255, 255, 255),
		INFOCOLOR_RED = RGB( 255, 0, 0),
		INFOCOLOR_GREEN = RGB( 0, 255, 0),
		INFOCOLOR_BLUE = RGB( 0, 0, 255),
		INFOCOLOR_YELLOW = RGB( 255, 255, 0),
		INFOCOLOR_PUPPLE = RGB( 128, 0, 128),
	};

	void UpdateInventory();

	void OnNumberKey( int index, BOOL bPage);
	void DeleteDevice() { 
		SAFE_DELETE( m_pLogoView0);
		SAFE_DELETE( m_pLogoView1);
		SAFE_RELEASE( m_pLogo0 );
		SAFE_RELEASE( m_pLogo1 );
		SAFE_RELEASE( m_pLogo2 );
		SAFE_RELEASE( m_pLogo3 );
	}

	void ChattingClear() {
#ifdef _PARTY_CHATTING
		if ( KGameSys::m_pChattingControl )
		{
			KGameSys::m_pChattingControl->m_Msg.Clear();
			KGameSys::m_pChattingControl->m_CommonPage.Clear();
		}
#endif
	}
}


#ifdef _DEBUG
void KGameSys::DrawTrace()
{
#if defined( _SOCKET_TEST)

	if( !m_bGamePlay || !KCommand::m_bShowFrame)
		return;

	XSystem::m_pDevice->SetRenderState( D3DRS_LIGHTING, FALSE);
	XSystem::m_pDevice->SetTexture( 0 , NULL);

	const int c_border = 70;
	const int c_view = 50 * CELL_SIZE / 4;

	// Box
	DrawLine( c_border, c_border, c_border, c_border + c_view, D3DCOLOR_ARGB(255,0,0,0));
	DrawLine( c_border, c_border, c_border + c_view, c_border, D3DCOLOR_ARGB(255,0,0,0));
	DrawLine( c_border + c_view, c_border, c_border + c_view, c_border + c_view, D3DCOLOR_ARGB(255,0,0,0));
	DrawLine( c_border, c_border + c_view, c_border + c_view, c_border + c_view, D3DCOLOR_ARGB(255,0,0,0));

	CGameUser* pHero = CGame_Character::m_Master;
	if( !pHero)
		return;

	int base_x = pHero->m_vServerPt[ 0];
	int base_y = pHero->m_vServerPt[ 2];

	D3DXVECTOR3 arrow[3];
	arrow[ 0] = D3DXVECTOR3( 0, -10.0f, 0);
	arrow[ 1] = D3DXVECTOR3( -5, -5.0f, 0);
	arrow[ 2] = D3DXVECTOR3( +5, -5.0f, 0);
	D3DXMATRIX m;
	D3DXMatrixRotationZ( &m, pHero->m_Rotate + D3DX_PI);

	for( int i = 0 ; i < 3; ++i)
		D3DXVec3TransformCoord( &arrow[ i], &arrow[ i], &m);

	float offset = c_border + c_view / 2;

	DWORD arrowcolor = D3DCOLOR_ARGB( 255, 255, 0, 0);
	DrawLine( offset, offset, offset + arrow[0].x, offset + arrow[ 0].y, arrowcolor);
	DrawLine( offset + arrow[ 0].x, offset + arrow[ 0].y, offset + arrow[1].x, offset + arrow[ 1].y, arrowcolor);
	DrawLine( offset + arrow[ 0].x, offset + arrow[ 0].y, offset + arrow[2].x, offset + arrow[ 2].y, arrowcolor);

	for( CGame_Character::t_TargetInfoMap::iterator it = CGame_Character::m_TargetInfoMap.begin(); it != CGame_Character::m_TargetInfoMap.end(); ++it) {
		CGameTarget* pTarget = (*it).second.m_pTarget;

		if( pTarget->m_byKind == CK_MONSTER )
		{
			int x = (pTarget->m_vServerPt[ 0] - base_x)/4;
			int y = (pTarget->m_vServerPt[ 2] - base_y)/4;

			if( abs( x) > ( c_border + c_view/2) || abs( y) > ( c_border + c_view/2))
			{
				TRACE(" 범위를 벗어난 몬스터가 있습니다 ID=%d\n", pTarget->m_CharaterID);
			}
			else
			{
				x = x + c_border + c_view/2;
				y = c_border + c_view/2 - y;

				DWORD cross = D3DCOLOR_ARGB( 255, 0, 0, 255);

				DrawLine( x, y - 5, x, y + 5, cross);
				DrawLine( x - 5, y, x + 5, y, cross);
			}
		}
	}
	XSystem::m_pDevice->SetRenderState( D3DRS_LIGHTING, TRUE);

#endif
}
#endif






BOOL KGameSys::SelectPlayer( LPCSTR szName, int action)
{
	CGameTarget * pTarget = CGame_Character::FindCharacterName( szName);
	if( !pTarget)
		return FALSE;

	if ( action == SK_LBUTTON )
		OnLButtonDown( pTarget, pTarget->m_vPosi);
	else if ( action == SK_RBUTTON )
		OnRButtonDown( pTarget, pTarget->m_vPosi);

	return TRUE;
}

void KGameSys::LoginEffect( BOOL bEnable)
{
	m_bLoginEffect = bEnable;

	if( m_bLoginEffect)
	{
		//	if( NULL == m_pLogoView0)
		//		m_pLogoView0 = KWindowCollector::Load( "logo", FALSE, CContext::GetRoot());

		if( NULL == m_pLogoView1)
			m_pLogoView1 = KWindowCollector::Load( "logo_center", FALSE, CContext::GetRoot());

		if( NULL == m_pLogo0) 
		{

			// 국내 일 경우 넷마블 로그를 사용한다.
			if( KGameSys::m_nACP == 949)
			{
				XSystem::SetPath( 0, "Data\\HyperText\\");
				m_pLogo0 = CTexture::Load( "logo0.gtx", CTexture::NO_MIPMAP);
			}

			//else if( KGameSys::m_nACP == 936 || KGameSys::m_nACP == 950)
			//{
			//	// 중문은 중문버전 로고를 읽자.
			//	XSystem::SetPath( 0, "Data\\HyperText\\");
			//	m_pLogo0 = CTexture::Load( "logo3.gtx", CTexture::NO_MIPMAP);
			//}
		}		
		if( NULL == m_pLogo1) // 오른쪽 아래( 아이닉스소프트 로고)
		{
			XSystem::SetPath( 0, "Data\\HyperText\\");
			m_pLogo1 = CTexture::Load( "logo1.gtx", CTexture::NO_MIPMAP);
		}
		if( NULL == m_pLogo2) // 위쪽 중앙
		{
			if( KGameSys::m_nACP == 936 || KGameSys::m_nACP == 950)
			{
				XSystem::SetPath( 0, "Data\\HyperText\\");
				m_pLogo2 = CTexture::Load( "logo4.gtx", CTexture::NO_MIPMAP);
			}			
		}
		if( NULL == m_pLogo3) // 왼쪽 아래
		{
			if( KGameSys::m_nACP == 936 || KGameSys::m_nACP == 950)
			{
				XSystem::SetPath( 0, "Data\\HyperText\\");
				m_pLogo3 = CTexture::Load( "logo6.gtx", CTexture::NO_MIPMAP);
			}			
		}
	}
	else
	{
		SAFE_DELETE( m_pLogoView0);
		SAFE_DELETE( m_pLogoView1);

		SAFE_RELEASE( m_pLogo0);
		SAFE_RELEASE( m_pLogo1);
		SAFE_RELEASE( m_pLogo2);
		SAFE_RELEASE( m_pLogo3);
	}
}

BOOL KGameSys::DrawLoadingAndLogin()
{
#ifdef _SOCKET_TEST
	if( m_bLoginEffect) {
		FillRectWithD3D( 
			0.0f, 
			0.0f,
			float( KWindowCollector::GetViewWidth()),
			float( 100), 
			D3DCOLOR_ARGB( 255, 0, 0, 0));

		FillRectWithD3D( 
			0.0f,
			float( KWindowCollector::GetViewHeight()-100),
			float( KWindowCollector::GetViewWidth()),
			float( KWindowCollector::GetViewHeight()),
			D3DCOLOR_ARGB( 255, 0, 0, 0));

		if( m_pLogo0) {			
			RECT rc = { 0, 0, 112, 20};
			// 중문 버전 로고 크기가 틀리다
			if( KGameSys::m_nACP == 936 || KGameSys::m_nACP == 950)
			{
				rc.bottom = 35;
				rc.right = 130;
			}

			OffsetRect( &rc, 
				0,
				( KWindowCollector::GetViewHeight() - rc.bottom) );
			FillRectWithD3D(
				float( rc.left), float( rc.top), float( rc.right), float( rc.bottom),
				D3DCOLOR_ARGB( 255, 255, 255, 255), m_pLogo0->m_pTexture);
		}
		if( m_pLogo1) {
			RECT rc = { 0, 0, 130, 35};
			OffsetRect( &rc, 
				/*( KWindowCollector::GetViewWidth() - 256) / 2, 130);*/
				( KWindowCollector::GetViewWidth() - rc.right),
				( KWindowCollector::GetViewHeight() - rc.bottom) );
			FillRectWithD3D(
				float( rc.left), float( rc.top), float( rc.right), float( rc.bottom),
				D3DCOLOR_ARGB( 255, 255, 255, 255), m_pLogo1->m_pTexture);
		}	
		if( m_pLogo2) {
			RECT rc = { 0, 0, 117, 60 };
			OffsetRect( &rc, 
				( KWindowCollector::GetViewWidth() - rc.right) / 2,
				0 );
			FillRectWithD3D(
				float( rc.left), float( rc.top), float( rc.right), float( rc.bottom),
				D3DCOLOR_ARGB( 255, 255, 255, 255), m_pLogo2->m_pTexture);

		}
		if( m_pLogo3) {
			RECT rc = { 0, 0, 88, 31 };
			OffsetRect( &rc, 
				0, 
				( KWindowCollector::GetViewHeight() - rc.bottom) );
			FillRectWithD3D(
				float( rc.left), float( rc.top), float( rc.right), float( rc.bottom),
				D3DCOLOR_ARGB( 255, 255, 255, 255), m_pLogo3->m_pTexture);

		}
	}
#endif

	return FALSE;
}

void KGameSys::DrawTipAndDrag()
{
	// 툴팁 그리는 곳
	if( m_pToolTip)
		m_pToolTip->Draw();

	// 드래그 상태의 아이콘을 그린다.
	if( m_pDragControl)
		m_pDragControl->Draw();
}

// DEF_S34_DIOB_080424_13 // 공격 받아도 회피 안되게 적용할 몬스터들을 추가해준다.( 문 몬스터는 ChkScenario3DoorMonster()를 사용한다. )
BOOL KGameSys::ChkCastleMonster( CGameTarget* pTarget)
{
	if( !pTarget)
		return FALSE;

	if( pTarget->m_byKind != CK_MONSTER )
		return FALSE;


	// 부이름이 있는 몬스터는 점령전 관련 몬스터다	
	if( strlen( pTarget->m_pCharaterGuildName) > 0 && !(KGameSys::GetCannonID( ((CGameMonster*)pTarget)->m_nCodeNo )) )	
	{
		return TRUE;
	}
	else
	{
		// 부이름이 없으면 몬스터 코드로 한번 더 비교
		int nCode = ((CGameMonster*)pTarget)->m_nCodeNo;
		if( nCode == 100 || nCode == 101)	// || nCode == 319)		// sea 2006-02-03공성병기도 회피가 안되게
			return TRUE;
	}


	return FALSE;
}



BOOL KGameSys::ChkEventBoxMonster( CGameTarget* pTarget)
{
	if( !pTarget)
		return FALSE;

	if( pTarget->m_byKind != CK_MONSTER )
		return FALSE;

	//이벤트용 박스 몬스터이면
	if( ((CGameMonster*)pTarget)->m_byRace == MR_ITEM)
		return TRUE;	

	return FALSE;
}





/**
*  마우스 커서의 타켓팅된 물체 판별
* \param pTarget 타켓
* \return 타켓팅 되어야 하면 1 아니면 -1 아이템이면 3
*/
int KGameSys::GetMouseCursorIndex( CGameTarget* pTarget)
{
	int nIndex = -1;
	if( !pTarget)
		return nIndex;

	switch( pTarget->m_byKind)
	{
	case CK_PLAYER:
		nIndex = 1;
		break;
	case CK_MONSTER:
		if( ((CGameMonster*)pTarget)->m_byRace == MR_ITEM)
			nIndex = 3;
		else
			nIndex = 1;
		break;
	case CK_NPC:
        
        if (!pTarget->m_pKMacroCode->bName)
			nIndex = -1;
		else
			nIndex = 1;
		break;
	}

	return nIndex;
}

BOOL KGameSys::ChkShowMonsterName( CGameTarget* pTarget) // DEF_S34_DIOB_080424_08
{
	if( !pTarget)
		return FALSE;

	switch( pTarget->m_byKind)
	{
	case CK_MONSTER:
		{
			int nCode = ((CGameMonster*)pTarget)->m_nCodeNo;
			// 성문 몬스터 & 도깨비 어르신은 이름 표시를 하지 않는다.
			if( nCode == 101 || nCode == 213)
				return FALSE;


			if( ((CGameMonster*)pTarget)->m_byRace == MR_MAGIC)
				return FALSE;
		} break;
	case CK_NPC:
		{
			// 도깨비탑의 의자NPC & 철문NPC 는 선택할 수 없다(이름 없음)
			if( pTarget->m_pKMacroCode->codeno == 18 || pTarget->m_pKMacroCode->codeno == 28)
				return FALSE;

		} break;
	}

	return TRUE;
}

BOOL KGameSys::ChkItem_Index( int nIndex, int nNum)
{
	if( CGame_Character::m_Master)
	{
		BOOL bItemFlag = FALSE;			
		for( DWORD i = 0; i < KMainCharInfo::m_vItemInfo.size(); ++i)
		{						
			CItemInfo& r = KMainCharInfo::m_vItemInfo[ i];
			if( r.wIndex == nIndex && r.nNum >= nNum) 		
				return TRUE;	
		}
	}

	return FALSE;
}

BOOL KGameSys::IsTransformStep( BYTE byStep)
{
	if( byStep >= 4)		
		return FALSE;

	if( m_nAnger >= m_nMaxAnger[byStep])
		return TRUE;

	return FALSE;
}

BYTE KGameSys::IsTransformItem( BYTE byStep)
{
	BYTE byFlag = 0;			
	for( DWORD i = 0; i < KMainCharInfo::m_vItemInfo.size(); ++i)
	{						
		CItemInfo& r = KMainCharInfo::m_vItemInfo[i];
		KMacro::CItem* pItemDB = ( KMacro::CItem*)KMacro::FindMacro( KMacro::CMacroBase::MT_ITEM, r.wIndex);
		if( r && r.IsWearItem())
		{
			if( pItemDB->m_nSmallClass == ISC_COCOON)		
			{
				byFlag = 1;
				if( r.byMaxEnd >= ( byStep + 1) * 10 + 1)
				{
					byFlag = 2;
					break;
				}
			}
		}
	}

	return byFlag;
}

BYTE KGameSys::GetTransformSkillNumber( BYTE byType)
{

	if( byType == 1)		return 100;
	else if( byType == 2)	return 101;
	else if( byType == 3)	return 102;	
	return byType;
}

BOOL KGameSys::ChkObjectCrash_Point( CGameTarget* pTarget)
{
	if( !pTarget)
		return FALSE;

	// '공격'할려는 상대와의 사이에 오브젝트가 있는지 확인한다.
	D3DXVECTOR3 point = CGame_Character::m_Master->m_vPosi;
	D3DXVECTOR3 velocity = pTarget->m_vPosi - CGame_Character::m_Master->m_vPosi;
	point.y += CGame_Character::m_Master->m_pKMacroCode->attheight; //diob=공격높이
	velocity.y += pTarget->m_pKMacroCode->attheight;

	XEngine::m_nAction = (XEngine::ACTION) (XEngine::FLOOR | XEngine::COLLISION); //diob=(행동) (바닥 | 충돌)
	BOOL bWall = XEngine::CollidePoint( point, velocity); //diob=타겟과의 사이에 벽이 있는지 검사
	if( bWall)
	{
		CGame_Character::m_bAttackAuto = false;		
		CGame_Character::Send_Move(-2);
		KGameSys::AddInfoMessage( KMsg::Get( 880), TEXTCOLOR_FAILED); //diob=( sys 880 "목표가 시야에서 벗어나 공격할 수 없습니다.")

		// 자동전투
		ReactBattleSystem::TargetUnLock();

		return FALSE;
	}

	return TRUE;
}

/**
*  일반적인 공격 마우스 왼쪽 버튼 사용시
* \return 
*/
BOOL KGameSys::SendAttack()
{
#ifdef _SOCKET_TEST

	if( CGame_Character::m_Master == NULL )
		return FALSE;

	// 선택되지 않았다면 공격하지 않는다.
	if (m_nSelUID)
	{
		CGameTarget* pTarget = CGame_Character::FindCharacter(m_nSelUID);


		if( !pTarget || pTarget->m_byKind != CK_MONSTER || pTarget->m_iDie ) //  || pTarget->m_iDie > 2
		{		
			CGame_Character::m_bAttackAuto = false;
			return FALSE;
		}

		// 공격할 수 없는 몬스터 무적 상태
		if( pTarget->m_dwGState & CGS_INVINCIBLE)
		{
			KGameSys::SelUID( -1, SK_NONE, SK_NONE);
			CGame_Character::m_bAttackAuto = false;
			return TRUE;
		}

		// 점령전 관련 몬스터면...
		if( ChkCastleMonster( pTarget))
		{
			// 점령전이 아니면 공격할 수 없다 && 문, 깃발, 용병 몬스터중 같은 동맹(부)은 공격하지 않는다
			if( KMainCharInfo::m_bCastle)
			{
				if( KGuildSystem::Chk_AllianceGuildMember( (char*)pTarget->m_pCharaterGuildName) && 
					!(KMainCharInfo::m_dwGState & CGS_ONPK))
				{
					CGame_Character::m_bAttackAuto = false;
					return FALSE;
				}
			}			
			else
			{
				if( !(KMainCharInfo::m_dwGState & CGS_ONPK))
				{
					CGame_Character::m_bAttackAuto = false;
					return FALSE;
				}
			}
		}



		// 상자 몬스터 체크
		if( ChkEventBoxMonster( pTarget))
		{
			if( SendAskMonster())
			{
				KGameSys::SelUID( -1, SK_NONE, SK_NONE);
				CGame_Character::m_bAttackAuto = false;				
				return TRUE;
			}
			return FALSE;
		}




		KMacro::CItem* pItem = KMainCharInfo::GetWearWeapon();
		if(!pItem)
		{			
			CGame_Character::m_bAttackAuto = false;
			return FALSE;
		}

		// 둔갑술(건치...)는 일반공격을 할 수 없다.
		if( CGame_Character::m_Master->m_dwGState & CGS_ONTRANSFORM)
		{
			if( CGame_Character::m_Master->m_metamoType == METAMO_GUNCHI)
			{
				CGame_Character::m_bAttackAuto = false;				
				return FALSE;
			}
		}

		if( pTarget->m_iDie == 0 )
		{
			CGame_Character::m_bAttackAuto = true;
			float dx, dy, dz, dRange, wRange;

			// 마스터와 타멧과의 거리를 계산한다.
			dx = fabs(CGame_Character::m_Master->m_vPosi.x - pTarget->m_vPosi.x);
			dy = fabs(CGame_Character::m_Master->m_vPosi.y - pTarget->m_vPosi.y);
			dz = fabs(CGame_Character::m_Master->m_vPosi.z - pTarget->m_vPosi.z);
			dRange = sqrtf(dx*dx + dz*dz);

			// 공격하려는 상대와 오브젝트 사이의 충돌을 확인한다.
			if( !ChkObjectCrash_Point( pTarget))
				return FALSE;

			// 둔갑술을 사용중일땐 신수 공격 범위를 본다.
			if( CGame_Character::m_Master->m_dwGState & CGS_ONTRANSFORM)
			{
				KMacro::CShinsu_Ability* pAbility = KMacro::FindShinsu_Ability( CGame_Character::m_Master->m_metamoType);
				if (pAbility)
					wRange = pAbility->m_nRange + pTarget->m_fEdgeZ;
			}
			else
			{
				wRange = pItem->m_wRange + pTarget->m_fEdgeZ;
				if( KMainCharInfo::Chk_ArcherSkill_LongShot())
				{
					BYTE byLevel = KMainCharInfo::Get_ArcherSkill_LongShot_Level();
					wRange = pItem->m_wRange + (byLevel * 20) + pTarget->m_fEdgeZ;
				}
			}

			// 사정거리 감소에 걸렸으면 사정거리 50%감소
			if( KMainCharInfo::m_n64MState_EX & CMSEX_CLOUDSIGHT)
				wRange /= 2;


			// 절대 거리보다 
			if ( wRange < dRange )
			{
				if( CGame_Character::m_Master->m_n64MState & CMS_MOVESTOP)
					return TRUE;

				return FALSE;
			}

			if ( CGame_Character::m_Master->m_MoveGubun )
				CGame_Character::Send_Move(0, true);

			float s_diff = g_fCurrentTime - CGame_Character::m_fAttackTime;
			float s_delay = CGame_Character::m_Master->m_fWeaponDelay;
			if ( s_diff > s_delay )
			{
				if ( CGame_Character::m_Master->m_bRun )
				{
                    KSocket::WritePacketAutoCrc(C2S_SKILL, "bb", 0, !CGame_Character::m_Master->m_bRun);
				}

				CGame_Character::m_fAttackTime = g_fCurrentTime;
				CGame_Character::m_Master->m_vAttack = *pTarget->GetEffectBoneTranslation(EFFECTBONE_SPINE1); //diob=몸통
				CGame_Character::m_Master->m_Rotate = CGame_Character::CalcRotateYaw(CGame_Character::m_Master->m_vAttack, CGame_Character::m_Master->m_vPosi);
				CGame_Character::m_Master->ModelPosition();

                KSocket::WritePacketAutoCrc(C2S_ATTACK, "bd", pTarget->m_byKind, pTarget->m_CharaterID);

				//여기서 탑 몬스터가 자신의 길드명을 가지고 있으면 그냥 넘어간다.
				//DEF_SCENARIO_3_1_KENSHIN_2006_07_14						// 시나리오 3-1 작업
						// 공격하면 무조건 해당 타켓은 공격 당하게 되어 있다
						CGame_Character::m_Master->ModelAttack(m_nSelUID, 0xffff, 1, 1);

				static bool s_bFirst = true;
				if( s_bFirst) {
					WRITELOG( "KGameSys::SendAttack\n");
					s_bFirst = false;
				}
			}
			return TRUE;
		}
		else
		{
			CGame_Character::m_bAttackAuto = false;
			return TRUE;
		}
	}
#endif
	return FALSE;
}

BOOL KGameSys::IsPvPSystem()
{
	return KGameSys::m_dwSystem & ( 1 << SYS_PK);
}

BOOL KGameSys::IsPlayerAttack()
{
	CGameTarget* pTarget = CGame_Character::FindCharacter( m_nSelUID);



	if( !pTarget || pTarget->m_byKind != CK_PLAYER || pTarget->m_iDie ) //  || pTarget->m_iDie > 2
	{
		CGame_Character::m_bAttackAuto = false;
		return FALSE;
	}

	// 상대가 좌판 상태이면 공격할 수 없다.
	// 단 내가 PK모드일때는 공격이 가능하다.
	if( (pTarget->m_dwGState & CGS_ONSTALL) && !(KMainCharInfo::m_dwGState & CGS_ONPK))
	{
		return FALSE;
	}




	// 공성전 중 일때
	if( KMainCharInfo::m_bCastle)
	{
		// 내가 PK모드 일때는 적, 아군 모두 죽일 수 있다
		// 내가 PK모드가 아니면...
		if( !(KMainCharInfo::m_dwGState & CGS_ONPK) && !(pTarget->m_dwGState & CGS_ONPK))
		{
			if( KMainCharInfo::m_dwGState & CGS_ONPVP)
			{
				// 내가 PVP모드고 상대가 대전 상대가 아니고, 상대가 PK모드가 아니면 공격할 수 없음
				if( CGame_Character::m_Master)
				{
					if( !(pTarget->m_dwGState & CGS_ONPK) && !(pTarget->m_CharaterID == CGame_Character::m_Master->m_nTargetID_PvP))
						return FALSE;
				}
			}
			else
			{
				// 상대가 같은 길드원이나 동맹원이면 공격하지 않는다.
				if( KGuildSystem::Chk_GuildMember( (char*)pTarget->m_pCharaterName) ||
					KGuildSystem::Chk_AllianceGuildMember_ID( pTarget->m_dwGID))				
					return FALSE;

				if( KMainCharInfo::m_nGuildClass == 6)
					return FALSE;
			}
		}
	}
	else
	{
		// 내가 PK, PVP 모드가 아니고 상대도 PK모드가 아니면 공격할 수 없음
		if( !(KMainCharInfo::m_dwGState & CGS_ONPK) && !(KMainCharInfo::m_dwGState & CGS_ONPVP))
		{ 
			if( !(pTarget->m_dwGState & CGS_ONPK))
				return FALSE;
		}
		else if( KMainCharInfo::m_dwGState & CGS_ONPVP)
		{
			// 내가 PVP모드고 상대가 대전 상대가 아니고, 상대가 PK모드가 아니면 공격할 수 없음
			if( CGame_Character::m_Master)
			{
				if( !(pTarget->m_dwGState & CGS_ONPK) && !(pTarget->m_CharaterID == CGame_Character::m_Master->m_nTargetID_PvP))
					return FALSE;
			}
		}
	}

	return TRUE;
}

BOOL KGameSys::SendAttack_Player()
{
#ifdef _SOCKET_TEST
	if( CGame_Character::m_Master == NULL)
		return FALSE;

	if ( m_nSelUID )
	{
		CGameTarget* pTarget = CGame_Character::FindCharacter(m_nSelUID);


		if( !pTarget || pTarget->m_byKind != CK_PLAYER || pTarget->m_iDie ) //  || pTarget->m_iDie > 2
		{
			CGame_Character::m_bAttackAuto = false;
			return FALSE;
		}

		// 상태가 기절 상태이면 공격 불가능
		if( KMainCharInfo::m_n64MState & CMS_STUN || KMainCharInfo::m_n64MState & CMS_SLEEP
			)
		{
			TRACE( "SendAttack_Player _기절씁니다");
			TRACE( "User : %s, %x \n", CGame_Character::m_Master->m_pCharaterName, KMainCharInfo::m_n64MState);
			CGame_Character::m_bAttackAuto = false;
			return FALSE;
		}






		// 무기가 없으면 공격 불가능
		KMacro::CItem* pItem = KMainCharInfo::GetWearWeapon();
		if(!pItem)
		{	
			CGame_Character::m_bAttackAuto = false;
			return FALSE;
		}

		// 둔갑술(건치...)는 일반공격을 할 수 없다.
		if( CGame_Character::m_Master->m_dwGState & CGS_ONTRANSFORM)
		{
			if( CGame_Character::m_Master->m_metamoType == METAMO_GUNCHI)
			{
				CGame_Character::m_bAttackAuto = false;
				return FALSE;
			}
		}

		// 상대가 살아 있어야 함
		if( pTarget->m_iDie == 0 )
		{
			CGame_Character::m_bAttackAuto = true;
			float dx, dy, dz, dRange, wRange;
			dx = fabs(CGame_Character::m_Master->m_vPosi.x - pTarget->m_vPosi.x);
			dy = fabs(CGame_Character::m_Master->m_vPosi.y - pTarget->m_vPosi.y);
			dz = fabs(CGame_Character::m_Master->m_vPosi.z - pTarget->m_vPosi.z);

			// 우선 무사와 주술사 기본 공격은 3차원으로 거리를 체크한다.
			if( CGame_Character::m_Master->m_JobNo == PC_KNIGHT || CGame_Character::m_Master->m_JobNo == PC_MAGE)
				dRange = sqrtf(dx*dx + dy*dy + dz*dz);
			else
				dRange = sqrtf(dx*dx + dz*dz);

			if( !ChkObjectCrash_Point( pTarget))
				return FALSE;

			// 둔갑술을 사용중일땐 신수 공격 범위를 본다.
			if( CGame_Character::m_Master->m_dwGState & CGS_ONTRANSFORM)
			{
				KMacro::CShinsu_Ability* pAbility = KMacro::FindShinsu_Ability( CGame_Character::m_Master->m_metamoType);
				if( pAbility)
					wRange = pAbility->m_nRange + pTarget->m_fEdgeZ;
			}
			else
			{
				wRange = pItem->m_wRange + pTarget->m_fEdgeZ;
				if( KMainCharInfo::Chk_ArcherSkill_LongShot())
				{
					BYTE byLevel = KMainCharInfo::Get_ArcherSkill_LongShot_Level();
					wRange = pItem->m_wRange + (byLevel * 20) + pTarget->m_fEdgeZ;
				}
			}

			// 사정거리 감소에 걸렸으면 사정거리 50%감소
			if (KMainCharInfo::m_n64MState_EX & CMSEX_CLOUDSIGHT)
				wRange /= 2;

			if (wRange < dRange)
			{	
				if( CGame_Character::m_Master->m_n64MState & CMS_MOVESTOP)
					return TRUE;

				return FALSE;
			}

			if ( CGame_Character::m_Master->m_MoveGubun)
				CGame_Character::Send_Move(0, true);
			float s_diff = g_fCurrentTime - CGame_Character::m_fAttackTime;
			float s_delay = CGame_Character::m_Master->m_fWeaponDelay;

			if ( s_diff > s_delay)
			{
				if ( CGame_Character::m_Master->m_bRun )
				{
                    KSocket::WritePacketAutoCrc(C2S_SKILL, "bb", 0, !CGame_Character::m_Master->m_bRun);
				}

				CGame_Character::m_fAttackTime = g_fCurrentTime;		
				CGame_Character::m_Master->m_vAttack = *pTarget->GetEffectBoneTranslation(EFFECTBONE_SPINE1);
				CGame_Character::m_Master->m_Rotate = CGame_Character::CalcRotateYaw(CGame_Character::m_Master->m_vAttack, CGame_Character::m_Master->m_vPosi);
				CGame_Character::m_Master->ModelPosition();

                KSocket::WritePacketAutoCrc(C2S_ATTACK, "bd", pTarget->m_byKind, pTarget->m_CharaterID);

				CGame_Character::m_Master->ModelAttack(m_nSelUID, 0xffff, 1, 1);
				static bool s_bFirst = true;
				if( s_bFirst) {
					WRITELOG( "KGameSys::SendAttack\n");
					s_bFirst = false;
				}
			}
			return TRUE;
		}
		else
		{
			CGame_Character::m_bAttackAuto = false;
			return TRUE;
		}
	}
#endif
	return FALSE;
}

BOOL KGameSys::SendAskNpc()
{
#ifdef _SOCKET_TEST
	if ( m_nSelUID && m_nSelKind == CK_NPC )
	{
		CGameTarget* pTarget = CGame_Character::FindCharacter(m_nSelUID);
		if( !pTarget  || pTarget->m_byKind != CK_NPC )
		{
			return TRUE;
		}
		float length = D3DXVec3Length( &( CGame_Character::m_Master->m_vPosi - pTarget->m_vMove));

		if(length < METER * 6)
		{


			// 공성전용 깃발 지지대면
			if( ((CGameNpc*)pTarget)->m_nShape == 16)
			{
                KSocket::WritePacketAutoCrc(C2S_GUILD, "bd", G_WAR_UNFURL, pTarget->m_CharaterID);
			}
			else if( ((CGameNpc*)pTarget)->m_nShape == 29)		// sea 2006-01-20 공성병기 NPC 
			{	
                // 공성전용 조종대 NPC ( sea 20060107 ) 
                // 클릭시에..NPC ID 저장 
				View_Script::m_nNpcID = pTarget->m_CharaterID;
				KSiegeGunSystem::Set_UseSiegeGun(pTarget->m_CharaterID);
                KSocket::WritePacketAutoCrc(C2S_SIEGEGUN, "db", pTarget->m_CharaterID, 0);
			}

			else
			{
				// 클릭시 NPC의 캐릭터 고유 넘버를 스크립트에 저장 
				// 서버에서 이 넘버를 가지고 NPC를 판별
				View_Script::m_nNpcID = pTarget->m_CharaterID;

                KSocket::WritePacketAutoCrc(C2S_ASKNPC, "d", pTarget->m_CharaterID);
			}
			return TRUE;
		}
		else
		{
			if( CGame_Character::m_Master->m_n64MState & CMS_MOVESTOP)
				return TRUE;
		}
	}
#endif
	return FALSE;
}

BOOL KGameSys::SendAskMonster()
{
#ifdef _SOCKET_TEST
	if( m_nSelUID && m_nSelKind == CK_MONSTER )
	{
		CGameTarget* pTarget = CGame_Character::FindCharacter(m_nSelUID);

		if( !pTarget || pTarget->m_byKind != CK_MONSTER )
		{
			return TRUE;
		}
		float length = D3DXVec3Length( &( CGame_Character::m_Master->m_vPosi - pTarget->m_vMove));
		if( length < METER * 2.4) {
			KBoxMonsterSystem::Set_UseBox( pTarget->m_CharaterID);
            KSocket::WritePacketAutoCrc(C2S_GETITEMMONSTER , "d", pTarget->m_CharaterID);
			return TRUE;
		}
		else
		{
			if( CGame_Character::m_Master->m_n64MState & CMS_MOVESTOP)
				return TRUE;
		}
	}
#endif
	return FALSE;
}


BOOL KGameSys::SendAskPlayer()
{
#ifdef _SOCKET_TEST
	if ( m_nSelUID && m_nSelKind == CK_PLAYER )
	{
		CGameTarget* pTarget = CGame_Character::FindCharacter(m_nSelUID);
		if( !pTarget || pTarget->m_byKind != CK_PLAYER || pTarget->m_iDie != 0)
		{
			return TRUE;
		}

		if( KMainCharInfo::m_n64MState & CMS_MOVESTOP || KMainCharInfo::m_n64MState & CMS_STUN || KMainCharInfo::m_n64MState & CMS_SLEEP
			)
			return TRUE;

		float length = D3DXVec3Length( &( CGame_Character::m_Master->m_vPosi - pTarget->m_vMove));

		if( pTarget->m_dwGState & CGS_ONSTALL)
		{
			if( (KMainCharInfo::m_dwGState & CGS_ONPK) || (KMainCharInfo::m_dwGState & CGS_ONPVP))
			{
				KGameSys::AddInfoMessage( KMsg::Get(536), TEXTCOLOR_INFOMSG);
			}
			else
			{
				if( length < 32 ) 
				{
                    KSocket::WritePacketAutoCrc(C2S_GETSTALLINFO, "bd", 0, pTarget->m_CharaterID);
					return TRUE;
				}
				else
				{
					if( CGame_Character::m_Master->m_n64MState & CMS_MOVESTOP)
						return TRUE;
				}
			}
		}
	}
#endif
	return FALSE;
}

BOOL KGameSys::SendPickUpItem()
{
#ifdef _SOCKET_TEST
	if ( m_nSelUID && m_nSelKind == CK_ITEM )
	{
		CGameDropItem * pItem = CGame_Item::FindItem(m_nSelUID);
		if( !pItem )
		{
			return TRUE;
		}
		float dx, dz;
		dx = fabs(CGame_Character::m_Master->m_vPosi.x - pItem->m_vPosi.x);
		dz = fabs(CGame_Character::m_Master->m_vPosi.z - pItem->m_vPosi.z);
		if ( sqrtf( dx*dx + dz*dz ) < 16 )
		{
			// 서버 타일 좌표로.
			int nx = ToServer( pItem->m_vPosi.x, XSystem::m_originPatchX) >> 5;
			int nz = ToServer( pItem->m_vPosi.z, XSystem::m_originPatchY) >> 5;

            KSocket::WritePacketAutoCrc(C2S_PICKUPITEM, "ddd", m_nSelUID, nx, nz);
			return TRUE;
		}
		else
		{
			if( CGame_Character::m_Master->m_n64MState & CMS_MOVESTOP)
				return TRUE;
		}
	}
#endif
	return FALSE;
}

BOOL KGameSys::ChkGState_OpenStall()
{
	if( KMainCharInfo::m_dwGState != 0)
	{
		return FALSE;
	}

	return TRUE;
}

BOOL KGameSys::SendOpenStall()
{

	// 영문서버에서는 캐릭터 레벨 11이상이 아니면 아이템을 버리거나 거래를 할 수 없다.
	if( KGameSys::ChkCountryCode( KGameSys::ENG) && KMainCharInfo::m_byLevel <= 10)
	{
		KGameSys::AddInfoMessage( KMsg::Make(897, 11).c_str(), TEXTCOLOR_FAILED);				
		return FALSE;
	}


	// m_dwGState로 판단
	if( !(KMainCharInfo::m_dwGState & CGS_ONSTALL) && !KGameSys::ChkOnActionGState( CGame_Character::m_Master, CGS_ONSTALL))//!ChkGState_OpenStall()) 
	{
		KGameSys::AddInfoMessage( KMsg::Get( 317), TEXTCOLOR_FAILED);
		return FALSE;
	}

	if( (KMainCharInfo::m_dwGState & CGS_ONPK) || (KMainCharInfo::m_dwGState & CGS_ONPVP))
	{
		KGameSys::AddInfoMessage( KMsg::Get(536), TEXTCOLOR_INFOMSG);		
		return FALSE;
	}

	// 그외 상태로 판단(파티중, 거래, )
	if( KPartySystem::IsParty() || ( !IsMovable() && !(KMainCharInfo::m_dwGState & CGS_ONSTALL)) ||
		KWindowCollector::Find( "trade") ||	KWindowCollector::Find( "store2") || KWindowCollector::Find( "storehonor") ||
		KWindowCollector::Find( "putoutstorage") || KWindowCollector::Find( "putinstorage") ||
		KWindowCollector::Find( "mbyesno") || KWindowCollector::Find( "mbok") ||
		KWindowCollector::Find( "cookinglist") || KWindowCollector::Find( "guildmsgbox")||
		KWindowCollector::Find( "cub")
		) {
			KGameSys::AddInfoMessage( KMsg::Get( 317), TEXTCOLOR_FAILED);
			return FALSE;
		}


		for( CGame_Character::t_TargetInfoMap::iterator it = CGame_Character::m_TargetInfoMap.begin(); it != CGame_Character::m_TargetInfoMap.end(); ++it) {
			CGameTarget* pTarget = (*it).second.m_pTarget;
			if( pTarget->m_byKind == CK_NPC) {
				// NPC와의 거리를 체크해서 좌판을 열 수 있는지 본다.
				float dx, dz, dlen;
				dx = fabs(CGame_Character::m_Master->m_vPosi.x - pTarget->m_vMove.x);
				dz = fabs(CGame_Character::m_Master->m_vPosi.z - pTarget->m_vMove.z);
				dlen = sqrtf( dx*dx + dz*dz );
				if( dlen <= 35)
				{
					KGameSys::AddInfoMessage( KMsg::Get( 717), TEXTCOLOR_FAILED);
					return FALSE;
				}
			}
		}

		if( !KWindowCollector::Find( "bazaa"))
		{
			/*
#ifdef DEF_S34_DIOB_080424 // DEF_S34_DIOB_080424_19
			if( ( KMainCharInfo::m_dwGState & CGS_BATTLEFIELD_RED ) || ( KMainCharInfo::m_dwGState & CGS_BATTLEFIELD_BLUE ) )
			{
				KGameSys::AddInfoMessage( KMsg::Get( 317 ), TEXTCOLOR_FAILED);
				return FALSE;
			}
#endif
			*/

				(KHyperView*) KWindowCollector::Load( "bazaa");
			if( KMainCharInfo::m_dwGState & CGS_ONSTALL)
			{
                KSocket::WritePacketAutoCrc(C2S_GETSTALLINFO, "bd", 0, CGame_Character::m_Master->m_CharaterID);
			}
		}
		else
			KWindowCollector::CloseReservation( "bazaa");

		return TRUE;
}

BOOL KGameSys::SendOpenGuildWindow()
{
	if( KMainCharInfo::GetGuildID() == 0)
	{
		KGameSys::AddInfoMessage( KMsg::Get(497), TEXTCOLOR_FAILED);
		return FALSE;
	}

	if( !KWindowCollector::Find( "guildmain") && !KWindowCollector::Find( "guildalliance") &&
		!KWindowCollector::Find( "guildcommission") && !KWindowCollector::Find( "guildnotice") &&
		!KWindowCollector::Find( "guildpeople")) 	
	{
		KWindowCollector::Load( "guildmain");
		if( KMainCharInfo::m_bGuildMaster)
		{
            KSocket::WritePacketAutoCrc(C2S_GUILD, "b", G_ADMININFO);
		}

        KSocket::WritePacketAutoCrc(C2S_GUILD, "b", G_BASICINFO);
	}
	else
	{
		KWindowCollector::CloseReservation( "guildmain");
		KWindowCollector::CloseReservation( "guildalliance");
		KWindowCollector::CloseReservation( "guildcommission");
		KWindowCollector::CloseReservation( "guildnotice");
		KWindowCollector::CloseReservation( "guildpeople");
	}


	return TRUE;
}

BOOL KGameSys::SendOpenSFriendWindow()
{

	if( !KWindowCollector::Find( "friend_post"))
		KWindowCollector::Load( "friend_post");
	else
		KWindowCollector::CloseReservation( "friend_post");

	return TRUE;
}

BOOL KGameSys::SendOpenTransformWindow()
{
	if( !KWindowCollector::Find( "transform"))	
		KWindowCollector::Load( "transform");
	else
		KWindowCollector::CloseReservation( "transform");

	return TRUE;
}

BOOL KGameSys::SendOpenMasterSystemWindow()
{
	if( !KWindowCollector::Find( "masterpeople"))
	{		
		KMasterSystem::GetMasterList();
		KHyperView* pView = (KHyperView*) KWindowCollector::Load( "masterpeople");
		if( pView)				
			pView->OnSetType( 4);
	}
	else
		KWindowCollector::CloseReservation( "masterpeople");

	return TRUE;
}

BOOL KGameSys::SendOpenSavePositionWindow()
{
	if( !KWindowCollector::Find( "saveposition"))			
		KWindowCollector::Load( "saveposition");
	else
		KWindowCollector::CloseReservation( "saveposition");

	return TRUE;
}

BOOL KGameSys::SendAskTrade()
{
#ifdef _SOCKET_TEST

	if( (KMainCharInfo::m_dwGState & CGS_ONSTALL) || !ChkOnActionGState( CGame_Character::m_Master, 0))
	{
		if( KMainCharInfo::m_dwGState != CGS_KO)
			return FALSE;
	}


	if ( m_nSelUID && m_nSelKind == CK_PLAYER )
	{
		CGameTarget* pTarget = CGame_Character::FindCharacter(m_nSelUID);

		if( !pTarget || pTarget->m_byKind != CK_PLAYER)// || pTarget->m_iDie != 0)
		{
			return TRUE;
		}

		//상대의 상태도 본다.
		if( (pTarget->m_dwGState & CGS_ONSTALL) && !ChkOnActionGState( pTarget, 0))
		{
			KGameSys::AddInfoMessage( KMsg::Get( 336));
			if( pTarget->m_dwGState != CGS_KO)
				return FALSE;
		}

		float length = D3DXVec3Length( &( CGame_Character::m_Master->m_vPosi - pTarget->m_vMove));
		if( length < 32 ) 
		{
			std::string s;
			s = KMsg::Make( 180, pTarget->m_pCharaterName);
			KGameSys::AddInfoMessage( s.c_str() );

            KSocket::WritePacketAutoCrc(C2S_ASKTRADE, "d", pTarget->m_CharaterID);
			return TRUE;
		}
		CGame_Character::m_bFollow = true;
		KGameSys::AddInfoMessage( KMsg::Get( 189));
	}
#endif
	return FALSE;
}

BOOL KGameSys::SendAskParty()
{
#ifdef _SOCKET_TEST
	if ( m_nSelUID && m_nSelKind == CK_PLAYER )
	{
		CGameTarget* pTarget = CGame_Character::FindCharacter(m_nSelUID);
		if( !pTarget || pTarget->m_byKind != CK_PLAYER )
		{
			return TRUE;
		}

		//상대의 상태도 본다.
		if( (pTarget->m_dwGState & CGS_ONSTALL) && !ChkOnActionGState( pTarget, 0))
		{
			KGameSys::AddInfoMessage( KMsg::Get( 337));
			return FALSE;
		}

		std::string s;


		s = KMsg::Make( 272, pTarget->m_pCharaterName);
		KGameSys::AddInfoMessage( s.c_str() );
        KSocket::WritePacketAutoCrc(C2S_ASKPARTY, "d", pTarget->m_CharaterID);


		return TRUE;
	}

#endif // end _SOCKET_TEST

	return FALSE;
}

void KGameSys::SelUID( int uid, int kind, int action)
{
#ifdef _SOCKET_TEST

	m_nSelUID = uid;
	m_nSelKind = kind;
	m_nSelAction = action;

	static char buf[ MAX_PATH];

	if( kind == SK_NONE)
	{
		m_pDestInfoControl->SetInfo( 0, "", 0, SK_NONE);
	}
	else if ( kind != CK_ITEM )
	{
		CGameTarget* pTarget = CGame_Character::FindCharacter(uid);

		if( pTarget)
		{
			sprintf( buf, "%s", pTarget->m_pCharaterName);

			if( pTarget->m_byKind == CK_MONSTER ) 
			{
				CGameMonster* pMonster = (CGameMonster*)pTarget;
				KMacro::CodeInfo* pInfo = pMonster->m_pKMacroCode;

				if( pInfo && !pInfo->page.empty())
				{
					if( NULL == KWindowCollector::Find( pInfo->name.c_str() ))
						KWindowCollector::Load( pInfo->name.c_str() );
				}

				m_pDestInfoControl->SetInfo( float( pTarget->m_nCurHP) / float( pTarget->m_nMaxHP), buf, pTarget->m_byKind, pTarget->m_CharaterID, pTarget->m_dwNameColor, pTarget);
				m_bDelayDamege = FALSE;
			}
			else
			{
				if( (pTarget->m_dwGState & CGS_ONPK) && pTarget->m_byKind == CK_PLAYER)
				{
					if (pTarget->m_dwGState & CGS_PKSTATEOPEN)
						m_pDestInfoControl->SetInfo(1.f, buf, pTarget->m_byKind, pTarget->m_CharaterID, TEXTCOLOR_RED, pTarget);
					else
						m_pDestInfoControl->SetInfo(1.f, KMsg::Get(548), pTarget->m_byKind, pTarget->m_CharaterID, TEXTCOLOR_RED, pTarget);
				}
				else
				{
					m_pDestInfoControl->SetInfo(1.f, buf, pTarget->m_byKind, pTarget->m_CharaterID);		
				}
			}			
		}
	}
#endif
}

/*
******************************************************************

함    수    명 : OnMoveEnd

설          명 : 초창기 개발시에 소켓 테스트용으로 사용한듯 현재 미사용

******************************************************************
*/
BOOL KGameSys::OnMoveEnd() // 이동 정지
{
	if( (!m_bGamePlay || m_nSelAction < 0 || m_nSelKind < 0 ) &&
		CGame_Character::m_Master->m_byRangeSkillCast == 0)
		return FALSE;

	if ( m_nSelAction == SK_LBUTTON )
	{
		if( m_nSelKind == CK_MONSTER )
			return SendAttack();
		else if( m_nSelKind == CK_ITEM)
			return SendPickUpItem();
		else if ( m_nSelKind == CK_NPC )
			return SendAskNpc();
		else if ( m_nSelKind == CK_PLAYER )
		{	
			if( IsPlayerAttack())
				return SendAttack_Player();
			else
				return SendAskPlayer();	
		}
	}
	else if( m_nSelAction == SK_RBUTTON )
	{
		if (m_pQuickSlotControl->m_SelSlot.m_pMacro)
		{
			if( CGame_Character::Chk_SkillCast())
			{
				if( CGame_Character::m_Master->Chk_DashSkillCast())
					CGame_Character::Send_Skill( CGame_Character::m_Master->m_bSkillNo, 1);
				else if( CGame_Character::m_Master->Chk_RangeSkillCast())
					CGame_Character::Send_Skill( CGame_Character::m_Master->m_byRangeSkillIndex, 0);
				else				
					return m_pQuickSlotControl->m_SelSlot.m_pMacro->OnAction();
			}
			else 
				return FALSE;
		}
		else
			return TRUE;
	}

	return FALSE;
}


/**
*  마우스 오른 클릭시 실행
* \param pTarget 클릭한 타켓
* \param vPick 
* \param bSHIFT 
* \return 
*/
BOOL KGameSys::OnRButtonDown(CGameTarget* pTarget, D3DXVECTOR3 vPick, BOOL bSHIFT)
{
	//  EXPL:퀵슬롯이 없거나, 퀵슬롯의 퀵창이 없거나, 타켓이 없을때 무효!!!
	if( !m_pQuickSlotControl || !m_pQuickSlotControl->m_SelSlot.m_pMacro || !pTarget)
		return FALSE;

	//  EXPL:게임이 현재 플래이 상태가 아닐때
	if( !m_bGamePlay)
	{
		View_Charsel_Info* pView = (View_Charsel_Info*) KWindowCollector::Find( "charsel_info");

		if( pView && pTarget) {
			pView->OnCharSel( pTarget->m_CharaterID);
			pView->SetFocus();
		}
	}

	// 캐릭터가 있으며, 캐릭터가 죽지 않았을 때
	else if( CGame_Character::m_Master && !CGame_Character::m_Master->m_iDie)
	{
		SelUID( -1, SK_NONE, SK_NONE);
		CGame_Character::m_bFollow = false;
		if( pTarget)
		{
			// 타켓이 몬스터or플래이어 일때
			if( pTarget->m_byKind == CK_MONSTER || pTarget->m_byKind == CK_PLAYER )
			{

				SelUID( pTarget->m_CharaterID, pTarget->m_byKind, SK_RBUTTON);
				// 퀵창의 퀵슬롯 실행!!!
				if ( m_pQuickSlotControl->m_SelSlot.m_pMacro->OnAction() )
					return TRUE;
				// 캐릭터의 타켓 위치와 방향을 나타낸다
				vPick = pTarget->m_vPosi; //diob=참수
			}
			else
				return FALSE;
		}
		if(bSHIFT == FALSE && CGame_Character::m_bFollow)
		{
			vPick.x = floorf( vPick.x);
			vPick.y = floorf( vPick.y);
			vPick.z = floorf( vPick.z);
			CGame_Character::m_Master->SetMove(vPick);
		}
	}
	return FALSE;
}

void KGameSys::SetActionMacro( DWORD dwKey)
{
	if( m_pQuickSlotControl)
	{
		m_pQuickSlotControl->m_SelSlot.SetMacro( dwKey);
		m_pQuickSlotControl->InvalidateRect();
	}
}

void KGameSys::SetActionMacro_Buffer( DWORD dwKey)
{
	if( m_pCharBuff)	
		m_pCharBuff->ActionMacro( dwKey);	
}



void KGameSys::OpenPostKeep()
{
	if( !KWindowCollector::Find( "friend_post_keep"))
		KWindowCollector::Load( "friend_post_keep");
}

int KGameSys::GetSelSkillActionNumber( void)
{
	if( NULL == m_pQuickSlotControl)
		return -1;

	KMacro::CMacroBase* pMacro = m_pQuickSlotControl->m_SelSlot.m_pMacro;

	if( NULL == pMacro)
		return -1;

	if( !pMacro->IsType( KMacro::CMacroBase::MT_SKILL))
		return -1;

	return ((KMacro::CSkill*) pMacro)->m_nSkillAction;
}

char* KGameSys::LoadQuickSlot_ToServer( char* p)
{
	if( m_pQuickSlotControl)
		m_pQuickSlotControl->LoadTable_ToServer( p);

	return p;
}
void KGameSys::SaveQuickSlot_ToServer()
{
	if( m_pQuickSlotControl)
		m_pQuickSlotControl->SaveTable_ToServer();
}

void KGameSys::ShowMapSubMenu( int nShow)
{
	m_pMapSubMenu->ShowMapSubMenu( nShow);
}


POINT KGameSys::GetMenuBarSlotPos( int nIndex)
{
	return m_pMainBarControl->GetMenuPos( nIndex);
}

void KGameSys::MoveMapSubMenu()
{
	m_pMapSubMenu->MoveSubMenu();
}

//diob 버프 시작과 종료
void KGameSys::InsertBuff( int nID, int nTargetID, __int64 n64Index, BYTE bySkillLevel, __int64 n64State, BYTE byType, __int64 extension_)
{    
	if( m_pCharBuff)
		m_pCharBuff->Insert_Buff( nID, nTargetID, n64Index, bySkillLevel, n64State, byType, extension_);
}

void KGameSys::ChangeChattingWindow()
{
	BYTE byType = m_pChattingControl->m_byWindowType+1;
	int nTab = m_pChattingControl->m_nSelectTab;
	if( byType > 4)
		byType = 0;

	SAFE_DELETE( m_pChattingControl);

	m_pChattingControl = new CChatting( byType);
	m_pChattingControl->Create();
	m_pChattingControl->UpdataChattingBox();
	m_pChattingControl->SelectTab( nTab);

	SetMoveWindow_HelpTip();
	if( byType == 4)
		m_pHelpTip->m_bHide = TRUE;
	else
		m_pHelpTip->m_bHide = FALSE;

	WritePrivateProfileInt( KMainCharInfo::m_szName.c_str(), "CHATTINGWINDOW_TYPE", byType, "./setting.ini");
}

BYTE KGameSys::GetChattingWindowType()
{
	return m_pChattingControl->m_byWindowType;
}

RECT KGameSys::GetChattingRect()
{
	RECT temp = {0, 0, 0, 0};

	if (m_pChattingControl)
	{
		temp.left = m_pChattingControl->m_ptWindow.x;
		temp.top = m_pChattingControl->m_ptWindow.y;
		temp.right = m_pChattingControl->m_ptWindow.x + m_pChattingControl->m_rcInfo.right;
		temp.bottom = m_pChattingControl->m_ptWindow.y + m_pChattingControl->m_rcInfo.bottom;
	}

	return temp;
}
void KGameSys::AddChattingString( LPCTSTR szText, int nColor)
{
	m_pChattingControl->m_CommonPage.AddString( szText, nColor);
}

void KGameSys::AddMessageString( LPCTSTR szText, int nColor)
{
	m_pChattingControl->m_Msg.AddString( szText, nColor);
}

void KGameSys::SetMoveWindow_HelpTip()
{
	int nHeight = m_pChattingControl->GetWindowHeight();
	POINT pt = m_pChattingControl->GetWidowPosition();
	POINT pos;

	pos.x = pt.x;
	if( pt.y -m_pHelpTip->m_sizeWindow.cy > 0)
		pos.y = pt.y -m_pHelpTip->m_sizeWindow.cy;
	else
		pos.y = pt.y + nHeight +4;

	m_pHelpTip->MoveHelpTipWindow( pos);
}

void KGameSys::AddNoticeString( LPCTSTR szText, int nColor)
{
	if( m_pHelpTip)
	{
		m_pHelpTip->AddNoticeString( szText, nColor);

		if( m_pHelpTip->m_bHide)
			m_pChattingControl->AddMsg( szText, nColor, -1);
	}
}


void KGameSys::SetPileSkillTime( float fTime)
{
	m_pPileSkillBar->SetPileSkillTime( fTime);
}

void KGameSys::HidePileSkillBar( BOOL bHide)
{
	m_pPileSkillBar->HidePileSkillBar( bHide);
}

void KGameSys::DrawPileSkillBar()
{
	m_pPileSkillBar->DrawPileSkillBar();
}

int KGameSys::GetPileSkillBarCount()
{
	return m_pPileSkillBar->GetPileSkillBarCount();
}

BOOL KGameSys::Chk_BuffItemUse( DWORD dwItemIndex) // 유료아이템추가 
{
	BOOL bFlag = FALSE;
	switch( dwItemIndex)
	{	
		// 경험의 돌
	case 469: case 470: case 471: case 472: case 1139: case 1169: 
		{
			bFlag = KBStateSystem::Chk_BState( CBS_EXPADD130);
		} break;
		// 부귀의 돌
	case 473: case 474: case 475: case 476: case 1140: case 1170: 
		{
			bFlag = KBStateSystem::Chk_BState( CBS_MONEYADD120);
		} break;
		// 어획의 돌
	case 477: case 478: case 479: case 480: case 1141:
		{
			bFlag = KBStateSystem::Chk_BState( CBS_FISHADD200);
		} break;
	}

	return bFlag;
}

void KGameSys::OpenChattingMacro()
{
	KHyperView *pView = (KHyperView*) KWindowCollector::Find( "chattingmacro");
	if( pView)	
		KWindowCollector::CloseReservation( "chattingmacro");
	else
		KWindowCollector::Load( "chattingmacro");
}

void KGameSys::Chk_ChattingMacroKey( WPARAM wParam)
{
#ifndef _DEBUG
	// 매크로 재사용 시간은 2초
	if( GetTickCount() - m_nChattingMacro_KeyTime < 2000)
		return;
	else
		m_nChattingMacro_KeyTime = GetTickCount();
#endif

	char szKey[MAX_PATH]={0,};
	char szBuff[MAX_PATH]={0,};
	int nKey;
	switch( wParam)
	{
	case VK_F2:		nKey = 2;	break;
	case VK_F3:		nKey = 3;	break;
	case VK_F4:		nKey = 4;	break;
	case VK_F5:		nKey = 5;	break;
	case VK_F6:		nKey = 6;	break;
	case VK_F7:		nKey = 7;	break;
	case VK_F8:		nKey = 8;	break;
	case VK_F9:		nKey = 9;	break;
	case VK_F10:	nKey = 10;	break;
	case VK_F11:	nKey = 11;	break;
	default:
		return;
	}

#ifndef _DEBUG
	if( m_bChattingMacro_Delay)
	{
		// 매크로 남용 벌칙에 걸리면 10분간 매크로 사용 금지
		if( GetTickCount() - m_nChattingMacro_DelayTime < 600000)
		{
			KGameSys::AddInfoMessage( KMsg::Get(740), TEXTCOLOR_INFOMSG);
			return;
		}
		else		
			m_bChattingMacro_Delay = FALSE;		
	}
#endif

	sprintf( szKey, "F%d", nKey);
	GetPrivateProfileString( KMainCharInfo::m_szName.c_str(), szKey, "", szBuff, MAX_PATH, "./chttingmacro.ini");

	// 등록된 '글'이 없으면
	if( strlen( szBuff) <= 0)
		return;

	if( KCommand::ProcessCommand( szBuff))
		return;

    KSocket::WritePacketAutoCrc(C2S_CHATTING, "s", szBuff);

	m_nChattingMacro_Count++;

	// 22초에 한번씩 체크
	if( GetTickCount() - m_nChattingMacro_KeyTotalTime >= 22000)
	{
		// 22초안에 매크로 사용을 10번이상 했으면 매크로 사용을 10분간 금지
		if( m_nChattingMacro_Count >= 10)
		{
			m_bChattingMacro_Delay = TRUE;
			m_nChattingMacro_DelayTime = GetTickCount();

			KGameSys::AddInfoMessage( KMsg::Get(740), TEXTCOLOR_INFOMSG);
		}

		m_nChattingMacro_Count = 0;
		m_nChattingMacro_KeyTotalTime = GetTickCount();
	}
}

BOOL KGameSys::IsTransformSkill( BYTE bySkill)
{
	if( bySkill == 100 || bySkill == 101 || bySkill == 102)
		return TRUE;

	return FALSE;
}

void KGameSys::OnNumberKey( int index, BOOL bPage)
{
	if( m_pQuickSlotControl)
	{
		if( bPage)
			m_pQuickSlotControl->OnChangePage( index);
		else
			m_pQuickSlotControl->Run( index);
	}
}

BOOL KGameSys::OnKeyDown( WPARAM wParam, LPARAM lParam)
{
	if( !m_bGamePlay)
		return FALSE;

	if( wParam == VK_ESCAPE) 
	{
		if( KWindowCollector::CloseTop())
			return TRUE;

		if( NULL == KWindowCollector::Find( "optionmain")) {
			KWindowCollector::Load( "optionmain");
			return TRUE;
		}
	}
	else if( wParam == VK_RETURN) {
		CControl* pFocus = CContext::GetFocus();
		if( pFocus != NULL && ( pFocus && pFocus->IsEditor()))
			return FALSE;

		if( wParam == VK_RETURN && ( pFocus == NULL || ( pFocus && !pFocus->IsEditor())))
			KGameSys::OnChattingFocus();
		return TRUE;
	}

	if( wParam >= '0' && wParam <= '9') {
		int index = wParam - '0';
		if( index == 0) 
			index = 9;
		else 
			index--;

		OnNumberKey( index, ( 0xFFF0 & GetAsyncKeyState( VK_CONTROL)) ? TRUE : FALSE);
		return TRUE;
	}

	return FALSE;
}

BOOL KGameSys::OnChar( WPARAM wParam, LPARAM lParam)
{
	if( !m_bGamePlay)
		return FALSE;

	KHyperView* pView = NULL;

	CControl* pFocus = CContext::GetFocus();
	if( pFocus != NULL && ( pFocus && pFocus->IsEditor()))
		return FALSE;

	// 월드맵이 열려 있으면 단축키를 사용할 수 없다.(단 월드맵 단축키는 제외)
	if( KCommand::m_bShowWorldMap)
	{
		switch( wParam)
		{
		case ',':
		case '<':
			break;
		default:
			return FALSE;
		}		
	}

	// 귓말 답변
	if( wParam == VK_BACK) {
		if( KGameSys::OnWisperCandidate())
			return TRUE;
	}

	// 귓말, 파티, 거래 단축키
	if( ( 0xFFF0 & GetAsyncKeyState( VK_SHIFT))) {
		switch( wParam)
		{
		case 'z':
		case 'Z':
			{
				if( m_pQuickSlotControl)
				{
					m_pQuickSlotControl->m_SelSlot.SetMacro( KMacro::CMacroBase::MT_SYSTEM, 21);
					m_pQuickSlotControl->InvalidateRect();
				}
			} return TRUE;
		case 'x':
		case 'X':
			{
				if( m_pQuickSlotControl)
				{
					m_pQuickSlotControl->m_SelSlot.SetMacro( KMacro::CMacroBase::MT_SYSTEM, 10);
					m_pQuickSlotControl->InvalidateRect();
				}
			} return TRUE;
		case 'c':
		case 'C':
			{
				if( m_pQuickSlotControl)
				{
					m_pQuickSlotControl->m_SelSlot.SetMacro( KMacro::CMacroBase::MT_SYSTEM, 7);
					m_pQuickSlotControl->InvalidateRect();
				}
			} return TRUE;
		}
	}

	int nx = 0, nz = 0;
	switch( wParam)
	{
		// 단축키 입력
	case 'c':		// "menu_info"
	case 'C':
		{
			KMacro::CSystem* pSys = KMacro::FindSystem( 43);		// 드롭 메뉴로 변경하기 위해 수정...
			if( pSys) pSys->OnLButtonClk();
		} return TRUE;

	case 'v':		// "명예시스템 창열기"
	case 'V':
		{
			KSocket::WritePacket2(C2S_REQ_HONOR_INFO, "");	// 명예시스템 데이터 요청

			KHyperView* pView = (KHyperView*) KWindowCollector::Find( "honor" );
			if( !pView )
			{
				pView = (KHyperView*) KWindowCollector::Load( "honor" );			
			}	
			else
				pView->OnCancel();

		} return TRUE;

	case 'i':		// "menu_inventory"
	case 'I':
		{
			// 시스템 관련 메세지 찾기 FindSystem()
			KMacro::CSystem* pSys = KMacro::FindSystem( 1);
			if( pSys) pSys->OnLButtonClk();
		} return TRUE;

	case 's':		// "menu_skill"
	case 'S':
		{
			KMacro::CSystem* pSys = KMacro::FindSystem( 2);
			if( pSys) pSys->OnLButtonClk();
		} return TRUE;

	case 'p':		// "menu_party"
	case 'P':
		{
			KMacro::CSystem* pSys = KMacro::FindSystem( 3);
			if( pSys) pSys->OnLButtonClk();
		} return TRUE;

	case 'm':		// "menu_map"
	case 'M':
		{
			KMacro::CSystem* pSys = KMacro::FindSystem( 17);
			if( pSys) pSys->OnLButtonClk();
		} return TRUE;

	case ',':		// "menu_map"
	case '<':
		{
			KMacro::CSystem* pSys = KMacro::FindSystem( 14);
			if( pSys) pSys->OnLButtonClk();
		} return TRUE;

	case 'q':		// "action009"
	case 'Q':
		{			
			KMacro::CSystem* pSys = KMacro::FindSystem( 9);
			if( pSys) pSys->OnLButtonClk();
		} return TRUE;

	case 'X':
	case 'x':
		{
			CGame_Character::Reset_ComboSkill( 11);
			CGame_Character::Send_Skill( 11);
		} return TRUE;

	case 'Z':
	case 'z':
		{
			CGame_Character::Reset_ComboSkill( 0);
			CGame_Character::Send_Skill( 0);
		} return TRUE;

	case 'T':
	case 't':
		{
			if( KGameSystemChk::ChkSystemKey( KGameSystemChk::STALL))
			{
				KMacro::CSystem* pSys = KMacro::FindSystem( 11);
				if( pSys) pSys->OnLButtonClk();
			}
		} return TRUE;

	case 'F':
	case 'f':
		{
			if( KGameSystemChk::ChkSystemKey( KGameSystemChk::FRIEND))
			{
				KMacro::CSystem* pSys = KMacro::FindSystem( 20);	
				if( pSys) pSys->OnLButtonClk();
			}
		} return TRUE;

	case 'G':
	case 'g':
		{
			if( KGameSystemChk::ChkSystemKey( KGameSystemChk::GUILD))
			{
				KMacro::CSystem* pSys = KMacro::FindSystem( 12);
				if( pSys) pSys->OnLButtonClk();
			}
		} return TRUE;

	case 'H':
	case 'h':
		{
			//#ifndef DEF_UI_RENEWALL_081016
			// 리뉴얼시 아래 메뉴는 삭제
			if( KGameSystemChk::ChkSystemKey( KGameSystemChk::TRANSFORM))
			{
				KMacro::CSystem* pSys = KMacro::FindSystem( 13);
				if( pSys) pSys->OnLButtonClk();
			}
			//#endif
		} return TRUE;

	case 32:
		{
			KMacro::CSystem* pSys = KMacro::FindSystem( 8);
			if( pSys) pSys->OnLButtonClk();
		} return TRUE;

	case ']':
	case '}':
		{
			KGameSys::ChangeChattingWindow();
		} return TRUE;

	case '[':
	case '{':
		{
			KGameSys::OpenChattingMacro();
		} return TRUE;

	case '.':
	case '>':
		{
			if( KGameSystemChk::ChkSystemKey( KGameSystemChk::SAVEPOSTION))
			{
				KMacro::CSystem* pSys = KMacro::FindSystem( 19);
				if( pSys) pSys->OnLButtonClk();
			}
		} return TRUE;

	case '/':
	case '?':
		{
			KGameSys::OnChattingFocus();
			KGameSys::OnChattingEditInitEX( 1);
		} return TRUE;

	}

	return FALSE;
}

void KGameSys::AddChattingMessage( char chType, LPCSTR pChatting, int nColor)
{
#ifdef _PARTY_CHATTING
	if( m_pChattingControl){
		m_pChattingControl->AddChatting( chType, pChatting, nColor);
	}
#endif
}

void KGameSys::AddInfoMessage( LPCSTR pMsg, int nColor, int nType)
{
#ifdef _PARTY_CHATTING
	if( m_pChattingControl)
	{
		m_pChattingControl->AddMsg( pMsg, nColor, nType);	
	}
#else
	KHyperView* pView = (KHyperView*) KWindowCollector::Find( "chatting");
	if( pView && pView->m_pRoot)
	{
		HyperElement::CList* pList = ( HyperElement::CList*) pView->m_pRoot->FindElement( "info");
		if( pList) {
			pList->AddString( pMsg, nColor);
			pList->OnVScroll( SB_BOTTOM);
		}
	}
#endif //_PARTY_CHATTING
}

void KGameSys::SetProperty( char* p)
{
	using namespace KMainCharInfo;	

	char* pGuildName = 0;
	WORD hp,hpmax,mp, mpmax;
	__int64 xp;

	ReadPacket( p, "bsbwbbbbb"
		"wwwwwwwbI"
		"wwwwwwbbbbbd", 
		&KMainCharInfo::m_byGrade, &pGuildName, &m_byGRole, &m_wContribute, &m_byStr, &m_byHth, &m_byInt, &m_byWis, &m_byDex, 
		&hp, &hpmax, &mp, &mpmax,
		&m_wHit, &m_wDodge, &m_wDefense,
		&m_byAbsorb, &xp, 
		&m_wMinattack, &m_wMaxattack, &m_wMinmagic, &m_wMaxmagic, &m_wPupoint, &m_wSupoint,
		&m_byFire, &m_byIce, &m_byLightning, &m_byCurse, &m_byPalsy, &m_nAnger);

	if ( (KMainCharInfo::m_byGrade & 1) == 0 )
		KMainCharInfo::m_byGrade |= 1;

	m_szGName = pGuildName;

	m_nHP = hp;
	m_nMaxHP = hpmax;

	m_nMP = mp;
	m_nMaxMP = mpmax;

	m_nXP = xp;
	m_nMaxXP = g_nNeedExp[m_byLevel]; // 레벨로 계산.

	m_byMortal = 0;

	for( KGuildSystem::v_GuildMember::iterator it = KGuildSystem::m_GuildMember.begin(); it != KGuildSystem::m_GuildMember.end(); ++it)
	{
		if( !strcmp( (*it).m_strName.c_str(), KMainCharInfo::m_szName.c_str()) && (*it).m_byClass == 1)
		{		
			KMainCharInfo::m_bGuildMaster = TRUE;
			break;
		}
	}

	UpdateStatus();	
}

void KGameSys::ClearHP()
{
	m_nHP = 0;
	UpdateStatus();
}

template< typename t, typename value_t>
void UpdateValue( t& dest, value_t value, int desc, int minus_color = INFOCOLOR_NORMAL, int plus_color = INFOCOLOR_NORMAL)
{
	if( dest == value)
		return;



	int nMsgType = -1;
	LPCSTR pDesc = KMsg::Get( desc);

	if( NULL == pDesc)
		return;

	using namespace KGameSys;
	std::string msg;
	int color;

	__int64 diff = __int64( value) - __int64( dest);
	if( diff > 0) {
		msg = KMsg::Make( 26, pDesc, diff);
		color = plus_color;
	} else {
		msg = KMsg::Make( 27, pDesc, -diff);
		color = minus_color;
	}

	if( desc == 47)
		nMsgType = KGameSys::MSG_HP;
	else if( desc == 48)
		nMsgType = KGameSys::MSG_MP;
	else if( desc == 54)
		nMsgType = KGameSys::MSG_EXP;
	else if( desc == 644)
		nMsgType = KGameSys::MSG_RAGE;

	KGameSys::AddInfoMessage( msg.c_str(), color, nMsgType);

	dest = t( value);
}

void KGameSys::UpdateProperty( char* p) // DEF_THIEF_DIOB_081002 // 체력/마나
{
	BYTE byKind;
	p = ReadPacket( p, "b", &byKind);

	WORD wValue;
	int  nValue;

	if( byKind != P_RAGE)
		ReadPacket( p, "w", &wValue);
	else
		ReadPacket( p, "d", &nValue);

	switch( byKind)
	{
	case P_CURHP:
		{		
			const int previousHP = m_nHP;
			UpdateValue( m_nHP, wValue, 47);
			if (CGame_Character::m_Master)
				AddBattleRecovery(*CGame_Character::m_Master, previousHP, m_nHP);
		} break;
	case P_CURMP:
		UpdateValue( m_nMP, wValue, 48);
		break;
	case P_HP:
		{
			WORD wHP, wMaxHP;
			ReadPacket( p, "ww", &wHP, &wMaxHP);
			UpdateValue( m_nHP, wHP, 47);
			UpdateValue( m_nMaxHP ,wMaxHP, 49);
		} break;
	case P_MP:
		{
			WORD wMP, wMaxMP;
			ReadPacket( p, "ww", &wMP, &wMaxMP);
			UpdateValue( m_nMP, wMP, 48);
			UpdateValue( m_nMaxMP ,wMaxMP, 50);
		} break;
	case P_RESFIRE:
		UpdateValue( KMainCharInfo::m_byFire, wValue, 28);
		break;
	case P_RESICE:
		UpdateValue( KMainCharInfo::m_byIce, wValue, 29);
		break;
	case P_RESLITNING:
		UpdateValue( KMainCharInfo::m_byLightning, wValue, 30);
		break;
	case P_RESPALSY:
		UpdateValue( KMainCharInfo::m_byPalsy, wValue, 31);
		break;
	case P_RESCURSE:
		UpdateValue( KMainCharInfo::m_byCurse, wValue, 32);
		break;
	case P_RESISTALL:
		{
			WORD wFire, wIce, wLightning, wPalsy, wCurse;
			ReadPacket( p, "wwwww", &wFire, &wIce, &wLightning, &wPalsy, &wCurse);

			UpdateValue( KMainCharInfo::m_byFire, wFire, 28);
			UpdateValue( KMainCharInfo::m_byIce, wIce, 29);
			UpdateValue( KMainCharInfo::m_byLightning, wLightning, 30);
			UpdateValue( KMainCharInfo::m_byPalsy, wPalsy, 31);
			UpdateValue( KMainCharInfo::m_byCurse, wCurse, 32);
		} break;
	case P_STR:
		{
            BYTE byStr;
            WORD wHit, wMinAttack, wMaxAttack;
            ReadPacket( p, "bwww", &byStr, &wHit, &wMinAttack, &wMaxAttack);
            UpdateValue( KMainCharInfo::m_byStr, byStr, 33);
			UpdateValue( KMainCharInfo::m_wHit, wHit, 38);
			UpdateValue( KMainCharInfo::m_wMinattack, wMinAttack, 42);
			UpdateValue( KMainCharInfo::m_wMaxattack, wMaxAttack, 43);
		} break;
	case P_HTH:
		{
            BYTE byHth;
            WORD wHP, wMaxHP, wPalsy;
            ReadPacket( p, "bwww", &byHth, &wHP, &wMaxHP, &wPalsy);
            UpdateValue( KMainCharInfo::m_byHth, byHth, 34);
			UpdateValue( m_nHP, wHP, 47);
			UpdateValue( m_nMaxHP, wMaxHP, 49);
			UpdateValue( KMainCharInfo::m_byPalsy, wPalsy, 31);
		} break;
	case P_INT:
		{
            BYTE byInt;
            WORD wMinMagic, wMaxMagix, wFire, wIce, wLight;
            ReadPacket( p, "bwwwww", &byInt, &wMinMagic, &wMaxMagix, &wFire, &wIce, &wLight);
            UpdateValue( KMainCharInfo::m_byInt, byInt, 35);

			UpdateValue( KMainCharInfo::m_wMinmagic, wMinMagic, 44);
			UpdateValue( KMainCharInfo::m_wMaxmagic, wMaxMagix, 45);

			UpdateValue( KMainCharInfo::m_byFire, wFire, 28);
			UpdateValue( KMainCharInfo::m_byIce, wIce, 29);
			UpdateValue( KMainCharInfo::m_byLightning, wLight, 30);
		} break;
	case P_WIS:
		{
            BYTE byWis;
            WORD wMP, wMaxMP, wCurse;
            ReadPacket( p, "bwww", &byWis, &wMP, &wMaxMP, &wCurse);
            UpdateValue( KMainCharInfo::m_byWis, byWis, 36);
			UpdateValue( m_nMP, wMP, 48);
			UpdateValue( m_nMaxMP, wMaxMP, 50);
			UpdateValue( KMainCharInfo::m_byCurse, wCurse, 32);
		} break;
	case P_DEX:
		{
            BYTE byDex;
			WORD wHit, wDodge, wMinAttack, wMaxAttack;

			ReadPacket( p, "bwwww", &byDex, &wHit, &wDodge, &wMinAttack, &wMaxAttack);

            UpdateValue( KMainCharInfo::m_byDex, byDex, 37);
			UpdateValue( KMainCharInfo::m_wHit, wHit, 38);
			UpdateValue( KMainCharInfo::m_wDodge, wDodge, 39);
			UpdateValue( KMainCharInfo::m_wMinattack, wMinAttack, 42);
			UpdateValue( KMainCharInfo::m_wMaxattack, wMaxAttack, 43);
		} break;
	case P_HIT:
		UpdateValue( KMainCharInfo::m_wHit, wValue, 38);
		break;
	case P_DODGE:

		UpdateValue( KMainCharInfo::m_wDodge, wValue, 39);
		break;
	case P_DEFENSE:


		UpdateValue( KMainCharInfo::m_wDefense, wValue, 40);
		break;
	case P_ABSORB:
		UpdateValue( KMainCharInfo::m_byAbsorb, wValue, 41);
		break;
	case P_MINATTACK:
		UpdateValue( KMainCharInfo::m_wMinattack, wValue, 42);
		break;
	case P_MAXATTACK:
		UpdateValue( KMainCharInfo::m_wMaxattack, wValue, 43);
		break;
	case P_MINMAGIC:
		UpdateValue( KMainCharInfo::m_wMinmagic, wValue, 44);
		break;
	case P_MAXMAGIC:
		UpdateValue( KMainCharInfo::m_wMaxmagic, wValue, 45);
		break;
	case P_MINMAXATTACK:
		{
			WORD wMinAttack, wMaxAttack;
			ReadPacket( p, "ww", &wMinAttack, &wMaxAttack);

			UpdateValue( KMainCharInfo::m_wMinattack, wMinAttack, 42);
			UpdateValue( KMainCharInfo::m_wMaxattack, wMaxAttack, 43);
		} break;
	case P_MINMAXMAGIC:
		{
			WORD wMinMagic, wMaxMagic;
			ReadPacket( p, "ww", &wMinMagic, &wMaxMagic);

			UpdateValue( KMainCharInfo::m_wMinmagic, wMinMagic, 44);
			UpdateValue( KMainCharInfo::m_wMaxmagic, wMaxMagic, 45);
		} break;
	case P_ASPEED:
		KMainCharInfo::m_wAttackSpeed = wValue;
		break;
	case P_PUPOINT:		// property upgrade point
		UpdateValue( KMainCharInfo::m_wPupoint, wValue, 51);
		break;
	case P_SUPOINT:		// skill upgrade point
		{
			UpdateValue( KMainCharInfo::m_wSupoint, wValue, 52);
			SAFE_FINDUPDATE( skill);
			SAFE_FINDUPDATE( learnskill);
		} break;
	case P_LEVEL:
		{
			BYTE byLevel;
			ReadPacket( p, "b", &byLevel);
			UpdateValue( KMainCharInfo::m_byLevel, byLevel, 53);
			m_nMaxXP = g_nNeedExp[KMainCharInfo::m_byLevel]; // 레벨로 계산.


			// sea 2006-02-03			
			KGameSys::UpdateGuide();

		} break;
	case P_EXP:
		{
#if 0
			__int64 exp, upexp, tmp = 0;
			ReadPacket( p, "Il", &exp, &upexp);
			m_nXP = exp;
			UpdateValue( tmp, upexp, 54, TEXTCOLOR_YELLOW, TEXTCOLOR_YELLOW);
#else
			__int64 exp, up;
			ReadPacket( p, "II", &exp, &up);

			m_nXP = exp;

			exp = 0;
			UpdateValue( exp, up, 54, TEXTCOLOR_YELLOW, TEXTCOLOR_YELLOW);
#endif
		} break;
	case P_CONTRIBUTE:
		{
			WORD wContribute;
			ReadPacket( p, "w", &wContribute);
			UpdateValue( KMainCharInfo::m_wContribute, wContribute, 267);
		} break;
	case P_HASTE:
		{
			WORD speed;
			p = ReadPacket( p, "w", &speed);
		} break;
	case P_RAGE:
		{
			UpdateValue( m_nAnger, nValue, 644);
			UpdateAnger();
		} break;
	case P_MORTAL:
		{
			UpdateValue( m_byMortal, wValue, 733);
			UpdateAnger();
		} break;
	}


	UpdateStatus();
}

void KGameSys::UpdateStatus()
{
	if( m_nMaxHP <= 0)	m_nMaxHP = 1;
	if( m_nMaxMP <= 0)	m_nMaxMP = 1;
	if( m_nMaxXP <= 0)	m_nMaxXP = 1;

	float fHP = float( m_nHP) / float( m_nMaxHP);
	float fMP = float( m_nMP) / float( m_nMaxMP);
	float fXP = float( m_nXP) / float( m_nMaxXP);

	__int64 xp = m_nXP;
	__int64 xpmax = m_nMaxXP;

	if( !m_bGamePlay)
		return;

	if ( m_pStatusControl )
	{
		m_pStatusControl->SetStatus( fHP, fMP, fXP);
	}
	View_Info* pInfoView = ( View_Info*) KWindowCollector::Find( "info");
	if( pInfoView) {
		pInfoView->UpdateData();
	}
}

void KGameSys::UpdateAnger()
{
	if( m_pAngerControl)
	{
		float fXP = float( m_nAnger) / float( m_nMaxAnger[3]);
		m_pAngerControl->SetAnger( fXP);
	}
}

void KGameSys::UseSkillMSG( CGameTarget* pTarget, BYTE byIndex, BYTE bSuccess)
{
	if( CGame_Character::m_Master != pTarget)
		return;

	BOOL bFlag=FALSE;
	switch( KMainCharInfo::m_byJob)
	{
	case PC_KNIGHT:
		break;
	case PC_MAGE:
		{
			if( byIndex == 54 || byIndex == 61)
				bFlag = TRUE;
			if( byIndex == 54)
				bSuccess =  TRUE;

		} break;
	case PC_ARCHER:
		{
			if( byIndex == 18 || byIndex == 19 ||
				byIndex == 22 || byIndex == 23 || byIndex == 27 || byIndex == 33 || byIndex == 34 ||
				byIndex == 35 || byIndex == 36 || byIndex == 37 || byIndex == 38 || byIndex == 39 ||
				byIndex == 40 || byIndex == 41 || byIndex == 43 || byIndex == 44 || byIndex == 45 )
				bFlag = TRUE;
		} break;
	}

	if( bFlag)
	{
		KMacro::CSkill* pSkill;

		// 변신전 기술과 변신후 기술은 다르다
		if( byIndex >= 64 && !KGameSys::IsTransformSkill( byIndex))
			pSkill = KMacro::FindShinsuSkill( CGame_Character::m_Master->m_metamoType, byIndex);	
		else
			pSkill = KMacro::FindSkill( byIndex);	

		if( NULL == pSkill)
			return;
		if( NULL == pSkill->GetName())
			return;

		if( bSuccess)
			KGameSys::AddInfoMessage( KMsg::Make( 793, pSkill->GetName()).c_str(), KGameSys::TEXTCOLOR_BLUE);
		else
			KGameSys::AddInfoMessage( KMsg::Make( 794, pSkill->GetName()).c_str(), KGameSys::TEXTCOLOR_FAILED);
	}
}



void KGameSys::DrawRangeSkillCast()
{
	if( !CGame_Character::m_Master)
		return;

	if( CGame_Character::m_Master->m_byRangeSkillCast == 0)
		return;

	// 지역을 선택하는 기술 사용시 범위 그리기

	POINT pt;

	// 현재 포인트를 얻는다.
	GetCursorPos( &pt);
	// 포인트를 현재 스크린으로 변환한다.
	ScreenToClient( CContext::m_hWnd, &pt);    
	D3DXVECTOR2 vec2( ( pt.x * 2 + 1) / (float)g_pMyD3DApp->m_d3dpp.BackBufferWidth - 1.0f,
		-( pt.y * 2 + 1) / (float)g_pMyD3DApp->m_d3dpp.BackBufferHeight + 1.0f);
	D3DXVECTOR3 vFrom( vec2.x * XSystem::m_vNear.x, vec2.y * XSystem::m_vNear.y, XSystem::m_vNear.z);
	D3DXVECTOR3 vTo( vec2.x * XSystem::m_vFar.x, vec2.y * XSystem::m_vFar.y, XSystem::m_vFar.z);
	D3DXVECTOR3 vOut;
	D3DXVec3TransformCoord( &vFrom, &vFrom, &XSystem::m_mViewInv);
	D3DXVec3TransformCoord( &vTo, &vTo, &XSystem::m_mViewInv);

	XEngine::Pick( &vOut, vFrom, vTo, XEngine::CAMERA);

	XSystem::m_pDevice->SetRenderState( D3DRS_SRCBLEND, D3DBLEND_ONE);
	XSystem::m_pDevice->SetRenderState( D3DRS_DESTBLEND, D3DBLEND_ONE);
	XSystem::m_pDevice->SetRenderState( D3DRS_ALPHABLENDENABLE, TRUE);
	XSystem::m_pDevice->SetRenderState( D3DRS_ALPHATESTENABLE, TRUE);
	XSystem::m_pDevice->SetRenderState( D3DRS_ALPHAREF, 0x08);

	// 범위 지정 Texture를 사용
	if( CGame_Character::m_Master->m_byRangeSkillCast == 2)
	{
		vOut.x = CGame_Character::m_Master->m_vPosRangeSkill.x;
		vOut.z = CGame_Character::m_Master->m_vPosRangeSkill.y;
		vOut.y = CGame_Character::m_Master->m_vPosRangeSkill.z;
	}

	XSystem::DrawDecal( vOut, 32.f, XSystem::m_pTexture_Decal_SkillEX->m_pTexture);

	XSystem::m_pDevice->SetRenderState( D3DRS_ALPHABLENDENABLE, FALSE);
	XSystem::m_pDevice->SetRenderState( D3DRS_ALPHATESTENABLE, FALSE);	
}

BOOL KGameSys::ChkRangeSkillCast( UINT msg)
{
	if( !CGame_Character::m_Master)
		return FALSE;

	if( CGame_Character::m_Master->m_byRangeSkillCast != 1)
		return FALSE;

	// 지역 선택 도중 이동은 기술 취소다.
	if( msg == WM_RBUTTONDOWN)
	{
		CGame_Character::Reset_RangeSkill();
		return FALSE;
	}
	else if( msg == WM_LBUTTONDOWN)
	{
		POINT pt;
		GetCursorPos( &pt);		
		ScreenToClient( CContext::m_hWnd, &pt);
		D3DXVECTOR2 vec2( ( pt.x * 2 + 1) / (float)g_pMyD3DApp->m_d3dpp.BackBufferWidth - 1.0f,
			-( pt.y * 2 + 1) / (float)g_pMyD3DApp->m_d3dpp.BackBufferHeight + 1.0f);
		D3DXVECTOR3 vFrom( vec2.x * XSystem::m_vNear.x, vec2.y * XSystem::m_vNear.y, XSystem::m_vNear.z);
		D3DXVECTOR3 vTo( vec2.x * XSystem::m_vFar.x, vec2.y * XSystem::m_vFar.y, XSystem::m_vFar.z);
		D3DXVECTOR3 vOut;
		D3DXVec3TransformCoord( &vFrom, &vFrom, &XSystem::m_mViewInv);
		D3DXVec3TransformCoord( &vTo, &vTo, &XSystem::m_mViewInv);
		XEngine::Pick( &vOut, vFrom, vTo, XEngine::CAMERA);

		// 범위 공격을 할 위치를 저장
		CGame_Character::m_Master->m_vPosRangeSkill.x = vOut.x;
		CGame_Character::m_Master->m_vPosRangeSkill.y = vOut.z;
		CGame_Character::m_Master->m_vPosRangeSkill.z = vOut.y;
		CGame_Character::m_Master->m_byRangeSkillCast = 2;		

		vOut.x = floorf( vOut.x);
		vOut.y = floorf( vOut.y);
		vOut.z = floorf( vOut.z);
		CGame_Character::m_Master->SetMove( vOut);
		m_nSelAction = SK_RBUTTON;

		CGame_Character::Send_Skill( CGame_Character::m_Master->m_byRangeSkillIndex, 0);
	}

	return TRUE;
}

void KGameSys::CancelRangeSkillCast()
{
	if( !CGame_Character::m_Master)
		return;

	if( CGame_Character::m_Master->m_byRangeSkillCast != 1)
		return;

	// 지역 선택 도중 다른 행동을 하면 취소
	CGame_Character::Reset_RangeSkill();
}

void KGameSys::UpdateInventory()
{
	View_Inventory* pInventory = ( View_Inventory*) KWindowCollector::Find( "inventory");
	if( pInventory)
	{
		pInventory->UpdateData();
	}

}

//- sea 2006-02-23 ---------------------------------------------------------------------------------------
// 초보자 가이드 업데이트 ( 스크립트 띄우기 )
void KGameSys::UpdateGuide()
{
	//if( !KGameSys::ChkCountryCode(KGameSys::KOR))
	//	return ;
	View_GuideBook* pGuide = ( View_GuideBook*) KWindowCollector::Find( "guide_book");
	if( pGuide) {		// 이미 스크립트가 띄어져 있는 상태일때 
		pGuide->OnSetType(0);
		pGuide->UpdateData();
	}
	else
	{
		KWindowCollector::Load( "guide_book");
	}
}

void KGameSys::ValidateQuickslot()
{
	if( m_pQuickSlotControl)	
		m_pQuickSlotControl->Validate();	
}

void KGameSys::UpdateWeaponUpgrageWindow()
{
	View_WeaponUpGrade* pWeaponUpgrade = ( View_WeaponUpGrade*) KWindowCollector::Find( "weaponupgrade");
	if( pWeaponUpgrade) {
		pWeaponUpgrade->UpdateInfo();
	}
}

void KGameSys::ChangeTargetMaxHp( int nID, int nMaxHp)
{
	CGameTarget* pTarget = CGame_Character::FindCharacter( nID);
	if( pTarget)
	{
		pTarget->m_nMaxHP = nMaxHp;
		if( pTarget->m_nMaxHP <= pTarget->m_nCurHP)
			pTarget->m_nCurHP = pTarget->m_nMaxHP;

		if( pTarget == m_pDestInfoControl->GetTarget())
		{
			if( strlen( pTarget->m_pCharaterGuildName) > 0)
				m_pDestInfoControl->SetInfo( float( pTarget->m_nCurHP) / float( pTarget->m_nMaxHP), pTarget->m_pCharaterGuildName, pTarget->m_byKind, pTarget->m_CharaterID, pTarget->m_dwNameColor, pTarget);
			else
				m_pDestInfoControl->SetInfo( float( pTarget->m_nCurHP) / float( pTarget->m_nMaxHP), pTarget->m_pCharaterName, pTarget->m_byKind, pTarget->m_CharaterID, pTarget->m_dwNameColor, pTarget);
		}
	}
}

/**
*  공격 데미지 계산
* \param nID 공격 받는자 id
* \param nCurHP 받은 데미지
* \param nCurHP_ADD 추가 데미지
* \param tID 공격 자 id
* \param byType 공격 타입 (0:실패 1:성공 2:크리 3:무속성)
* \param byNormalAttack 노말 공격 여부 (0:마법공격? 1:노말공격)
* \param bDelayDamage 딜레이데미지 여부?
*/
void KGameSys::OnDamage( int nID, int nCurHP, int nCurHP_ADD, int tID, BYTE byType, BYTE byNormalAttack, BOOL bDelayDamage) // 도적 신수 스킬
{
	if ( nCurHP == 0xFFFF )
	{
		ASSERT( nCurHP != 0xFFFF);
		return;
	}
	BOOL bCritical = byType & 2;
	BOOL bBlock = byType & 4;



#ifdef _SOCKET_TEST
	if( !m_bGamePlay)
		return;



	// 공격 받은자가 마스터 일 때
	if( CGame_Character::m_Master && nID == CGame_Character::m_Master->m_CharaterID)
	{
		// 내가 데미지가 있고 스킬이 변신 스킬이면 스킬 시전 취소
		if( nCurHP > 0)
		{
			BYTE bySkill = CGame_Character::m_Master->m_bSkillNo;
			if( CGame_Character::m_Master->m_ActionNo == GO_SKILL && KGameSys::IsTransformSkill( bySkill))
			{
                KSocket::WritePacketAutoCrc(C2S_ACTION, "b", AT_COMMON);
				KGameSys::AddInfoMessage( KMsg::Get( 656), KGameSys::TEXTCOLOR_BLUE);
			}
		}

		int nDamage;

		// 공격에 따른 데미지 및 체력 계산
		if( byNormalAttack) // 노말 공격시
		{
			nDamage	= nCurHP + nCurHP_ADD;
			m_nHP = m_nHP - nDamage;
		}
		else    // 그외?
		{
			nDamage	= m_nHP - (nCurHP + nCurHP_ADD);
			AddBattleRecovery(*CGame_Character::m_Master, m_nHP, nCurHP + nCurHP_ADD);
			m_nHP = nCurHP + nCurHP_ADD;
		}

		// hp가 0 이하이면 0으로 처리
		if( m_nHP <= 0)		
			m_nHP = 0;		

		if (byNormalAttack)
			AddBattleDamage(*CGame_Character::m_Master, nDamage, tID, bCritical != FALSE);

		// 데미지가 있다면 메시지로 데미지를 표시해 준다.
		if( m_nHP != -1 && nDamage > 1)
		{
			std::string info = KMsg::Make( bCritical?185:0, nDamage);
			AddInfoMessage( info.c_str(), bCritical?TEXTCOLOR_RED:TEXTCOLOR_ORANGE, MSG_DAMAGE);
		}

		// 상태 갱신
		UpdateStatus();

		// 공격자를 찾는다.
		CGameTarget* pTarget = CGame_Character::FindCharacter(tID);

		// 공격자가 체력이 0 이하이면(공격자가 죽었다면)
		if( pTarget && m_nHP <= 0)
		{
			// 공격자가 플레이어 이고 자신이 피케이 상태였다면 해당 메시지(540) 출력
			if( (pTarget->m_byKind == CK_PLAYER) && (pTarget->m_dwGState & CGS_ONPK))
				AddInfoMessage( KMsg::Make(540, pTarget->m_pCharaterName).c_str(), TEXTCOLOR_RED);

			// 공격자가 몬스터 였다면 pvp 상태를 제거?
			if( pTarget->m_byKind == CK_MONSTER )
				KMainCharInfo::m_bPVPSrart = FALSE;
		}

		// 공격자가 체력이 0 이상이면 자동 공격 타켓으로 설정?
		if( pTarget && m_nHP > 0)
			ReactBattleSystem::SetTarget( tID);

		return;
	}

	// 공격 받은자를 찾는다.
	CGameTarget* pTarget = CGame_Character::FindCharacter(nID);

	// 공격 받은자가 존재한다면
	if( pTarget)
	{
		int nDamage=0;

		// A death update can precede the attack packet carrying the final hit.
		if (byNormalAttack)
			AddBattleDamage(*pTarget, nCurHP + nCurHP_ADD, tID, bCritical != FALSE);

		if( byNormalAttack) // 노멀 공격시 데미지 게산
		{
			if( pTarget->m_iDie != 0)
				pTarget->m_nCurHP = nCurHP = nCurHP_ADD = 0;

			nDamage	= nCurHP + nCurHP_ADD;
			if( pTarget->m_nCurHP < nDamage)
				pTarget->m_nCurHP = 0;
			else				
				pTarget->m_nCurHP = pTarget->m_nCurHP - nDamage;
		}   // 그외 계산
		else
		{
			if( pTarget->m_iDie != 0 )
				nCurHP = nCurHP_ADD = 0;

			nDamage	= pTarget->m_nCurHP - ( nCurHP + nCurHP_ADD);
			if (pTarget->m_byKind == CK_MONSTER)
				AddBattleRecovery(*pTarget, pTarget->m_nCurHP, nCurHP + nCurHP_ADD);
			pTarget->m_nCurHP = nCurHP + nCurHP_ADD;
		}

		// 공격 받은자가 타켓팅된 상태일때?
		if( pTarget == m_pDestInfoControl->GetTarget())
		{
			// 공격 받은자 이름 출력
			static char buf[ MAX_PATH];
			sprintf( buf, "%s", pTarget->m_pCharaterName);

			// 타켓팅 된 타켓 추출
			CGameTarget* pTargetKind = CGame_Character::FindCharacter(m_nSelUID);

			// 공격 받은자가 몬스터 일때

			if( pTarget->m_byKind == CK_MONSTER )
			{
				if( !bDelayDamage && (nDamage > 0 || pTarget->m_nCurHP == 0) )
				{
					if( strlen( pTarget->m_pCharaterGuildName) > 0)
						m_pDestInfoControl->SetInfo( float( pTarget->m_nCurHP) / float( pTarget->m_nMaxHP), pTarget->m_pCharaterGuildName, pTarget->m_byKind, pTarget->m_CharaterID, pTarget->m_dwNameColor, pTarget);
					else
						m_pDestInfoControl->SetInfo( float( pTarget->m_nCurHP) / float( pTarget->m_nMaxHP), buf, pTarget->m_byKind, pTarget->m_CharaterID, pTarget->m_dwNameColor, pTarget);
				}
			}
			else // 그외
			{
				if( (pTarget->m_dwGState & CGS_ONPK) && pTarget->m_byKind == CK_PLAYER)
				{
					if( pTarget->m_dwGState & CGS_PKSTATEOPEN)
						m_pDestInfoControl->SetInfo( 1, buf, pTarget->m_byKind, pTarget->m_CharaterID, TEXTCOLOR_RED, pTarget);
					else
						m_pDestInfoControl->SetInfo( 1, KMsg::Get(548), pTarget->m_byKind, pTarget->m_CharaterID, TEXTCOLOR_RED, pTarget);
				}
				else
					m_pDestInfoControl->SetInfo( 1, buf, pTarget->m_byKind, pTarget->m_CharaterID, pTarget->m_dwNameColor, pTarget);
			}

			// 공격자가 마스터이고 데미지가 있을때
			if( CGame_Character::m_Master && tID == CGame_Character::m_Master->m_CharaterID && nDamage > 0)
				KGameSys::AddInfoMessage( KMsg::Make( bCritical?186:102, (nDamage-nCurHP_ADD)).c_str(), bCritical?TEXTCOLOR_RED:RGB( 255, 190, 155), MSG_DAMAGE);			
			// 공격자가 마스터이고 추가 데미지가 있을때
			if( CGame_Character::m_Master && tID == CGame_Character::m_Master->m_CharaterID && nCurHP_ADD > 0)
				KGameSys::AddInfoMessage( KMsg::Make( 871, nCurHP_ADD).c_str(), TEXTCOLOR_RED, MSG_DAMAGE);

			// 타켓팅 된 상대가 몬스터 일 때
			if( pTargetKind && pTargetKind->m_byKind == CK_MONSTER )
			{
				if( bDelayDamage)
				{
					m_nDelayDamageTime = GetTickCount();
					m_nSaveDamege = nDamage;				
				}
				m_bDelayDamege = bDelayDamage;
			}

			// 타켓팅 상대가 자신이고 데미지가 없을 때 타켓을 푼다.
			if( m_nSelUID == pTarget->m_CharaterID && pTarget->m_nCurHP <= 0) 
				ReactBattleSystem::TargetUnLock();
		}
	}
#endif
}

void KGameSys::OnDamageEX()
{
	if( !m_bDelayDamege || !InGamePlay())
		return;

	CGameTarget* pTarget = CGame_Character::FindCharacter( m_nSelUID);
	if( pTarget)
	{
		int nTime = GetTickCount() - m_nDelayDamageTime;		
		float fPer = float(m_nSaveDamege/1000.0f);

		if( nTime >= 1000)
		{
			nTime = 1000;
			m_bDelayDamege = FALSE;
		}

		static char buf[ MAX_PATH ] = { 0, };
		sprintf( buf, "%s", pTarget->m_pCharaterName);


		if( strlen( pTarget->m_pCharaterGuildName) > 0)
			m_pDestInfoControl->SetInfo( float(( pTarget->m_nCurHP)+(m_nSaveDamege - fPer*nTime)) / float( pTarget->m_nMaxHP), pTarget->m_pCharaterGuildName, pTarget->m_byKind, pTarget->m_CharaterID, pTarget->m_dwNameColor, pTarget);
		else
			m_pDestInfoControl->SetInfo( float(( pTarget->m_nCurHP)+(m_nSaveDamege - fPer*nTime)) / float( pTarget->m_nMaxHP), buf, pTarget->m_byKind, pTarget->m_CharaterID, pTarget->m_dwNameColor, pTarget);
	}
}

void KGameSys::Indirect_Damage( int nID, int nDamage)
{
	if( !InGamePlay())
		return;

	CGameTarget* pTarget = CGame_Character::FindCharacter( nID);
	if( pTarget && CGame_Character::m_Master)
	{
		pTarget->m_nCurHP -= nDamage;
		if( pTarget->m_nCurHP <= 0)
			pTarget->m_nCurHP = 0;

		AddBattleDamage(*pTarget, nDamage, 0, false);
		KGameSys::AddInfoMessage( KMsg::Make( 0, nDamage).c_str(), TEXTCOLOR_ORANGE, MSG_DAMAGE);
	}
}

/*
***************************************************************************

함    수    명 : OnLButtonDown

설          명 : 메인게임에서 마우스 왼쪽버튼을 클릭했을 때 실행되는 함수
마우스가 캐취한 현재 타켓이 입력된다.
***************************************************************************
*/
void KGameSys::OnLButtonDown( CGameTarget* pTarget, D3DXVECTOR3 vPick, BOOL bSHIFT)
{
	// 게임이 현재 플래이 상태가 아닐때(캐릭 선택, 제너레이터 상태일때)
	if( !m_bGamePlay)
	{
		// 캐릭터 선택 상태
		View_Charsel_Info* pSel = (View_Charsel_Info*) KWindowCollector::Find( "charsel_info");
		// 캐릭터 생성 상태
		View_Chargen* pGen = (View_Chargen*) KWindowCollector::Find( "chargen");

		if( pSel) {
			pSel->OnCharSel( pTarget? pTarget->m_CharaterID : -1);
			pSel->SetFocus();
		} else if( pGen) {
			pGen->OnCharSel( pTarget? pTarget->m_CharaterID : -1);
			pGen->SetFocus();
		}		
	}
	// 게임이 현재 플래이 상태일때
	else if( CGame_Character::m_Master && !CGame_Character::m_Master->m_iDie)
	{
		// 노점 상태일때		
		if( CGame_Character::m_Master->m_dwGState & CGS_ONSTALL)
			return;
		// 캐릭터가 스턴(stun)상태거나 잠잘때(sleep)일 때
		if (CGame_Character::m_Master->m_n64MState & CMS_STUN || CGame_Character::m_Master->m_n64MState & CMS_SLEEP
			)
			return;
		// 캐릭터가 기원(?) 상태일 때

		SelUID( -1, SK_NONE, SK_NONE);

		if( pTarget)
		{
			/*
			float fGetMapHeight = XEngine::GetFloor(CGame_Character::m_Master->m_vPosi.x, CGame_Character::m_Master->m_vPosi.z);

			if( CGame_Character::m_Master->m_vPosi.y > (fGetMapHeight + 3.0f) || 
				CGame_Character::m_Master->m_vPosi.y < (fGetMapHeight - 3.0f))
			{
				return;
			}
			*/

				if( pTarget->m_byKind == CK_MONSTER )
				{

					SelUID( pTarget->m_CharaterID, CK_MONSTER, SK_LBUTTON);

					if( SendAttack())
						return;

					vPick = pTarget->m_vPosi;
				}
				else if ( pTarget->m_byKind == CK_PLAYER )  
				{
					SelUID( pTarget->m_CharaterID, CK_PLAYER, SK_LBUTTON);	
					if( IsPlayerAttack())
					{
						if( SendAttack_Player())
							return;	
						vPick = pTarget->m_vPosi;
					}
					else
					{
						if( SendAskPlayer())
							return;	
						vPick = pTarget->m_vPosi;
					}
				}
				else if( pTarget->m_byKind == CK_NPC )
				{
					SelUID( pTarget->m_CharaterID, CK_NPC, SK_LBUTTON);
					if( SendAskNpc())
						return;
					vPick = pTarget->m_vPosi;
				}
		} 
		else
		{   // 기타 오브젝트 등
			if (CGame_Character::m_Master->m_n64MState & CMS_MOVESTOP)
				return;

			// 아이템 픽업
			CGameDropItem * pItem = CGame_Item::FindFromPtr( XCollision::m_pModel);
			if ( pItem && pItem->m_ItemID != 0 )
			{
				SelUID( pItem->m_ItemID, CK_ITEM, SK_LBUTTON);
				if ( SendPickUpItem() )
					return;
				vPick = pItem->m_vPosi;
			}
#if 0
			// 테스트용 몬스터 만들기?
			if( ( 0xFFF0 & GetAsyncKeyState( VK_SHIFT)) ) {

				static int test = 0;

				CGameTarget* pDbgUser = NULL;

				int nDest = test % 30;

				if( nDest < 28) {
					MONSTERDESC mdesc;
					mdesc.byKind = CK_MONSTER;
					mdesc.nPID = test;
					mdesc.nCodeNo= nDest+1;

					pDbgUser = CGame_Character::CreateMonster( &mdesc, vPick);
				}
				else {
					CHARDESC cdesc;
					cdesc.nPID = test;
					cdesc.byHero = 0;
					cdesc.byKind = CK_PLAYER;
					cdesc.byWeapon = 1;
					cdesc.byShield = 1;
					cdesc.byJob = ( nDest == 28)? 0 : 2;

					pDbgUser = CGame_Character::CreateUser( &cdesc, vPick);
				}

				pDbgUser->ModelPosition();

				++test;
			}

#endif

		}

		if( bSHIFT == FALSE)
		{
			// 픽업 높이를 얻어온다
			vPick.x = floorf( vPick.x);
			vPick.y = floorf( vPick.y);
			vPick.z = floorf( vPick.z);

			//#ifdef DEF_CANNON_TEST02_KENSHIN_2006_01_06 // 대포 다시연습
			float fRotate;

			if(!(CGame_Character::m_Master->m_n64MState & CMS_HIDE_CANNON) && 
				CGame_Character::m_nCannonID == -1)
			{
				{
					CGame_Character::m_Master->SetMove(vPick);
					m_bMoveLockCannon = FALSE;
				}
			}

			else if((CGame_Character::m_Master->m_n64MState & CMS_HIDE_CANNON) && CGame_Character::m_nCannonID != -1)
			{
				CGameTarget* pCannon = NULL;
				D3DXVECTOR3 vCannon;
				float nCannonLength = 0.0f;
				BOOL bLeftAndRigth = FALSE;

				if(CGame_Character::m_nCannonID != -1)
				{
					pCannon = CGame_Character::FindCharacter(CGame_Character::m_nCannonID);

					vCannon = D3DXVECTOR3(pCannon->m_vPosi.x - vPick.x, 
						pCannon->m_vPosi.y - vPick.y, 
						pCannon->m_vPosi.z - vPick.z);

					nCannonLength = D3DXVec3Length(&vCannon);

					// 대포 종류에 따른 사거리 체크.
					float fMaxLength = 1200.0f;
					float fMinLength = 200.0f;

					if( KGameSys::GetCannonID( ((CGameMonster*)pCannon)->m_nCodeNo ) )
					{
						if( ((CGameMonster*)pCannon)->m_nCodeNo == 319 )
						{
							fMaxLength = CANNON_MAX_LENGTH_BEKHO;
							fMinLength = CANNON_MIN_LENGTH_BEKHO;
						}
						else if( ((CGameMonster*)pCannon)->m_nCodeNo == 320 )
						{
							fMaxLength = CANNON_MAX_LENGTH_CHUNGYOUNG;
							fMinLength = CANNON_MIN_LENGTH_CHUNGYOUNG;
						}
						else if( ((CGameMonster*)pCannon)->m_nCodeNo == 321 )
						{
							fMaxLength = CANNON_MAX_LENGTH_JOOJAK;
							fMinLength = CANNON_MIN_LENGTH_JOOJAK;
						}
					}


					if((nCannonLength > fMaxLength || nCannonLength < fMinLength) && !m_bCannonReady)  //메세지 출력 할 것! : 타겟 범위를 벗어났습니다.
					{
						KGameSys::AddInfoMessage( KMsg::Get( 1217), TEXTCOLOR_BLUE);

						m_bMoveLockCannon = FALSE;
						m_bCannonReady = FALSE;
						CGame_Character::m_Master->m_vMove = vPick;
						m_byCannonRtating = 0;
					}
					else if(nCannonLength <= fMaxLength && nCannonLength >= fMinLength)
					{
						fRotate	= CGame_Character::CalcRotateYaw(vPick, pCannon->m_vPosi);  //CalcRotateYaw_Upgrade 0 ~ 2파이까지 계산 된것
						m_bMoveLockCannon = TRUE;
						CGame_Character::m_Master->m_vMove = vPick;

						if(m_bCannonReady == TRUE)
						{
							m_bCannonReady = FALSE;
						}

						if(pCannon->m_Rotate == fRotate)
						{
							m_byCannonRtating = 2;  // 발사 지점의 각도가 현재 캐논이 보고 있는 각도와 같은경우 (2 : 회전 완료)
						}
						else
						{
							/*
							BYTE byCheck = 0;
							//기존의 좌우 60도로 계산 하는 부분
							byCheck = CGame_Character::CalcDegreeAndLeftRight(m_fCannonFirstRotate, m_fCannonTransperRotate, fRotate, &bLeftAndRigth);

							if(byCheck == 2)
							{
								m_byCannonRtating = 2;  // 발사 지점의 각도가 현재 캐논이 보고 있는 각도와 같은경우 (2 : 회전 완료)
							}
							else if(byCheck == 1)
							{
								//int nnx = ToClient(CGame_Character::m_Master->m_vMove.x, XSystem::m_originPatchX);
								//int nnz = ToClient(CGame_Character::m_Master->m_vMove.z, XSystem::m_originPatchY);
								int nx = ToServer(CGame_Character::m_Master->m_vMove.x, XSystem::m_originPatchX);
								int nz = ToServer(CGame_Character::m_Master->m_vMove.z, XSystem::m_originPatchY);

								m_byCannonRtating = 1;  //여기서는 회전이 구체적으로 적용되면 1로 셋팅 (1 : 회전중)

								pCannon->m_byRotateGubun = bLeftAndRigth + 1;  //0:정지, 1:좌, 2:우
								pCannon->m_fLastRotate = fRotate;

								KSocket::WritePacket( C2S_SIEGEGUNCONTROL, "bddb", 2, nx, nz, bLeftAndRigth);
							}
							else if(byCheck == 0)
							{
								KGameSys::AddInfoMessage( KMsg::Get( 1218), TEXTCOLOR_BLUE);

								m_bMoveLockCannon = FALSE;
								m_bCannonReady = FALSE;
								CGame_Character::m_Master->m_vMove = vPick;
								m_byCannonRtating = 0;
							}
							*/

								BOOL byCheck = 0;
							byCheck = CGame_Character::CalcLeftRightUpdate(m_fCannonTransperRotate, fRotate, &bLeftAndRigth);

							if(byCheck == 0)
							{
								m_byCannonRtating = 2;  // 발사 지점의 각도가 현재 캐논이 보고 있는 각도와 같은경우 (2 : 회전 완료)
							}
							else if(byCheck == 1)
							{
								//KGameSys::MoveLock();
								//int nnx = ToClient(CGame_Character::m_Master->m_vMove.x, XSystem::m_originPatchX);
								//int nnz = ToClient(CGame_Character::m_Master->m_vMove.z, XSystem::m_originPatchY);
								int nx = ToServer(CGame_Character::m_Master->m_vMove.x, XSystem::m_originPatchX);
								int nz = ToServer(CGame_Character::m_Master->m_vMove.z, XSystem::m_originPatchY);

								m_byCannonRtating = 1;  //여기서는 회전이 구체적으로 적용되면 1로 셋팅 (1 : 회전중)

								pCannon->m_byRotateGubun = bLeftAndRigth + 1;  //0:정지, 1:좌, 2:우
								pCannon->m_fLastRotate = fRotate;

                                KSocket::WritePacketAutoCrc(C2S_SIEGEGUNCONTROL, "bddb", 2, nx, nz, bLeftAndRigth);
							}

						}
					}
				}
				else
				{
					m_bMoveLockCannon = TRUE;
					CGame_Character::m_Master->m_vMove = vPick;
				}
			}
			//#else
			//			CGame_Character::m_Master->SetMove(vPick);
			//#endif


		}
	}
}

BOOL KGameSys::InGamePlay()
{
	return m_bGamePlay;
}

void KGameSys::BeginPlay()
{
	EndPlay();

#if 0

	if( NULL == KWindowCollector::Find( "info"))
		KWindowCollector::Load( "info");

#else

	m_pStatusControl = new CStatus();
	m_pStatusControl->Create();

	m_pDestInfoControl = new CDestInfo();
	m_pDestInfoControl->Create();

	m_pQuickSlotControl = new CQuickSlot();
	m_pQuickSlotControl->Create();

//# ifndef DEF_UI_CONTENTS_KUMADORI_090227
	m_pMainBarControl = new CMainBar();
	m_pMainBarControl->Create();
/*# else
	m_pMainBarControl = new MainBar();
	m_pMainBarControl->Create();
# endif // #endif DEF_UI_CONTENTS_KUMADORI_090227 */


#ifdef _PARTY_CHATTING
	int nType = GetPrivateProfileInt( KMainCharInfo::m_szName.c_str(), "CHATTINGWINDOW_TYPE", -1, "./setting.ini");
	if( nType == -1)
	{
		WritePrivateProfileInt( KMainCharInfo::m_szName.c_str(), "CHATTINGWINDOW_TYPE", 0, "./setting.ini");
		nType = 0;
	}
	m_pChattingControl = new CChatting( nType);
	m_pChattingControl->Create();
#else
	if( NULL == KWindowCollector::Find( "chatting"))
		KWindowCollector::Load( "chatting");
#endif

	m_pToolTip = new CToolTip();
	m_pToolTip->Create();

	m_pDragControl = new CDragControl();
	m_pDragControl->Create();

	m_pAngerControl = new CAnger();
	m_pAngerControl->Create();



	m_pMapSubMenu = new CMapSubMenu();
	m_pMapSubMenu->Create();


	m_pCharBuff = new CCharBuff();
	m_pCharBuff->Create();
	InsertBuff(0, 0, 0, 0, 0, CCharBuff::CHK_MAIL);

	m_pHelpTip = new CHelpTip();
	m_pHelpTip->Create();

	m_pPileSkillBar = new CPileSkillBar();
	m_pPileSkillBar->Create();

	CContext::SetFocus( NULL);
#endif


	if( !KWindowCollector::Find( "screeninfo"))
		KWindowCollector::Load( "screeninfo");

	m_bGamePlay = TRUE;
	KGameSys::LoginEffect( FALSE);

	UpdateStatus();
	UpdateAnger();

	ValidateLayout();

#ifdef _TOOL
    // 툴 일 때 처음 게임 시작시 포커스를 없애 준다.
    CContext::SetFocus( NULL);
#endif

}

/**
*  전체 시스템에서 사용할 툴팁을 생성하는 함수
* \param pTip 툴팁의 내용
*/
void KGameSys::SetToolTip(LPCTSTR pTip)
{


	if( m_pToolTip) {
		m_pToolTip->SetTip( pTip);
		if( pTip)
			m_pToolTip->BringControlToTop();
	}
}

void KGameSys::SetDrag( DWORD dwIndex, int nIID)
{
	if( nIID != 0)
		m_pDragControl->SetIID( nIID);

	if( m_pDragControl) {
		m_pDragControl->SetMacro( dwIndex);
	}
}

void KGameSys::OnChattingFocus()
{
#ifdef _PARTY_CHATTING
	if( m_pChattingControl)
		m_pChattingControl->m_Edit.SetFocus();
#else
	CHyperView* pView = KWindowCollector::Find( "chatting");
	if( pView && pView->m_pRoot)
	{
		HyperElement::CEdit* pEdit = ( HyperElement::CEdit*) pView->m_pRoot->FindElement( "input");
		if( pEdit)
			pEdit->m_editor.SetFocus();
	}
#endif
}

void KGameSys::OnChattingEditInitEX( BYTE byType)
{
	if( m_pChattingControl)
		m_pChattingControl->EditInitEX( byType);
}


void KGameSys::EndPlay()
{
	battleDamage.clear();

	if ( CGame_Character::m_Master )
		CGame_Character::m_Master->MoveEnd();

	if (m_bGamePlay)
		ChangeEnv(ENV_CLEAR);

	// 메인 화면상의 윈도우 소멸
	SAFE_DELETE( m_pStatusControl);
	SAFE_DELETE( m_pDestInfoControl);
	SAFE_DELETE( m_pQuickSlotControl);
	SAFE_DELETE( m_pMainBarControl);
	SAFE_DELETE( m_pToolTip);
	SAFE_DELETE( m_pDragControl);
	SAFE_DELETE( m_pAngerControl);
	SAFE_DELETE( m_pMapSubMenu);
	SAFE_DELETE( m_pCharBuff);
	SAFE_DELETE( m_pHelpTip);
	SAFE_DELETE( m_pPileSkillBar);



#ifdef _PARTY_CHATTING
	SAFE_DELETE( m_pChattingControl);
#else
	KWindowCollector::CloseReservation( "chatting");
#endif
	KWindowCollector::CloseReservation( "screeninfo");

	m_bGamePlay = FALSE;
	m_bLoginEffect = TRUE;

	KUserHelper::ClearHistroy();

	g_cEvent.End();	
}

static void MoveHudControl(CControl* control, int dx, int dy)
{
	if (!control || !control->IsInitialized() || (dx == 0 && dy == 0))
		return;

	const POINT position = {control->m_ptWindow.x + dx, control->m_ptWindow.y + dy};
	control->OnMove(position);
}

template <class View>
static void PositionCharacterSelectionView(const char* name)
{
	View* view = static_cast<View*>(KWindowCollector::Find(name));
	if (view && view->IsInitialized())
		view->PositionForViewport();
}

void KGameSys::ValidateLayout(int previousWidth, int previousHeight)
{
	const int width = KWindowCollector::GetViewWidth();
	const int height = KWindowCollector::GetViewHeight();
	if (previousWidth > 0 && previousHeight > 0 &&
		(width != previousWidth || height != previousHeight))
	{
		if (m_bGamePlay)
		{
			MoveHudControl(m_pMainBarControl, width - previousWidth, 0);
			MoveHudControl(m_pQuickSlotControl, width - previousWidth, 0);
			MoveHudControl(m_pDestInfoControl, width / 2 - previousWidth / 2, 0);
#ifdef _PARTY_CHATTING
			MoveHudControl(m_pChattingControl, 0, height - previousHeight);
#else
			MoveHudControl(KWindowCollector::Find("chatting"), 0, height - previousHeight);
#endif
		}

		PositionCharacterSelectionView<View_Charsel_Info>("charsel_info");
		PositionCharacterSelectionView<View_Charsel_Create>("charsel_create");
		PositionCharacterSelectionView<View_Charsel_Delete>("charsel_delete");
		PositionCharacterSelectionView<View_Charsel_Select>("charsel_select");
	}
	CContext::OnSize(width, height);
}


// KCamera
namespace KCamera
{
	int m_nDetail = -1;
#ifdef _SOCKET_TEST
	BYTE m_nState = CAMERA_LOGIN;
#else
	BYTE m_nState = CAMERA_FOLLOW_PLAYER;
#endif
	BYTE m_nCameraAnimation = 0;
	KMacro::CameraKeyFrame*	m_pKeyFrame=0;
	int  m_nKeyFrame = 0;

	BOOL m_bChanged = FALSE;
	D3DXVECTOR3 m_vLastCameraTrans;

	D3DXVECTOR2 m_vLastCameraYawPitch;
	float m_fCameraAnimation;
	int   m_nLoop=0;

	float m_fOldYaw, m_fOldPitch;
	D3DXVECTOR3 m_vOldFrom;

}

BOOL KCamera::FrameMove( float fTime) //diob= 카메라: 루프 돈다.
{
	KMacro::CameraKeyFrame *pNextFrame;
	BOOL ret = m_bChanged;
	m_bChanged = FALSE;

	if (IsCameraAnimation())
	{
		if (!m_pKeyFrame || !m_nKeyFrame)
			return FALSE;

		m_fCameraAnimation += fTime;

		while (1)
		{
			if (m_fCameraAnimation <= m_pKeyFrame->m_fTime)
				break;

			pNextFrame = m_pKeyFrame + 1;
			if (m_fCameraAnimation < pNextFrame->m_fTime)
				break;

			if (--m_nKeyFrame == 0)
			{
				if (m_nLoop > 0)
				{
					m_fCameraAnimation -= pNextFrame->m_fTime;
					KMacro::CameraInfo* ppMacroCamera=KMacro::FindCameraInfo(m_nCameraAnimation);
					if (ppMacroCamera && ppMacroCamera->m_pKeyFrame)
					{
						m_pKeyFrame = ppMacroCamera->m_pKeyFrame + (m_nLoop - 1);
						m_nKeyFrame = ppMacroCamera->m_nKeyCount - m_nLoop;						
						m_fCameraAnimation += m_pKeyFrame->m_fTime;
						continue;
					}
				}
				KCamera::SetCameraAnimation(0);
				break;
			}
			m_pKeyFrame = pNextFrame;
		}
		//		TRACE( "KCamera::FrameMove(), %f\n", m_fCameraAnimation);

		if (m_nKeyFrame)
		{
			if (m_fCameraAnimation > m_pKeyFrame->m_fTime)
			{
				pNextFrame = m_pKeyFrame + 1;

				KMacro::CameraInfo *pCamera = KMacro::FindCameraInfo(m_nCameraAnimation);
				KMacro::CameraKeyFrame *pSplineKeyFrames[4];				

				pSplineKeyFrames[1] = m_pKeyFrame;
				pSplineKeyFrames[2] = m_pKeyFrame + 1;

				if (m_pKeyFrame == &pCamera->m_pKeyFrame[0])
					pSplineKeyFrames[0] = m_pKeyFrame;
				else
					pSplineKeyFrames[0] = m_pKeyFrame - 1;

				if (pSplineKeyFrames[2] == &pCamera->m_pKeyFrame[pCamera->m_nKeyCount-1])
					pSplineKeyFrames[3] = pSplineKeyFrames[2];
				else
					pSplineKeyFrames[3] = pSplineKeyFrames[2] + 1;

				float t = (float)(m_fCameraAnimation - m_pKeyFrame->m_fTime) / (float)(pNextFrame->m_fTime - m_pKeyFrame->m_fTime);

				D3DXVec3CatmullRom(&m_vLastCameraTrans, 
					&pSplineKeyFrames[0]->pos, 
					&pSplineKeyFrames[1]->pos, 
					&pSplineKeyFrames[2]->pos, 
					&pSplineKeyFrames[3]->pos, t);

				D3DXVec2CatmullRom(&m_vLastCameraYawPitch,
					&pSplineKeyFrames[0]->m_vYawPitch, 
					&pSplineKeyFrames[1]->m_vYawPitch, 
					&pSplineKeyFrames[2]->m_vYawPitch, 
					&pSplineKeyFrames[3]->m_vYawPitch, t);
			}
			else
			{
				m_vLastCameraTrans = m_pKeyFrame->pos;
				m_vLastCameraYawPitch = m_pKeyFrame->m_vYawPitch;				
			}
		}
		m_bChanged = TRUE;
		return TRUE;
	}
	return ret;
}

void KCamera::SetCameraState( BYTE nState, int nDetail) //diob= 카메라1
{
	//#ifdef DEF_CANNON_TEST02_KENSHIN_2006_01_06 // 대포 다시연습
	if( nState == CAMERA_FOLLOW_PLAYER|| nState == CAMERA_LOGIN || nState == CAMERA_CANNON)
		SetCameraAnimation(0);
	//#else
	//	if( nState == CAMERA_FOLLOW_PLAYER|| nState == CAMERA_LOGIN)
	//		SetCameraAnimation(0);
	//#endif

	m_bChanged = TRUE;
	m_nState = nState;
	m_nDetail = nDetail;

	//#ifdef DEF_CANNON_TEST02_KENSHIN_2006_01_06 // 대포 다시연습
	if( m_nState == CAMERA_FOLLOW_PLAYER || m_nState == CAMERA_CANNON)
		//#else
		//	if( m_nState == CAMERA_FOLLOW_PLAYER)
		//#endif
	{
		XSystem::m_fYaw = 0;
		XSystem::m_fPitch = 0;
	}
}

/**
*  지정된 카메라 애니매이션을 실행하는 함수
* \param bFlag 카메라애니매이션 키 (event.txt에 정의)
*/
void KCamera::SetCameraAnimation( BYTE bFlag) //diob= 카메라2
{
	D3DXVECTOR3 rFrom = XSystem::m_vCenter;

	if( bFlag ) {
		m_fCameraAnimation = 0;
		if (m_nCameraAnimation==0)
		{
			m_fOldYaw = XSystem::m_fYaw;
			m_fOldPitch = XSystem::m_fPitch;
			m_vOldFrom = XSystem::m_vCenter;
		}

		// 카메라 정보를 찾는다.
		KMacro::CameraInfo* ppMacroCamera=KMacro::FindCameraInfo(bFlag);

		ASSERT(ppMacroCamera && ppMacroCamera->m_pKeyFrame );
		if ( ppMacroCamera && ppMacroCamera->m_pKeyFrame )
		{
			m_pKeyFrame = ppMacroCamera->m_pKeyFrame;
			m_vLastCameraYawPitch = m_pKeyFrame->m_vYawPitch;
			m_vLastCameraTrans = m_pKeyFrame->pos;
			m_nKeyFrame = ppMacroCamera->m_nKeyCount - 1 ;
			m_nLoop = ppMacroCamera->m_nLoop;
			m_nCameraAnimation = bFlag;
			rFrom = m_vLastCameraTrans;
		}
	}
	else
	{
		if (m_nCameraAnimation)
		{
			XSystem::m_fYaw = m_fOldYaw;
			XSystem::m_fPitch = m_fOldPitch;
			m_nCameraAnimation = 0;
			rFrom = m_vOldFrom;
		}
	}

	if( XSystem::m_vCenter != rFrom) {
		HCURSOR hCursor = 0;
		hCursor = SetCursor(LoadCursor(NULL, IDC_WAIT));
		XSystem::SetCenter( rFrom);
		XSystem::m_dwFlags |= XSystem::RESET_RENDER | XSystem::SET_TERRAIN;
		YEngine::EnterAndLeave();
		if( hCursor )
			SetCursor(hCursor);
	}
}

/**
*  카메라의 상태를 설정하는 함수
* \param rFrom 카메라의 위치
* \param rAt 카메라의 방향
* \param rYaw 카메라 y
* \param rPitch 카메라 x
* \return 플레이어가 존재할때 FALSE 나머지 TRUE
*/
BOOL KCamera::SetCamera( D3DXVECTOR3& rFrom, D3DXVECTOR3& rAt, float& rYaw, float & rPitch) //diob= 카메라3: 화면 움직일때 들어온다.
{
	//#ifndef _SOCKET_TEST
	//	return FALSE;
	//#endif

	// 카메라가 애니중이라면(이벤트시)
	if( IsCameraAnimation())
	{
		rFrom = m_vLastCameraTrans;
		rYaw = m_vLastCameraYawPitch[0];
		rPitch = m_vLastCameraYawPitch[1];
	}
	else
	{		
		//#ifdef DEF_CANNON_TEST02_KENSHIN_2006_01_06 // 대포 다시연습
		if( m_nState == CAMERA_FOLLOW_PLAYER || m_nState == CAMERA_CANNON)
			return FALSE;
		//#else

		//		if( m_nState == CAMERA_FOLLOW_PLAYER)
		//			return FALSE;
		//#endif

		D3DXVECTOR3 vCenter(150, 2990, 153);		 
		D3DXVECTOR3 vTra(769.31f, 3075.25f, -139.96f);
		float fYaw = -6.2763f;
		float fPitch = -0.11f;
		float Deg = D3DXToDegree( fYaw);
		Deg = D3DXToDegree( fPitch);

		switch( m_nState)
		{
		case CAMERA_LOGIN:
			break;
		case CAMERA_CHARSEL_VIEW_ALL:
			{
				CGameTarget * pTarget =  CGame_Character::FindCharacter( m_nDetail);				
				if( pTarget)
				{
					//	SetCameraAnimation( 211);
					vTra = pTarget->m_vPosi;

					D3DXVECTOR3 dir = vTra - vCenter;
					D3DXVec3Normalize(&dir, &dir);
					vTra += dir * METER * 4;//4
					vTra.y += METER * 1.2;					

					/*
					D3DXVECTOR3 vTraTemp(201.965f, 3022.27f, 123.000f);
					float tempYaw = CGame_Character::CalcRotateYaw( vTra, vTraTemp);
					float tempDeg = D3DXToDegree( tempYaw);
					*/

					fYaw = CGame_Character::CalcRotateYaw(vTra, vCenter);
					float Deg = D3DXToDegree( fYaw);
					fPitch = 0;

				}
			} break;
		case CAMERA_CHARSEL_VIEW_ONE: // DEF_THIEF_DIOB_081002
			{
				CGameTarget * pTarget =  CGame_Character::FindCharacter( m_nDetail);				
				if( pTarget)
				{
					vTra = pTarget->m_vPosi;

					D3DXVECTOR3 dir = vTra - vCenter;
					D3DXVec3Normalize(&dir, &dir);
					vTra += dir * METER * 2.5f;
					vTra.y += METER * 1.5;
					fYaw = CGame_Character::CalcRotateYaw(vTra, vCenter);					
					fPitch = D3DXToRadian( 10.0f);

				}
			} break;
		case CAMERA_CHARSEL_VIEW_FACE:		
			{
				CGameTarget * pTarget =  CGame_Character::FindCharacter( m_nDetail);
				ASSERT( pTarget);
				if( pTarget)
				{
					vTra = pTarget->m_vPosi;

					D3DXVECTOR3 dir = vTra - vCenter;
					D3DXVec3Normalize(&dir, &dir);
					vTra += dir * METER * 1.4f;
					vTra.y = pTarget->GetEffectBoneTranslation(EFFECTBONE_HEAD)->y;

					fYaw = CGame_Character::CalcRotateYaw(vTra, vCenter);
					fPitch = D3DXToRadian( 10.0f);					
				}
			} break;
		case CAMERA_CHANGEFACE_VIEW_FACE:		
			{
				CGameTarget * pTarget =  CGame_Character::FindCharacter( m_nDetail);
				ASSERT( pTarget);
				if( pTarget)
				{
					vTra = pTarget->m_vPosi;

					D3DXVECTOR3 vTemp = vTra;
					vTemp.x += 10.0f;
					D3DXVECTOR3 dir = vTra - vTemp;
					D3DXVec3Normalize(&dir, &dir);
					vTra += dir * METER * 1.4f;
					vTra.y = pTarget->GetEffectBoneTranslation(EFFECTBONE_HEAD)->y+2.0f;

					fYaw = CGame_Character::CalcRotateYaw(vTra, vTemp);
					fPitch = D3DXToRadian( 10.0f);

					pTarget->m_Rotate = CGame_Character::CalcRotateYaw(vTra, vTemp);
					pTarget->ModelPosition();
				}
			} break;
		case CAMERA_CHARSEL_VIEW_NONE:
			break;
		}

		rFrom = vTra;
		rYaw = fYaw;
		rPitch = fPitch;
	}

	rAt = D3DXVECTOR3( 0.0f, 0.0f, 1.0f);
	D3DXMATRIX m;
	D3DXMatrixRotationYawPitchRoll( &m, rYaw, rPitch, 0.0f);
	D3DXVec3TransformNormal( &rAt, &rAt, &m);
	rAt = rAt + rFrom;

	if( XSystem::m_vCenter != rFrom) {

		HCURSOR hCursor = 0;
		if( m_nState != CAMERA_CHARSEL_VIEW_FACE && !IsCameraAnimation())
			hCursor = SetCursor(LoadCursor(NULL, IDC_WAIT));

		XSystem::SetCenter( rFrom);
		XSystem::m_dwFlags |= XSystem::RESET_RENDER | XSystem::SET_TERRAIN;
		YEngine::EnterAndLeave();
		if( hCursor ) {
			SetCursor(hCursor);
		}
	}

	return TRUE;
}

void KWindowCollector::Trade( int nDestID)
{
	if( Find( "trade"))
		CloseReservation( "trade");

	View_Trade::m_nDestID = nDestID;
	View_Trade* pTrade = ( View_Trade*) Load( "trade");
}

void KGameSys::FreeData()
{
	if( CGame_Character::m_Master)
	{
		CGame_Character::m_Master->End_DashSkill();
		CGame_Character::Reset_ComboSkill( 0);
	}
}

void KGameSys::MoveLock()
{ 
	m_nMoveLock++;

	if( !IsMovable() && CGame_Character::m_Master)
		CGame_Character::m_Master->ModelChange ( 0);

	FreeData();
}

BOOL KGameSys::IsMovable() 
{ 
	return m_nMoveLock == 0;
}

void KGameSys::ReleaseMoveLock()
{
	ASSERT(m_nMoveLock>0);
	m_nMoveLock--;
	if( m_nMoveLock < 0)	
		m_nMoveLock = 0;

	if( m_nMoveLock == 0)
		FreeGameSystem_Fish();
}

void KGameSys::InitMoveLock()
{	
	m_nMoveLock = 0;
}


BOOL KGameSys::IsAdultVersion() 
{
	// 중국 심의 신청의 위해서 우리나라 틴섭과 같은 상태로...
	if( KGameSys::ChkCountryCode( KGameSys::CHI))
		return FALSE;

	return m_nAge >= 18;
}

BOOL KGameSys::OnWisperCandidate()
{
#ifdef _PARTY_CHATTING
	if( m_pChattingControl)
	{
		CEditor& rEditor = m_pChattingControl->m_Edit;
		rEditor.SetFocus();

		LPCTSTR p = KUserHelper::GetHistroy();
		char buf[ 128];
		if( p)
			_snprintf( buf, 128, "@%s ", p);
		else
			return TRUE;

		rEditor.Clear();
		rEditor.Load(buf);
		rEditor.OnKeyDown( VK_END);

		return TRUE;
	}
#else
	CHyperView* pView = KWindowCollector::Find( "chatting");
	if( pView && pView->m_pRoot)
	{
		HyperElement::CEdit* pEdit = ( HyperElement::CEdit*) pView->m_pRoot->FindElement( "input");
		if( pEdit)
			pEdit->m_editor.SetFocus();

		LPCTSTR p = KUserHelper::GetHistroy();
		char buf[ 128];
		if( p) {
			_snprintf( buf, 128, "/%s %s", KMsg::Get( 197), p);
			pEdit->SetText( buf);
			pEdit->m_editor.OnKeyDown( VK_END);
			return TRUE;
		} else {
			_snprintf( buf, 128, "/%s", KMsg::Get( 197));
			pEdit->SetText( buf);
			pEdit->m_editor.OnKeyDown( VK_END);
			return TRUE;
		}
	}
#endif
	return FALSE;
}


void KGameSys::Friend_Post_UpdateList()
{
	View_Friend_Post* pView = ( View_Friend_Post*) KWindowCollector::Find( "friend_post");
	if( pView)
		pView->UpdateList();
}

void KGameSys::Friend_Post_UpdateMailList()
{
	InsertBuff(0, 0, 0, 0, 0, CCharBuff::CHK_MAIL);
	View_Friend_Post_Keep* pView = ( View_Friend_Post_Keep*) KWindowCollector::Find( "friend_post_keep");
	if( pView)
		pView->UpdateMailList();
}

void KGameSys::Friend_Post_ReSetMailInfo( BYTE byType)
{
	View_Friend_Post_Read* pRead = ( View_Friend_Post_Read*) KWindowCollector::Find( "friend_post_read");
	if( pRead)
	{
		if( byType == MAIL_T_GENERAL || byType == MAIL_T_NOTICE)
			pRead->ClearSlot_Pay();

		pRead->SetMailInfo();
	}
}

void KGameSys::Friend_Post_OnCancel()
{
	View_Friend_Post_Read* pRead = ( View_Friend_Post_Read*) KWindowCollector::Find( "friend_post_read");
	if( pRead)
		pRead->OnCancel();
}

void KGameSys::BeginProductionbar(BYTE byType, BYTE byTime, LPCSTR name_)
{
	View_Production_Bar* pView = ( View_Production_Bar*) KWindowCollector::Find(name_);

	if( !pView)
	{
		pView = (View_Production_Bar*) KWindowCollector::Load(name_);
		if( pView)
		{
			pView->OnSetType( byType);

			if( byType == LUCKY_BAG || byType == LUCKY_POT)
			{
				pView->SetTime( byTime);
			}
			else
			{
				if( byTime != 0)
					pView->SetTime( byTime);
			}
		}
	}
	else
	{
		pView->OnSetType( byType);
		if( byTime != 0)
			pView->SetTime( byTime);
	}
}

void KGameSys::UpDataProductionbar()
{
	View_Production_Bar* pView = ( View_Production_Bar*) KWindowCollector::Find( "productionbar");
	if( !pView)
	{
		pView = ( View_Production_Bar*) KWindowCollector::Find( "productionbar");
		if( pView)
			pView->UpdataProgress();
	}
	else
		pView->UpdataProgress();
}

void KGameSys::EndProductionbar()
{
	KWindowCollector::CloseReservation( "productionbar");
}

char* KGameSys::OpenReviveWindow( char* p)
{
	KHyperView *pView = (KHyperView*) KWindowCollector::Find( "revive");
	if( pView == NULL)
	{
		pView = (KHyperView*) KWindowCollector::Load( "revive");
		p = pView->ProcessPacket( p);
	}
	else			
	{
		p = pView->ProcessPacket( p);
	}

	return p;
}

void KGameSys::SetScreeninfo( BYTE byType, LPCTSTR lpMsg)
{
	View_ScreenInfo* pView = (View_ScreenInfo*) KWindowCollector::Find( "screeninfo");
	if( pView)				
	{
		pView->OnSetType( byType);
		pView->SetLine( lpMsg);
	}
}




void KGameSys::SetSendMailItemName( CItemInfo* pInfo, int nItemNum)
{
	m_strSendMailItemName = "";
	std::strstream s;
	if( pInfo)
	{
		KMacro::CItem* pItem = KMacro::FindItem( pInfo->wIndex);
		if( pItem)
		{
			BOOL bEnchanted = (pInfo->byXAttack || pInfo->byXDefense || pInfo->byXDodge || pInfo->byXHit || pInfo->byXMagic);
			if (bEnchanted)
			{
				if ( pItem->m_nSmallClass == ISC_SWORD || pItem->m_nSmallClass == ISC_BOW || pItem->m_nSmallClass == ISC_SWORD2HAND
					)
				{
					if (pInfo->byXAttack)
						s << "+" << (int)pInfo->byXAttack << " ";
					if (pInfo->byXHit || pInfo->byXMagic)
						s << KMsg::Get(302);
				}
				else if ( pItem->m_nSmallClass == ISC_WAND)
				{
					if (pInfo->byXMagic)
						s << "+" << (int)pInfo->byXMagic << " ";
					if (pInfo->byXAttack || pInfo->byXHit)
						s << KMsg::Get(302);
				}
			}

			CPrefix *pPrefix = (CPrefix*) KMacro::FindMacro( KMacro::CMacroBase::MT_PREFIX, pInfo->byPrefix);
			if( pPrefix)
			{
				s << KMsg::Get( KMsg::T_PREFIX, pInfo->byPrefix) << " ";
			}

			s << KMsg::Get( KMsg::T_ITEMNAME, pItem->m_nName);

			int nNum = pInfo->nNum - nItemNum;
			if( nNum > 1 && pItem->m_nBigClass != IC_TRANSFORM)
			{
				if( pItem->m_nSmallClass == ISC_COIN)
					s << " " << nNum << KMsg::Get( 111);
				else
					s << " " << nNum << KMsg::Get( 112);
			}

			s << std::ends;

			m_strSendMailItemName = s.str();
		}
	}
}

void KGameSys::SetChangeName_MsgBox( const char* p, BOOL bSuccess)
{
	View_ChangeName_MSG* Msg = ( View_ChangeName_MSG*) KWindowCollector::Find( "changename_msg");
	if( Msg)
		Msg->SetMsg( p, bSuccess);
}

char* KGameSys::SuccessSendMailMessage( char* p)
{	
	char* szName=NULL;	
	p = ReadPacket( p, "s", &szName);

	if( m_strSendMailItemName.size() > 1)
		KGameSys::AddInfoMessage( KMsg::Make( 1019, szName, m_strSendMailItemName.c_str()).c_str(), TEXTCOLOR_BLUE);
	else
		KGameSys::AddInfoMessage( KMsg::Make( 964, szName).c_str(), TEXTCOLOR_BLUE);

	m_strSendMailItemName = "";	// 여기서 아이템이름 다시 초기화

	return p;
}

void KGameSys::OpenChangeNameWindow( BYTE byType)
{
	// 유료아이템추가 
	if( byType == 0)
	{
		if( !( KGameSys::ChkItem_Index( 1018, 1) || KGameSys::ChkItem_Index( 639, 1) || KGameSys::ChkItem_Index( 1163, 1)) )			// sea 20061024 639-> 1018
		{
			KMacro::CItem* pItem = KMacro::FindItem( 639);	// sea 20061024 639-> 1018
			if( pItem)
				KGameSys::AddInfoMessage( KMsg::Make( 1055, KMsg::Get(KMsg::T_ITEMNAME, pItem->m_nName)).c_str(), TEXTCOLOR_FAILED);			
			return;
		}
	}
	else if( byType == 1)
	{
		if( !( KGameSys::ChkItem_Index( 640, 1)|| KGameSys::ChkItem_Index( 1164, 1)))
		{
			KMacro::CItem* pItem = KMacro::FindItem( 640);
			if( pItem)
				KGameSys::AddInfoMessage( KMsg::Make( 1055, KMsg::Get(KMsg::T_ITEMNAME, pItem->m_nName)).c_str(), TEXTCOLOR_FAILED);
			return;
		}
	}

	KHyperView* pView = (KHyperView*) KWindowCollector::Load( "changename");
	if( pView)
		pView->OnSetType( byType);
}

void KGameSys::OpenDiceEvent_SelectWindow()
{
	if( KMainCharInfo::m_byLevel < 10)
		KGameSys::AddInfoMessage( KMsg::Get( 1059), TEXTCOLOR_FAILED);
	else
	{		
		if( !KWindowCollector::Find( "diceevent_select"))		
			KWindowCollector::Load( "diceevent_select");
	}
}

char* KGameSys::OpenDiceEvent_ResultWindow( char* p, BYTE byType)
{
	if( !KWindowCollector::Find( "diceevent_result"))
	{
		KHyperView* pView = (KHyperView*) KWindowCollector::Load( "diceevent_result");
		if( pView)
		{
			pView->OnSetType( byType);
			p=pView->ProcessPacket( p);	
		}
	}

	return p;
}

BOOL KGameSys::ChkOnActionGState( CGameTarget* pTarget, DWORD dwGState)
{
	if( !pTarget)
		return FALSE;

	BOOL bFlag = FALSE;
	if( pTarget->m_dwGState == 0)
		bFlag = TRUE;

	if( (CGS_ONSTALL & dwGState) && dwGState != 0)
		bFlag = TRUE;

	if( pTarget->m_dwGState & CGS_INVINCIBLE)
		bFlag = TRUE;	

	if( pTarget->m_dwGState & CGS_REST)
		bFlag = FALSE;
	if( pTarget->m_dwGState & CGS_KO)
		bFlag = FALSE;
	if( pTarget->m_dwGState & CGS_ONREVIVAL)
		bFlag = FALSE;
	if( pTarget->m_dwGState & CGS_FISH)
		bFlag = FALSE;
	if( pTarget->m_dwGState & CGS_COOKING)
		bFlag = FALSE;
	if( pTarget->m_dwGState & CGS_ONPVP)
		bFlag = FALSE;
	if( pTarget->m_dwGState & CGS_ONPK)
		bFlag = FALSE;
	if( pTarget->m_dwGState & CGS_ONTRANSFORM)
		bFlag = FALSE;
	if( pTarget->m_dwGState & CGS_WAR_UNFURLSTANDARD)
		bFlag = FALSE;
	if( pTarget->m_dwGState & CGS_PKSTATEOPEN)
		bFlag = FALSE;
	if( pTarget->m_dwGState & CGS_ONPORTAL)
		bFlag = FALSE;
	if( pTarget->m_dwGState & CGS_OPENBOX)
		bFlag = FALSE;

	if( pTarget->m_dwGState & CGS_DARK)
		bFlag = TRUE;
	if( pTarget->m_dwGState & CGS_SAINT)
		bFlag = TRUE;
	if( pTarget->m_dwGState & CGS_FLAME)
		bFlag = TRUE;
	if( pTarget->m_dwGState & CGS_ICE)
		bFlag = TRUE;
	if( pTarget->m_dwGState & CGS_LIGHT)
		bFlag = TRUE;
	if( pTarget->m_dwGState & CGS_POISON)
		bFlag = TRUE;
	if( pTarget->m_dwGState & CGS_PARAL)
		bFlag = TRUE;
	if( pTarget->m_dwGState & CGS_POWER)
		bFlag = TRUE;
	if( pTarget->m_dwGState & CGS_TECH)
		bFlag = TRUE;
	if( pTarget->m_dwGState & CGS_FANTA)
		bFlag = TRUE;
	if( pTarget->m_dwGState & CGS_BLOOD)
		bFlag = TRUE;

	return bFlag;
}

void KGameSys::FreeGameSystem_Fish()
{
	if( CGame_Character::m_Master)
	{
		if( CGame_Character::m_Master->m_dwGState & CGS_FISH)
			KWindowCollector::CloseReservation( "fishbar");
	}
}

void KGameSys::ChkSystemCorrupt()
{
#ifdef _SOCKET_RELEASE
	unsigned int nTick = 10000;
	if( !m_bChkCRC_GameExit)
		nTick = 20000;

	if( GetTickCount() - m_nChkCRCTime > nTick)
	{
		m_nChkCRCTime = GetTickCount();
		if( KGameSys::InGamePlay())
		{
			if( m_bChkCRC_GameExit)
			{
                KSocket::WritePacketAutoCrc(C2S_GAMEEXIT, "");
			}

			if( (XSystem::m_dwFlags & XSystem::CORRUPT) && !m_bChkCRC_GameExit)
			{			
				// 클라이언트 실행 파일 에러 강제 막음
				KWindowCollector::MBox( 1033, MB_OK, KWindowCollector::ACTION_GAMEEXIT);
				m_bChkCRC_GameExit = TRUE;
			}		
		}
	}
#endif
}

void KGameSys::NoObjectModel( LPCTSTR lpStr)
{
	if( !m_bChkCRC_GameExit)
	{
		KWindowCollector::MBox( KMsg::Make( 1051, lpStr).c_str(), MB_OK, KWindowCollector::ACTION_GAMEEXIT);
		m_nChkCRCTime = GetTickCount();
	}

	m_bChkCRC_GameExit = TRUE;
}




BOOL KGameSys::ChkCountryCode( BYTE byCountry)
{
	return ( byCountry == m_byCountry) ? TRUE : FALSE;
}

BOOL KGameSys::ReadClientCountryCode()
{
	m_nClientCountry = 0;
	FILE* fp=NULL;
	BOOL bEncode=TRUE;

#if defined(_DEBUG)
	fp = fopen("Config\\ClientVer.txt", "rb");
	if( fp)
		bEncode = FALSE;
#endif
	if( fp == 0 && bEncode)
		fp = fopen("Data\\Config\\ClientVer.dat", "rb");

	if (fp == 0)
	{
		m_nClientCountry = GetPrivateProfileInt( "CLIENTVERSION", "COUNTRY", 0, "./system.ini");		
		if( m_nClientCountry >= 2)
			m_nClientCountry = 2;		
	}
	else
	{	
		fseek(fp, 0, SEEK_END);
		int size = ftell(fp);
		char *buffer = (char *) _alloca(size);
		rewind(fp);
		fread(buffer, 1, size, fp);
		fclose(fp);

		if( bEncode)
			Decode( 4, ( BYTE*) buffer, size);

		if( !strncmp( &buffer[5], "1", 1))
		{
			int nSize = sizeof( "*Country");		
			for( int n=0; n<size; n++)
			{
				if( !strncmp( &buffer[n], "*Country", nSize-1))
				{
					KGameSys::m_nClientCountry = _tstoi( &buffer[n+nSize]);				
					break;
				}
			}

			BOOL bKorTest = FALSE;
			nSize = sizeof( "*KOR_TEST");
			for( int n=0; n<size; n++)
			{
				if( !strncmp( &buffer[n], "*KOR_TEST", nSize-1))
				{
					if( _tstoi( &buffer[n+nSize]) == 1)
						KGameSys::m_byTestClient = KOR_TEST;

					bKorTest = TRUE;
					break;
				}
			}

			nSize = sizeof( "*CHI_TEST");
			for( int n=0; n<size; n++)
			{
				if( !strncmp( &buffer[n], "*CHI_TEST", nSize-1))
				{
					if( _tstoi( &buffer[n+nSize]) == 1)
						KGameSys::m_byTestClient |= CHI_TEST;
					break;
				}
			}

			if( !bKorTest)
			{
				char szCode[MAX_PATH]={0,};
				int nTest = GetPrivateProfileInt( "CLIENTVERSION", "TEST", -1, "./system.ini");
				if( nTest == 1)
				{
					sprintf( szCode,"*Ver 1\n*Country %d\n*KOR_TEST 1\n*CHI_TEST 0", KGameSys::m_nClientCountry);
					KGameSys::m_byTestClient |= KOR_TEST;
				}
				else
					sprintf( szCode,"*Ver 1\n*Country %d\n*KOR_TEST 0\n*CHI_TEST 0", KGameSys::m_nClientCountry);		

				Encode( 4, (BYTE*) szCode, sizeof(szCode));

				FILE* fp = fopen( "Data\\Config\\ClientVer.dat", "wb");
				fwrite( szCode, 1, sizeof(szCode), fp);
				fclose( fp);
			}
		}
		else if( !strncmp( &buffer[5], "0", 1))
		{
			m_nClientCountry = GetPrivateProfileInt( "CLIENTVERSION", "COUNTRY", 0, "./system.ini");
		}		
	}

	return TRUE;
}

BOOL KGameSys::ChkFile_Country( LPCTSTR lpFileName)
{
	XSystem::SetPath(0, "");

	XFileEx file;
	const std::string normal = std::string("config\\") + lpFileName + ".txt";
	if (file.Open(normal.c_str()))
		return IsConfigForClientCountry(file.m_pViewBegin, file.GetLength());

	const std::string coded = std::string("data\\config\\") + lpFileName + ".dat";
	if (!file.Open(coded.c_str()) || file.GetLength() == 0 || file.GetLength() > INT_MAX)
		return FALSE;

	std::vector<BYTE> decoded(file.GetLength());
	Decode(KAL_CONFIG_DECODE_NUMBER, &decoded[0], reinterpret_cast<BYTE*>(file.m_pViewBegin), decoded.size());
	return IsConfigForClientCountry(reinterpret_cast<const char*>(&decoded[0]), decoded.size());
}

BOOL KGameSys::IsConfigForClientCountry(const char* buffer, DWORD size)
{
	static const char marker[] = ";(country_type";
	const DWORD countryLength = 3;
	const DWORD requiredLength = sizeof(marker) + countryLength;
	if (size < requiredLength)
		return FALSE;

	for (DWORD offset = 0; offset <= size - requiredLength; ++offset)
	{
		if (memcmp(buffer + offset, marker, sizeof(marker) - 1) != 0)
			continue;

		const char* country = buffer + offset + sizeof(marker);
		const int clientCountry = GetClientCountryCode();
		return (memcmp(country, "KOR", countryLength) == 0 && clientCountry == 1)
			|| (memcmp(country, "ENG", countryLength) == 0 && clientCountry == 2)
			|| (memcmp(country, "CHI", countryLength) == 0 && clientCountry == 3);
	}
	return FALSE;
}

void KGameSys::InitializeClientCodePage()
{
	ReadClientCountryCode();
#if defined(_DEBUG)
	const int country = GetPrivateProfileInt("CLIENTVERSION", "COUNTRY", 0, "./system.ini");
#else
	const int country = GetClientCountryCode();
#endif

	switch (country)
	{
	case 0:
		m_nACP = GetACP();
		break;
	case 2:
		m_nACP = Control::CP_ENGLISH;
		break;
	case 3:
		m_nACP = Control::CP_SIMPLIFIED_CHINESE;
		break;
	case 4:
		m_nACP = Control::CP_TRADITIONAL_CHINESE;
		break;
	default:
		m_nACP = Control::CP_KOREAN;
		break;
	}

	Control::m_nCodePage = m_nACP;
	Control::m_bHongKong = m_nACP == Control::CP_SIMPLIFIED_CHINESE &&
		GetACP() == Control::CP_TRADITIONAL_CHINESE;
	Control::m_nClientCP = Control::m_bHongKong ? Control::CP_TRADITIONAL_CHINESE : m_nACP;
}

int KGameSys::GetClientCountryCode()
{
	return m_nClientCountry;
}

BOOL KGameSys::ChkShowQuestPosition()
{
	return View_Quest::s_bShowPosition;
}
int KGameSys::GetQuestPosition_X()
{
	return View_Quest::s_nX;
}
int KGameSys::GetQuestPosition_Y()
{
	return View_Quest::s_nY;
}

/*
/////// 홈피 ///////
회색	/ 자신보다 10 레벨 이상 낮음	/ 0 퍼센트 
청색	/ 자신보다 5~9 레벨 이상 낮음	/ 50 퍼센트 
녹색	/ 자신보다 1~4 레벨 이상 낮음	/ 75 퍼센트 
황색	/ 동급레벨						/ 100 퍼센트 
주황색	/ 자신보다 1~4 레벨 높음		/ 125 퍼센트 
적색	/ 자신보다 5~9 레벨 높음		/ 150 퍼센트 
보라색	/ 자신보다 10 레벨 이상 높음	/ 200 퍼센트 

/////// 소스 ///////
회색: 	7랩 이하
청색: 	6랩 ~ 4랩 이하
녹색: 	3랩 ~ 1랩 이하
황색: 	동랩 ~ 2랩 이상 =>> 노란색으로 바꿔야할거 같음 홈피에;;
주황색: 3랩 ~ 6랩 이상
적색: 	7랩 ~ 11랩 이상
보라색: 12랩 이상

기획팀에 보고가 되었으니 곧 작업 하여야 할 듯
*/

DWORD KGameSys::GetMonsterNameColor( CGameTarget* pTarget)
{
	DWORD dwColor = RGB(255, 255, 255);

	if ( pTarget && pTarget->m_byKind == CK_MONSTER )
	{	
		int nLevelForm[ 8 ][ 2 ] = 
		{
			{1, 10}, {11, 20}, {21, 30}, {31, 40}, {41, 50}, {51, 60}, {61, 70}, {71, 255}
		};

		int nVSForm[ 8 ][ 7 ][ 2 ] = 
		{
			{{-255, -7},  {-6, -4},   {-3, -1},  {0, 2},  {3, 6}, {7, 11}, {12, 255}},
			{{-255, -8},  {-7, -5},   {-4, -2},  {-1, 2}, {3, 6}, {7, 11}, {12, 255}},
			{{-255, -9},  {-8, -6},   {-5, -3},  {-2, 1}, {2, 5}, {6, 10}, {11, 255}},
			{{-255, -10}, {-9, -7},   {-6, -4},  {-3, 1}, {2, 5}, {6, 10}, {11, 255}},
			{{-255, -11}, {-10, -8},  {-7, -5},  {-4, 0}, {1, 4}, {5, 9},  {10, 255}},
			{{-255, -12}, {-11, -9},  {-8, -6},  {-5, 0}, {1, 4}, {5, 9},  {10, 255}},
			{{-255, -13}, {-12, -10}, {-9, -7},  {-6, 0}, {1, 3}, {4, 8},  {9, 255}},
			{{-255, -14}, {-13, -11}, {-10, -8}, {-7, 0}, {1, 3}, {4, 8},  {9, 255}}
		};

		DWORD dwColorForm[ 7 ] = 
		{
			RGB( 170, 170, 170 ), RGB( 58, 76, 244 ), RGB( 0, 255, 0 ), RGB( 230, 230, 0 ), RGB( 255, 180, 60 ), RGB( 255, 0, 0 ), RGB( 210, 90, 225 )
		};

		int nSelectForm = 0;
		int nAccountLevel = 0;

		for( int i = 0; i < 8; ++i )
		{										
			if ( nLevelForm[ i ][ 0 ] <= KMainCharInfo::m_byLevel && nLevelForm[ i ][ 1 ] >= KMainCharInfo::m_byLevel )
			{
				for ( int k = 0; k < 7; ++k )
				{
					nAccountLevel = pTarget->m_pKMacroCode->levelno - KMainCharInfo::m_byLevel;

					if ( nVSForm[ i ][ k ][ 0 ] <= nAccountLevel && nVSForm[ i ][ k ][ 1 ] >=  nAccountLevel )
					{
						nSelectForm = k;													
						break;
					}										
				}
				break;
			}											
		}

		dwColor = dwColorForm[ nSelectForm ];
	}

	return dwColor;
}



void KGameSys::SetTip_InGuildWar( CGameTarget* pTarget)
{


	if( KMainCharInfo::m_bCastle && KGuildSystem::Chk_GuildWarGID( pTarget->m_dwGID) && pTarget->m_byKind == CK_PLAYER)
	{


		if( KGuildSystem::Chk_GuildMember( (char*)pTarget->m_pCharaterName) || 
			KGuildSystem::Chk_AllianceGuildMember( (char*)pTarget->m_pCharaterGuildName))
		{

		}
		else
		{
			pTarget->DeleteSetTip();
		}
	}
	else if( KGuildSystem::Chk_GuildWarGID( pTarget->m_dwGID) && pTarget->m_byKind == CK_MONSTER)
	{
		if( KGuildSystem::Chk_AllianceGuildMember( (char*)pTarget->m_pCharaterGuildName))
		{
			pTarget->SetTip( pTarget->m_pCharaterGuildName, RGB( 130, 130, 130), 5000, TRUE);
		}
		else
		{
			pTarget->DeleteSetTip();
		}
	}
}

void KGameSys::BuyStallItem()
{
	View_Bazaa* pBazaa = ( View_Bazaa*) KWindowCollector::Find( "bazaa");
	if( pBazaa)
		pBazaa->OnSellCancel();
}

void KGameSys::CancelStallItem()
{
	View_Bazaa* pBazaa = ( View_Bazaa*) KWindowCollector::Find( "bazaa");
	if( pBazaa)
		pBazaa->ResetSection();
}




BOOL KGameSys::SetWhisper()
{	
#ifdef _SOCKET_TEST
	if ( m_nSelUID && m_nSelKind == CK_PLAYER )
	{
		CGameTarget* pTarget = CGame_Character::FindCharacter(m_nSelUID);

		if( !pTarget || pTarget->m_byKind != CK_PLAYER)// || pTarget->m_iDie != 0)		
			return FALSE;		

		if( m_pChattingControl)
		{
			CEditor& rEditor = m_pChattingControl->m_Edit;
			rEditor.SetFocus();		

			char buf[ 128];
			_snprintf( buf, 128, "@%s ", pTarget->m_pCharaterName);	

			rEditor.Clear();
			rEditor.Load(buf);
			rEditor.OnKeyDown( VK_END);			
		}
	}
#endif	
	return TRUE;
}

void KGameSys::ChangeHelmetOption()
{
	for( CGame_Character::t_TargetInfoMap::iterator it = CGame_Character::m_TargetInfoMap.begin(); it != CGame_Character::m_TargetInfoMap.end(); ++it)
	{
		if ( (*it).second.m_pTarget->m_byKind == CK_PLAYER )		
			((CGameUser*)(*it).second.m_pTarget)->OnChangedPart();		
	}
}

BOOL KGameSys::GetCannonID(int nID)
{
	switch(nID)
	{
	case 319: // 백호비천뇌
		return TRUE;
		break;

	case 320: // 청룡비천뇌
		return TRUE;
		break;

	case 321: // 주작비천뇌
		return TRUE;
		break;
	}

	return FALSE;
}

namespace KMessageBox
{
	std::string m_szDeviceMessage;

	BOOL bReservation =	FALSE;
	char m_vText[ 2048];
	char m_vCaption[ 2048];
	UINT m_uType;

	void ProcessReservation() {
		if( bReservation){
			MessageBox( NULL, m_vText, m_vCaption, MB_OK);
			bReservation = FALSE;
		}
	}

	void Reservation( HWND hWnd, LPCSTR lpText, LPCSTR lpCaption, UINT uType)
	{
		m_uType = uType;
		strncpy( m_vText, lpText, 2048);
		m_vText[2048-1] = '\0';
		strncpy( m_vCaption, lpCaption, 2048);
		m_vCaption[2048-1] = '\0';
		bReservation = TRUE;
	}
}
