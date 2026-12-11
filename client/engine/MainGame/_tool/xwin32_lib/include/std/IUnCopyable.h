
#ifndef __IUNCOPYABLE_HEADER__
#define __IUNCOPYABLE_HEADER__

/*
******************************************************************
*
*  클  래  스  명 : IUnCopyable
*  기 본 처 리 자 : (생성자)		public
*					(소멸자) 		public
*					(대입연산자) 	private
*					(복사생성자) 	private
* 
*  설          명 : 복사를 방지 하기 위한 기초 클래스
*					사용시에 반드시 private 상속으로 사용한다.
*					private의 상속의 개념을 알도록
* 
******************************************************************
*/

class IUnCopyable
{
public:
	IUnCopyable() {}
	~IUnCopyable() {}

protected:
private:
	IUnCopyable(const IUnCopyable&);
	IUnCopyable& operator=(const IUnCopyable&);
};

#endif