#pragma once

#ifndef OS_NAME
	#ifdef _WIN32
		#define OS_NAME "Windows"
	#else
		#define OS_NAME "Linux"
	#endif
#endif