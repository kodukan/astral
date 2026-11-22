# Astral

A portable C99 library providing double-precision sun and moon position calculations through a simple C API.

## Files

- `astral.h` — public types, API declarations, and implementation guarded by `ASTRAL_IMPLEMENTATION`.
- `astral_vsop87d_earth.inc` — VSOP87D Earth periodic-series coefficients included by the implementation.
- `tests/astral_test.c` — small usage/example program.
- [`tests/reference_comparison.md`](tests/reference_comparison.md) — comparison results against JPL Horizons, including tested dates, locations, and differences.

The `.inc` file is a required companion to `astral.h`; keep it beside the header when compiling.

## Build and use

Define `ASTRAL_IMPLEMENTATION` in exactly one C translation unit before including the header. Other translation units include the header without that define.

```c
#define ASTRAL_IMPLEMENTATION
#include "astral.h"
```

C++ projects can include the header directly; its public function declarations use C linkage.

The implementation uses `cos()` and returns `NAN` for an invalid date, so link the math library where the platform requires it.

## Date and time conventions

`astral_date_t` represents a UTC calendar date and time. `astral_julian_date()` currently:

- Validates month, day, hour, minute, and second fields; seconds are in the range 0–59.
- Uses the proleptic Gregorian calendar, including dates before its historical adoption.
- Uses astronomical year numbering: year 0 is 1 BCE, year -1 is 2 BCE, and so on.
- Returns `NAN` for invalid input.

The result is the Julian Date for the supplied calendar date/time. `astral_sun_position()` interprets it as UT1 and estimates TT using the Espenak-Meeus Delta T polynomials. For modern observations, the JD made from UTC is a practical UT1 approximation; this neglects the small UT1−UTC offset. Before UTC existed, the proleptic Gregorian date/time is treated as a UT1-like input. Ancient Delta T is uncertain, so historical apparent positions inherit uncertainty in Earth's rotation time.

## Supported date range and accuracy

Solar and lunar position calculations accept Julian Dates from astronomical year −4000 through +4000. Dates outside this interval are rejected. The model is intended for broad historical and future coverage; accuracy can degrade by several degrees toward the interval limits, particularly for the compact Meeus lunar series. No accuracy guarantee is made outside the supported interval.

The comparison run in [`tests/reference_comparison.md`](tests/reference_comparison.md) covered eight arbitrary dates from −3977 through +2482 at five arbitrary locations. In those sampled cases, the largest local direction difference from JPL Horizons was about 0.024° for the Sun and 0.517° for the Moon. The maximum rise/set/transit difference was about 2.8 minutes. These are spot-check results, not uniform error bounds over every date in the supported interval.

## Solar calculation

### 1. Earth position from VSOP87D

The included coefficients represent the VSOP87D periodic series for Earth's heliocentric ecliptic longitude `L`, latitude `B`, and radius `R`. For each coordinate, the evaluator sums the periodic terms in each order and combines the orders as a polynomial in

```text
T = (JD_TT - 2451545.0) / 365250
```

Conceptually, each order is a sum of terms `A * cos(B + C*T)`, and the coordinate is the sum of each order multiplied by the corresponding power of `T`. VSOP87D is the spherical-coordinate solution referred to the mean ecliptic and equinox of date; its output is heliocentric and is not, by itself, the apparent geocentric position of the Sun.

### 2. From Earth's orbit to the apparent Sun

`astral_sun_position()` reverses Earth's heliocentric vector to obtain the geocentric Sun direction. It applies annual aberration and an abbreviated four-term nutation model, then rotates the apparent ecliptic coordinates to the true equator of date. It returns geocentric right ascension and declination in degrees. The compact nutation series is not the full IAU nutation model used for high-precision astrometry.

