#ifndef ARRAY_HEAD_FILE
#define ARRAY_HEAD_FILE

#pragma once

//////////////////////////////////////////////////////////////////////////////////

//数组模板类
template <class TYPE, class ARG_TYPE=const TYPE &> class PsArray
{
public:
	PsArray();
	virtual ~PsArray();

public:
	bool is_empty() const;
	int get_count() const;

public:
	TYPE * get_data();
	const TYPE * get_data() const;
	int add(ARG_TYPE newElement);
	void copy(const PsArray & Src);
	int append(const PsArray & Src);
	TYPE & get_at(int nIndex);
	const TYPE & get_at(int nIndex) const;
	TYPE & element_at(int nIndex);
	const TYPE & element_at(int nIndex) const;

public:
	void set_size(int nNewSize);
	void set_at(int nIndex, ARG_TYPE newElement);
	void set_at_grow(int nIndex, ARG_TYPE newElement);
	void inset_at(int nIndex, const PsArray & Src);
	void inset_at(int nIndex, ARG_TYPE newElement, int nCount=1);
	void remove_at(int nIndex, int nCount=1);
	void remove_all();

public:
	TYPE & operator[](int nIndex);
	const TYPE & operator[](int nIndex) const;

public:
	void free_memory();
	void allor_memory(int nNewCount);

protected:
	TYPE *							p_data_;							
	int						    	max_count_;					
	int						    	grow_count_;						
	int							    element_count_;			
};

//////////////////////////////////////////////////////////////////////////////////
// PsArray<TYPE, ARG_TYPE> 内联函数

//是否空组
template<class TYPE, class ARG_TYPE> 
inline bool PsArray<TYPE, ARG_TYPE>::is_empty() const
{
	return (element_count_==0);
}

//获取数目
template<class TYPE, class ARG_TYPE>
inline int PsArray<TYPE, ARG_TYPE>::get_count() const
{
	return element_count_;
}

//增加元素
template<class TYPE, class ARG_TYPE>
inline int PsArray<TYPE,ARG_TYPE>::add(ARG_TYPE newElement)
{
	int nIndex=element_count_;
	set_at_grow(nIndex,newElement);
	return nIndex;
}

//操作重载
template<class TYPE, class ARG_TYPE>
inline TYPE & PsArray<TYPE, ARG_TYPE>::operator[](int nIndex)
{ 
	return element_at(nIndex);
}

//操作重载
template<class TYPE, class ARG_TYPE>
inline const TYPE & PsArray<TYPE, ARG_TYPE>::operator[](int nIndex) const
{ 
	return get_at(nIndex);
}

//////////////////////////////////////////////////////////////////////////////////
// PsArray<TYPE, ARG_TYPE> 外联函数

//构造函数
template<class TYPE, class ARG_TYPE> 
PsArray<TYPE, ARG_TYPE>::PsArray()
{
	p_data_=nullptr;
	max_count_=0;
	grow_count_=0;
	element_count_=0;

	return;
}

//构造函数
template<class TYPE, class ARG_TYPE> 
PsArray<TYPE,ARG_TYPE>::~PsArray()
{
	if (p_data_!=nullptr)
	{
		for (int i=0;i<element_count_;i++)	(p_data_+i)->~TYPE();
		delete [] (short *)p_data_;
		p_data_=nullptr;
	}

	return;
}

//获取缓冲
template<class TYPE, class ARG_TYPE> 
TYPE * PsArray<TYPE,ARG_TYPE>::get_data()
{
	return p_data_;
}

//获取缓冲
template<class TYPE, class ARG_TYPE> 
const TYPE * PsArray<TYPE,ARG_TYPE>::get_data() const
{
	return p_data_;
}

//拷贝数组
template<class TYPE, class ARG_TYPE> 
void PsArray<TYPE,ARG_TYPE>::copy(const PsArray & Src)
{
	if (this==&Src) return;

	//拷贝数组
	allor_memory(Src.element_count_);
	if (element_count_>0)
	{
		for (int i=0;i<element_count_;i++) (p_data_+i)->~TYPE();
		memset(p_data_,0,element_count_*sizeof(TYPE));
	}
	for (int i=0;i<Src.element_count_;i++)	p_data_[i]=Src.p_data_[i];
	element_count_=Src.element_count_;

	return;
}

