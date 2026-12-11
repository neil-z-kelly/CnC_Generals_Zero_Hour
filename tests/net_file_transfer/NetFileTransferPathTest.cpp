// Regression tests for peer-supplied filenames in FILE / FILEANNOUNCE network commands.
// Built once against each game tree's GameNetwork/NetFileTransferPath.h (see Makefile).

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "GameNetwork/NetFileTransferPath.h"

#ifndef _MAX_PATH
#define _MAX_PATH 260	// value of the Win32 target
#endif

static int s_failures = 0;

#define CHECK(cond) \
	do { if (!(cond)) { printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); ++s_failures; } } while (0)

// Same layout as the stack buffer in NetPacket::readFileMessage, followed by a canary that
// catches writes past the end of it.
struct FilenameBuffer
{
	char filename[_MAX_PATH];
	unsigned char canary[128];
};

static void initBuffer(FilenameBuffer &b)
{
	memset(b.filename, 'X', sizeof(b.filename));
	memset(b.canary, 0xCD, sizeof(b.canary));
}

static bool canaryIntact(const FilenameBuffer &b)
{
	for (size_t k = 0; k < sizeof(b.canary); ++k)
		if (b.canary[k] != 0xCD)
			return false;
	return true;
}

// The packet lives in a heap block of exactly dataLength bytes so reading past it is caught by ASan.
static unsigned char *makePacket(const unsigned char *bytes, int dataLength)
{
	unsigned char *p = (unsigned char *)malloc(dataLength);
	memcpy(p, bytes, dataLength);
	return p;
}

static void testValidFilenameIsRead()
{
	const char name[] = "maps\\mymap\\mymap.map";
	unsigned char raw[64];
	memset(raw, 0x7F, sizeof(raw));
	memcpy(raw, name, sizeof(name));	// includes the terminator
	unsigned char *packet = makePacket(raw, sizeof(raw));

	FilenameBuffer b;
	initBuffer(b);
	int i = 0;
	CHECK(readNetFilename(packet, i, sizeof(raw), b.filename, sizeof(b.filename)));
	CHECK(strcmp(b.filename, name) == 0);
	CHECK(i == (int)sizeof(name));
	CHECK(canaryIntact(b));
	free(packet);
}

static void testLongestNameThatFitsIsRead()
{
	const int nameLen = _MAX_PATH - 1;
	unsigned char raw[_MAX_PATH + 8];
	memset(raw, 'a', sizeof(raw));
	raw[nameLen] = 0;
	unsigned char *packet = makePacket(raw, sizeof(raw));

	FilenameBuffer b;
	initBuffer(b);
	int i = 0;
	CHECK(readNetFilename(packet, i, sizeof(raw), b.filename, sizeof(b.filename)));
	CHECK((int)strlen(b.filename) == nameLen);
	CHECK(i == nameLen + 1);
	CHECK(canaryIntact(b));
	free(packet);
}

// sfind-2ac794cf / sfind-f7093f3b: a FILE / FILEANNOUNCE name longer than filename[_MAX_PATH]
// used to be copied without a bound, overwriting the stack.
static void testOverlongFilenameIsRejectedWithoutOverflow()
{
	const int nameLen = _MAX_PATH + 40;
	unsigned char raw[476];	// MAX_PACKET_SIZE
	memset(raw, 'A', sizeof(raw));
	raw[nameLen] = 0;
	unsigned char *packet = makePacket(raw, sizeof(raw));

	FilenameBuffer b;
	initBuffer(b);
	int i = 0;
	CHECK(!readNetFilename(packet, i, sizeof(raw), b.filename, sizeof(b.filename)));
	CHECK(i == 0);
	CHECK(canaryIntact(b));
	free(packet);
}

static void testNameOfExactlyBufferSizeIsRejected()
{
	const int nameLen = _MAX_PATH;
	unsigned char raw[_MAX_PATH + 8];
	memset(raw, 'b', sizeof(raw));
	raw[nameLen] = 0;
	unsigned char *packet = makePacket(raw, sizeof(raw));

	FilenameBuffer b;
	initBuffer(b);
	int i = 0;
	CHECK(!readNetFilename(packet, i, sizeof(raw), b.filename, sizeof(b.filename)));
	CHECK(i == 0);
	CHECK(canaryIntact(b));
	free(packet);
}

// The terminator must be inside the received packet; the old loop kept reading past its end.
static void testUnterminatedFilenameIsRejected()
{
	const int dataLength = 40;
	unsigned char raw[dataLength];
	memset(raw, 'c', sizeof(raw));
	raw[0] = 'D';	// command bytes before the filename
	unsigned char *packet = makePacket(raw, dataLength);

	FilenameBuffer b;
	initBuffer(b);
	int i = 1;
	CHECK(!readNetFilename(packet, i, dataLength, b.filename, sizeof(b.filename)));
	CHECK(i == 1);
	CHECK(canaryIntact(b));
	free(packet);
}

