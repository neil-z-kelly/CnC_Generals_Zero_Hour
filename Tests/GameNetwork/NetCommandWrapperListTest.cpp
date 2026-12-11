// Regression tests for wrapper-command chunk reassembly
// (GameNetwork/NetCommandWrapperList.cpp).  Every field of a NETCOMMANDTYPE_WRAPPER
// command comes straight off the wire, so a peer must not be able to make
// reassembly write outside the buffer it allocated or allocate without limit.
// Build and run with run_tests.sh, which compiles the real
// NetCommandWrapperList.cpp of each game tree under AddressSanitizer.

#include "PreRTS.h"
#include "GameNetwork/NetCommandWrapperList.h"
#include "GameNetwork/NetPacket.h"

#include <vector>

// Matches MAX_WRAPPED_COMMAND_DATA_LENGTH in NetCommandWrapperList.h.
static const UnsignedInt kMaxWrappedCommandDataLength = 16 * 1024 * 1024;

int NetPacket::s_constructCalls = 0;
UnsignedByte NetPacket::s_lastData[256];
UnsignedShort NetPacket::s_lastDataLength = 0;

NetCommandRef *NetPacket::ConstructNetCommandMsgFromRawData(UnsignedByte *data, UnsignedShort dataLength)
{
	++s_constructCalls;
	s_lastDataLength = dataLength;
	memcpy(s_lastData, data, std::min<size_t>(dataLength, sizeof(s_lastData)));
	return new NetCommandRef(new NetCommandMsg);
}

NetCommandList::~NetCommandList()
{
	for (unsigned i = 0; i < m_count; ++i) {
		delete m_refs[i]->getCommand();
		delete m_refs[i];
	}
}

NetCommandRef *NetCommandList::addMessage(NetCommandMsg *msg)
{
	m_refs[m_count] = new NetCommandRef(msg);
	return m_refs[m_count++];
}

static int s_failures = 0;

#define CHECK(cond) do { if (!(cond)) { ++s_failures; \
	fprintf(stderr, "%s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #cond); } } while (0)

static void sendChunk(NetCommandWrapperList *list, UnsignedShort id, UnsignedInt chunkNumber, UnsignedInt numChunks,
	UnsignedInt totalDataLength, UnsignedInt dataOffset, UnsignedByte *data, UnsignedInt dataLength)
{
	NetWrapperCommandMsg msg;
	msg.setWrappedCommandID(id);
	msg.setChunkNumber(chunkNumber);
	msg.setNumChunks(numChunks);
	msg.setTotalDataLength(totalDataLength);
	msg.setDataOffset(dataOffset);
	msg.setData(data, dataLength);
	NetCommandRef ref(&msg);
	list->processWrapper(&ref);
}

static int countReadyCommands(NetCommandWrapperList *list)
{
	NetCommandList *ready = list->getReadyCommands();
	int count = ready->size();
	ready->deleteInstance();
	return count;
}

static void testValidCommandIsReassembled()
{
	NetCommandWrapperList *list = new NetCommandWrapperList;
	UnsignedByte payload[10] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9 };
	NetPacket::s_constructCalls = 0;

	sendChunk(list, 1, 2, 3, 10, 8, payload + 8, 2);
	sendChunk(list, 1, 0, 3, 10, 0, payload, 4);
	CHECK(list->getPercentComplete(1) == 66);
	CHECK(countReadyCommands(list) == 0);
	sendChunk(list, 1, 1, 3, 10, 4, payload + 4, 4);
	CHECK(list->getPercentComplete(1) == 100);

	CHECK(countReadyCommands(list) == 1);
	CHECK(NetPacket::s_constructCalls == 1);
	CHECK(NetPacket::s_lastDataLength == 10);
	CHECK(memcmp(NetPacket::s_lastData, payload, sizeof(payload)) == 0);
	list->deleteInstance();
}