//追加数组
template<class TYPE, class ARG_TYPE> 
int PsArray<TYPE,ARG_TYPE>::append(const PsArray & Src)
{
	if (this==&Src)  throw("error 111");

	//拷贝数组
	if (Src.element_count_>0)
	{
		int nOldCount=element_count_;
		allor_memory(element_count_+Src.element_count_);
		for (int i=0;i<Src.element_count_;i++)	p_data_[element_count_+i]=Src.p_data_[i];
		element_count_+=Src.element_count_;
	}

	return element_count_;
}

//获取元素
template<class TYPE, class ARG_TYPE> 
TYPE & PsArray<TYPE,ARG_TYPE>::get_at(int nIndex)
{
	
	if ((nIndex<0)||(nIndex>=element_count_)) throw("error 111");
	
	return p_data_[nIndex];
}

//获取元素
template<class TYPE, class ARG_TYPE> 
const TYPE & PsArray<TYPE,ARG_TYPE>::get_at(int nIndex) const
{
	
	if ((nIndex<0)||(nIndex>=element_count_))  throw("error 111");
	
	return p_data_[nIndex];
}

//获取元素
template<class TYPE, class ARG_TYPE> 
TYPE & PsArray<TYPE,ARG_TYPE>::element_at(int nIndex)
{

	if ((nIndex<0)&&(nIndex>=element_count_))  throw("error 111");
	
	return p_data_[nIndex];
}

//获取元素
template<class TYPE, class ARG_TYPE> 
const TYPE & PsArray<TYPE,ARG_TYPE>::element_at(int nIndex) const
{

	if ((nIndex<0)&&(nIndex>=element_count_))  throw("error 111");

	return p_data_[nIndex];
}

//设置大小
template<class TYPE, class ARG_TYPE>
void PsArray<TYPE,ARG_TYPE>::set_size(int nNewSize)
{
	//效验参数

	if (nNewSize<0)	 throw("error 111");
	
	//设置大小
	allor_memory(nNewSize);
	if (nNewSize>element_count_)
	{
		for (int i=element_count_;i<nNewSize;i++) new ((void *)(p_data_+i)) TYPE;
	}
	else if (nNewSize<element_count_)
	{
		for (int i=nNewSize;i<element_count_;i++) (p_data_+i)->~TYPE();
		memset(p_data_+nNewSize,0,(element_count_-nNewSize)*sizeof(TYPE));
	}
	element_count_=nNewSize;

	return;
}

//设置元素
template<class TYPE, class ARG_TYPE>
void PsArray<TYPE,ARG_TYPE>::set_at(int nIndex, ARG_TYPE newElement)
{
	
	if ((nIndex>=0)&&(nIndex<element_count_)) p_data_[nIndex]=newElement;
	else  throw("error 111");

	return;
}

//设置元素
template<class TYPE, class ARG_TYPE>
void PsArray<TYPE,ARG_TYPE>::set_at_grow(int nIndex, ARG_TYPE newElement)
{
	//效验参数
	
	if (nIndex<0)  throw("error 111");

	//设置元素
	if (nIndex>=element_count_) set_size(element_count_+1);
	p_data_[nIndex]=newElement;

	return;
}

//插入数据
// template<class TYPE, class ARG_TYPE>
// void PsArray<TYPE,ARG_TYPE>::inset_at(int nIndex, const PsArray & Src)
// {
// 	//效验参数
// 	//if (nStartIndex<0)  throw("error 111");

// 	if (Src.element_count_>0)
// 	{
// 		//申请数组
// 		if (nIndex<element_count_)
// 		{
// 			int nOldCount=element_count_;
// 			set_size(element_count_+Src.element_count_);
// 			for (int i=0;i<nCount;i++) (p_data_+nOldCount+i)->~TYPE();
// 			memmove(p_data_+nIndex+nCount,p_data_+nIndex,(nOldCount-nIndex)*sizeof(TYPE));
// 			memset(p_data_+nIndex,0,Src.element_count_*sizeof(TYPE));
// 			for (int i=0;i<Src.element_count_;i++) new (p_data_+nIndex+i) TYPE();
// 		}
// 		else set_size(nIndex+nCount);

