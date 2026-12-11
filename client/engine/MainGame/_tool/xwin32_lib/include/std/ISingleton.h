
#ifndef __CSINGLETON_H__
#define __CSINGLETON_H__

template <typename T> class ISingleton
{
    static T* ms_Singleton;

public:
    // 생성자
    ISingleton()
    {        
        assert(!ms_Singleton);
        //int offset = ((int)(T*)1 - (int)(ISingleton <T>*)(T*)1);
        ms_Singleton = (T*)((int)this + ((int)(T*)1 - (int)(ISingleton <T>*)(T*)1));
        //ms_Singleton = static_cast<T*>(this);
    }

    // 소멸자
    ~ISingleton()
    {
        assert(ms_Singleton);
        ms_Singleton = 0;
    }

    //! 인터페이스 함수
    static T& getSingleton() 
    { 
        assert(ms_Singleton); 
        return *(ms_Singleton); 
    }

    static T* getSingletonPtr() 
    { 
        return ms_Singleton; 
    }
};

// 클래스내 정적 변수 선언
template <typename T> T* ISingleton <T>::ms_Singleton = 0;

#endif