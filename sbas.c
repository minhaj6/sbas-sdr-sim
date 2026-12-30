#include <stdio.h>
#include <string.h>
#include "sbas.h"

/*! \brief Extract an unsigned field from a message
 *  \param[in] msg Message bytes
 *  \param[in] pos Position of the first bit of the field (0 is the first transmitted bit)
 *  \param[in] len Number of bits in the field (up to 32)
 */
unsigned long sbasGetBitsU(const unsigned char *msg, int pos, int len)
{
	unsigned long v = 0UL;
	int i;

	for (i=pos; i<pos+len; i++)
		v = (v<<1) | ((msg[i/8]>>(7-i%8)) & 0x1UL);

	return (v);
}

/*! \brief Extract a signed (two's complement) field from a message */
long sbasGetBitsS(const unsigned char *msg, int pos, int len)
{
	long v = (long)sbasGetBitsU(msg, pos, len);

	if (v & (1L<<(len-1)))
		v -= (1L<<len);

	return (v);
}

/*! \brief Message type, the 6 bits that follow the 8-bit preamble */
int sbasMsgType(const unsigned char *msg)
{
	return ((int)sbasGetBitsU(msg, 8, 6));
}

/*! \brief Check the CRC-24Q parity in the last 24 bits of a message
 *  \returns 1 if the parity is correct, 0 otherwise
 */
int sbasCrcOk(const unsigned char *msg)
{
	unsigned long crc = 0UL;
	int i;

	// Dividing the whole 250-bit message by the generator leaves no remainder.
	for (i=0; i<SBAS_MSG_BITS; i++)
	{
		crc = (crc<<1) | sbasGetBitsU(msg, i, 1);
		if (crc & 0x1000000UL)
			crc ^= 0x1864CFBUL;
	}

	return (crc==0UL);
}

/*! \brief Encoded symbol of a continuous stream of one-second messages
 *
 *  The messages are convolutionally encoded at rate 1/2 with constraint
 *  length 7 and generators 171 and 133 (octal). The generator 171 symbol is
 *  sent first. Bits outside the table are taken as zero.
 *
 *  \param[in] msg Table of messages in transmission order
 *  \param[in] nmsg Number of messages in the table
 *  \param[in] isym Symbol index, 0 is the first symbol of the first message
 *  \returns The symbol, 0 or 1
 */
int sbasSymbol(unsigned char (*msg)[SBAS_MSG_BYTES], int nmsg, long isym)
{
	// Encoder taps as delays of the input bit.
	static const int tap[2][5] = {{0, 1, 2, 3, 6}, {0, 2, 3, 5, 6}};
	long ibit;
	int i,sym = 0;

	if (isym<0)
		return (0);

	for (i=0; i<5; i++)
	{
		ibit = isym/2 - tap[isym%2][i];

		if (ibit>=0 && ibit<(long)nmsg*SBAS_MSG_BITS)
			sym ^= (int)sbasGetBitsU(msg[ibit/SBAS_MSG_BITS], (int)(ibit%SBAS_MSG_BITS), 1);
	}

	return (sym);
}

/*! \brief Decode the satellite navigation message (message type 9) */
void sbasDecodeGeo(const unsigned char *msg, sbasgeo_t *geo)
{
	geo->t0 = (double)sbasGetBitsU(msg, 22, 13)*16.0;

	geo->pos[0] = (double)sbasGetBitsS(msg,  39, 30)*0.08;
	geo->pos[1] = (double)sbasGetBitsS(msg,  69, 30)*0.08;
	geo->pos[2] = (double)sbasGetBitsS(msg,  99, 25)*0.4;

	geo->vel[0] = (double)sbasGetBitsS(msg, 124, 17)*0.000625;
	geo->vel[1] = (double)sbasGetBitsS(msg, 141, 17)*0.000625;
	geo->vel[2] = (double)sbasGetBitsS(msg, 158, 18)*0.004;

	geo->acc[0] = (double)sbasGetBitsS(msg, 176, 10)*0.0000125;
	geo->acc[1] = (double)sbasGetBitsS(msg, 186, 10)*0.0000125;
	geo->acc[2] = (double)sbasGetBitsS(msg, 196, 10)*0.0000625;

	geo->af0 = (double)sbasGetBitsS(msg, 206, 12)/2147483648.0; // 2^-31
	geo->af1 = (double)sbasGetBitsS(msg, 218,  8)/1099511627776.0; // 2^-40

	return;
}

/*! \brief Read one line of an EMS file: PRN YY MM DD hh mm ss type hex-message
 *  \param[out] ymdhms Year (four digits), month, day, hour, minute, second
 *  \returns 1 if the line holds a message, 0 otherwise
 */
int sbasReadEmsLine(const char *line, int *prn, int ymdhms[6], unsigned char *msg)
{
	char hex[2*SBAS_MSG_BYTES+1];
	unsigned int byte;
	int type,i;

	if (sscanf(line, "%d %d %d %d %d %d %d %d %64s", prn, &ymdhms[0], &ymdhms[1], &ymdhms[2],
		&ymdhms[3], &ymdhms[4], &ymdhms[5], &type, hex)!=9)
		return (0);

	if (strlen(hex)!=2*SBAS_MSG_BYTES)
		return (0);

	for (i=0; i<SBAS_MSG_BYTES; i++)
	{
		if (sscanf(hex+2*i, "%2x", &byte)!=1)
			return (0);
		msg[i] = (unsigned char)byte;
	}

	ymdhms[0] += 2000;

	return (1);
}
