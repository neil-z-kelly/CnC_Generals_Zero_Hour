// Records what NetCommandWrapperList hands to the packet parser once a wrapped
// command is complete, so the tests can check the reassembled bytes.
#pragma once

#include "GameNetwork/NetCommandList.h"

class NetPacket
{
public:
	static NetCommandRef *ConstructNetCommandMsgFromRawData(UnsignedByte *data, UnsignedShort dataLength);

	static int s_constructCalls;
	static UnsignedByte s_lastData[256];
	static UnsignedShort s_lastDataLength;
};
