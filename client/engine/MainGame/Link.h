// Link.h: interface for the CLink class.
//
//////////////////////////////////////////////////////////////////////


#pragma once
#include <stddef.h>
#include <iterator>

//template <typename TYPE> TYPE *XConstruct();
//template <typename TYPE> void XDestruct(TYPE *ptr);

class CLink  
{
public:
	CLink	*m_pNext;
	CLink	*m_pPrev;

	void	Initialize() 
	{ 
		m_pPrev = m_pNext = this; 
	}
	void	Insert(CLink *pLink) 
	{ 
		m_pPrev = pLink->m_pPrev;
		m_pNext = pLink;
		pLink->m_pPrev->m_pNext = this;
		pLink->m_pPrev = this;
	}
	void	Append(CLink *pLink)
	{
		m_pNext = pLink->m_pNext; 
		m_pPrev = pLink; 
		pLink->m_pNext->m_pPrev = this; 
		pLink->m_pNext = this; 
	}

	void	Remove() 
	{ 
		m_pNext->m_pPrev = m_pPrev; 
		m_pPrev->m_pNext = m_pNext; 
	}

	void	PushFront(CLink *pParent)
	{
		Append(pParent);
	}

	void	PushBack(CLink *pParent)
	{
		Insert(pParent);
	}

	void	MoveTo(CLink	*pTo)
	{
		if (m_pNext != this) {
			pTo->m_pPrev->m_pNext = m_pNext;
			m_pNext->m_pPrev = pTo->m_pPrev;
			pTo->m_pPrev = m_pPrev;
			m_pPrev->m_pNext = pTo;
			m_pPrev = m_pNext = this; 
		}
	}

	BOOL	Empty()
	{
		return (this == m_pNext);
	}
};

#define LINK_POINTER(link, type, member) ((type *) ((char *)link - (size_t)&((type *)0)->member) )

template <typename TYPE, size_t offset = 0> class linked_list
{
public:
	typedef	TYPE	&reference;
	typedef	TYPE	*pointer;
	typedef	TYPE	value_type;
protected:
	CLink	m_list;
	long	m_nSize;

public:
	class iterator  : public std::iterator<std::bidirectional_iterator_tag, TYPE>
	{	// iterator for mutable list
	public:

		iterator() {}
		iterator(TYPE ptr) 
		{
			m_ptr = ptr;
		}

		explicit iterator(CLink *pLink)
		{
			m_ptr = (TYPE) ((char *) pLink - offset)	;
		}

		CLink* ToLinkPtr() const
		{
			return (CLink *)((char *) m_ptr + offset);
		}
		
		reference operator*() 
		{	// return designated value
			return m_ptr;
		}

		//pointer operator->() const
		//{	// return pointer to class object
		//	return (&**this);
		//}

		iterator& operator++()
		{	// preincrement
			m_ptr = iterator(ToLinkPtr()->m_pNext).m_ptr;
			return (*this);
		}

		iterator operator++(int)
		{	// postincrement
			iterator _Tmp = *this;
			++*this;
			return (_Tmp);
		}

		iterator& operator--()
		{	// predecrement
			m_ptr = iterator(ToLinkPtr()->m_pPrev).m_ptr;
			return (*this);
		}

		iterator operator--(int)
		{	// postdecrement
			iterator _Tmp = *this;
			--*this;
			return (_Tmp);
		}
		
		bool operator==(const iterator& _Right) const
		{	// test for iterator equality
			return (m_ptr == _Right.m_ptr);
		}

		bool operator!=(const iterator& _Right) const
		{	// test for iterator inequality
			return (!(*this == _Right));
		}

	protected:
		TYPE	m_ptr;
	};
	typedef iterator reverse_iterator;

	linked_list() 
	{
		m_list.Initialize();
		m_nSize = 0;
	}

	void	push_front(TYPE element)
	{
		iterator(element).ToLinkPtr()->Append(&m_list);
		m_nSize++;
	}		

	void	push_back(TYPE element)
	{
		iterator(element).ToLinkPtr()->Insert(&m_list);
		m_nSize++;
	}

	TYPE	front()
	{
		return *iterator(m_list.m_pNext);
	}

	TYPE	back()
	{
		return *iterator(m_list.m_pPrev);
	}

	void	pop_front()
	{
		m_list.m_pNext->Remove();
		m_nSize--;
	}

	void	pop_back()
	{
		m_list.m_pPrev->Remove();
		m_nSize--;
	}

	bool	empty()
	{
		return m_nSize == 0;
	}

	iterator begin()
	{
		return iterator(m_list.m_pNext);
	}

	iterator end()
	{
		return iterator(&m_list);
	}

	reverse_iterator rbegin()
	{	// return iterator for beginning of reversed mutable sequence
		return (reverse_iterator(m_list.m_pPrev));
	}

	reverse_iterator rend()
	{	// return iterator for end of reversed mutable sequence
		return end();
	}

	iterator insert(iterator where, TYPE element)
	{
		iterator(element).ToLinkPtr()->Insert(where.ToLinkPtr());
		m_nSize++;
		return iterator(element);
	}

	iterator erase(iterator where)
	{
		(where++).ToLinkPtr()->Remove();
		m_nSize--;
		return where;
	}
		
	void	clear()
	{
		m_nSize = 0;
		m_list.Initialize();
	}

	size_t	size()
	{
		return m_nSize;
	}

};