static void testFilenameStartingAtPacketEndIsRejected()
{
	const int dataLength = 8;
	unsigned char raw[dataLength] = { 'T', 1, 'D', 'x', 'x', 'x', 'x', 'x' };
	unsigned char *packet = makePacket(raw, dataLength);

	FilenameBuffer b;
	initBuffer(b);
	int i = dataLength;
	CHECK(!readNetFilename(packet, i, dataLength, b.filename, sizeof(b.filename)));
	CHECK(i == dataLength);
	CHECK(canaryIntact(b));
	free(packet);
}

// Names produced by GameState::realMapPathToPortableMapPath for a real map transfer.
static void testMapTransferNamesAreAllowed()
{
	CHECK(isSafeNetTransferPortablePath("maps\\mymap\\mymap.map"));
	CHECK(isSafeNetTransferPortablePath("maps\\mymap\\mymap.tga"));
	CHECK(isSafeNetTransferPortablePath("maps\\mymap\\map.ini"));
	CHECK(isSafeNetTransferPortablePath("userdata\\maps\\my map v1.2\\my map v1.2.map"));
	CHECK(isSafeNetTransferPortablePath("UserData\\Maps\\Tournament Desert\\readme.txt"));
	CHECK(isSafeNetTransferPortablePath("Maps\\.hidden\\x.map"));
}

// sfind-9ee8e6dc / sfind-e1a9869a: ConnectionManager::processFile wrote to whatever path the
// peer sent, so names that leave the map directories must be refused.
static void testNamesOutsideMapDirectoriesAreRejected()
{
	CHECK(!isSafeNetTransferPortablePath(NULL));
	CHECK(!isSafeNetTransferPortablePath(""));
	CHECK(!isSafeNetTransferPortablePath("maps\\"));
	CHECK(!isSafeNetTransferPortablePath("userdata\\maps\\"));
	CHECK(!isSafeNetTransferPortablePath("c:\\windows\\system32\\evil.dll"));
	CHECK(!isSafeNetTransferPortablePath("C:evil.dll"));
	CHECK(!isSafeNetTransferPortablePath("\\\\attacker\\share\\evil.dll"));
	CHECK(!isSafeNetTransferPortablePath("\\windows\\evil.dll"));
	CHECK(!isSafeNetTransferPortablePath("game.dat"));
	CHECK(!isSafeNetTransferPortablePath("save\\evil.map"));
	CHECK(!isSafeNetTransferPortablePath("userdata\\evil.ini"));
	CHECK(!isSafeNetTransferPortablePath("mapsx\\foo\\foo.map"));
}

static void testTraversalInsideMapDirectoriesIsRejected()
{
	CHECK(!isSafeNetTransferPortablePath("maps\\..\\..\\game.dll"));
	CHECK(!isSafeNetTransferPortablePath("maps\\..\\evil.dll"));
	CHECK(!isSafeNetTransferPortablePath("maps\\foo\\..\\..\\evil.dll"));
	CHECK(!isSafeNetTransferPortablePath("userdata\\maps\\..\\..\\options.ini"));
	CHECK(!isSafeNetTransferPortablePath("maps\\.\\x.map"));
	CHECK(!isSafeNetTransferPortablePath("maps\\...\\x.map"));
	CHECK(!isSafeNetTransferPortablePath("maps\\.. \\x.map"));
	CHECK(!isSafeNetTransferPortablePath("maps\\foo\\\\x.map"));
	CHECK(!isSafeNetTransferPortablePath("maps\\foo\\"));
	CHECK(!isSafeNetTransferPortablePath("maps\\foo/../../evil.dll"));
	CHECK(!isSafeNetTransferPortablePath("maps\\foo\\c:\\evil.dll"));
	CHECK(!isSafeNetTransferPortablePath("maps\\foo\\x.map:stream"));
	CHECK(!isSafeNetTransferPortablePath("maps\\foo\\x\x01.map"));
}

int main()
{
	testValidFilenameIsRead();
	testLongestNameThatFitsIsRead();
	testOverlongFilenameIsRejectedWithoutOverflow();
	testNameOfExactlyBufferSizeIsRejected();
	testUnterminatedFilenameIsRejected();
	testFilenameStartingAtPacketEndIsRejected();
	testMapTransferNamesAreAllowed();
	testNamesOutsideMapDirectoriesAreRejected();
	testTraversalInsideMapDirectoriesIsRejected();

	if (s_failures != 0)
	{
		printf("%d check(s) failed\n", s_failures);
		return 1;
	}
	printf("all checks passed\n");
	return 0;
}
