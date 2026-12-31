# SBAS-SDR-SIM

*An open-source SBAS signal simulator with configurable corrections and
integrity for security research.*

SBAS-SDR-SIM generates a Satellite Based Augmentation System (SBAS) L1 baseband
signal, which can be converted to RF with a software-defined radio such as
[ADALM-Pluto](https://wiki.analog.com/university/tools/pluto),
[bladeRF](http://nuand.com/), [HackRF](https://github.com/greatscottgadgets/hackrf) or
[USRP](http://www.ettus.com/). It can generate the SBAS satellite on its own, or
together with the GPS L1 C/A constellation so that a receiver gets a position fix
and the SBAS corrections in the same stream.

The SBAS signal carries real broadcast messages that you download from a service
provider's archive (WAAS or EGNOS), so the message content — satellite
positions, ionospheric corrections and integrity data — is the genuine broadcast
for the day you choose, not synthesized.

Existing open-source SBAS generation (e.g.
[multi-sdr-gps-sim](https://github.com/Mictronics/multi-sdr-gps-sim)) synthesizes
static, zero corrections with fixed integrity bounds; SBAS-SDR-SIM instead
replays the genuine broadcast — real corrections, ionospheric grid and integrity
data — and lets you modify the message stream for integrity and security
experiments (see [Research use](#research-use)).

This tool is built on [gps-sdr-sim](https://github.com/osqzss/gps-sdr-sim) by
Takuji Ebinuma, in the same spirit as
[galileo-sdr-sim](https://github.com/harshadms/galileo-sdr-sim): the GPS signal
generation, the I/Q output and the SDR players are reused as they are, and the
SBAS L1 data layer and geostationary satellite model are added on top.

## Decoding and verification

The companion decoder is [GNSS-SDR](https://gnss-sdr.org/), which added SBAS L1
reception in [version 0.0.22](https://github.com/gnss-sdr/gnss-sdr/blob/main/docs/CHANGELOG.md)
(October 2026): it acquires, tracks and decodes EGNOS and WAAS L1 (PRN 120–138),
checks the CRC-24Q of every frame, and can dump the decoded messages to a text
file. A configuration that does this is provided in
[`gnss-sdr-conf/gnss-sdr_gps_sbas.conf`](gnss-sdr-conf/gnss-sdr_gps_sbas.conf).

Running that configuration on a file from this simulator, the messages GNSS-SDR
decodes match the messages that were simulated, line for line. This is the test
the project is built against: encode a real message stream, play it through the
decoder, and get the same stream back.

<!-- TODO: add a GNSS-SDR tracking/decode screenshot here, e.g.
![GNSS-SDR tracking SBAS PRN 131](docs/gnss-sdr-sbas.png)
-->

Note that GNSS-SDR does not yet use SBAS satellites as ranging sources, so the
check is that the SBAS signal acquires, tracks and decodes correctly, not that it
changes the GPS position solution.

## Building

```
$ make
```

This builds two programs:

- `sbas-sdr-sim`, the signal generator.
- `waas2ems`, a converter from the FAA WAAS archive format to EMS text.

To build by hand:

```
$ gcc gpssim.c sbas.c -lm -O3 -o sbas-sdr-sim
$ gcc waas2ems.c sbas.c -o waas2ems
```

## Getting the SBAS messages

The repository ships one full day of real WAAS PRN 131 messages and a matching
GPS ephemeris under [`data/`](data), so you can run the simulator right away:

```
$ gunzip -k data/waas_prn131_2026-12-28.ems.gz data/brdc3620.26n.gz
```

See [`data/README.md`](data/README.md) for how to download other WAAS messages
from the FAA archive and convert them with `waas2ems`, how to get EGNOS messages
(the same archive mirrors EGNOS PRN 123 and 136), and how to get a matching GPS
ephemeris file. In short, for a different WAAS day:

```
$ curl -O https://nstb.tc.faa.gov/api/archive/122826/Geo131_00b7_2451_01
$ ./waas2ems < Geo131_00b7_2451_01 > waas131.ems
```

## Generating the signal

The SBAS satellite together with the GPS constellation, at a static location:

```
$ ./sbas-sdr-sim -e brdc3620.26n -w waas131.ems -l 33.2,-87.5,50 -t 2026/12/28,12:00:00 -d 120
```

The SBAS satellite on its own, by leaving out the ephemeris file:

```
$ ./sbas-sdr-sim -w waas131.ems -l 33.2,-87.5,50 -t 2026/12/28,12:00:00 -d 120
```

The GPS constellation on its own, by leaving out the message file, which is the
original gps-sdr-sim behaviour:

```
$ ./sbas-sdr-sim -e brdc3620.26n -l 33.2,-87.5,50 -d 120
```

The start time must fall within the span of the SBAS message file, and for the
combined mode within the ephemeris file as well. The message file sets the SBAS
satellite's position from its message type 9, so it must contain at least one.

```
Usage: sbas-sdr-sim [options]
Options:
  -e <gps_nav>     RINEX navigation file for GPS ephemerides (omit to generate the SBAS satellite only)
  -w <sbas_msg>    SBAS message file in EMS format (omit to generate the GPS satellites only)
  -u <user_motion> User motion file in ECEF x, y, z format (dynamic mode)
  -x <user_motion> User motion file in lat, lon, height format (dynamic mode)
  -g <nmea_gga>    NMEA GGA stream (dynamic mode)
  -c <location>    ECEF X,Y,Z in meters (static mode) e.g. 3967283.15,1022538.18,4872414.48
  -l <location>    Lat,Lon,Hgt (static mode) e.g. 33.2,-87.5,50
  -L <wnslf,dn,dtslf> User leap future event in GPS week number, day number, next leap second e.g. 2347,3,19
  -t <date,time>   Scenario start time YYYY/MM/DD,hh:mm:ss
  -T <date,time>   Overwrite TOC and TOE to scenario start time
  -d <duration>    Duration [sec] (dynamic mode max: 300, static mode max: 86400)
  -o <output>      I/Q sampling data file (default: gpssim.bin ; use - for stdout)
  -s <frequency>   Sampling frequency [Hz] (default: 2600000)
  -b <iq_bits>     I/Q data format [1/8/16] (default: 16)
  -i               Disable ionospheric delay for spacecraft scenario
  -p [fixed_gain]  Disable path loss and hold power level constant
  -v               Show details about simulated channels
```

## Verifying the output

With an SBAS-capable GNSS-SDR build, decode the file and compare the dump against
the input:

```
$ gnss-sdr --config_file=gnss-sdr-conf/gnss-sdr_gps_sbas.conf --signal_source=gpssim.bin
$ # GNSS-SDR writes the decoded messages to sbas_messages_PRN131.ems
```

The hex payloads in `sbas_messages_PRN131.ems` are a contiguous slice of
`waas131.ems`, starting a few seconds in (the time the receiver takes to acquire
and lock).

## Research use

Because the messages come from a file, the stream can be modified before
encoding — altered corrections, deflated integrity bounds, forged message
content — which makes the simulator an instrument for SBAS integrity and
message-forgery research that cannot be conducted on the live broadcast.
Transmit conducted-only, as below.

## Transmitting the samples

The output file is identical in format to gps-sdr-sim, so the same players and
SDR commands apply. See the player directory and the examples below. Connect the
SDR to the receiver under test through a DC block and a fixed 50–60 dB
attenuator, and never radiate over the air.

#### ADALM-Pluto (PlutoSDR):

```
> plutoplayer -t gpssim.bin
```

#### HackRF:

```
> sbas-sdr-sim -w waas131.ems -l 33.2,-87.5,50 -b 8
> hackrf_transfer -t gpssim.bin -f 1575420000 -s 2600000 -a 1 -x 0
```

#### BladeRF:

```
> bladeRF-cli -s bladerf.script
```

## License

The GPS signal generation is Copyright &copy; 2015–2025 Takuji Ebinuma and is
distributed under the [MIT License](http://www.opensource.org/licenses/mit-license.php).
The SBAS additions in `sbas.c`, `sbas.h` and `waas2ems.c` are released under the
same MIT License. The SBAS message layer follows the public specification RTCA DO-229 / ICAO SARPs Annex 10.
