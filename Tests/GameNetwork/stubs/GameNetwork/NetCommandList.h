// Minimal stand-ins for the network command types NetCommandWrapperList uses.
#pragma once

#include "PreRTS.h"

class NetCommandMsg
{
public:
	virtual ~NetCommandMsg() {}
};

class NetWrapperCommandMsg : public NetCommandMsg
{
public:
	NetWrapperCommandMsg() : m_data(NULL), m_dataLength(0), m_dataOffset(0), m_totalDataLength(0),
		m_chunkNumber(0), m_numChunks(0), m_wrappedCommandID(0) {}

	UnsignedByte *getData() { return m_data; }
	void setData(UnsignedByte *data, UnsignedInt dataLength) { m_data = data; m_dataLength = dataLength; }
	UnsignedInt getDataLength() { return m_dataLength; }
	UnsignedInt getChunkNumber() { return m_chunkNumber; }
	void setChunkNumber(UnsignedInt chunkNumber) { m_chunkNumber = chunkNumber; }
	UnsignedInt getNumChunks() { return m_numChunks; }
	void setNumChunks(UnsignedInt numChunks) { m_numChunks = numChunks; }
	UnsignedInt getTotalDataLength() { return m_totalDataLength; }
	void setTotalDataLength(UnsignedInt totalDataLength) { m_totalDataLength = totalDataLength; }
	UnsignedInt getDataOffset() { return m_dataOffset; }
	void setDataOffset(UnsignedInt offset) { m_dataOffset = offset; }
	UnsignedShort getWrappedCommandID() { return m_wrappedCommandID; }
	void setWrappedCommandID(UnsignedShort id) { m_wrappedCommandID = id; }

private:
	UnsignedByte *m_data;
	UnsignedInt m_dataLength;
	UnsignedInt m_dataOffset;
	UnsignedInt m_totalDataLength;
	UnsignedInt m_chunkNumber;
	UnsignedInt m_numChunks;
	UnsignedShort m_wrappedCommandID;
};

class NetCommandRef
{
public:
	explicit NetCommandRef(NetCommandMsg *msg) : m_msg(msg), m_relay(0) {}
	NetCommandMsg *getCommand() { return m_msg; }
	UnsignedByte getRelay() { return m_relay; }
	void setRelay(UnsignedByte relay) { m_relay = relay; }
	void deleteInstance() { delete this; }

private:
	NetCommandMsg *m_msg;
	UnsignedByte m_relay;
};

class NetCommandList
{
public:
	~NetCommandList();
	void init() {}
	NetCommandRef *addMessage(NetCommandMsg *msg);
	void deleteInstance() { delete this; }
	int size() { return (int)m_count; }

private:
	enum { MAX_REFS = 16 };
	NetCommandRef *m_refs[MAX_REFS];
	unsigned m_count = 0;
};
