#pragma once

#include "lisp.h"
#include "Editor.h"
#include "CControlEX.h"
#include "HyperView.h"



class XParser;

namespace HyperElement
{
	enum
	{
		COLOR_LINK				= RGB(0, 127, 255),
		COLOR_LINK_HIGHLIGHT	= RGB(0, 255, 255),
		COLOR_TEXT				= RGB(255, 255, 255),
	};
	class CElement;
	typedef std::vector<CElement *> ElementVector;
	typedef std::vector<int>		IntVector;

	enum ATTRIBUTE
	{ 
		A_NULL,
		A_BITMAP,
		A_BOLD,
		A_COLOR,
		A_COLORKEY,
		A_FONT,
		A_HEIGHT,
		A_LIMIT,
		A_MULTILINE,
		A_NUMBER,
		A_PARAMETER,
		A_PASSWORD,
		A_READONLY,
		A_SHADOW,
		A_TEXT,
		A_WIDTH,
        A_ALPHA,
		A_WRAP,
		A_TIP,
		A_DISABLED,
		A_NOSCROLL,
		A_NOFRAME,
		A_COUNTRY_TYPE,
		A_FILENAME,
        A_ENDPOS, // end pos
	};


	ATTRIBUTE FindAttribute(const char *pString);
	CElement *CreateElement(const char *pString, CHyperView *pView);
	COLORREF ToColor(lisp::var value);

	class CElement
	{
	public:
		CHyperView	*m_pView;
		std::string m_strTip;
		BOOL		m_bTipOwner;
		BOOL		m_bShow;

        CElement(CHyperView *pView) 
            :   m_pView(pView), 
                m_bTipOwner(FALSE), 
                m_bShow(TRUE)
                {}

		virtual ~CElement() {}
		virtual void Reset() {}
        BOOL	Load(XParser *pParser);
		BOOL	LoadAttribute(XParser *pParser, LPCSTR name);

		virtual BOOL IsContainer() { return FALSE; }
		virtual void Set(ATTRIBUTE nAttribute, lisp::var value) {}
		virtual void AddChild(CElement *pElement) {}
		virtual int	Layout() { return 0; }
		virtual POINT	UpdatePosition(HDC hdc, POINT pt, int nCellHeight) { return pt; }
		virtual POINT	OnPaint(HDC hdc, POINT pt, int nCellHeight) { return pt; }
		virtual BOOL	OnLButtonDown(POINT pt) { return FALSE; }


		virtual BOOL	PtInElement( POINT pt) { return FALSE;}
#if 1
		virtual BOOL	OnMouseMove(POINT pt);
		virtual void	OnMouseLeave();
#else
		virtual BOOL	OnMouseMove(POINT pt) { return FALSE; }
		virtual void	OnMouseLeave() {}
#endif


		virtual void	DoTab() {}
		virtual CElement *FindElement(LPCSTR szName) { return NULL; }
		virtual CElement *FindBackground() { return NULL;}
		virtual lisp::var GetParameter() { return lisp::nil; }
		virtual void	GetText(std::string *pstrText) { pstrText->clear(); }
		virtual void	GetText(LPSTR strText, int nMaxLen) { strText[0] = 0; }
		virtual void	SetText(LPCSTR szText) {}
		virtual BOOL IsLastOrder() { return FALSE;}
		virtual BOOL IsPosition() { return FALSE;}
		virtual void	KillFocus() {};

		static CElement *CreateObject(CHyperView *pView) { return new CElement(pView); }
		static DWORD SetAttribute(DWORD dwParam, lisp::var var);
	};

	class CContainer : public CElement {
	public:
		ElementVector	m_vChild;
		int	m_nFontHeight;
		int		m_nFontWeight;
		HFONT	m_hFont;

		CContainer(CHyperView* pView);
		virtual void Reset();

