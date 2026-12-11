#include "StdAfx.h"
#include "Event.h"
#include "XObjectDB.h"
#include "KGameSys.h"
#include "KGameSysex.h"

namespace Event
{
	t_Section	m_vSection;
	int			m_nEvent;

	/**
	 *  이벤트를 스크립트를 통해 생성한다.
	 * \param nEvent ?
	 * \return 성공시 TRUE 실패시 FALSE
	 */
	BOOL Event::BuildEvent( int nEvent)
	{
		m_vSection.clear();
		m_nEvent = nEvent;

		char buf[ MAX_PATH];
		sprintf( buf, "EventScript-%s", KGameSys::m_szLocale.c_str());

		return XObjectDB::Load( buf);
	}

	/**
	 *  읽어들인 스크립트를 실제 이벤트화 시킨다.
	 * \param param 스크립트에서 읽어들이 토큰들의 lisp
	 * \return 성공시 TRUE 실패시 FALSE
	 */
	BOOL CreateEvent( lisp::var param)
	{
		for ( ; param.consp() ; ) 
		{
			lisp::var list = param.pop();
			lisp::var it = list.pop();

			if( it.operator int() == m_nEvent)
			{
				for( ; list.consp() ; )
				{
					Section s;

					it = list.pop();
					LPCTSTR p = (LPCTSTR) it.pop();
					s.m_strLine = KMsg::Make( p, KMainCharInfo::m_szName.c_str());

					if( !it.null())
					{
						s.m_nCamera = ( int) it.pop();
						if( !it.null())
						{
							s.m_nFadeTime = ( int) it.pop();
							if( !it.null())
								s.m_nNextEvent = ( int) it.pop();
						}
					}
					m_vSection.push_back( s);
				}
			}
		}
		return TRUE;
	}

	void BeginCamera( unsigned int uiSection){
		if( uiSection < m_vSection.size()){
			int nCamera = m_vSection[ uiSection].m_nCamera;
			//if( nCamera != -1)
			if( nCamera )
				KCamera::SetCameraAnimation( nCamera);
		}
	}

	/**
	 *  다음 장으로 넘어가기 위한 페이드(딜래이)타임을 얻는다.
	 * \return 딜레이타임
	 */
	int GetFadeTime()
	{
		t_Section::iterator it = m_vSection.begin();
		if( it != m_vSection.end())
			return (*it).m_nFadeTime;

		return 0;
	}
}



//***********************************************************************************************//
// - 2006-02-08 ----------------------------------------------------------------------------
// sea	CGuideBook -> 초보자 가이드에 필요한 내용을 불러온다. 파일은 Config 안에 있음.
// 세부 사항 :	BuildGuideBook 에서는 파일의 이름을 불러와 준다. 
// 주의점 :	BuildGuideBook하고 CreateGuideBook 해야 한다. 
//***********************************************************************************************//


namespace CGuideBook
{
	t_Section	m_vSection;
	int			m_nLevel;		// 레벨 값을 받는다. 

	BOOL CGuideBook::BuildGuideBook( int nLevel)
	{
		m_vSection.clear();
		m_nLevel = nLevel+100000;		// 혹시 그냥 다른 숫자랑 헷갈릴수 있어서 더한다. 

		char buf[ MAX_PATH];
		sprintf( buf, "guidebook-%s", KGameSys::m_szLocale.c_str());		// 영문이 생길수도 있으므로 

		return XObjectDB::Load( buf);
	}

	BOOL CreateGuideBook( lisp::var param)
	{
		for ( ; param.consp() ; ) 
		{
			lisp::var list = param.pop();
			lisp::var it = list.pop();

			if( it.operator int() == m_nLevel)
			{
				for( ; list.consp() ; )
				{
					Section s;

					it = list.pop();
					LPCTSTR p = (LPCTSTR) it.pop();
					s.m_strLine = KMsg::Make(p);		// 필요한 레벨의 데이타만을 불러온다. 

					m_vSection.push_back( s);
				}
			}
		}
		return TRUE;
	}
}