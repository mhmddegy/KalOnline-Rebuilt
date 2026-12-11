#pragma once

#include "HyperView.h"

class CHyperViewer : public CHyperView
{
public:
	POINT	m_ptFrom;

	void	Create();
	void	Destroy();
	void	ChooseFont();
	BOOL	LoadSetting();
	void	SaveSetting();
	void	ResetSetting();
#ifndef GAME
	BOOL	Load(LPCSTR szFilename);
#endif

	virtual void OnLink(LPCSTR szName, lisp::var varParameter);
	virtual void OnCancel();
	virtual void OnPaint(HDC hdc, LPRECT prcClip);
#ifdef	GAME
	Control::CDC	*OnCreateDC();
	virtual	CControl *OnControlFromPoint(POINT pt);
	virtual void	OnLButtonDown(POINT pt, WPARAM wParam);
	virtual void	OnMouseMove(POINT pt, WPARAM wParam);
#endif
};

extern Control::CContext g_context;
extern CHyperViewer	g_view;