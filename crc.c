#include "crc.h"


u16 crc16(u8 *OriData,	u32	len	)
{

	u16 CRC = 0;
	u8 j, Tmp = 0;
	u32 i;
	for (i = 0; i<len; i++)
	{
		CRC ^= OriData[i];
		for (j = 0; j<8; j++)
		{
			Tmp = CRC & 0x0001;
			CRC = CRC >> 1;
			if (Tmp)CRC = (CRC ^ 0xA001);
		}
	}
	return CRC;
	
}