		virtual BOOL IsContainer() { return TRUE; }
		virtual void AddChild(CElement *pElement) { m_vChild.push_back(pElement); }
		virtual BOOL OnLButtonDown(POINT pt);
		virtual BOOL OnMouseMove(POINT pt);
		virtual void	Set(ATTRIBUTE nAttribute, lisp::var value);
		virtual CElement *FindElement(LPCSTR szName);
		virtual CElement *FindBackground();
	};

	class CFrame : public CContainer {
	public:
		int m_nOffset;
		int	m_nWrap;
		IntVector	m_vnLineHeight;

		CFrame(CHyperView *pView) : CContainer(pView) {}
		virtual void Reset();

		/**
		 *  자식들의 레이아웃을 계산한다?
         *  반드시 호출!
		 * \date 2008-04-11
		 * \return ?
		 */
		virtual int	Layout();
		virtual POINT	UpdatePosition(HDC hdc, POINT pt, int nCellHeight);
		virtual POINT	OnPaint(HDC hdc, POINT pt, int nCellHeight);
		virtual void	Set(ATTRIBUTE nAttribute, lisp::var value);

		static CElement *CreateObject(CHyperView *pView) { return new CFrame(pView); }
	};

	class CPage : public CContainer {
	public:

		CPage(CHyperView *pView) : CContainer(pView) {}

		virtual int	Layout();
		virtual POINT	UpdatePosition(HDC hdc, POINT pt, int nCellHeight);
		virtual POINT	OnPaint(HDC hdc, POINT pt, int nCellHeight);

		static CElement *CreateObject(CHyperView *pView) { return new CPage(pView); }
	};

	class CPosition : public CElement {
	public:
		POINT	m_ptPosition;
		std::string m_szName;

		CPosition(CHyperView *pView) : CElement(pView) {}
		virtual void Reset() { CElement::Reset(); m_ptPosition.x = m_ptPosition.y = 0x80000000; }

		virtual void Set(ATTRIBUTE nAttribute, lisp::var value);
		virtual POINT	UpdatePosition(HDC hdc, POINT pt, int nCellHeight);
		virtual POINT	OnPaint(HDC hdc, POINT pt, int nCellHeight);
		virtual BOOL IsPosition() { return TRUE;}

		CElement *FindElement(LPCSTR szName) {if( stricmp( szName, m_szName.c_str()) == 0) return this; return NULL;}

		static CElement *CreateObject(CHyperView *pView) { return new CPosition(pView); }
	};

	class COffset : public CElement {
	public:
		SIZE	m_sizeOffset;

		COffset(CHyperView *pView) : CElement(pView) {}
		virtual void Reset() { CElement::Reset(); m_sizeOffset.cx = m_sizeOffset.cy = 0x80000000; }

		virtual void Set(ATTRIBUTE nAttribute, lisp::var value);
		virtual int	Layout();
		virtual POINT	UpdatePosition(HDC hdc, POINT pt, int nCellHeight);
		virtual POINT	OnPaint(HDC hdc, POINT pt, int nCellHeight);

		static CElement *CreateObject(CHyperView *pView) { return new COffset(pView); }
	};

	class CDecoLine : public CElement {
	public:
		CDecoLine(CHyperView *pView) : CElement(pView) {}
		POINT m_ptBegin, m_ptEnd;

		virtual void Reset() { CElement::Reset(); m_ptBegin.x = 0x80000000; m_ptBegin.y = 0x80000000; m_ptEnd.x = 0x80000000; m_ptEnd.y = 0x80000000;}
		virtual void Set(ATTRIBUTE nAttribute, lisp::var value);
		virtual POINT	OnPaint(HDC hdc, POINT pt, int nCellHeight);

		static CElement *CreateObject(CHyperView *pView) { return new CDecoLine(pView); }
	};

	class CDotLine : public CElement {
	public:
		CDotLine(CHyperView *pView) : CElement(pView) {}
		POINT m_ptBegin, m_ptEnd;
		int m_nDraw, m_nEmpty;

