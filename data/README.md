# SBAS message data

`sbas-sdr-sim` needs a file of real SBAS messages to broadcast, in EMS text
format (one message per line). This folder explains how to obtain WAAS messages
from the FAA archive and convert them, and how to obtain EGNOS messages, which
are already in EMS format.

The simulator does not ship with a message file: the messages are published by
the service providers, and you pick the satellite and day you want to simulate.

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
