// Lisp.cpp: implementation of the Lisp class.
//
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "Lisp.h"

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////
using namespace lisp;

lisp::_null lisp::s_nil;
lisp::var lisp::nil;

lisp::_error lisp::s_error;	
lisp::var const lisp::error(&s_error);

int	lisp::_string::GetInteger() const
{
	return strtol(m_pString, 0, 0);
}

float	lisp::_string::GetFloat() const
{
	return (float) atof(m_pString);
}

unsigned	lisp::_string::GetUnsigned() const
{
	return strtoul(m_pString, 0, 0);
}

_object* lisp::_string::copy() const 
{ 
	char *p = (char *) malloc(sizeof(_string) + strlen(m_pString) + 1);
	return new (p) _string(strcpy(p + sizeof(_string), m_pString)); 
}

#ifdef _DEBUG
std::string lisp::_string::print(int level) const
{
	return std::string("\"") + m_pString + '"';
}

std::string lisp::_integer::print(int level) const
{
	char buf[20];
	sprintf(buf, "%d", m_nValue);
	return buf;
}

std::string lisp::_float::print(int level) const
{
	char buf[20];
	sprintf(buf, "%.2f", m_fValue);
	return buf;
}
#endif

int	lisp::_cons::length() const
{
	int len = 0;
	var v = m_cdr;
	for ( ; ; ) {
		++len;
		if (!v.consp()) {
			return len;
		}
		v = v.cdr();
	}
}

#ifdef _DEBUG
std::string	lisp::_cons::print(int level) const
{
	if (level >= 6)
		return "(...)";
	if (m_cdr.null())
		return '('+m_car.print(level+1)+')';
	if (m_cdr.consp()) 
		return '(' + m_car.print(level+5) + ' ' + (m_cdr.print(level+1).c_str() + 1);
	return '(' + m_car.print(level+5) + " . " + m_cdr.print(level+1) + ')';
}

std::string lisp::_null::print(int level) const
{
	return "()";
}

std::string lisp::_error::print(int level) const
{
	return "#error";
}
#endif

lisp::var lisp::var::get(LPCSTR name)
{
	var parent = *this;
	for ( ; !parent.null() ; ) {
		var child = parent.pop();
		if (strcmp(name, child.car()) == 0)
			return child;
	}
	return nil;
}

lisp::var lisp::var::get(int pos)
{
	var v = *this;
	for ( ; --pos >= 0; ) {
		v = v.cdr();
	}
	return v.car();
}

lisp::var lisp::var::get(LPCSTR name, int pos)
{
	var parent = *this;
	for ( ; !parent.null() ; ) {
		var child = parent.pop();
		if (strcmp(name, child.car()) == 0 && --pos < 0)
			return child;
	}
	return nil;
}

lisp::var lisp::var::nthcdr(int pos)
{
	var v = *this;
	for ( ; --pos >= 0; ) {
		v = v.cdr();
	}
	return v;
}

lisp::_object*	lisp::_cons::copy() const
{
	DWORD *vptr = *(DWORD **) this;
	const _cons *parent = this;

	_object *root;
	_object **ppObject = &root;
	for ( ; ; ) {
		const _object *child = parent->m_cdr.m_pObject;
		_cons *cons = new _cons(parent->m_car.m_pObject->copy(), 0);
		*ppObject = cons; 
		ppObject = &cons->m_cdr.m_pObject;
		if (*(DWORD **)child != vptr) { // if (!child->consp())
			*ppObject = child->copy();
			break;
		}
		parent = (const _cons *) child;
	}
	return root;
}

void lisp::_cons::destroy()
{
	DWORD *vptr = *(DWORD **) this;
	_cons *parent = this;
	for ( ; ; ) {
		_object *child = parent->m_cdr.m_pObject;
		parent->m_car.m_pObject->destroy();
		delete parent;
		if (*(DWORD **)child != vptr) { // if (!child->consp())
			child->destroy();
			break;
		}
		parent = (_cons *) child;
	}
}

lisp::var& __stdcall lisp::find_nil(var& v, int nDepth)
{
	var *p = &v;
	var *prev = p;
	for ( ; ; ) {
		if (!p->consp()) {
			if (nDepth == 0)
				return *p;
			nDepth--;
			p = &prev->car();
			prev = p;
		}
		else {
			prev = p;
			p = &p->cdr();
		}
	}
}

/**
 *  한쪽 리스트만 뒤집는 함수
 * \date 2008-04-23
 * \author oen
 * \param v 뒤집을 바
 * \return 뒤집힌 바
 */
var	lisp::nreverse(var v)
{
	_object *pInput = v.m_pObject;

	if (!pInput->consp())
		return pInput;

	_object *pOutput = 0;

	for ( ; ; ) 
    {
        // 현재 포커스를 임시 포커스로 백업
		_cons *pObject = (_cons *) pInput;
        // 현재 포커스를 뒤로 변경
		pInput = pObject->m_cdr.m_pObject;

        // 임시 포커스의 뒤에 이전 포커스를 입력
		pObject->m_cdr.m_pObject = pOutput;
		pOutput = pObject;

        // 현재 포커스가 컨스(앞뒤를 가지는 타입)이 아니면 끝낸다.
		if (!pInput->consp())
			break;
	}

    // 뒤집은 리스트를 가장 처음 요소의 뒷부분에 삽입
	((_cons *) v.m_pObject)->m_cdr.m_pObject = pInput;

	return pOutput;		
}