		virtual void Reset() { CElement::Reset(); m_ptBegin.x = 0x80000000; m_ptBegin.y = 0x80000000; m_ptEnd.x = 0x80000000; m_ptEnd.y = 0x80000000; m_nDraw = 0x80000000; m_nEmpty = 0x80000000; }
		virtual void Set(ATTRIBUTE nAttribute, lisp::var value);
		virtual POINT	OnPaint(HDC hdc, POINT pt, int nCellHeight);
		virtual void	OnDraw( HDC hdc, CPoint ptStart, CPoint ptEnd, bool flag);

		static CElement *CreateObject(CHyperView *pView) { return new CDotLine(pView); }
	};

	class CWord : public CElement {
	public:
		std::string	m_strText;
		COLORREF	m_nColor;
		BOOL		m_bShadow;

		CWord(CHyperView *pView) : CElement(pView), m_bShadow( 0) {}
		virtual void Reset();

		virtual void Set(ATTRIBUTE nAttribute, lisp::var value);
		virtual int	Layout() { return m_pView->m_nFontHeight; }
		virtual POINT	UpdatePosition(HDC hdc, POINT pt, int nCellHeight);
		virtual POINT	OnPaint(HDC hdc, POINT pt, int nCellHeight);

		static CElement *CreateObject(CHyperView *pView) { return new CWord(pView); }
	};

	class CLabel: public CWord {
	public:
		std::string m_strName;
		int m_nWidth;
		RECT m_rc;
		BOOL m_bNoFrame;		

		enum {
			OFFSET = 2,
		};

		CLabel(CHyperView *pView) : CWord(pView), m_nWidth( 0), m_bNoFrame( 0) {}
		
		virtual BOOL	PtInElement( POINT pt);
		virtual void	SetText(LPCSTR szText) { m_strText = szText;}
		virtual void	GetText(std::string *pstrText){ *pstrText = m_strText;}
		virtual void	GetText(LPSTR strText, int nMaxLen);
		virtual void	Set(ATTRIBUTE nAttribute, lisp::var value);
		virtual CElement *FindElement(LPCSTR szName) {if( stricmp( szName, m_strName.c_str()) == 0)return this; return NULL;}
		virtual POINT	OnPaint(HDC hdc, POINT pt, int nCellHeight);
		virtual BOOL OnLButtonDown( POINT pt);
		POINT UpdatePosition(HDC hdc, POINT pt, int nCellHeight);
		virtual int Layout() { return m_pView->m_nFontHeight + 4;}
		static CElement *CreateObject(CHyperView *pView) { return new CLabel(pView); }
	};

	class CLine : public CWord {
	public:
		enum { BORDERX = 3, BORDERY = 3};
		CLine(CHyperView *pView) : CWord(pView) {}
		virtual POINT	UpdatePosition(HDC hdc, POINT pt, int nCellHeight);
		virtual POINT	OnPaint(HDC hdc, POINT pt, int nCellHeight);
		virtual	int		Layout() { return CWord::Layout() + BORDERY * 2;}

		static CElement *CreateObject(CHyperView *pView) { return new CLine(pView); }
	};

    // 현재 라인을 수정할 수 있도록 하는 클래스
    class CEditLine : public CLine {
    public:
        typedef struct _EditLineMgr
        {
            POINT m_pointPaintFocus;
            POINT m_pointUpdataFocus;
        }EditLineMgr;

        static EditLineMgr g_editmgr;

        // 바뀌게 될 문자열
        std::string	m_strTextChanged;

        std::string m_strName;
        std::string m_strFormat;
        POINT m_pointEndPos;

        enum { BORDERX = 3, BORDERY = 3};
        CEditLine(CHyperView *pView) : CLine(pView) { m_pointEndPos.x = 0; } 
        virtual void Set(ATTRIBUTE nAttribute, lisp::var value);
        virtual void	GetText(LPSTR strText, int nMaxLen);
        virtual void	SetText(LPCSTR szText);
        virtual POINT	OnPaint(HDC hdc, POINT pt, int nCellHeight); 
        virtual POINT	UpdatePosition(HDC hdc, POINT pt, int nCellHeight);

