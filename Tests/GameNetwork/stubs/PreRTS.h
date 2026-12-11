// Minimal stand-in for the engine's precompiled header, just enough to compile
// GameNetwork/NetCommandWrapperList.cpp on its own for the regression tests.
#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdio>
#include <cstring>

typedef float Real;
typedef int Int;
typedef unsigned int UnsignedInt;
typedef unsigned short UnsignedShort;
typedef unsigned char UnsignedByte;
typedef bool Bool;

#ifndef TRUE
#define TRUE true
#endif
#ifndef FALSE
#define FALSE false
#endif

#define NEW new
#define REAL_TO_INT(x) ((Int)(x))
using std::min;

#define DEBUG_LOG(m) ((void)0)
#define DEBUG_CRASH(m) ((void)0)
#define DEBUG_ASSERTCRASH(c, m) ((void)0)

class MemoryPoolObject
{
public:
	void deleteInstance() { delete this; }
protected:
	virtual ~MemoryPoolObject() {}
};

#define MEMORY_POOL_GLUE_WITH_USERLOOKUP_CREATE(ARGCLASS, ARGPOOLNAME) \
protected: \
	virtual ~ARGCLASS(); \
public:

#define newInstance(ARGCLASS) new ARGCLASS
