/*
**	Command & Conquer Generals Zero Hour(tm)
**	Copyright 2025 Electronic Arts Inc.
**
**	This program is free software: you can redistribute it and/or modify
**	it under the terms of the GNU General Public License as published by
**	the Free Software Foundation, either version 3 of the License, or
**	(at your option) any later version.
**
**	This program is distributed in the hope that it will be useful,
**	but WITHOUT ANY WARRANTY; without even the implied warranty of
**	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
**	GNU General Public License for more details.
**
**	You should have received a copy of the GNU General Public License
**	along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

////////////////////////////////////////////////////////////////////////////////
//																																						//
//  (c) 2001-2003 Electronic Arts Inc.																				//
//																																						//
////////////////////////////////////////////////////////////////////////////////


///////////////////////////////////////////////////////////////////////////////////////
// FILE: NetFileTransferPath.h
// Description: Validation of peer-supplied filenames in FILE / FILEANNOUNCE net commands
///////////////////////////////////////////////////////////////////////////////////////

#pragma once
#ifndef __NET_FILE_TRANSFER_PATH_H__
#define __NET_FILE_TRANSFER_PATH_H__

#include <ctype.h>
#include <string.h>

// Copies the NUL-terminated filename at data[i] into dest and advances i past the terminator.
// Fails (leaving i alone) unless the terminator lies before dataLength and the name fits in dest.
inline bool readNetFilename(const unsigned char *data, int &i, int dataLength, char *dest, int destSize)
{
	if (destSize <= 0)
		return false;
	dest[0] = 0;
	if (i < 0)
		return false;

	int len = 0;
	while (len < destSize && i + len < dataLength && data[i + len] != 0)
		++len;
	if (len >= destSize || i + len >= dataLength)
		return false;

	memcpy(dest, data + i, len);
	dest[len] = 0;
	i += len + 1;
	return true;
}

// A received file may only be written below the maps or user-maps directory: the portable name must
// start with "Maps\" or "UserData\Maps\" and every following component must be a plain file or
// directory name (no drive letters, alternate streams, forward slashes, empty or dot-only components).
inline bool isSafeNetTransferPortablePath(const char *path)
{
	static const char *const allowedPrefixes[] = { "Maps\\", "UserData\\Maps\\" };

	if (path == NULL)
		return false;

	const char *rest = NULL;
	for (int p = 0; p < (int)(sizeof(allowedPrefixes) / sizeof(allowedPrefixes[0])) && rest == NULL; ++p)
	{
		const char *prefix = allowedPrefixes[p];
		int n = 0;
		while (prefix[n] != 0 && path[n] != 0 && tolower((unsigned char)path[n]) == tolower((unsigned char)prefix[n]))
			++n;
		if (prefix[n] == 0)
			rest = path + n;
	}
	if (rest == NULL || *rest == 0)
		return false;

	const char *component = rest;
	for (const char *c = rest; ; ++c)
	{
		if (*c == '\\' || *c == 0)
		{
			const char *q = component;
			while (q < c && (*q == '.' || *q == ' '))
				++q;
			if (q == c)
				return false;	// empty, ".", ".." or a name Windows would trim to one of those
			if (*c == 0)
				break;
			component = c + 1;
		}
		else if (*c == '/' || *c == ':' || (unsigned char)*c < 0x20)
		{
			return false;
		}
	}
	return true;
}

#endif // __NET_FILE_TRANSFER_PATH_H__