        virtual CElement *FindElement(LPCSTR szName);
        static CElement *CreateObject(CHyperView *pView) { return new CEditLine(pView); }
    };

	class CEdit : public CElement {
	public:
		CEditor	m_editor;
		std::string m_strText;
		std::string m_strName;
		int m_nStyle;
		int	m_nWidth;
		int	m_nLimit;
		int	m_nHeight;
		COLORREF	m_nColor;
		HPEN	m_hPen;
		BOOL m_bNoFrame;


		CEdit(CHyperView *pView);
		virtual void Reset();

		virtual void Set(ATTRIBUTE nAttribute, lisp::var value);
		virtual int	Layout();
		virtual POINT	UpdatePosition(HDC hdc, POINT pt, int nCellHeight);
		virtual POINT	OnPaint(HDC hdc, POINT pt, int nCellHeight);
		virtual void	DoTab() { m_editor.SetFocus(); } 
		virtual void	GetText(std::string *pstrText);
		virtual void	GetText(LPSTR strText, int nMaxLen);
		virtual void	SetText(LPCSTR szText);
		virtual CElement *FindElement(LPCSTR szName);

		static CElement *CreateObject(CHyperView *pView) { return new CEdit(pView); }
	};

	class CLink : public CWord {
	public:
		std::string m_strName;
		lisp::var   m_varParameter;
		BOOL	m_bHighLight;
		POINT	m_ptStart;
		POINT	m_ptEnd;
		int		m_nCellHeight;

		CLink(CHyperView *pView) : CWord(pView) {}
		virtual void Reset();

		virtual void Set(ATTRIBUTE nAttribute, lisp::var value);
		virtual int		Layout() { return CWord::Layout() + 2; }
		virtual POINT	UpdatePosition(HDC hdc, POINT pt, int nCellHeight);
		virtual POINT	OnPaint(HDC hdc, POINT pt, int nCellHeight);
		virtual BOOL	OnLButtonDown(POINT pt);
		virtual BOOL	OnMouseMove(POINT pt);
		virtual void	OnMouseLeave();
		virtual CElement *FindElement(LPCSTR szName);
		virtual lisp::var GetParameter() { return m_varParameter; }

		static CElement *CreateObject(CHyperView *pView) { return new CLink(pView); }
	};

	class CBitmap : public CElement {
	public:
		SIZE	m_size;
		HBITMAP	m_hBitmap;
		std::string	m_strBitmap;
		UINT		m_nColorKey;


#ifdef GAME
		int		m_nDesireWidth;
#endif
		
		CBitmap(CHyperView	*pView) : CElement(pView) { m_hBitmap = 0; }
		void	Reset();

		virtual void Set(ATTRIBUTE nAttribute, lisp::var value);
		virtual int	Layout();
		virtual POINT	UpdatePosition(HDC hdc, POINT pt, int nCellHeight);
		virtual POINT	OnPaint(HDC hdc, POINT pt, int nCellHeight);

		static CElement *CreateObject(CHyperView *pView) { return new CBitmap(pView); }
	};

	class CButton : public CBitmap {
	public:
		lisp::var	m_varParameter;
		POINT	m_pt;
		HBITMAP	m_hBitmap;
		std::string m_strName;
		std::string m_strText;
		COLORREF m_nColor;
		int	m_nDelta;
		BOOL	m_bHighLight;
		BOOL	m_bDisabled;

		
		CButton(CHyperView	*pView) : CBitmap(pView) 
        {
        }

		virtual void	Reset();

		virtual void Set(ATTRIBUTE nAttribute, lisp::var value);
		virtual int	Layout() { return CBitmap::Layout() + 1; }


		/**
		 *  처음 위치를 계산한다.!!!
		 * \date 2008-04-11
		 * \param hdc dc
		 * \param pt 위치
		 * \param nCellHeight ?
		 * \return 
		 */
		virtual POINT	UpdatePosition(HDC hdc, POINT pt, int nCellHeight);
		virtual POINT	OnPaint(HDC hdc, POINT pt, int nCellHeight);
		virtual BOOL	OnLButtonDown(POINT pt);
		virtual	BOOL	PtInElement( POINT pt);
		virtual BOOL	OnMouseMove(POINT pt);
		virtual void	OnMouseLeave();
		virtual void	SetText(LPCSTR szText) { m_strText = szText;}

