# Astral comparison run

This report compares the project output at the eight requested instants and five named locations (40 combinations) with NASA/JPL Horizons observer ephemerides. The project test driver uses the requested date/time as UTC, proleptic Gregorian input and zero elevation for each site. Approximate city-center coordinates were used: Cairo 30.0444°N, 31.2357°E; Paris 48.8566°N, 2.3522°E; Toronto 43.6532°N, 79.3832°W; Tokyo 35.6762°N, 139.6503°E; Sydney 33.8688°S, 151.2093°E. The resulting Julian dates were sent directly to Horizons, avoiding calendar-label ambiguity for ancient dates.

## Summary

All eight public calculations returned success for all 40 combinations. The direction checks use topocentric, airless JPL azimuth/elevation transformed to local east-north-up vectors. Sun and Moon right ascension/declination, lunar distance, phase angle, and illumination are compared with geocentric JPL results.

| Quantity | Mean absolute difference | Largest absolute difference |
| --- | ---: | ---: |
| Sun right ascension | 0.00555° | 0.02001° |
| Sun declination | 0.00127° | 0.00487° |
| Local Sun direction | 0.00652° | 0.02355° |
| Moon right ascension | 0.10515° | 0.49168° |
| Moon declination | 0.02848° | 0.14186° |
| Moon distance | 42.42 km | 151.66 km |
| Lunar phase angle | 0.10043° | 0.48680° |
| Illuminated fraction | 0.000602 | 0.003293 |
| Local Moon direction | 0.10731° | 0.51658° |

The largest differences in the geocentric lunar quantities occurred at the −3977-07-11 input. Across the four next-phase outputs for each input date (32 comparisons total), phase-event times differed from JPL by a mean absolute 12.09 minutes and a maximum absolute 57.82 minutes, also at −3977-07-11. JPL phase-event times were derived by interpolating the geocentric apparent ecliptic-longitude crossing, using six-hour samples around the project-predicted events.

| Local event | Mean absolute difference | Largest absolute difference |
| --- | ---: | ---: |
| Sunrise | 0.023 min | 0.093 min |
| Solar noon | 0.023 min | 0.091 min |
| Sunset | 0.037 min | 0.138 min |
| Moonrise | 0.486 min | 2.787 min |
| Lunar transit | 0.438 min | 2.051 min |
| Moonset | 0.391 min | 2.481 min |

All 240 local-event comparisons were bracketed. Sunrise/sunset and moonrise/moonset references were interpolated from JPL topocentric altitude samples around each calculated event, using the same standard horizon conventions as the project (solar center at −0.8333°; lunar center adjusted for 34′ refraction and lunar semidiameter). Transit references came from JPL local apparent hour angle crossings. Ancient UT1/Delta-T and Earth-orientation estimates still limit how literally historical civil clock times should be interpreted.

## Files

- `reference_comparison.csv`: all 40 input/location rows, model values, JPL references, and differences.
- `phase_event_comparison.csv`: all 32 next-phase event comparisons.
- `local_event_comparison.csv`: all 240 local rise, set, and transit comparisons.

## Date/location results

Differences below are project output minus the JPL reference. Direction differences are angular separations; distance, angle, and illumination differences are signed.

