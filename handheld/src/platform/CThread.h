/*
 *  CThread.h
 *  Created by aegzorz on 2007-02-09.
 *  Copyright 2007 Oxeye. All rights reserved.
 */

#ifndef _OX_CORE_CTHREAD_H_
#define _OX_CORE_CTHREAD_H_

#ifdef WIN32
	#include <windows.h>
#endif

#ifndef WIN32
	#include <pthread.h>
	#include <unistd.h>
#endif

using pthread_fn = void *( *  )( void * );

	class CThread
	{
	public:
		CThread( pthread_fn threadFunc, void* threadParam );

		virtual ~CThread();
		
		static void sleep( const unsigned int millis );
	
	private:
	#ifdef WIN32
		LPTHREAD_START_ROUTINE		mp_threadFunc;
		DWORD						m_threadID;
		HANDLE						m_threadHandle;
	#else
		pthread_fn					mp_threadFunc;
		pthread_t					m_thread;
		pthread_attr_t				m_attributes;
	#endif
	
	};



#endif // _OX_CORE_CTHREAD_H_
