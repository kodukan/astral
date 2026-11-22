#ifndef ASTRAL_H
#define ASTRAL_H

typedef struct astral_date_t {
    int year, month, day;
    int hour, minute, second;
} astral_date_t;

typedef struct astral_observer_t {
    double latitude;  // Degrees, positive north
    double longitude; // Degrees, positive east
    double elevation; // Meters above sea level
} astral_observer_t;

typedef struct astral_vec3_t {
    double x, y, z; // x:East, y:North, z:Up (ENU coordinate system)
} astral_vec3_t;

typedef struct astral_coords_t {
    double right_ascension; // Degrees, [0, 360)
    double declination;     // Degrees, [-90, 90]
} astral_coords_t;

typedef struct astral_moon_pos_t {
    double right_ascension; // Degrees, [0, 360)
    double declination;     // Degrees, [-90, 90]
    double distance_km;     // Geocentric center-to-center distance
} astral_moon_pos_t;

typedef struct astral_moon_phase_t {
    double phase_angle_degrees;  // Sun-Moon-Earth angle: 0 full, 180 new
    double illuminated_fraction; // [0, 1]
} astral_moon_phase_t;

typedef struct astral_sun_events_t {
    double sunrise_julian_date;    // UT1; NAN if no sunrise
    double solar_noon_julian_date; // UT1
    double sunset_julian_date;     // UT1; NAN if no sunset
} astral_sun_events_t;

typedef struct astral_moon_events_t {
    double moonrise_julian_date;      // UT1; NAN if no moonrise
    double lunar_transit_julian_date; // UT1; NAN if no transit
    double moonset_julian_date;       // UT1; NAN if no moonset
} astral_moon_events_t;

typedef struct astral_moon_phase_events_t {
    double next_new_moon_julian_date;      // UT1
    double next_first_quarter_julian_date; // UT1
    double next_full_moon_julian_date;     // UT1
    double next_last_quarter_julian_date;  // UT1
} astral_moon_phase_events_t;

#define ASTRAL_PI                 3.14159265358979323846
#define ASTRAL_DEGREES_TO_RADIANS (ASTRAL_PI / 180.0)
#define ASTRAL_RADIANS_TO_DEGREES (180.0 / ASTRAL_PI)

#define ASTRAL_SUCCESS             0
#define ASTRAL_ERROR_INVALID_DATE  -1
#define ASTRAL_ERROR_INVALID_INPUT -2
#define ASTRAL_ERROR_NULL_POINTER  -3
#define ASTRAL_ERROR_NO_EVENT      -4

#if defined(__cplusplus)
extern "C" {
#endif

double astral_julian_date(astral_date_t date);

// Returns apparent geocentric RA/Dec in degrees; input is JD(UT1),
// with UTC treated as a practical modern approximation. Supported years:
// -4000..4000. Accuracy may degrade by several degrees toward the limits.
int astral_sun_position(double julian_date, astral_coords_t* coordinates);

// Returns apparent geocentric RA/Dec and distance; input is JD(UT1). Uses
// the Meeus lunar periodic series and supports years -4000..4000. Accuracy
// may degrade by several degrees toward the limits.
int astral_moon_position(double julian_date, astral_moon_pos_t* position);

// Returns the geocentric phase angle and illuminated fraction; input is JD(UT1).
int astral_moon_phase(double julian_date, astral_moon_phase_t* phase);

// Returns a normalized local east-north-up direction; latitude/longitude are
// degrees.
int astral_sun_direction(double julian_date, astral_observer_t observer, astral_vec3_t* direction);

// Returns a normalized topocentric local ENU direction, including lunar
// horizontal parallax. Latitude/longitude are degrees; elevation is meters.
int astral_moon_direction(double julian_date, astral_observer_t observer, astral_vec3_t* direction);

// Calculates apparent sunrise, transit (solar noon), and sunset for the local
// solar day.
int astral_solar_events(double julian_date, astral_observer_t observer, astral_sun_events_t* events);

// Calculates moonrise, upper transit, and moonset for the local lunar day.
int astral_lunar_events(double julian_date, astral_observer_t observer, astral_moon_events_t* events);

// Calculates the next occurrence of each primary lunar phase after julian_date.
int astral_moon_phase_events(double julian_date, astral_moon_phase_events_t* events);

#if defined(__cplusplus)
}
#endif

#ifdef ASTRAL_IMPLEMENTATION

#include <math.h>
#include <stdint.h>
#include <stddef.h>

typedef struct astral_vsop_term_t {
    double amplitude;
    double phase;
    double frequency;
} astral_vsop_term_t;

typedef struct astral_vsop_series_t {
    const astral_vsop_term_t* terms;
    size_t count;
} astral_vsop_series_t;

#include "astral_vsop87d_earth.inc"

// Mathematical floor division.
// C integer division truncates toward zero, so negative values need special
// handling.
static int64_t astral_floor_div(int64_t a, int64_t b)
{
    int64_t q = a / b;
    int64_t r = a % b;

    if (r < 0) q--;

    return q;
}

// Evaluate one VSOP87 periodic series.
static double astral_vsop_evaluate_series(const astral_vsop_series_t* series, double t)
{
    double sum = 0.0;
    for (size_t i = 0; i < series->count; i++)
    {
        const astral_vsop_term_t* term = &series->terms[i];
        sum += term->amplitude * cos(term->phase + term->frequency * t);
    }

    return sum;
}

// Evaluate a complete VSOP87 coordinate.
static double astral_vsop_evaluate_coordinate(const astral_vsop_series_t* series, size_t order_count, double t)
{
    double value = 0.0;
    double t_power = 1.0;
    for (size_t i = 0; i < order_count; i++)
    {
        value += astral_vsop_evaluate_series(&series[i], t) * t_power;
        t_power *= t;
    }

    return value;
}

// Check whether a year is a leap year in the Gregorian calendar.
static int astral_is_leap_year(int year)
{
    return (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
}

// Return the number of days in a month.
static int astral_days_in_month(int year, int month)
{
    static const int days[] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };

    if (month < 1 || month > 12) return 0;
    if (month == 2 && astral_is_leap_year(year)) return 29;

    return days[month - 1];
}

