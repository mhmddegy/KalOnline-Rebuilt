
#ifndef _TSMARTPOINTER_H_
#define _TSMARTPOINTER_H_

/**
*	스마트 오브젝트 템플릿
*	
* \date 2008-09-03
* \developer oen 
*/
template <typename TYPE>
class TSmartObject
{
public:
    virtual ~TSmartObject ();

    /// 참조 증가 함수
    void incrementReferences ();
    /// 참조 감소 함수
    void decrementReferences ();
    /// 참조 카운트 출력
    int getReferences () const;

protected:
    TSmartObject ();

private:

    int m_iReferences;  //@ 참조 카운트
};

// 생성자
template <typename TYPE>
TSmartObject<TYPE>::TSmartObject ()
{
    m_iReferences = 0;
}

// 소멸자
template <typename TYPE>
TSmartObject<TYPE>::~TSmartObject ()
{

}

// 참조 증가
template <typename TYPE>
void TSmartObject<TYPE>::incrementReferences ()
{
    m_iReferences++;
}

// 참조 출력
template <typename TYPE>
int TSmartObject<TYPE>::getReferences () const
{
    return m_iReferences;
}

// 참조 감수
template <typename TYPE>
void TSmartObject<TYPE>::decrementReferences ()
{
    if (--m_iReferences == 0)
    {
        delete this;
    }
}

/**
 *	스마트(똑똑한) 포인터 템플릿
 *	
 * \date 2008-09-03
 * \developer oen 
 */
template <typename TYPE>
class TSmartPointer
{
public:
    /// 대입 생성자
    TSmartPointer (TYPE* pObject = 0);
    TSmartPointer (const TSmartPointer& rhPointer);
    ~TSmartPointer ();

    /// 안전성 검사
    bool empty();

    /// 접근자
    operator TYPE * () const;
    TYPE& operator * () const;
    TYPE* operator -> () const;

    /// 대입 연산자
    TSmartPointer& operator = (TYPE* pObject);
    TSmartPointer& operator = (const TSmartPointer& rhReference);

    /// 비교 연산자
    bool operator == (TYPE* pObject) const;
    bool operator != (TYPE* pObject) const;
    bool operator == (const TSmartPointer& rhReference) const;
    bool operator != (const TSmartPointer& rhReference) const;

protected:
private:

    TYPE* m_pObject;    //@ 공유 오브젝트
};

// 포인트 대입 생성자
template <typename TYPE>
TSmartPointer<TYPE>::TSmartPointer (TYPE* pObject)
{
    m_pObject = pObject;
    if (m_pObject)
    {
        m_pObject->incrementReferences();
    }
}

// 참조 대입 생성자
template <typename TYPE>
TSmartPointer<TYPE>::TSmartPointer (const TSmartPointer& rhPointer)
{
    m_pObject = rhPointer.m_pObject;
    if (m_pObject)
    {
        m_pObject->incrementReferences();
    }
}

// 파괴자
template <typename TYPE>
TSmartPointer<TYPE>::~TSmartPointer ()
{
    if (m_pObject)
    {
        m_pObject->decrementReferences();
    }
}

// 안전성 검사
template <typename TYPE>
bool TSmartPointer<TYPE>::empty ()
{
    if (m_pObject == NULL)
        return true;

    return false;
}

// * 형 변환 연산자
template <typename TYPE>
TSmartPointer<TYPE>::operator TYPE * () const
{
    return m_pObject;
}

// * 참조자
template <typename TYPE>
TYPE& TSmartPointer<TYPE>::operator * () const
{
    return *m_pObject;
}

// -> 포인트형 접근자
template <typename TYPE>
TYPE* TSmartPointer<TYPE>::operator-> () const
{
    return m_pObject;
}

// 타입 포인트 대입 연산자
template <typename TYPE>
TSmartPointer<TYPE>& TSmartPointer<TYPE>::operator = (TYPE* pObject)
{
    if (m_pObject != pObject)
    {
        if (pObject)
        {
            pObject->incrementReferences();
        }

        if (m_pObject)
        {
            m_pObject->decrementReferences();
        }

        m_pObject = pObject;
    }
    return *this;
}

// 포인트형 대입 생성자
template <typename TYPE>
TSmartPointer<TYPE>& TSmartPointer<TYPE>::operator = (const TSmartPointer& rhPointer)
{
    if (m_pObject != rhPointer.m_pObject)
    {
        if (rhPointer.m_pObject)
        {
            rhPointer.m_pObject->incrementReferences();
        }

        if (m_pObject)
        {
            m_pObject->decrementReferences();
        }

        m_pObject = rhPointer.m_pObject;
    }
    return *this;
}

// 동등 비교 연산자
template <typename TYPE>
bool TSmartPointer<TYPE>::operator == (TYPE* pObject) const
{
    return m_pObject == pObject;
}

// 반등 비교 연산자
template <typename TYPE>
bool TSmartPointer<TYPE>::operator != (TYPE* pObject) const
{
    return m_pObject != pObject;
}

// 포인터 참조형 동등 비교 연산자
template <typename TYPE>
bool TSmartPointer<TYPE>::operator == (const TSmartPointer& rhPointer) const
{
    return m_pObject == rhPointer.m_pObject;
}

// 포인터 참조형 반등 비교 연산자
template <typename TYPE>
bool TSmartPointer<TYPE>::operator != (const TSmartPointer& rhPointer) const
{
    return m_pObject != rhPointer.m_pObject;
}

#endif