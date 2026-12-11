
#ifndef _TSINGLETON_H_
#define _TSINGLETON_H_

/**
 *	싱글톤 템플릿
 *	
 * \date 2008-09-02
 * \developer oen 
 */
template <typename T> class TSingleton
{
    static T* ms_Singleton;

public:
    // 생성자
    TSingleton()
    {
        //ASSERT_EX(ms_Singleton != NULL, _T("이미 싱글톤이 존재합니다."));
        //int offset = ((int)(T*)1 - (int)(ISingleton <T>*)(T*)1);
        ms_Singleton = (T*)((int)this + ((int)(T*)1 - (int)(TSingleton <T>*)(T*)1));
        //ms_Singleton = static_cast<T*>(this);
    }

    // 소멸자
    ~TSingleton()
    {
        //ASSERT_EX(ms_Singleton == NULL, _T("싱글톤이 존재하지 않습니다."));
        ms_Singleton = 0;
    }

    //! 인터페이스 함수
    static T& GetSingleton() 
    { 
        //ASSERT_EX(ms_Singleton == NULL, _T("싱글톤이 존재하지 않습니다."));
        return *(ms_Singleton); 
    }

    static T* GetSingletonPtr() 
    { 
        //ASSERT_EX(ms_Singleton == NULL, _T("싱글톤이 존재하지 않습니다."));
        return ms_Singleton;
    }
};

// 클래스내 정적 변수 선언
template <typename T> T* TSingleton <T>::ms_Singleton = NULL;

#endif