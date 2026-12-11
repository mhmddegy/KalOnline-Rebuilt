#pragma once
#include "lisp.h"
namespace Event
{
	class Section
	{
	public:
		Section() : m_nCamera(0), m_nFadeTime(0), m_nNextEvent(0) {}
		std::string	m_strLine;
		int			m_nCamera;
		int			m_nFadeTime;
		int			m_nNextEvent;
	};

	typedef std::vector< Section> t_Section;
	extern t_Section m_vSection;

	BOOL BuildEvent( int nEvent);
	BOOL CreateEvent( lisp::var param);

	void BeginCamera( unsigned int uiSection);

	int GetFadeTime();
}

//- sea 2006-02-08 ---------------------------------------------------------------------------------------
// 초보자 가이드 
namespace CGuideBook
{
	class Section
	{
	public:		
		std::string	m_strLine;	
	};

	typedef std::vector< Section> t_Section;
	extern t_Section m_vSection;

	BOOL BuildGuideBook( int nLevel);
	BOOL CreateGuideBook( lisp::var param);	
}