/**
    Entry point for cross compilation.

    This is ugly, yes. But it will change in the "half near" future
    to a more correct system of solving the cross-platform entry
    point "problem" */

#define _SECURE_SCL 0

#ifdef PEWIKU_VLD
	#include <vld.h>
#endif

#include "platform/log.h"

#include "NinecraftApp.h"
#define MAIN_CLASS NinecraftApp

#ifdef WIN32
	#include "main_win32.h"
#endif

#ifdef __linux__
    #include "main_unix.h"
#endif

