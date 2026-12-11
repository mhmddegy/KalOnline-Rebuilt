
#include "StdAfx.h"
#include ".\KGameSys_dv.h"

void View_DV_Reputation::OnInit()
{
	// 타입 초기화
	m_byType = DV_GIVE;

	// 갯수 초기화
	m_nIndex = 0;
	m_nNum = 0;
}

void View_DV_Reputation::OnSetType( BYTE byType )
{
	m_byType = byType;
}

/*
// 서버측에서 반납관련해서 리뉴얼할 예정임

// 패킷 ( Deva_Reputation_Give 반납, Deva_Reputation_View 열람 )
// Deva_Reputation_Give S2C_MESSAGEV, "bdd", MSG_ITEM_RETURN_COMPLETE, nIndex, m_nNum
// Deva_Reputation_View S2C_MESSAGEV, "bd",	MSG_ITEM_RETURN_INFO,     m_nNum
*/

char* View_DV_Reputation::ProcessPacket( char* p )
{
	switch( m_byType )
	{
	case DV_GIVE:
		{
			// 유저가 보유한 아이템 인덱스와 갯수를 받아서 읽어옴
			p = ReadPacket( p, "dd", &m_nIndex, &m_nNum );

			// 소진된 데바의 영혼 조각을 가지고 있으면
			if ( m_nNum > 0 )
			{
				char szNum[ MAX_PATH ] = { 0, };

				itoa( m_nNum, szNum, 10 );
				SetText( "num0", szNum );
			}
			else
			{
				// 소진된 데바의 영혼 조각이 가지고 있지 않으면
				Close();
				KWindowCollector::Load( "Deva_Reputation_Nothing_Give" );
			}
		}
	case DV_VIEW:	// 서버가 보유중인 아이템 인덱스와 갯수를 받아서 읽어옴
		{
			p = ReadPacket( p, "d", &m_nNum );

			char stNum[10] = {0};

			itoa( m_nNum, stNum, 10 ); SetText( "num", stNum );

			InvalidateRect();
		}
	}

	return p;
}