		virtual CElement *FindElement(LPCSTR szName);
		virtual lisp::var GetParameter() { return m_varParameter; }

		static CElement *CreateObject(CHyperView *pView) { return new CButton(pView); }
	};

	class CCheckButton : public CElement
	{
	public:
		std::string m_strName;
		BOOL	m_bCheck;
		int		m_nDelta;
		POINT	m_pt;

		enum { WIDTH = 12, HEIGHT = 12,};

		CCheckButton( CHyperView* pView ) : CElement( pView ), m_bCheck( FALSE ), m_nDelta( 0 )
		{
			m_pt.x = 0;
			m_pt.y = 0;
		}

		virtual int		Layout()	{ return HEIGHT;}
		virtual POINT	UpdatePosition( HDC hdc, POINT pt, int nCellHeight);
		virtual POINT	OnPaint( HDC hdc, POINT pt, int nCellHeight);
		virtual BOOL	OnLButtonDown( POINT pt);
		virtual void Set(ATTRIBUTE nAttribute, lisp::var value);
		CElement *FindElement(LPCSTR szName) {if( stricmp( szName, m_strName.c_str()) == 0) return this; return NULL;}

		static CElement *CreateObject( CHyperView *pView) { return new CCheckButton( pView);}

	};

	class CBackground : public CFrame {
	public:
		CBackground(CHyperView *pView) : CFrame(pView) {}

		virtual POINT	UpdatePosition(HDC hdc, POINT pt, int nCellHeight)  {
			int scroll = m_pView->m_nScroll;
			m_pView->m_nScroll = 0;
			CFrame::UpdatePosition(hdc, pt, nCellHeight); 
			m_pView->m_nScroll = scroll;
			return pt; 
		}

        /**
         *  캡션명을 변경한다.
         * \param originalCaption_ 오리지널 캡션명
         * \param chanedCaption_ 변경할 캡션명
         */
        void    setCaption(LPCSTR originalCaption_, LPCSTR chanedCaption_)
        {
            CElement* element = NULL;
            while (1)
            {
                element = FindElement(originalCaption_);
                if (element)
                    element->SetText(chanedCaption_);
                else break;
            }
        }

		virtual POINT	OnPaint(HDC hdc, POINT pt, int nCellHeight);
		static CElement *CreateObject(CHyperView *pView) { return new CBackground(pView); }

		CElement* FindBackground() { return this;}
	};

	/**
     *  후 처리 요소 클래스
     *
	 *	순차적으로 적재되어 있는 요소 ( CElement ) 들 중에 IsLastOrder 이 FALSE 가 되는 놈들을 우선적으로 처리하고
     *  그 다음 으로 처리 되는 순서를 가진다.
	 *	최 상위로 처리하기 위함이 아닌 가 싶다.
     *
	 * \date 2008-10-31
	 * \developer oen 
	 */
	class CLastOrderElement : public CBitmap {
	public:
		CLastOrderElement(CHyperView *pView) : CBitmap(pView) {}

		BOOL IsLastOrder() { return TRUE;}
		POINT m_ptForLastOrder;
		int m_nCellHeightForLastOrder;
	};

	class CSeparator : public CElement {
	public:
		enum { HEIGHT = 5,};
		
		CSeparator(CHyperView *pView) : CElement( pView) {}

		virtual int Layout() { return HEIGHT;}
		virtual POINT UpdatePosition( HDC hdc, POINT pt, int nCellHeight);
		virtual POINT OnPaint( HDC hdc, POINT pt, int nCellHeight);
		static CElement* CreateObject( CHyperView* pView) { return new CSeparator( pView);}
	};

	class CList : public CElement
	{
	public:
		enum { BORDER = 3};

