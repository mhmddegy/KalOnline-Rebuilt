
#include "predeclare.h"

#ifndef _CXSCREENMODESETTING_H_
#define _CXSCREENMODESETTING_H_

/**
* 스크린 모드 설정 클래스
*
* \par requirements
* win98 or later\n
* win2k or later\n
* 
* \date 2008-02-22
* \write
* \author oen
* \bug 
*/
class CXScreenModeSetting
{
public:
    CXScreenModeSetting();
    ~CXScreenModeSetting();

    enum SCREENMODE_PARAM
    {
        HEIGHT,
        WIDTH,
        HERZ,
        PIXEL,
    };

    struct SCREEN_INFO
    {
        SCREEN_INFO()
        {
            m_height = 0;
            m_width = 0;
            m_herz = 0;
            m_pixel = 0;
        }

        BOOL_ operator ==(DEVMODE* dev_)
        {
            if (dev_->dmPelsHeight == m_height &&
                dev_->dmPelsWidth  == m_width &&
                dev_->dmBitsPerPel == m_pixel &&
                dev_->dmDisplayFrequency == m_herz
                )
            {
                return TRUE_;
            }

            return FALSE_;
        }

        SIZE_T_ m_height;
        SIZE_T_ m_width;
        SIZE_T_ m_pixel;
        SIZE_T_ m_herz;        
    };

    //! 스크린모드 생성 : 현재 모드를 미리 얻어오며 여러가지 초기화 실시
    BOOL_ createScreenMode();
    //! 스크린모드 삭제
    VOID_ deleteScreenMode();

    //! 스크린 모드 변경 : 0일시에는 기본 디폴트 값을 사용한다.
    BOOL_ changeMode(SIZE_T_ width_ = 0, SIZE_T_ height_ = 0, SIZE_T_ pixel_ = 0, SIZE_T_ hz_ = 0, DWORD_ flags_ = CDS_FULLSCREEN);
    //! 초기 상태로 롤백 시킨다.
    BOOL_ changeDefaultMode();

    //! 현재 스크린 모드의 상태값을 얻어온다.
    SIZE_T_ getCurrentMode(SCREENMODE_PARAM param_);
    //! 디폴트 스크린 모드의 상태값을 얻어온다.
    SIZE_T_ getDefaultMode(SCREENMODE_PARAM param_);

    //! 현재 표시할 수 있는 모드 출력
    SCREEN_INFO getEnumScreenMode(SIZE_T_ outEnum_);
    //! 현재 표시할 수 있는 모드 갯수 출력
    SIZE_T_ getSizeEnumScreenMode();

protected:

    //! 초기화
    VOID_ _init();

    //! 모든 모드를 설정
    BOOL_ _setEnumScreenMode();

    //! 현재 모든 모드중에 해당 상태를 가진 모드를 찾는다.
    SIZE_T_ _searchEnumDev(SCREEN_INFO* screenInfo_);

    //! 파람을 변환
    SIZE_T_ _convertParam(SCREENMODE_PARAM param_, DEVMODE* dev_);

private:

    DEVMODE m_defaultDev;   //!< 디폴트 데브모드
    DEVMODE m_nowDev;       //!< 현재 데브모드

    DEVMODE* m_enumDev;     //!< 표시할 수 있는 모든 데브모드
    SIZE_T_ m_sizeEnumDev;  //!< 표시할 수 있는 모든 데브모드 갯수
};

#endif