// Convert a Gregorian calendar date to days since 1970-01-01.
static int64_t astral_days_from_civil(int year, int month, int day)
{
    int64_t y = year;
    int64_t m = month;

    y -= (m <= 2);

    int64_t era = astral_floor_div(y, 400);
    int64_t year_of_era = y - era * 400;

    int64_t adjusted_month = m + (m > 2 ? -3 : 9);
    int64_t day_of_year = (153 * adjusted_month + 2) / 5 + day - 1;
    int64_t day_of_era = year_of_era * 365 + year_of_era / 4 - year_of_era / 100 + day_of_year;

    return era * 146097 + day_of_era - 719468;
}

static void astral_earth_position(double jd_tt, double* longitude, double* latitude, double* radius)
{
    double t = (jd_tt - 2451545.0) / 365250.0;

    *longitude = astral_vsop_evaluate_coordinate(astral_vsop_l, sizeof(astral_vsop_l) / sizeof(astral_vsop_l[0]), t);
    *latitude = astral_vsop_evaluate_coordinate(astral_vsop_b, sizeof(astral_vsop_b) / sizeof(astral_vsop_b[0]), t);
    *radius = astral_vsop_evaluate_coordinate(astral_vsop_r, sizeof(astral_vsop_r) / sizeof(astral_vsop_r[0]), t);
}

// Estimate Delta T = TT - UT1 in seconds using the Espenak-Meeus polynomials.
// This is intended for historical/ancient dates, not precision timekeeping.
static double astral_delta_t_seconds(double year)
{
    double t, u;

    if (year < -500.0)
    {
        u = (year - 1820.0) / 100.0;
        return -20.0 + 32.0 * u * u;
    }
    else if (year < 500.0)
    {
        u = year / 100.0;
        return 10583.6 - 1014.41 * u + 33.78311 * pow(u, 2) - 5.952053 * pow(u, 3) - 0.1798452 * pow(u, 4) +
               0.022174192 * pow(u, 5) + 0.0090316521 * pow(u, 6);
    }
    else if (year < 1600.0)
    {
        u = (year - 1000.0) / 100.0;
        return 1574.2 - 556.01 * u + 71.23472 * pow(u, 2) + 0.319781 * pow(u, 3) - 0.8503463 * pow(u, 4) -
               0.005050998 * pow(u, 5) + 0.0083572073 * pow(u, 6);
    }
    else if (year < 1700.0)
    {
        t = year - 1600.0;
        return 120.0 - 0.9808 * t - 0.01532 * t * t + t * t * t / 7129.0;
    }
    else if (year < 1800.0)
    {
        t = year - 1700.0;
        return 8.83 + 0.1603 * t - 0.0059285 * t * t + 0.00013336 * t * t * t - t * t * t * t / 1174000.0;
    }
    else if (year < 1860.0)
    {
        t = year - 1800.0;
        return 13.72 - 0.332447 * t + 0.0068612 * pow(t, 2) + 0.0041116 * pow(t, 3) - 0.00037436 * pow(t, 4) +
               0.0000121272 * pow(t, 5) - 0.0000001699 * pow(t, 6) + 0.000000000875 * pow(t, 7);
    }
    else if (year < 1900.0)
    {
        t = year - 1860.0;
        return 7.62 + 0.5737 * t - 0.251754 * pow(t, 2) + 0.01680668 * pow(t, 3) - 0.0004473624 * pow(t, 4) +
               pow(t, 5) / 233174.0;
    }
    else if (year < 1920.0)
    {
        t = year - 1900.0;
        return -2.79 + 1.494119 * t - 0.0598939 * pow(t, 2) + 0.0061966 * pow(t, 3) - 0.000197 * pow(t, 4);
    }
    else if (year < 1941.0)
    {
        t = year - 1920.0;
        return 21.20 + 0.84493 * t - 0.076100 * pow(t, 2) + 0.0020936 * pow(t, 3);
    }
    else if (year < 1961.0)
    {
        t = year - 1950.0;
        return 29.07 + 0.407 * t - t * t / 233.0 + pow(t, 3) / 2547.0;
    }
    else if (year < 1986.0)
    {
        t = year - 1975.0;
        return 45.45 + 1.067 * t - t * t / 260.0 - pow(t, 3) / 718.0;
    }
    else if (year < 2005.0)
    {
        t = year - 2000.0;
        return 63.86 + 0.3345 * t - 0.060374 * pow(t, 2) + 0.0017275 * pow(t, 3) + 0.000651814 * pow(t, 4) +
               0.00002373599 * pow(t, 5);
    }
    else if (year < 2050.0)
    {
        t = year - 2000.0;
        return 62.92 + 0.32217 * t + 0.005589 * t * t;
    }
    else if (year < 2150.0)
    {
        u = (year - 1820.0) / 100.0;
        return -20.0 + 32.0 * u * u - 0.5628 * (2150.0 - year);
    }
    else
    {
        u = (year - 1820.0) / 100.0;
        return -20.0 + 32.0 * u * u;
    }
}

static double astral_decimal_year_from_jd(double jd_ut1)
{
    int year = (int)floor(2000.0 + (jd_ut1 - 2451545.0) / 365.2425);
    double year_start = 2440587.5 + (double)astral_days_from_civil(year, 1, 1);
    double next_year_start = 2440587.5 + (double)astral_days_from_civil(year + 1, 1, 1);

    while (jd_ut1 < year_start)
    {
        year--;
        next_year_start = year_start;
        year_start = 2440587.5 + (double)astral_days_from_civil(year, 1, 1);
    }
    while (jd_ut1 >= next_year_start)
    {
        year++;
        year_start = next_year_start;
        next_year_start = 2440587.5 + (double)astral_days_from_civil(year + 1, 1, 1);
    }

    return year + (jd_ut1 - year_start) / (next_year_start - year_start);
}

static double astral_degrees_to_radians(double degrees)
{
    return degrees * ASTRAL_DEGREES_TO_RADIANS;
}

static double astral_radians_to_degrees(double radians)
{
    return radians * ASTRAL_RADIANS_TO_DEGREES;
}

static double astral_wrap_degrees(double degrees)
{
    degrees = fmod(degrees, 360.0);
    return degrees < 0.0 ? degrees + 360.0 : degrees;
}

typedef struct astral_moon_term_t {
    int d, m, moon_m, f;
    double longitude, distance, latitude;
} astral_moon_term_t;

