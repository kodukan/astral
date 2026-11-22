#define ASTRAL_IMPLEMENTATION
#include "astral.h"

#include <stdio.h>

#ifdef __cplusplus
#define ASTRAL_TEST_ZERO_INIT { }
#else
#define ASTRAL_TEST_ZERO_INIT { 0 }
#endif

int main(void)
{
    astral_date_t date = { 2026, 11, 7, 12, 0, 0 };
    astral_observer_t observer = { 40.7128, -74.0060, 10.0 };
    astral_coords_t sun = ASTRAL_TEST_ZERO_INIT;
    astral_moon_pos_t moon = ASTRAL_TEST_ZERO_INIT;
    astral_moon_phase_t moon_phase = ASTRAL_TEST_ZERO_INIT;
    astral_vec3_t sun_direction = ASTRAL_TEST_ZERO_INIT;
    astral_vec3_t moon_direction = ASTRAL_TEST_ZERO_INIT;
    astral_sun_events_t solar_events = ASTRAL_TEST_ZERO_INIT;
    astral_moon_events_t lunar_events = ASTRAL_TEST_ZERO_INIT;
    astral_moon_phase_events_t phase_events = ASTRAL_TEST_ZERO_INIT;
    double julian_date = astral_julian_date(date);
    int status;

    printf("Date: %04d-%02d-%02d %02d:%02d:%02d UTC\n", date.year, date.month, date.day, date.hour, date.minute,
           date.second);
    printf("Julian Date: %.8f\n\n", julian_date);

    status = astral_sun_position(julian_date, &sun);
    printf("Sun position (status %d): RA %.8f deg, Dec %.8f deg\n", status, sun.right_ascension, sun.declination);

    status = astral_moon_position(julian_date, &moon);
    printf("Moon position (status %d): RA %.8f deg, Dec %.8f deg, distance %.3f km\n", status, moon.right_ascension,
           moon.declination, moon.distance_km);

    status = astral_moon_phase(julian_date, &moon_phase);
    printf("Moon phase (status %d): angle %.8f deg, illuminated fraction %.8f\n", status,
           moon_phase.phase_angle_degrees, moon_phase.illuminated_fraction);

    status = astral_sun_direction(julian_date, observer, &sun_direction);
    printf("Sun direction at New York (status %d): east %.8f, north %.8f, up %.8f\n", status, sun_direction.x,
           sun_direction.y, sun_direction.z);

    status = astral_moon_direction(julian_date, observer, &moon_direction);
    printf("Moon direction at New York (status %d): east %.8f, north %.8f, up %.8f\n", status, moon_direction.x,
           moon_direction.y, moon_direction.z);

    status = astral_solar_events(julian_date, observer, &solar_events);
    printf("Solar events (status %d): sunrise %.8f, solar noon %.8f, sunset %.8f UT1 JD\n", status,
           solar_events.sunrise_julian_date, solar_events.solar_noon_julian_date, solar_events.sunset_julian_date);

    status = astral_lunar_events(julian_date, observer, &lunar_events);
    printf("Lunar events (status %d): moonrise %.8f, upper transit %.8f, moonset %.8f UT1 JD\n", status,
           lunar_events.moonrise_julian_date, lunar_events.lunar_transit_julian_date, lunar_events.moonset_julian_date);

    status = astral_moon_phase_events(julian_date, &phase_events);
    printf("Next lunar phases (status %d): new %.8f, first quarter %.8f, full %.8f, last quarter %.8f UT1 JD\n", status,
           phase_events.next_new_moon_julian_date, phase_events.next_first_quarter_julian_date,
           phase_events.next_full_moon_julian_date, phase_events.next_last_quarter_julian_date);

    return 0;
}

#undef ASTRAL_TEST_ZERO_INIT
