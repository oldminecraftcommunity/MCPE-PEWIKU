/*
 *  CThread.cpp
 *  oxeye
 *
 *  Created by aegzorz on 2007-02-09.
 *
 */

#include "CThread.h"



	CThread::CThread( pthread_fn threadFunc, void* threadParam )
	{
	#ifdef WIN32
		mp_threadFunc = (LPTHREAD_START_ROUTINE) threadFunc;
		
		m_threadHandle = CreateThread(
			nullptr,				// pointer to security attributes
			0,               // initial thread stack size
			mp_threadFunc,		// pointer to thread function
			threadParam,        // argument for new thread
			0,               // creation flags
			&m_threadID        // pointer to receive thread ID
		);
	#else
		mp_threadFunc = (pthread_fn)threadFunc;

		pthread_attr_init(&m_attributes);
		// The owner joins the generation thread before the level can be destroyed.
		pthread_attr_setdetachstate( &m_attributes, PTHREAD_CREATE_JOINABLE );
		/*int error =*/ pthread_create(&m_thread, &m_attributes, mp_threadFunc,threadParam);
	#endif
	}
	
	void CThread::sleep( const unsigned int millis )
	{
		#ifdef WIN32
			Sleep( millis );
		#else
			usleep(millis * 1000);
		#endif
	}

	CThread::~CThread()
	{
	#ifdef WIN32
		TerminateThread(m_threadHandle, 0);
	#else
		pthread_join(m_thread, nullptr);
		pthread_attr_destroy(&m_attributes);
	#endif
	}