// Dominant terms from the Meeus lunar longitude/distance and latitude series.
// Longitude is in microdegrees, distance in meters, and latitude in
// microdegrees. Terms omitted from this compact implementation are smaller.
static const astral_moon_term_t astral_lunar_terms[] = {
    { 0, 0, 1, 0, 6288774, -20905355, 0 }, { 2, 0, -1, 0, 1274027, -3699111, 0 }, { 2, 0, 0, 0, 658314, -2955968, 0 },
    { 0, 0, 2, 0, 213618, -569925, 0 },    { 0, 1, 0, 0, -185116, 48888, 0 },     { 0, 0, 0, 2, -114332, -3149, 0 },
    { 2, 0, -2, 0, 58793, 246158, 0 },     { 2, -1, -1, 0, 57066, -152138, 0 },   { 2, 0, 1, 0, 53322, -170733, 0 },
    { 2, -1, 0, 0, 45758, -204586, 0 },    { 0, 1, -1, 0, -40923, -129620, 0 },   { 1, 0, 0, 0, -34720, 108743, 0 },
    { 0, 1, 1, 0, -30383, 104755, 0 },     { 2, 0, 0, -2, 15327, 10321, 0 },      { 0, 0, 1, 2, -12528, 0, 0 },
    { 0, 0, 1, -2, 10980, 79661, 0 },      { 4, 0, -1, 0, 10675, -34782, 0 },     { 0, 0, 3, 0, 10034, -23210, 0 },
    { 4, 0, -2, 0, 8548, -21636, 0 },      { 2, 1, -1, 0, -7888, 24208, 0 },      { 0, 0, 0, 1, 0, 0, 5128122 },
    { 0, 0, 1, 1, 0, 0, 280602 },          { 0, 0, 1, -1, 0, 0, 277693 },         { 2, 0, 0, -1, 0, 0, 173237 },
    { 2, 0, -1, 1, 0, 0, 55413 },          { 2, 0, -1, -1, 0, 0, 46271 },         { 2, 0, 0, 1, 0, 0, 32573 },
    { 0, 0, 2, 1, 0, 0, 17198 },           { 2, 0, 1, -1, 0, 0, 9266 },           { 0, 0, 2, -1, 0, 0, 8822 },
    { 2, -1, 0, -1, 0, 0, 8216 },          { 2, 0, -2, -1, 0, 0, 4324 },          { 2, 0, 1, 1, 0, 0, 4200 },
    { 2, 1, 0, -1, 0, 0, -3359 },          { 2, -1, -1, 1, 0, 0, 2463 },          { 2, -1, 0, 1, 0, 0, 2211 },
    { 2, -1, -1, -1, 0, 0, 2065 },         { 0, 1, -1, -1, 0, 0, -1870 },         { 4, 0, -1, -1, 0, 0, 1828 },
    { 0, 1, 0, 1, 0, 0, -1794 },
};

static void astral_nutation_angles(double jd_tt, double* delta_psi, double* delta_epsilon, double* mean_obliquity);

// Calculate apparent geocentric lunar equatorial coordinates and distance.
int astral_moon_position(double julian_date, astral_moon_pos_t* position)
{
    const double min_jd = 2440587.5 + (double)astral_days_from_civil(-4000, 1, 1);
    const double max_jd = 2440587.5 + (double)astral_days_from_civil(4001, 1, 1);
    const size_t term_count = sizeof(astral_lunar_terms) / sizeof(astral_lunar_terms[0]);
    double delta_t, jd_tt, t, l_prime, d, m, moon_m, f, e;
    double sum_longitude = 0.0, sum_distance = 0.0, sum_latitude = 0.0;
    double a1, a2, a3, longitude, latitude, distance;
    double delta_psi, delta_epsilon, mean_obliquity, true_obliquity;
    double lambda, beta, x, y, z, ra, dec;

    if (position == NULL) return ASTRAL_ERROR_NULL_POINTER;
    if (!isfinite(julian_date) || julian_date < min_jd || julian_date >= max_jd) return ASTRAL_ERROR_INVALID_INPUT;

    delta_t = astral_delta_t_seconds(astral_decimal_year_from_jd(julian_date));
    jd_tt = julian_date + delta_t / 86400.0;
    t = (jd_tt - 2451545.0) / 36525.0;

    l_prime = astral_degrees_to_radians(astral_wrap_degrees(218.3164591 + 481267.88123421 * t - 0.0015786 * t * t +
                                                            t * t * t / 538841.0 - t * t * t * t / 65194000.0));
    d = astral_degrees_to_radians(astral_wrap_degrees(297.8501921 + 445267.1114034 * t - 0.0018819 * t * t +
                                                      t * t * t / 545868.0 - t * t * t * t / 113065000.0));
    m = astral_degrees_to_radians(
        astral_wrap_degrees(357.5291092 + 35999.0502909 * t - 0.0001536 * t * t + t * t * t / 24490000.0));
    moon_m = astral_degrees_to_radians(astral_wrap_degrees(134.9633964 + 477198.8675055 * t + 0.0087414 * t * t +
                                                           t * t * t / 69699.0 - t * t * t * t / 14712000.0));
    f = astral_degrees_to_radians(astral_wrap_degrees(93.2720950 + 483202.0175233 * t - 0.0036539 * t * t -
                                                      t * t * t / 3526000.0 + t * t * t * t / 863310000.0));
    e = 1.0 - 0.002516 * t - 0.0000074 * t * t;

    for (size_t i = 0; i < term_count; i++)
    {
        const astral_moon_term_t* term = &astral_lunar_terms[i];
        double argument = term->d * d + term->m * m + term->moon_m * moon_m + term->f * f;
        double factor = (term->m == 1 || term->m == -1) ? e : (term->m == 2 || term->m == -2) ? e * e : 1.0;
        sum_longitude += term->longitude * factor * sin(argument);
        sum_distance += term->distance * factor * cos(argument);
        sum_latitude += term->latitude * factor * sin(argument);
    }

    a1 = astral_degrees_to_radians(astral_wrap_degrees(119.75 + 131.849 * t));
    a2 = astral_degrees_to_radians(astral_wrap_degrees(53.09 + 479264.290 * t));
    a3 = astral_degrees_to_radians(astral_wrap_degrees(313.45 + 481266.484 * t));
    sum_longitude += 3958.0 * sin(a1) + 1962.0 * sin(l_prime - f) + 318.0 * sin(a2);
    sum_latitude += -2235.0 * sin(l_prime) + 382.0 * sin(a3) + 175.0 * sin(a1 - f) + 175.0 * sin(a1 + f) +
                    127.0 * sin(l_prime - moon_m) - 115.0 * sin(l_prime + moon_m);

    longitude = astral_wrap_degrees(l_prime * ASTRAL_RADIANS_TO_DEGREES + sum_longitude / 1000000.0);
    latitude = sum_latitude / 1000000.0;
    distance = 385000.56 + sum_distance / 1000.0;

    astral_nutation_angles(jd_tt, &delta_psi, &delta_epsilon, &mean_obliquity);
    true_obliquity = astral_degrees_to_radians(mean_obliquity + delta_epsilon);
    lambda = astral_degrees_to_radians(longitude + delta_psi);
    beta = astral_degrees_to_radians(latitude);
    x = cos(lambda) * cos(beta);
    y = sin(lambda) * cos(beta) * cos(true_obliquity) - sin(beta) * sin(true_obliquity);
    z = sin(lambda) * cos(beta) * sin(true_obliquity) + sin(beta) * cos(true_obliquity);
    ra = astral_wrap_degrees(astral_radians_to_degrees(atan2(y, x)));
    dec = astral_radians_to_degrees(asin(z));

    if (!isfinite(ra) || !isfinite(dec) || !isfinite(distance) || distance <= 0.0) return ASTRAL_ERROR_INVALID_INPUT;

    position->right_ascension = ra;
    position->declination = dec;
    position->distance_km = distance;
    return ASTRAL_SUCCESS;
}