static void testChunkLongerThanBufferIsDropped()
{
	// 16-byte reassembly buffer, one chunk claiming 64 bytes at offset 0.
	NetCommandWrapperList *list = new NetCommandWrapperList;
	std::vector<UnsignedByte> attack(64, 0x41);

	sendChunk(list, 2, 0, 1, 16, 0, &attack[0], (UnsignedInt)attack.size());
	CHECK(list->getPercentComplete(2) == 0);
	CHECK(countReadyCommands(list) == 0);
	list->deleteInstance();
}

static void testChunkPastEndOfBufferIsDropped()
{
	NetCommandWrapperList *list = new NetCommandWrapperList;
	std::vector<UnsignedByte> attack(32, 0x42);

	// starts inside the buffer, runs off the end.
	sendChunk(list, 3, 0, 2, 16, 8, &attack[0], 16);
	// starts at the very end of the buffer.
	sendChunk(list, 3, 1, 2, 16, 16, &attack[0], 1);
	// offset far beyond the buffer.
	sendChunk(list, 3, 1, 2, 16, 0x10000, &attack[0], 4);
	CHECK(list->getPercentComplete(3) == 0);
	CHECK(countReadyCommands(list) == 0);

	// a chunk ending exactly at the end of the buffer still fits.
	sendChunk(list, 3, 1, 2, 16, 15, &attack[0], 1);
	CHECK(list->getPercentComplete(3) == 50);
	list->deleteInstance();
}

static void testWrappingOffsetIsDropped()
{
	// offset + length wraps around 2^32 to a small value.
	NetCommandWrapperList *list = new NetCommandWrapperList;
	std::vector<UnsignedByte> attack(32, 0x43);

	sendChunk(list, 4, 0, 1, 16, 0xFFFFFFF0u, &attack[0], (UnsignedInt)attack.size());
	CHECK(list->getPercentComplete(4) == 0);
	CHECK(countReadyCommands(list) == 0);
	list->deleteInstance();
}

static void testOversizedTotalDataLengthIsRejected()
{
	NetCommandWrapperList *list = new NetCommandWrapperList;
	UnsignedByte payload[4] = { 1, 2, 3, 4 };

	sendChunk(list, 5, 0, 2, kMaxWrappedCommandDataLength + 1, 0, payload, sizeof(payload));
	CHECK(list->getPercentComplete(5) == 0);
	CHECK(countReadyCommands(list) == 0);

	// the limit itself is still accepted.
	sendChunk(list, 6, 0, 2, kMaxWrappedCommandDataLength, 0, payload, sizeof(payload));
	CHECK(list->getPercentComplete(6) == 50);
	list->deleteInstance();
}

static void testMoreChunksThanBytesIsRejected()
{
	NetCommandWrapperList *list = new NetCommandWrapperList;
	UnsignedByte payload[4] = { 1, 2, 3, 4 };

	sendChunk(list, 7, 0, 1000, 4, 0, payload, sizeof(payload));
	CHECK(list->getPercentComplete(7) == 0);
	CHECK(countReadyCommands(list) == 0);
	list->deleteInstance();
}

static void testZeroChunksIsRejected()
{
	// with no chunks to wait for, the node would count as complete and hand an
	// uninitialized buffer to the packet parser.
	NetCommandWrapperList *list = new NetCommandWrapperList;
	UnsignedByte payload[8] = { 0 };
	NetPacket::s_constructCalls = 0;

	sendChunk(list, 8, 0, 0, 8, 0, payload, sizeof(payload));
	CHECK(countReadyCommands(list) == 0);
	CHECK(NetPacket::s_constructCalls == 0);
	list->deleteInstance();
}

int main()
{
	testValidCommandIsReassembled();
	testChunkLongerThanBufferIsDropped();
	testChunkPastEndOfBufferIsDropped();
	testWrappingOffsetIsDropped();
	testOversizedTotalDataLengthIsRejected();
	testMoreChunksThanBytesIsRejected();
	testZeroChunksIsRejected();

	if (s_failures != 0) {
		fprintf(stderr, "%d check(s) failed\n", s_failures);
		return 1;
	}
	printf("All NetCommandWrapperList tests passed\n");
	return 0;
}