| Date/time (UTC) | Location | Sun ΔRA / ΔDec | Sun dir. Δ | Moon ΔRA / ΔDec | Moon dir. Δ | Moon distance Δ | Phase angle Δ | Illumination Δ |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 2482-01-01 13:31 | Cairo | 0.0168° / 0.0013° | 0.0173° | 0.1664° / 0.0348° | 0.1648° | -34.5 km | -0.1477° | 0.00088 |
| 2482-01-01 13:31 | Paris | 0.0168° / 0.0013° | 0.0165° | 0.1664° / 0.0348° | 0.1642° | -34.5 km | -0.1477° | 0.00088 |
| 2482-01-01 13:31 | Toronto | 0.0168° / 0.0013° | 0.0142° | 0.1664° / 0.0348° | 0.1629° | -34.5 km | -0.1477° | 0.00088 |
| 2482-01-01 13:31 | Tokyo | 0.0168° / 0.0013° | 0.0161° | 0.1664° / 0.0348° | 0.1663° | -34.5 km | -0.1477° | 0.00088 |
| 2482-01-01 13:31 | Sydney | 0.0168° / 0.0013° | 0.0157° | 0.1664° / 0.0348° | 0.1654° | -34.5 km | -0.1477° | 0.00088 |
| 2015-09-05 17:57 | Cairo | 0.0000° / -0.0000° | 0.0033° | 0.0075° / -0.0004° | 0.0082° | 26.3 km | 0.0070° | -0.00006 |
| 2015-09-05 17:57 | Paris | 0.0000° / -0.0000° | 0.0034° | 0.0075° / -0.0004° | 0.0083° | 26.3 km | 0.0070° | -0.00006 |
| 2015-09-05 17:57 | Toronto | 0.0000° / -0.0000° | 0.0020° | 0.0075° / -0.0004° | 0.0081° | 26.3 km | 0.0070° | -0.00006 |
| 2015-09-05 17:57 | Tokyo | 0.0000° / -0.0000° | 0.0016° | 0.0075° / -0.0004° | 0.0082° | 26.3 km | 0.0070° | -0.00006 |
| 2015-09-05 17:57 | Sydney | 0.0000° / -0.0000° | 0.0013° | 0.0075° / -0.0004° | 0.0082° | 26.3 km | 0.0070° | -0.00006 |
| 1975-06-21 02:05 | Cairo | -0.0000° / 0.0000° | 0.0018° | 0.0141° / -0.0021° | 0.0143° | -16.5 km | -0.0132° | 0.00008 |
| 1975-06-21 02:05 | Paris | -0.0000° / 0.0000° | 0.0022° | 0.0141° / -0.0021° | 0.0144° | -16.5 km | -0.0132° | 0.00008 |
| 1975-06-21 02:05 | Toronto | -0.0000° / 0.0000° | 0.0029° | 0.0141° / -0.0021° | 0.0143° | -16.5 km | -0.0132° | 0.00008 |
| 1975-06-21 02:05 | Tokyo | -0.0000° / 0.0000° | 0.0007° | 0.0141° / -0.0021° | 0.0141° | -16.5 km | -0.0132° | 0.00008 |
| 1975-06-21 02:05 | Sydney | -0.0000° / 0.0000° | 0.0022° | 0.0141° / -0.0021° | 0.0143° | -16.5 km | -0.0132° | 0.00008 |
| 1611-03-12 13:22 | Cairo | 0.0002° / 0.0001° | 0.0020° | 0.0007° / 0.0053° | 0.0053° | 1.3 km | 0.0033° | 0.00001 |
| 1611-03-12 13:22 | Paris | 0.0002° / 0.0001° | 0.0020° | 0.0007° / 0.0053° | 0.0053° | 1.3 km | 0.0033° | 0.00001 |
| 1611-03-12 13:22 | Toronto | 0.0002° / 0.0001° | 0.0025° | 0.0007° / 0.0053° | 0.0053° | 1.3 km | 0.0033° | 0.00001 |
| 1611-03-12 13:22 | Tokyo | 0.0002° / 0.0001° | 0.0015° | 0.0007° / 0.0053° | 0.0052° | 1.3 km | 0.0033° | 0.00001 |
| 1611-03-12 13:22 | Sydney | 0.0002° / 0.0001° | 0.0014° | 0.0007° / 0.0053° | 0.0053° | 1.3 km | 0.0033° | 0.00001 |
| 1079-02-22 11:14 | Cairo | -0.0013° / -0.0005° | 0.0019° | -0.0217° / 0.0018° | 0.0211° | -56.0 km | 0.0193° | -0.00006 |
| 1079-02-22 11:14 | Paris | -0.0013° / -0.0005° | 0.0029° | -0.0217° / 0.0018° | 0.0212° | -56.0 km | 0.0193° | -0.00006 |
| 1079-02-22 11:14 | Toronto | -0.0013° / -0.0005° | 0.0040° | -0.0217° / 0.0018° | 0.0215° | -56.0 km | 0.0193° | -0.00006 |
| 1079-02-22 11:14 | Tokyo | -0.0013° / -0.0005° | 0.0008° | -0.0217° / 0.0018° | 0.0218° | -56.0 km | 0.0193° | -0.00006 |
| 1079-02-22 11:14 | Sydney | -0.0013° / -0.0005° | 0.0022° | -0.0217° / 0.0018° | 0.0217° | -56.0 km | 0.0193° | -0.00006 |
| 0332-04-25 21:45 | Cairo | 0.0019° / 0.0008° | 0.0025° | 0.0311° / -0.0223° | 0.0376° | -39.2 km | -0.0346° | 0.00018 |
| 0332-04-25 21:45 | Paris | 0.0019° / 0.0008° | 0.0032° | 0.0311° / -0.0223° | 0.0376° | -39.2 km | -0.0346° | 0.00018 |
| 0332-04-25 21:45 | Toronto | 0.0019° / 0.0008° | 0.0031° | 0.0311° / -0.0223° | 0.0372° | -39.2 km | -0.0346° | 0.00018 |
| 0332-04-25 21:45 | Tokyo | 0.0019° / 0.0008° | 0.0025° | 0.0311° / -0.0223° | 0.0368° | -39.2 km | -0.0346° | 0.00018 |
| 0332-04-25 21:45 | Sydney | 0.0019° / 0.0008° | 0.0014° | 0.0311° / -0.0223° | 0.0368° | -39.2 km | -0.0346° | 0.00018 |
| -1324-11-02 10:09 | Cairo | 0.0041° / -0.0025° | 0.0028° | 0.1081° / -0.0194° | 0.0990° | 13.9 km | -0.0916° | 0.00025 |
| -1324-11-02 10:09 | Paris | 0.0041° / -0.0025° | 0.0019° | 0.1081° / -0.0194° | 0.0984° | 13.9 km | -0.0916° | 0.00025 |
| -1324-11-02 10:09 | Toronto | 0.0041° / -0.0025° | 0.0013° | 0.1081° / -0.0194° | 0.0971° | 13.9 km | -0.0916° | 0.00025 |
| -1324-11-02 10:09 | Tokyo | 0.0041° / -0.0025° | 0.0046° | 0.1081° / -0.0194° | 0.0977° | 13.9 km | -0.0916° | 0.00025 |
| -1324-11-02 10:09 | Sydney | 0.0041° / -0.0025° | 0.0060° | 0.1081° / -0.0194° | 0.0983° | 13.9 km | -0.0916° | 0.00025 |
| -3977-07-11 19:44 | Cairo | 0.0200° / 0.0049° | 0.0232° | 0.4917° / -0.1419° | 0.5094° | -151.7 km | -0.4868° | 0.00329 |
| -3977-07-11 19:44 | Paris | 0.0200° / 0.0049° | 0.0235° | 0.4917° / -0.1419° | 0.5128° | -151.7 km | -0.4868° | 0.00329 |
| -3977-07-11 19:44 | Toronto | 0.0200° / 0.0049° | 0.0228° | 0.4917° / -0.1419° | 0.5166° | -151.7 km | -0.4868° | 0.00329 |
| -3977-07-11 19:44 | Tokyo | 0.0200° / 0.0049° | 0.0201° | 0.4917° / -0.1419° | 0.5043° | -151.7 km | -0.4868° | 0.00329 |
| -3977-07-11 19:44 | Sydney | 0.0200° / 0.0049° | 0.0194° | 0.4917° / -0.1419° | 0.5032° | -151.7 km | -0.4868° | 0.00329 |

## Reference sources

- [NASA/JPL Horizons API documentation](https://ssd-api.jpl.nasa.gov/doc/horizons.html)
- [NASA/JPL Horizons manual](https://ssd.jpl.nasa.gov/horizons/manual.html)
- [JPL DE440/DE441 ephemerides paper](https://ssd.jpl.nasa.gov/doc/Park.2021.AJ.DE440.pdf)