// Calculate the geocentric Sun-Moon-Earth phase angle and lunar illumination.
int astral_moon_phase(double julian_date, astral_moon_phase_t* phase)
{
    const double astronomical_unit_km = 149597870.7;
    astral_coords_t sun;
    astral_moon_pos_t moon;
    double delta_t, jd_tt, earth_longitude, earth_latitude, sun_distance_au;
    double sun_ra, sun_dec, moon_ra, moon_dec, cos_elongation;
    double sun_distance, moon_distance, sun_moon_distance, cos_phase_angle;
    double phase_angle, illuminated_fraction;
    int status;

    if (phase == NULL) return ASTRAL_ERROR_NULL_POINTER;

    status = astral_sun_position(julian_date, &sun);
    if (status != ASTRAL_SUCCESS) return status;
    status = astral_moon_position(julian_date, &moon);
    if (status != ASTRAL_SUCCESS) return status;

    delta_t = astral_delta_t_seconds(astral_decimal_year_from_jd(julian_date));
    jd_tt = julian_date + delta_t / 86400.0;
    astral_earth_position(jd_tt, &earth_longitude, &earth_latitude, &sun_distance_au);
    if (!isfinite(sun_distance_au) || sun_distance_au <= 0.0) return ASTRAL_ERROR_INVALID_INPUT;
    (void)earth_longitude;
    (void)earth_latitude;

    sun_ra = astral_degrees_to_radians(sun.right_ascension);
    sun_dec = astral_degrees_to_radians(sun.declination);
    moon_ra = astral_degrees_to_radians(moon.right_ascension);
    moon_dec = astral_degrees_to_radians(moon.declination);
    cos_elongation = sin(sun_dec) * sin(moon_dec) + cos(sun_dec) * cos(moon_dec) * cos(moon_ra - sun_ra);
    cos_elongation = fmax(-1.0, fmin(1.0, cos_elongation));

    sun_distance = sun_distance_au * astronomical_unit_km;
    moon_distance = moon.distance_km;
    sun_moon_distance =
        sqrt(sun_distance * sun_distance + moon_distance * moon_distance - 2.0 * sun_distance * moon_distance * cos_elongation);
    if (!isfinite(sun_moon_distance) || sun_moon_distance <= 0.0) return ASTRAL_ERROR_INVALID_INPUT;

    cos_phase_angle = (moon_distance - sun_distance * cos_elongation) / sun_moon_distance;
    cos_phase_angle = fmax(-1.0, fmin(1.0, cos_phase_angle));
    phase_angle = acos(cos_phase_angle);
    illuminated_fraction = 0.5 * (1.0 + cos_phase_angle);
    if (!isfinite(phase_angle) || !isfinite(illuminated_fraction)) return ASTRAL_ERROR_INVALID_INPUT;

    phase->phase_angle_degrees = astral_radians_to_degrees(phase_angle);
    phase->illuminated_fraction = illuminated_fraction;
    return ASTRAL_SUCCESS;
}

// Four-term nutation approximation and mean obliquity, in degrees.
static void astral_nutation_angles(double jd_tt, double* delta_psi, double* delta_epsilon, double* mean_obliquity)
{
    double t = (jd_tt - 2451545.0) / 36525.0;
    double mean_sun_longitude = astral_degrees_to_radians(280.4665 + 36000.7698 * t);
    double mean_moon_longitude = astral_degrees_to_radians(218.3165 + 481267.8813 * t);
    double ascending_node = astral_degrees_to_radians(125.04452 - 1934.136261 * t + 0.0020708 * t * t + t * t * t / 450000.0);

    *delta_psi = (-17.20 * sin(ascending_node) - 1.32 * sin(2.0 * mean_sun_longitude) - 0.23 * sin(2.0 * mean_moon_longitude) +
                  0.21 * sin(2.0 * ascending_node)) /
                 3600.0;
    *delta_epsilon = (9.20 * cos(ascending_node) + 0.57 * cos(2.0 * mean_sun_longitude) +
                      0.10 * cos(2.0 * mean_moon_longitude) - 0.09 * cos(2.0 * ascending_node)) /
                     3600.0;
    *mean_obliquity = 23.0 + 26.0 / 60.0 + 21.448 / 3600.0 + (-46.8150 * t - 0.00059 * t * t + 0.001813 * t * t * t) / 3600.0;
}

