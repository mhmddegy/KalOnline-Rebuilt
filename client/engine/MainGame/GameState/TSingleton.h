
#ifndef _TSINGLETON_H_
#define _TSINGLETON_H_

/**
 *	싱글톤 템플릿
 *	
 * \date 2007-04-02
 * \developer oen 
 */
template <typename TYPE> class TSingleton
{
    static TYPE* ms_Singleton;

public:
    TSingleton()
    {
        ASSERT(ms_Singleton == NULL && _T("이미 싱글톤이 존재합니다."));
        ms_Singleton = (TYPE*)((int)this + ((int)(TYPE*)1 - (int)(TSingleton <TYPE>*)(TYPE*)1));
    }

    ~TSingleton()
    {
        ASSERT(ms_Singleton == NULL && _T("싱글톤이 존재하지 않습니다."));
        ms_Singleton = 0;
    }

    static TYPE& GetSingleton() 
    {
        ASSERT(ms_Singleton == NULL && _T("싱글톤이 존재하지 않습니다."));
        return *(ms_Singleton); 
    }

    static TYPE* GetSingletonPtr() 
    {
        ASSERT(ms_Singleton == NULL && _T("싱글톤이 존재하지 않습니다."));
        return ms_Singleton;
    }
};

template <typename TYPE> TYPE* TSingleton <TYPE>::ms_Singleton = NULL;

#endif