#include "checksum.h"

u32 CheckSum(const void *data, u32 length)
{
	const u8 *bytes = data;
	const u32 *words = data;
	u32 count = length >> 2;
	u32 trailing = length & 3;
	u32 sum = length + count + trailing;
	u32 i;

	for (i = 1; i <= trailing; i++)
		sum += bytes[length - i];
	for (i = 0; i < count; i++) {
		sum += words[i];
		if (i & 1)
			sum >>= 1;
		else
			sum <<= 1;
		sum = ~sum;
	}
	return sum;
}