class CPointerLink : public CLink
{
public:
	void	*m_ptr;
};

typedef	linked_list<CPointerLink *> POINTER_LINK;

template <typename TYPE> class pointer_list
{
public:
	typedef	TYPE	&reference;
	typedef	TYPE	*pointer;
	typedef	TYPE	value_type;
protected:
	POINTER_LINK	m_linklist;

public:
	class iterator : public std::iterator<std::bidirectional_iterator_tag, TYPE>
	{	// iterator for mutable list
	public:

		iterator() {}
		explicit iterator(POINTER_LINK::iterator it) 
		{
			m_it = it;
		}

		reference operator*() 
		{	// return designated value
			return (reference) (*m_it)->m_ptr;
		}

		//pointer operator->() const
		//{	// return pointer to class object
		//	return (&**this);
		//}

		iterator& operator++()
		{	// preincrement
			++m_it;
			return (*this);
		}

		iterator operator++(int)
		{	// postincrement
			iterator _Tmp = *this;
			++*this;
			return (_Tmp);
		}

		iterator& operator--()
		{	// predecrement
			++m_it;
			return (*this);
		}

		iterator operator--(int)
		{	// postdecrement
			iterator _Tmp = *this;
			--*this;
			return (_Tmp);
		}
		
		bool operator==(const iterator& _Right) const
		{	// test for iterator equality
			return (m_it == _Right.m_it);
		}

		bool operator!=(const iterator& _Right) const
		{	// test for iterator inequality
			return (!(*this == _Right));
		}

	protected:
		POINTER_LINK::iterator m_it;
	};

	~pointer_list()
	{
		clear();
	}

	void	push_front(TYPE element)
	{
		CPointerLink *ptr = XConstruct<CPointerLink>();
		ptr->m_ptr = element;
		m_linklist.push_front(ptr);
	}		

	void	push_back(TYPE element)
	{
		CPointerLink *ptr = XConstruct<CPointerLink>();
		ptr->m_ptr = element;
		m_linklist.push_back(ptr);
	}

	TYPE	front()
	{
		return (TYPE) m_linklist.front()->m_ptr;
	}

	TYPE	back()
	{
		return (TYPE) m_linklist.back()->m_ptr;
	}

	void	pop_front()
	{
		CPointerLink *ptr = m_linklist.front();
		m_linklist.pop_front();
		XDestruct(ptr);
	}

	void	pop_back()
	{
		CPointerLink *ptr = m_linklist.back();
		m_linklist.pop_back();
		XDestruct(ptr);
	}

	bool	empty()
	{
		return m_linklist.empty();
	}

	iterator begin()
	{
		return iterator(m_linklist.begin());
	}

	iterator end()
	{
		return iterator(m_linklist.end());
	}

	iterator insert(iterator where, TYPE element)
	{
		CPointerLink *ptr = Construct<CPointerLink>();
		ptr->m_ptr = element;

		return iterator(m_linklist.insert(where.m_it, ptr));
	}

	iterator erase(iterator where)
	{
		CPointerLink *ptr = *where.m_it;
		where = iterator(m_linklist.erase(where.m_it));
		XDestruct(ptr);
		return where;
	}
		
	void	clear()
	{
		for (POINTER_LINK::iterator it = m_linklist.begin(); it != m_linklist.end(); ) {
			CPointerLink *ptr = *it++;
			XDestruct(ptr);
		}
		m_linklist.clear();
	}

	size_t	size()
	{
		return m_linklist.size();
	}

};
