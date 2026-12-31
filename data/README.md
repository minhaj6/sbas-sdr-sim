# SBAS message data

`sbas-sdr-sim` needs a file of real SBAS messages to broadcast, in EMS text
format (one message per line). This folder explains how to obtain WAAS messages
from the FAA archive and convert them, and how to obtain EGNOS messages, which
are already in EMS format.

## Bundled sample: one day of WAAS

This folder ships one full day of real data, gzipped, so you can run the
simulator without downloading anything first:

- `waas_prn131_2026-12-28.ems.gz` — a whole day (86,400 messages) of WAAS PRN 131
  for 2026-12-28, already converted to EMS text.
- `brdc3620.26n.gz` — the GPS broadcast ephemeris for the same day (GPS day 362),
  so the combined GPS + SBAS mode works and the corrections match the ephemeris.

Unpack them and run from the repository root:

```
$ gunzip -k data/waas_prn131_2026-12-28.ems.gz data/brdc3620.26n.gz
$ ./sbas-sdr-sim -e data/brdc3620.26n -w data/waas_prn131_2026-12-28.ems \
      -l 33.2,-87.5,50 -t 2026/12/28,12:00:00 -d 120
```

Any start time within that day works, since the file covers all 24 hours. For a
different satellite, day, or provider, follow the sections below.

The WAAS data is from the FAA archive and the ephemeris from ESA's public
archive; both are public. To simulate anything else, pick the satellite and day
you want and fetch them as described next.

## WAAS (United States)

The FAA publishes the raw WAAS broadcast daily, one file per geostationary
satellite, at:

    https://nstb.tc.faa.gov/api/archive/

Each day has its own directory named `MMDDYY` (month, day, two-digit year). The
satellite files are named `Geo<PRN>_<hex>_<GPSweek>_01`, for example
`Geo131_00b7_2451_01` for PRN 131. The active WAAS satellites are PRN 131, 133
and 135.

Download one satellite for one day and convert it with the `waas2ems` tool that
is built alongside the simulator:

    curl -O https://nstb.tc.faa.gov/api/archive/122826/Geo131_00b7_2451_01
    ../waas2ems < Geo131_00b7_2451_01 > waas131.ems

`waas2ems` reads the FAA binary records, checks the CRC of each message, and
writes EMS text. The record layout it expects is documented at the top of
`waas2ems.c`; it was worked out from the files, not from an FAA document, so if a
future file format changes, that is the place to look.

## EGNOS (Europe)

EGNOS messages are archived in EMS format already, so no conversion is needed.
The ESA EMS archive is at:

    ftp://ems.estec.esa.int/pub/

Files are organised as `PRN<nnn>/y<YYYY>/d<DDD>/h<HH>.ems` (day of year, hour).
Concatenate the hours you want into one file:

    cat h00.ems h01.ems h02.ems > egnos123.ems

## EMS line format

Each line holds one message:

    PRN YY MM DD hh mm ss type hex

where `hex` is the 250-bit message as 64 hexadecimal characters (32 bytes, the
last 6 bits are zero padding). The time is the start of the message's
transmission, in UTC, to the second. `type` is the SBAS message type, which is
redundant with the message bits and is there for readability.

## GPS ephemeris, for the combined mode

To generate GPS together with the SBAS satellite you also need a GPS broadcast
ephemeris (RINEX navigation) file for the same day. One public source that does
not require registration is ESA's archive:

    ftp://gssc.esa.int/gnss/data/daily/<YYYY>/<DDD>/brdc<DDD>0.<YY>n.gz

For example, for day 362 of 2026:

    curl -O ftp://gssc.esa.int/gnss/data/daily/2026/362/brdc3620.26n.gz
    gunzip brdc3620.26n.gz

Use a day that matches the SBAS message file, so the broadcast corrections refer
to the ephemeris being simulated.