The time-scale distinction matters here: TT is used for the VSOP87D orbital evaluation, while Earth's rotation and local sky orientation depend on UT1. The implementation estimates `Delta T = TT - UT1` with the Espenak-Meeus piecewise polynomials. Accepted input dates run from the start of astronomical year -4000 through the end of year +4000. Accuracy may degrade by several degrees toward the limits of this interval. Delta T estimates in ancient periods are model-dependent and can be uncertain by minutes.

### 3. Local direction in ENU coordinates

`astral_vec3_t` is intended to use a local east-north-up coordinate frame: `x = east`, `y = north`, `z = up`. Once solar declination `δ`, observer latitude `φ`, and local hour angle `H` are known, a unit direction in this convention is:

```text
east  = -cos(δ) * sin(H)
north =  cos(φ) * sin(δ) - sin(φ) * cos(δ) * cos(H)
up    =  sin(φ) * sin(δ) + cos(φ) * cos(δ) * cos(H)
```

Angles must use consistent units in an implementation (the C math functions expect radians). The hour angle comes from local apparent sidereal time minus right ascension; observer longitude and Earth's rotation therefore enter in this conversion, not in the geocentric solar ephemeris. `astral_sun_direction()` uses the USNO approximate GMST expression and adds the equation of the equinoxes using the same abbreviated nutation series as the solar-position calculation. Observer elevation is currently unused; solar parallax and atmospheric effects are not included.

### 4. Solar events

Sunrise and sunset are observer-dependent horizon crossings, not fixed points in the Sun's orbit. For a selected solar altitude `h₀`, the corresponding hour angle magnitude satisfies:

```text
cos(H₀) = (sin(h₀) - sin(φ) * sin(δ)) / (cos(φ) * cos(δ))
```

`astral_sun_events()` uses `h₀ = -0.8333°`, accounting approximately for the Sun's apparent radius and atmospheric refraction. It first estimates solar noon as the Sun's meridian transit, then refines the rise and set times using the Sun's changing right ascension and declination. The input JD selects the local solar day, determined using the observer's east-positive longitude; returned UT1 Julian Dates can fall on an adjacent UTC date. If no horizon crossing occurs (polar day/night), it returns `ASTRAL_ERROR_NO_EVENT`, leaves sunrise and sunset as `NAN`, and still provides solar noon. Solar noon is not necessarily 12:00 on a civil clock. Observer elevation is not used, and actual refraction varies with atmospheric conditions.

### 5. Lunar position, phase, and events

`astral_moon_position()` uses a compact set of dominant terms from the Meeus lunar theory to calculate geocentric right ascension, declination, and distance. `astral_moon_direction()` applies topocentric parallax for an observer. `astral_moon_phase()` calculates the geocentric phase angle and illuminated fraction from the Sun-Earth-Moon geometry.

`astral_moon_events()` calculates moonrise, upper transit, and moonset for the local day selected by the input Julian Date. Rise and set are defined by the apparent upper limb reaching the astronomical horizon, using 34 arcminutes of horizon refraction and the Moon's semidiameter. `astral_moon_phase_events()` returns the next occurrence of each primary phase, defined by the Moon's apparent ecliptic longitude relative to the Sun at 0°, 90°, 180°, and 270°.

## API overview

