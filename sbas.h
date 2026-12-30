#ifndef SBAS_H
#define SBAS_H

// SBAS L1 message functions (RTCA DO-229, Appendix A).
// A message is 250 bits, stored in 32 bytes with the first transmitted bit
// in the most significant bit of byte 0 and six zero bits of padding at the end.

/*! \brief Number of bits in one SBAS message */
#define SBAS_MSG_BITS (250)

/*! \brief Number of bytes that hold one SBAS message */
#define SBAS_MSG_BYTES (32)

/*! \brief Number of encoded symbols per message (rate 1/2 code) */
#define SBAS_MSG_SYMBOLS (500)

/*! \brief Satellite position, velocity, acceleration and clock from message type 9 */
typedef struct
{
	double t0;	/*!< Time of applicability, seconds of the day */
	double pos[3];	/*!< ECEF position (m) */
	double vel[3];	/*!< ECEF velocity (m/s) */
	double acc[3];	/*!< ECEF acceleration (m/s^2) */
	double af0;	/*!< Clock offset (s) */
	double af1;	/*!< Clock drift (s/s) */
} sbasgeo_t;

unsigned long sbasGetBitsU(const unsigned char *msg, int pos, int len);
long sbasGetBitsS(const unsigned char *msg, int pos, int len);
int sbasMsgType(const unsigned char *msg);
int sbasCrcOk(const unsigned char *msg);
int sbasSymbol(unsigned char (*msg)[SBAS_MSG_BYTES], int nmsg, long isym);
void sbasDecodeGeo(const unsigned char *msg, sbasgeo_t *geo);
int sbasReadEmsLine(const char *line, int *prn, int ymdhms[6], unsigned char *msg);

#endif
