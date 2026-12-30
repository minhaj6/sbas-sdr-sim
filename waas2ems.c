// waas2ems: convert a WAAS message file from the FAA archive
// (https://nstb.tc.faa.gov/api/archive/) into EMS text, one message per line:
//
//   PRN YY MM DD hh mm ss type hex-message
//
// Usage: waas2ems < Geo131_00b7_2451_01 > waas131.ems
//
// The FAA file is a sequence of 55-byte records, one per second. The layout
// below was worked out from the files, it is not taken from FAA documentation.
//
//   bytes  0- 3  marker FA CE DE AD
//   bytes  4- 5  GPS week, most significant byte first
//   bytes  6- 9  time of week in milliseconds, most significant byte first
//   byte  20     PRN
//   bytes 21-52  250-bit message followed by 6 zero bits
//   bytes 53-54  checksum of the record (not used here)

#include <stdio.h>
#include <string.h>
#include "sbas.h"

#define RECORD_BYTES (55)

/*! \brief Convert days since 1970/01/01 into a calendar date */
static void days2date(long days, int *y, int *m, int *d)
{
	static const int mdays[12] = {31,28,31,30,31,30,31,31,30,31,30,31};
	int leap,len;

	for (*y=1970; ; (*y)++)
	{
		leap = ((*y%4==0 && *y%100!=0) || *y%400==0);
		if (days<365+leap)
			break;
		days -= 365+leap;
	}

	for (*m=1; ; (*m)++)
	{
		len = mdays[*m-1] + (*m==2 ? leap : 0);
		if (days<len)
			break;
		days -= len;
	}

	*d = (int)days+1;

	return;
}

int main(void)
{
	static const unsigned char marker[4] = {0xFA, 0xCE, 0xDE, 0xAD};
	unsigned char rec[RECORD_BYTES];
	const unsigned char *msg = rec+21;
	long nbad = 0L;
	long week,sec;
	int y,m,d,i;

	while (fread(rec, 1, RECORD_BYTES, stdin)==RECORD_BYTES)
	{
		if (memcmp(rec, marker, 4)!=0 || !sbasCrcOk(msg))
		{
			nbad++;
			continue;
		}

		week = (rec[4]<<8) | rec[5];
		sec = (long)((((unsigned long)rec[6]<<24) | (rec[7]<<16) | (rec[8]<<8) | rec[9])/1000UL);

		// GPS week 0 started on 1980/01/06, which is day 3657 since 1970/01/01.
		days2date(3657L + week*7L + sec/86400L, &y, &m, &d);
		sec %= 86400L;

		printf("%d %02d %02d %02d %02ld %02ld %02ld %d ", rec[20], y%100, m, d,
			sec/3600L, (sec/60L)%60L, sec%60L, sbasMsgType(msg));
		for (i=0; i<SBAS_MSG_BYTES; i++)
			printf("%02X", msg[i]);
		printf("\n");
	}

	if (nbad>0L)
		fprintf(stderr, "waas2ems: skipped %ld records with a bad marker or a bad CRC\n", nbad);

	return (0);
}