- `astral_julian_date(astral_date_t)` — converts a calendar date to Julian Date and returns `NAN` for invalid fields.
- `astral_sun_position(double julian_date, astral_coords_t*)` — returns apparent geocentric right ascension and declination.
- `astral_moon_position(double julian_date, astral_moon_pos_t*)` — returns apparent geocentric right ascension, declination, and center-to-center distance in kilometers using a compact set of dominant Meeus lunar terms.
- `astral_moon_phase(double julian_date, astral_moon_phase_t*)` — returns the geocentric Sun-Moon-Earth phase angle in degrees (0° at full Moon, 180° at new Moon) and illuminated fraction from 0 to 1.
- `astral_sun_direction(double julian_date, astral_observer_t, astral_vec3_t*)` — returns a normalized local ENU unit vector. Latitude is limited to [-90°, 90°]; longitude is positive east. Elevation is reserved for future topocentric corrections.
- `astral_moon_direction(double julian_date, astral_observer_t, astral_vec3_t*)` — returns a normalized topocentric local ENU unit vector, accounting for lunar horizontal parallax and observer elevation. Latitude is limited to [-90°, 90°]; longitude is positive east.
- `astral_solar_events(double julian_date, astral_observer_t, astral_sun_events_t*)` — returns the local solar day's sunrise, meridian transit, and sunset as UT1 Julian Dates. At polar day/night, returns `ASTRAL_ERROR_NO_EVENT`; noon remains available and missing rise/set values are `NAN`.
- `astral_lunar_events(double julian_date, astral_observer_t, astral_moon_events_t*)` — returns moonrise, upper transit, and moonset for the local day as UT1 Julian Dates. A missing event is `NAN`; returns `ASTRAL_ERROR_NO_EVENT` if any of the three does not occur during that day.
- `astral_moon_phase_events(double julian_date, astral_moon_phase_events_t*)` — returns the next new, first-quarter, full, and last-quarter instants as UT1 Julian Dates.

The Sun and Moon position/phase/direction functions interpret their Julian Date as UT1; a Julian Date made from modern UTC is a practical approximation. Historical dates use estimated Delta T. Solar direction and event calculations currently ignore observer elevation and solar parallax. Lunar direction applies topocentric parallax and observer elevation.

## Calculation references

- Bretagnon, P. & Francou, G. (1988), “Planetary theories in rectangular and spherical variables: VSOP87 solutions,” *Astronomy and Astrophysics*, 202, 309–315. [Paper (ADS scan)](https://articles.adsabs.harvard.edu/pdf/1988A%26A...202..309B).
- IMCCE, [VSOP87 data archive](https://ftp.imcce.fr/pub/ephem/planets/vsop87/). This archive provides the reference coefficient files, including the Earth VSOP87D source series used to prepare the included coefficients.
- Centre de Données astronomiques de Strasbourg, [catalog record VI/81: Planetary Solutions VSOP87](https://cdsarc.cds.unistra.fr/viz-bin/ReadMe/VI/81?format=html&tex=true), describing the published VSOP87 data collection.
- U.S. Naval Observatory, [Converting Between Julian Dates and Gregorian Calendar Dates](https://aa.usno.navy.mil/faq/JD_formula), a reference for Julian Date conventions and calendar conversion.
- Espenak & Meeus, NASA Technical Publication 2009-214174, [Five Millennium Canon of Solar Eclipses: Delta T polynomial](https://eclipse.gsfc.nasa.gov/5MCSE/TP2009-214174.pdf), basis for the estimated TT−UT1 correction.
- U.S. Naval Observatory, [Circular 181: Nutation Series Evaluation](https://aa.usno.navy.mil/publications/Circular_181), background for nutation in longitude and obliquity.
- U.S. Naval Observatory, [Computing Approximate Sidereal Time](https://aa.usno.navy.mil/faq/GAST), source for the approximate GMST, equation-of-equinoxes, and local longitude formulas used by `astral_sun_direction()`.
- U.S. Naval Observatory, [Rise, Set, and Twilight Definitions](https://aa.usno.navy.mil/faq/RST_defs), definition of apparent upper-limb moonrise and moonset.
- U.S. Naval Observatory, [Phases of the Moon and Percent Illuminated](https://aa.usno.navy.mil/faq/moon_phases), definitions of primary lunar phases by ecliptic longitude and illuminated fraction.
- Reda & Andreas, NREL, [Solar Position Algorithm for Solar Radiation Applications](https://docs.nlr.gov/docs/fy08osti/34302.pdf), a detailed reference for solar apparent position, transit and rise/set calculations, and the conventional -0.8333° apparent horizon altitude.

## License

See [LICENSE](LICENSE).
