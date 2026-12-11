#ifndef __KINTERFACE03_H__INCLUDED_
#define __KINTERFACE03_H__INCLUDED_

#pragma once

#include "Utility.h"
#include "HyperView.h"
#include "kgamesys.h"
#include "kgamesysex.h"

#include "lisp.h"
#include "Editor.h"
#include "CControlEX.h"
#include "KControl.h"
#include "HyperElement.h"
#include "Control.h"
#include <map>

class CControl;

#define SAFE_LISTSEL( name, index)		\
	HyperElement::CList* name = (HyperElement::CList*) FindElement( #name); \
	if( name)							\
	name->SetCurSel( index)

#define SAFE_LISTGET( name, index)		\
	HyperElement::CList* name = (HyperElement::CList*) FindElement( #name); \
	if( name && ( name->GetCurSel() != -1) )								\
	index = name->GetCurSel()

#define MAX_MEMBER 20
///////////////////////////////////////////////////////////////////////////////

//////////////////////////////////////////////////////////////////////////////////////////////////
// 
// Section : Scenario 3-1  Destructing Key Points
// 
// Author: seahaha, blueyalu
//
// System:  #define DEF_SCENARIO3_1_SEA_20060901	
//			#define DEF_SCENARIO3_BLUEYALU_20060901	
//			#define DEF_SCENARIO3	(DEF_SCENARIO3_BLUEYALU_20060901 | DEF_SCENARIO3_1_SEA_20060901)
//
// Desc: Game event system files for Scenario 3-1
//          
//////////////////////////////////////////////////////////////////////////////////////////////////

//////////////////////////////////////////////////////////////////////////
// 시나리오 3 거점 파괴 인터페이스 파일	 Scenario_Position_Destruction
// #define DEF_SCENARIO3_1_SEA_20060901							// 시나리오 3 거점 파괴 추가 scenario position destruction
//
//////////////////////////////////////////////////////////////////////////


/////////////////////////////////////////////////////////////////////////////////
///		class View_Scenario3_Confirm : 확정부 확인 뷰
///		writen by yalu
///
/////////////////////////////////////////////////////////////////////////////////




//////////////////////////////////////////////////////////////////////////////////////////////////
// 
// Section : Scenario 3-2  Protect Lord
// 
// Author: seahaha, blueyalu
//
// System: 
//
// Desc: Game event system files for Scenario 3-2
//          
//////////////////////////////////////////////////////////////////////////////////////////////////


/**
* 드래그 인 드롭 할 수 있는 HyperView!!
* 드래그를 하려면 이 클래스를 상속 받도록 하라.
*
* \date 2008-03-11
* \write 
* \author oen
* \bug 
*/
class KHyperViewMoveable
    : public KHyperView
{
public:

    void OnLButtonDown(POINT pt, WPARAM wParam);
    void OnMouseMove(POINT pt, WPARAM wParam);
    CControl* OnControlFromPoint(POINT pt);

protected:
private:
};




#endif //__KINTERFACE03_H__INCLUDED_