static double astral_greenwich_apparent_sidereal_degrees(double jd_ut1)
{
    double jd_ut1_midnight = floor(jd_ut1 + 0.5) - 0.5;
    double elapsed_hours = 24.0 * (jd_ut1 - jd_ut1_midnight);
    double delta_t = astral_delta_t_seconds(astral_decimal_year_from_jd(jd_ut1));
    double jd_tt = jd_ut1 + delta_t / 86400.0;
    double d_ut1 = jd_ut1_midnight - 2451545.0;
    double t_tt = (jd_tt - 2451545.0) / 36525.0;
    double gmst_hours =
        6.697375 + 0.065707485828 * d_ut1 + 1.0027379 * elapsed_hours + 0.0854103 * t_tt + 0.0000258 * t_tt * t_tt;
    double delta_psi, delta_epsilon, mean_obliquity;
    double gast_hours;

    gmst_hours = fmod(gmst_hours, 24.0);
    if (gmst_hours < 0.0) gmst_hours += 24.0;

    astral_nutation_angles(jd_tt, &delta_psi, &delta_epsilon, &mean_obliquity);
    gast_hours = gmst_hours + delta_psi * cos(astral_degrees_to_radians(mean_obliquity + delta_epsilon)) / 15.0;

    return astral_wrap_degrees(15.0 * gast_hours);
}

static int astral_solar_hour_angle(double jd_ut1, double longitude, double* hour_angle_degrees, double* declination_degrees)
{
    astral_coords_t sun;
    double hour_angle;
    int status = astral_sun_position(jd_ut1, &sun);

    if (status != ASTRAL_SUCCESS) return status;

    hour_angle = astral_wrap_degrees(astral_greenwich_apparent_sidereal_degrees(jd_ut1) + longitude - sun.right_ascension);
    if (hour_angle > 180.0) hour_angle -= 360.0;

    *hour_angle_degrees = hour_angle;
    *declination_degrees = sun.declination;
    return ASTRAL_SUCCESS;
}

static int astral_solar_noon_for_day(double julian_date, double longitude, double* solar_noon)
{
    double local_midnight = floor(julian_date + longitude / 360.0 + 0.5) - 0.5 - longitude / 360.0;
    double guess = local_midnight + 0.5;

    for (int i = 0; i < 8; i++)
    {
        double hour_angle, declination;
        double correction;
        int status = astral_solar_hour_angle(guess, longitude, &hour_angle, &declination);
        if (status != ASTRAL_SUCCESS) return status;
        (void)declination;

        correction = -hour_angle / 360.98564736629;
        guess += correction;
        if (fabs(correction) < 1.0e-10)
        {
            *solar_noon = guess;
            return ASTRAL_SUCCESS;
        }
    }

    *solar_noon = guess;
    return ASTRAL_SUCCESS;
}

// Convert a UTC calendar date/time to Julian Date.
// Uses astronomical year numbering and the proleptic Gregorian calendar.
// Returns NAN for invalid input.
double astral_julian_date(astral_date_t date)
{
    if (date.month < 1 || date.month > 12) return NAN;

    if (date.day < 1 || date.day > astral_days_in_month(date.year, date.month)) return NAN;
    if (date.hour < 0 || date.hour > 23) return NAN;
    if (date.minute < 0 || date.minute > 59) return NAN;
    if (date.second < 0 || date.second > 59) return NAN;

    int64_t days = astral_days_from_civil(date.year, date.month, date.day);
    double day_fraction = date.hour / 24.0 + date.minute / 1440.0 + date.second / 86400.0;

    return 2440587.5 + (double)days + day_fraction;
}

// Calculate apparent geocentric solar right ascension and declination.
// The input is interpreted as JD(UT1); for modern dates, a JD produced from
// UTC is a practical approximation. Ancient dates use estimated Delta T.
// Validity is limited to calendar years -4000 through 4000. Accuracy may
// degrade by several degrees toward the limits.
int astral_sun_position(double julian_date, astral_coords_t* coordinates)
{
    const double min_jd = 2440587.5 + (double)astral_days_from_civil(-4000, 1, 1);
    const double max_jd = 2440587.5 + (double)astral_days_from_civil(4001, 1, 1);
    double delta_t, jd_tt, earth_longitude, earth_latitude, earth_radius;
    double delta_psi, delta_epsilon, mean_obliquity, true_obliquity;
    double sun_longitude, sun_latitude, lambda, beta, epsilon;
    double x, y, z, right_ascension, declination;

    if (coordinates == NULL) return ASTRAL_ERROR_NULL_POINTER;
    if (!isfinite(julian_date) || julian_date < min_jd || julian_date >= max_jd) return ASTRAL_ERROR_INVALID_INPUT;

    delta_t = astral_delta_t_seconds(astral_decimal_year_from_jd(julian_date));
    jd_tt = julian_date + delta_t / 86400.0;
    astral_earth_position(jd_tt, &earth_longitude, &earth_latitude, &earth_radius);

    if (!isfinite(earth_longitude) || !isfinite(earth_latitude) || !isfinite(earth_radius) || earth_radius <= 0.0)
        return ASTRAL_ERROR_INVALID_INPUT;

    // VSOP87D gives heliocentric ecliptic coordinates of date. Reverse the
    // Earth vector to get the geocentric Sun, then apply aberration and
    // nutation.
    sun_longitude = earth_longitude + ASTRAL_PI;
    sun_latitude = -earth_latitude;

    astral_nutation_angles(jd_tt, &delta_psi, &delta_epsilon, &mean_obliquity);
    true_obliquity = astral_degrees_to_radians(mean_obliquity + delta_epsilon);

    sun_longitude =
        astral_wrap_degrees(astral_radians_to_degrees(sun_longitude) - 20.4898 / (3600.0 * earth_radius) + delta_psi);
    lambda = astral_degrees_to_radians(sun_longitude);
    beta = sun_latitude;
    epsilon = true_obliquity;

    x = cos(lambda) * cos(beta);
    y = sin(lambda) * cos(beta) * cos(epsilon) - sin(beta) * sin(epsilon);
    z = sin(lambda) * cos(beta) * sin(epsilon) + sin(beta) * cos(epsilon);

    right_ascension = astral_wrap_degrees(astral_radians_to_degrees(atan2(y, x)));
    declination = astral_radians_to_degrees(asin(z));
    if (!isfinite(right_ascension) || !isfinite(declination)) return ASTRAL_ERROR_INVALID_INPUT;

    coordinates->right_ascension = right_ascension;
    coordinates->declination = declination;
    return ASTRAL_SUCCESS;
}