		CControlEx::CListBox m_listbox;
		CList(CHyperView *pView):CElement(pView)
        { 
            m_bDisabled = 0; m_listbox.m_bNoScroll = 0; m_listbox.m_bNoFrame = 0;
        }

		virtual void Reset()
		{ 
			// m_editor.CEditor::Destroy()
			m_listbox.CListBox::Destroy();
			CElement::Reset();
		}
		virtual int	Layout();
		virtual POINT UpdatePosition( HDC hdc, POINT pt, int nCellHeight);
		virtual POINT OnPaint( HDC hdc, POINT pt, int nCellHeight);
		virtual void Set(ATTRIBUTE nAttribute, lisp::var value);
		CElement* FindElement(LPCSTR szName) {
			if (strcmp(szName, m_strName.c_str()) == 0)
				return this;
			return 0;
		}

		static CElement *CreateObject(CHyperView *pView) { return new CList(pView); }

		int GetCurSel() { return m_listbox.GetCurSel();}
		void SetCurSel( int sel) { m_listbox.SetCurSel( sel);}

        void AddString( LPCTSTR pStr, int nColor, bool bMark = false );
		void AllClear();
		void OnVScroll(WPARAM wParam);
		int GetSize();




		// void OnSelChange();
		// void SetInter( int* pInter) { m_listbox.m_pInter = inter;}
		int m_nWidth;
		int m_nHeight;
		POINT	m_pt;
		std::string m_strName;
		BOOL m_bDisabled;

	};


	class CProgressBar : public CElement
	{
	public:
		CControlEx::CProgress m_bar;
		std::string m_strName;
		int m_nWidth;

		CProgressBar(CHyperView *pView):CElement( pView), m_nWidth( 0){}

		virtual void Reset()
		{ 
			m_bar.Destroy();
			CElement::Reset();
		}

		virtual int	Layout();
		virtual POINT UpdatePosition( HDC hdc, POINT pt, int nCellHeight);
		virtual POINT OnPaint( HDC hdc, POINT pt, int nCellHeight);
		virtual void Set(ATTRIBUTE nAttribute, lisp::var value);
		// virtual BOOL OnLButtonDown(POINT pt);

		CElement* FindElement(LPCSTR szName) { if (strcmp(szName, m_strName.c_str()) == 0) return this; return 0;}

		static CElement *CreateObject(CHyperView *pView) { return new CProgressBar(pView); }
	};

	/**
	 *	콤보 박스
     *  후 처리 요소 로써 가장 나중에 처리된다.
	 *	
	 * \date 2008-10-31
	 * \developer oen 
	 */
	class CComboBox: public CLastOrderElement {
	public:

        enum { INVALID_POS = -1};

		CComboBox(CHyperView *pView) : CLastOrderElement(pView), m_nPos( INVALID_POS){}

		virtual POINT	UpdatePosition(HDC hdc, POINT pt, int nCellHeight);
		virtual POINT	OnPaint(HDC hdc, POINT pt, int nCellHeight);

		virtual void Reset();
		virtual void Set(ATTRIBUTE nAttribute, lisp::var value);
		virtual BOOL OnLButtonDown(POINT pt);
		virtual void KillFocus();

		static CElement *CreateObject(CHyperView *pView) { return new CComboBox(pView); }

		std::vector< std::string> m_vList;  //@ 콤보 박스의 문자열들!!!

		int m_nPos;             //@ 콤보 박스의 문자열 수
		POINT	m_pt;           //@ 콤보 박스 위치


	};

	class CFileChk : public CElement {
	public:
		CFileChk(CHyperView *pView) : CElement(pView) {
			m_nCountryType = -1;
			m_strFilename = "";
		}

		static CElement *CreateObject(CHyperView *pView) { return new CFileChk(pView); }
		virtual void Set(ATTRIBUTE nAttribute, lisp::var value);
		virtual CElement *FindElement(LPCSTR szName);

		std::string m_strName;
		std::string m_strFilename;
		int m_nCountryType;
	};

}