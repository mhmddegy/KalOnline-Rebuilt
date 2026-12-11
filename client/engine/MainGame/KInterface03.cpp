#include "StdAfx.h"
#include "kInterface03.h"
#include "kgamesysex.h"
#include "Ksocket.h"

#include "GameData/GameUser.h"
#include "GameData/GameMonster.h"
#include "GameData/GameItem.h"
#include "GameData/GameNPC.h"
#include "GameData/GameEffect.h"

#include "roam.h"	
#include "mmap.h"
#include "../common/common.h"
#include "D3DFramework/d3dres.h"
#include "SunLight.h"
#include "GameData/GameEnv.h"
#include "D3DFramework/d3dfont.h"
#include "XSound.h"
#include "MapEditor.h"
#include "EffectEditor.h"

#ifdef _DEBUG
#include "xobjectdb.h"
#endif

#include "main.h"
#include "Misc.h"

using namespace Control;
using namespace CControlEx;
using namespace KGameSys;
using HyperElement::CElement;
using HyperElement::CPosition;
using HyperElement::CList;
using HyperElement::CPage;
using HyperElement::CWord;
using HyperElement::CLabel;
using HyperElement::CBackground;





void KHyperViewMoveable::OnLButtonDown(POINT pt, WPARAM wParam)
{
    m_ptFrom = pt;
    SetCapture();
}

void KHyperViewMoveable::OnMouseMove(POINT pt, WPARAM wParam)
{
    if (wParam & MK_LBUTTON && m_ptFrom.x != -1 && this == CContext::GetCapture())
    {
        POINT ptNew = { m_ptWindow.x + pt.x - m_ptFrom.x, m_ptWindow.y + pt.y - m_ptFrom.y};
        OnMove( ptNew);
        m_ptFrom = pt;

        OnSize( KWindowCollector::GetViewWidth(), KWindowCollector::GetViewHeight() -ANGERHEIGHT);
    }
    else
    {
        ReleaseCapture();
    }
}

CControl* KHyperViewMoveable::OnControlFromPoint(POINT pt)
{
    CControl *pControl = CControl::OnControlFromPoint(pt);
    if( pControl)
        return pControl;

    if( PtInRect( &m_rcClip, pt)) 
        return this;
    return 0;
}