// Convert apparent geocentric solar coordinates to a local ENU unit vector.
int astral_sun_direction(double julian_date, astral_observer_t observer, astral_vec3_t* direction)
{
    double hour_angle_degrees, declination_degrees;
    double latitude, declination, hour_angle, east, north, up, length;
    int status;

    if (direction == NULL) return ASTRAL_ERROR_NULL_POINTER;
    if (!isfinite(julian_date) || !isfinite(observer.latitude) || !isfinite(observer.longitude) ||
        !isfinite(observer.elevation) || observer.latitude < -90.0 || observer.latitude > 90.0)
        return ASTRAL_ERROR_INVALID_INPUT;

    status = astral_solar_hour_angle(julian_date, observer.longitude, &hour_angle_degrees, &declination_degrees);
    if (status != ASTRAL_SUCCESS) return status;

    latitude = astral_degrees_to_radians(observer.latitude);
    declination = astral_degrees_to_radians(declination_degrees);
    hour_angle = astral_degrees_to_radians(hour_angle_degrees);

    east = -cos(declination) * sin(hour_angle);
    north = cos(latitude) * sin(declination) - sin(latitude) * cos(declination) * cos(hour_angle);
    up = sin(latitude) * sin(declination) + cos(latitude) * cos(declination) * cos(hour_angle);

    length = sqrt(east * east + north * north + up * up);
    if (!isfinite(length) || length <= 0.0) return ASTRAL_ERROR_INVALID_INPUT;

    direction->x = east / length;
    direction->y = north / length;
    direction->z = up / length;
    return ASTRAL_SUCCESS;
}

// Convert the apparent geocentric lunar position to a topocentric ENU vector.
int astral_moon_direction(double julian_date, astral_observer_t observer, astral_vec3_t* direction)
{
    const double earth_equatorial_radius_km = 6378.14;
    const double earth_flattening_factor = 0.99664719;
    astral_moon_pos_t moon;
    double latitude, hour_angle, declination, horizontal_parallax;
    double u, rho_sin_phi, rho_cos_phi, sin_parallax;
    double denominator, delta_ra, topocentric_ra, topocentric_dec;
    double local_hour_angle, east, north, up, length;
    double gast_degrees;
    int status;

    if (direction == NULL) return ASTRAL_ERROR_NULL_POINTER;
    if (!isfinite(julian_date) || !isfinite(observer.latitude) || !isfinite(observer.longitude) ||
        !isfinite(observer.elevation) || observer.latitude < -90.0 || observer.latitude > 90.0)
        return ASTRAL_ERROR_INVALID_INPUT;

    status = astral_moon_position(julian_date, &moon);
    if (status != ASTRAL_SUCCESS) return status;

    latitude = astral_degrees_to_radians(observer.latitude);
    declination = astral_degrees_to_radians(moon.declination);
    gast_degrees = astral_greenwich_apparent_sidereal_degrees(julian_date);
    hour_angle = astral_degrees_to_radians(astral_wrap_degrees(gast_degrees + observer.longitude - moon.right_ascension));
    if (hour_angle > ASTRAL_PI) hour_angle -= 2.0 * ASTRAL_PI;

    horizontal_parallax = asin(earth_equatorial_radius_km / moon.distance_km);
    sin_parallax = sin(horizontal_parallax);
    u = atan2(earth_flattening_factor * sin(latitude), cos(latitude));
    rho_sin_phi = earth_flattening_factor * sin(u) + observer.elevation / 6378140.0 * sin(latitude);
    rho_cos_phi = cos(u) + observer.elevation / 6378140.0 * cos(latitude);

    denominator = cos(declination) - rho_cos_phi * sin_parallax * cos(hour_angle);
    delta_ra = atan2(-rho_cos_phi * sin_parallax * sin(hour_angle), denominator);
    topocentric_ra = astral_degrees_to_radians(moon.right_ascension) + delta_ra;
    topocentric_dec = atan2((sin(declination) - rho_sin_phi * sin_parallax) * cos(delta_ra), denominator);

    local_hour_angle = astral_degrees_to_radians(gast_degrees + observer.longitude) - topocentric_ra;
    local_hour_angle = fmod(local_hour_angle + ASTRAL_PI, 2.0 * ASTRAL_PI);
    if (local_hour_angle < 0.0) local_hour_angle += 2.0 * ASTRAL_PI;
    local_hour_angle -= ASTRAL_PI;

    east = -cos(topocentric_dec) * sin(local_hour_angle);
    north = cos(latitude) * sin(topocentric_dec) - sin(latitude) * cos(topocentric_dec) * cos(local_hour_angle);
    up = sin(latitude) * sin(topocentric_dec) + cos(latitude) * cos(topocentric_dec) * cos(local_hour_angle);

    length = sqrt(east * east + north * north + up * up);
    if (!isfinite(length) || length <= 0.0) return ASTRAL_ERROR_INVALID_INPUT;

    direction->x = east / length;
    direction->y = north / length;
    direction->z = up / length;
    return ASTRAL_SUCCESS;
}