// 		//拷贝数组
// 		//ASSERT((nIndex+Src.element_count_)<=element_count_);
// 		while (nCount--) p_data_[nIndex++]=newElement;
// 	}

// 	return;
// }

//插入数据
template<class TYPE, class ARG_TYPE>
void PsArray<TYPE,ARG_TYPE>::inset_at(int nIndex, ARG_TYPE newElement, int nCount)
{
	//效验参数
	if ((nIndex<0)||(nCount<=0))  throw("error 111");

	//申请数组
	if (nIndex<element_count_)
	{
		int nOldCount=element_count_;
		set_size(element_count_+nCount);
		for (int i=0;i<nCount;i++) (p_data_+nOldCount+i)->~TYPE();
		memmove(p_data_+nIndex+nCount,p_data_+nIndex,(nOldCount-nIndex)*sizeof(TYPE));
		memset(p_data_+nIndex,0,nCount*sizeof(TYPE));
		for (int i=0;i<nCount;i++) new (p_data_+nIndex+i) TYPE();
	}
	else set_size(nIndex+nCount);

	//拷贝数组
	while (nCount--) p_data_[nIndex++]=newElement;

	return;
}

//删除数据
template<class TYPE, class ARG_TYPE>
void PsArray<TYPE,ARG_TYPE>::remove_at(int nIndex, int nCount)
{
	//效验参数
	if ((nIndex<0)||(nCount<0)||((nIndex+nCount>element_count_)))  throw("error 111");

	//删除数据
	int nMoveCount=element_count_-(nIndex+nCount);
	for (int i=0;i<nCount;i++) (p_data_+nIndex+i)->~TYPE();
	if (nMoveCount>0) memmove(p_data_+nIndex,p_data_+nIndex+nCount,nMoveCount*sizeof(TYPE));
	element_count_-=nCount;

	return;
}

//删除元素
template<class TYPE, class ARG_TYPE>
void PsArray<TYPE,ARG_TYPE>::remove_all()
{
	if (element_count_>0)
	{
		for (int i=0;i<element_count_;i++) (p_data_+i)->~TYPE();
		memset(p_data_,0,element_count_*sizeof(TYPE));
		element_count_=0;
	}

	return;
}

//释放内存
template<class TYPE, class ARG_TYPE>
void PsArray<TYPE,ARG_TYPE>::free_memory()
{
	if (element_count_!=max_count_)
	{
		TYPE * pNewData=nullptr;
		if (element_count_!=0)
		{
			pNewData=(TYPE *) new short[element_count_*sizeof(TYPE)];
			memcpy(pNewData,p_data_,element_count_*sizeof(TYPE));
		}
		delete [] (short *)p_data_;
		p_data_=pNewData;
		max_count_=element_count_;
	}

	return;
}

//申请内存
template<class TYPE, class ARG_TYPE>
void PsArray<TYPE,ARG_TYPE>::allor_memory(int nNewCount)
{
	//效验参数

	if (nNewCount>max_count_)
	{
		//计算数目
		int nGrowCount=grow_count_;
		if (nGrowCount==0)
		{
			nGrowCount=element_count_/8;
			nGrowCount=(nGrowCount<4)?4:((nGrowCount>1024)?1024:nGrowCount);
		}
		nNewCount+=nGrowCount;

		//申请内存
		TYPE * pNewData=(TYPE *) new short[nNewCount*sizeof(TYPE)];
		memcpy(pNewData,p_data_,element_count_*sizeof(TYPE));
		memset(pNewData+element_count_,0,(nNewCount-element_count_)*sizeof(TYPE));
		delete [] (short *)p_data_;

		//设置变量
		p_data_=pNewData;
		max_count_=nNewCount;
	}

	return;
}

//////////////////////////////////////////////////////////////////////////////////

#endif