// Calculate local apparent sunrise, solar noon, and sunset for the solar day
// containing julian_date. Rise/set use a standard apparent horizon of -0.8333
// deg.
int astral_solar_events(double julian_date, astral_observer_t observer, astral_sun_events_t* events)
{
    const double horizon_altitude = -0.8333;
    const double earth_rotation_degrees_per_day = 360.98564736629;
    astral_sun_events_t result;
    double hour_angle, declination, latitude, denominator, ratio, half_day_angle;
    double sunrise, sunset;
    int status;

    if (events == NULL) return ASTRAL_ERROR_NULL_POINTER;
    if (!isfinite(julian_date) || !isfinite(observer.latitude) || !isfinite(observer.longitude) ||
        !isfinite(observer.elevation) || observer.latitude < -90.0 || observer.latitude > 90.0)
        return ASTRAL_ERROR_INVALID_INPUT;

    result.sunrise_julian_date = NAN;
    result.sunset_julian_date = NAN;
    status = astral_solar_noon_for_day(julian_date, observer.longitude, &result.solar_noon_julian_date);
    if (status != ASTRAL_SUCCESS) return status;

    status = astral_solar_hour_angle(result.solar_noon_julian_date, observer.longitude, &hour_angle, &declination);
    if (status != ASTRAL_SUCCESS) return status;
    (void)hour_angle;

    latitude = astral_degrees_to_radians(observer.latitude);
    declination = astral_degrees_to_radians(declination);
    denominator = cos(latitude) * cos(declination);

    // At a geographic pole the Sun's altitude does not cross the horizon in
    // the ordinary rising/setting sense; likewise if no hour angle exists.
    if (fabs(denominator) < 1.0e-12)
    {
        *events = result;
        return ASTRAL_ERROR_NO_EVENT;
    }

    ratio = (sin(astral_degrees_to_radians(horizon_altitude)) - sin(latitude) * sin(declination)) / denominator;
    if (ratio < -1.0 || ratio > 1.0)
    {
        *events = result;
        return ASTRAL_ERROR_NO_EVENT;
    }

    half_day_angle = astral_radians_to_degrees(acos(ratio));
    sunrise = result.solar_noon_julian_date - half_day_angle / earth_rotation_degrees_per_day;
    sunset = result.solar_noon_julian_date + half_day_angle / earth_rotation_degrees_per_day;

    // Refine the initial hour-angle estimates using the changing solar
    // declination and apparent right ascension at each event time.
    for (int event = 0; event < 2; event++)
    {
        double guess = event == 0 ? sunrise : sunset;
        double target_sign = event == 0 ? -1.0 : 1.0;

        for (int iteration = 0; iteration < 8; iteration++)
        {
            double event_hour_angle, event_declination, event_ratio, target_hour_angle;
            double residual, correction;

            status = astral_solar_hour_angle(guess, observer.longitude, &event_hour_angle, &event_declination);
            if (status != ASTRAL_SUCCESS) return status;

            event_declination = astral_degrees_to_radians(event_declination);
            event_ratio = (sin(astral_degrees_to_radians(horizon_altitude)) - sin(latitude) * sin(event_declination)) /
                          (cos(latitude) * cos(event_declination));
            if (event_ratio < -1.0 || event_ratio > 1.0)
            {
                *events = result;
                return ASTRAL_ERROR_NO_EVENT;
            }

            target_hour_angle = target_sign * astral_radians_to_degrees(acos(event_ratio));
            residual = event_hour_angle - target_hour_angle;
            if (residual > 180.0)
                residual -= 360.0;
            else if (residual < -180.0)
                residual += 360.0;

            correction = -residual / earth_rotation_degrees_per_day;
            guess += correction;
            if (fabs(correction) < 1.0e-10) break;
        }

        if (event == 0)
            sunrise = guess;
        else
            sunset = guess;
    }

    result.sunrise_julian_date = sunrise;
    result.sunset_julian_date = sunset;
    *events = result;
    return ASTRAL_SUCCESS;
}

static int astral_moon_altitude_minus_horizon(double julian_date, astral_observer_t observer, double horizon_altitude,
                                              double* residual)
{
    astral_vec3_t direction;
    int status = astral_moon_direction(julian_date, observer, &direction);

    if (status != ASTRAL_SUCCESS) return status;
    *residual = astral_radians_to_degrees(asin(fmax(-1.0, fmin(1.0, direction.z)))) - horizon_altitude;
    return ASTRAL_SUCCESS;
}

static int astral_refine_lunar_horizon_crossing(double left, double right, astral_observer_t observer, double horizon_altitude,
                                                double left_residual, double* crossing)
{
    for (int iteration = 0; iteration < 48; iteration++)
    {
        double middle = 0.5 * (left + right);
        double middle_residual;
        int status = astral_moon_altitude_minus_horizon(middle, observer, horizon_altitude, &middle_residual);

        if (status != ASTRAL_SUCCESS) return status;
        if ((left_residual <= 0.0 && middle_residual >= 0.0) || (left_residual >= 0.0 && middle_residual <= 0.0))
        {
            right = middle;
        }
        else
        {
            left = middle;
            left_residual = middle_residual;
        }
    }

    *crossing = 0.5 * (left + right);
    return ASTRAL_SUCCESS;
}

// Calculate local moonrise, upper transit, and moonset for the local day.
int astral_lunar_events(double julian_date, astral_observer_t observer, astral_moon_events_t* events)
{
    const double refraction_degrees = 34.0 / 60.0;
    const double sample_step = 1.0 / 48.0;
    const double lunar_hour_angle_rate = 347.8;
    astral_moon_events_t result = { NAN, NAN, NAN };
    astral_moon_pos_t moon;
    double local_midnight, horizon_altitude, previous_time, previous_residual;
    double transit_guess;
    int status;

    if (events == NULL) return ASTRAL_ERROR_NULL_POINTER;
    if (!isfinite(julian_date) || !isfinite(observer.latitude) || !isfinite(observer.longitude) ||
        !isfinite(observer.elevation) || observer.latitude < -90.0 || observer.latitude > 90.0)
        return ASTRAL_ERROR_INVALID_INPUT;

    status = astral_moon_position(julian_date, &moon);
    if (status != ASTRAL_SUCCESS) return status;

    local_midnight = floor(julian_date + observer.longitude / 360.0 + 0.5) - 0.5 - observer.longitude / 360.0;
    horizon_altitude = -(refraction_degrees + astral_radians_to_degrees(asin(1737.4 / moon.distance_km)));
    status = astral_moon_altitude_minus_horizon(local_midnight, observer, horizon_altitude, &previous_residual);
    if (status != ASTRAL_SUCCESS) return status;
    previous_time = local_midnight;

    for (int sample = 1; sample <= 48; sample++)
    {
        double sample_time = local_midnight + sample * sample_step;
        double sample_residual;

        status = astral_moon_altitude_minus_horizon(sample_time, observer, horizon_altitude, &sample_residual);
        if (status != ASTRAL_SUCCESS) return status;

        if (previous_residual <= 0.0 && sample_residual > 0.0 && isnan(result.moonrise_julian_date))
        {
            status = astral_refine_lunar_horizon_crossing(previous_time, sample_time, observer, horizon_altitude,
                                                          previous_residual, &result.moonrise_julian_date);
            if (status != ASTRAL_SUCCESS) return status;
        }
        else if (previous_residual >= 0.0 && sample_residual < 0.0 && isnan(result.moonset_julian_date))
        {
            status = astral_refine_lunar_horizon_crossing(previous_time, sample_time, observer, horizon_altitude,
                                                          previous_residual, &result.moonset_julian_date);
            if (status != ASTRAL_SUCCESS) return status;
        }

        previous_time = sample_time;
        previous_residual = sample_residual;
    }

    // Refine upper transit by driving the geocentric hour angle to zero.
    transit_guess = local_midnight + 0.5;
    for (int iteration = 0; iteration < 12; iteration++)
    {
        double hour_angle;
        status = astral_moon_position(transit_guess, &moon);
        if (status != ASTRAL_SUCCESS) return status;

        hour_angle = astral_wrap_degrees(astral_greenwich_apparent_sidereal_degrees(transit_guess) + observer.longitude -
                                         moon.right_ascension);
        if (hour_angle > 180.0) hour_angle -= 360.0;
        transit_guess -= hour_angle / lunar_hour_angle_rate;
        if (fabs(hour_angle) < 1.0e-8) break;
    }
    if (transit_guess >= local_midnight && transit_guess < local_midnight + 1.0)
        result.lunar_transit_julian_date = transit_guess;

    *events = result;
    if (isnan(result.moonrise_julian_date) || isnan(result.moonset_julian_date) || isnan(result.lunar_transit_julian_date))
        return ASTRAL_ERROR_NO_EVENT;
    return ASTRAL_SUCCESS;
}

static int astral_moon_sun_ecliptic_elongation(double julian_date, double* elongation_degrees)
{
    astral_coords_t sun;
    astral_moon_pos_t moon;
    double delta_t, jd_tt, delta_psi, delta_epsilon, mean_obliquity;
    double obliquity, sun_ra, sun_dec, moon_ra, moon_dec;
    double sun_y, sun_z, moon_y, moon_z, sun_longitude, moon_longitude;
    int status;

    status = astral_sun_position(julian_date, &sun);
    if (status != ASTRAL_SUCCESS) return status;
    status = astral_moon_position(julian_date, &moon);
    if (status != ASTRAL_SUCCESS) return status;

    delta_t = astral_delta_t_seconds(astral_decimal_year_from_jd(julian_date));
    jd_tt = julian_date + delta_t / 86400.0;
    astral_nutation_angles(jd_tt, &delta_psi, &delta_epsilon, &mean_obliquity);
    obliquity = astral_degrees_to_radians(mean_obliquity + delta_epsilon);
    sun_ra = astral_degrees_to_radians(sun.right_ascension);
    sun_dec = astral_degrees_to_radians(sun.declination);
    moon_ra = astral_degrees_to_radians(moon.right_ascension);
    moon_dec = astral_degrees_to_radians(moon.declination);

    sun_y = cos(sun_dec) * sin(sun_ra);
    sun_z = sin(sun_dec);
    moon_y = cos(moon_dec) * sin(moon_ra);
    moon_z = sin(moon_dec);
    sun_longitude = atan2(sun_y * cos(obliquity) + sun_z * sin(obliquity), cos(sun_dec) * cos(sun_ra));
    moon_longitude = atan2(moon_y * cos(obliquity) + moon_z * sin(obliquity), cos(moon_dec) * cos(moon_ra));

    *elongation_degrees = astral_wrap_degrees(astral_radians_to_degrees(moon_longitude - sun_longitude));
    return isfinite(*elongation_degrees) ? ASTRAL_SUCCESS : ASTRAL_ERROR_INVALID_INPUT;
}

static double astral_signed_angle_difference(double angle_degrees, double target_degrees)
{
    double difference = fmod(angle_degrees - target_degrees + 540.0, 360.0);
    if (difference < 0.0) difference += 360.0;
    return difference - 180.0;
}

static int astral_refine_moon_phase_event(double estimate, double target_degrees, double* event_julian_date)
{
    double left = estimate - 3.0;
    double right = estimate + 3.0;
    double left_elongation, right_elongation, left_residual, right_residual;
    int status;

    status = astral_moon_sun_ecliptic_elongation(left, &left_elongation);
    if (status != ASTRAL_SUCCESS) return status;
    status = astral_moon_sun_ecliptic_elongation(right, &right_elongation);
    if (status != ASTRAL_SUCCESS) return status;
    left_residual = astral_signed_angle_difference(left_elongation, target_degrees);
    right_residual = astral_signed_angle_difference(right_elongation, target_degrees);
    if (left_residual > 0.0 || right_residual < 0.0) return ASTRAL_ERROR_INVALID_INPUT;

    for (int iteration = 0; iteration < 48; iteration++)
    {
        double middle = 0.5 * (left + right);
        double middle_elongation, middle_residual;

        status = astral_moon_sun_ecliptic_elongation(middle, &middle_elongation);
        if (status != ASTRAL_SUCCESS) return status;
        middle_residual = astral_signed_angle_difference(middle_elongation, target_degrees);
        if (middle_residual >= 0.0)
            right = middle;
        else
            left = middle;
    }

    (void)left_residual;
    (void)right_residual;
    *event_julian_date = 0.5 * (left + right);
    return ASTRAL_SUCCESS;
}

// Calculate the next New, First Quarter, Full, and Last Quarter Moon times.
int astral_moon_phase_events(double julian_date, astral_moon_phase_events_t* events)
{
    const double synodic_month_days = 29.530588861;
    const double targets[] = { 0.0, 90.0, 180.0, 270.0 };
    astral_moon_phase_events_t result;
    double elongation;
    double* outputs[] = { &result.next_new_moon_julian_date, &result.next_first_quarter_julian_date,
                          &result.next_full_moon_julian_date, &result.next_last_quarter_julian_date };
    int status;

    if (events == NULL) return ASTRAL_ERROR_NULL_POINTER;
    if (!isfinite(julian_date)) return ASTRAL_ERROR_INVALID_INPUT;

    status = astral_moon_sun_ecliptic_elongation(julian_date, &elongation);
    if (status != ASTRAL_SUCCESS) return status;

    for (size_t i = 0; i < sizeof(targets) / sizeof(targets[0]); i++)
    {
        double days_until = astral_wrap_degrees(targets[i] - elongation) / 360.0 * synodic_month_days;
        double estimate = julian_date + days_until;
        status = astral_refine_moon_phase_event(estimate, targets[i], outputs[i]);
        if (status != ASTRAL_SUCCESS) return status;
    }

    *events = result;
    return ASTRAL_SUCCESS;
}

#endif // ASTRAL_IMPLEMENTATION

#endif // ASTRAL_H
