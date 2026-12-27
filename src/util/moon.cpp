#include "moon.h"

#include <math.h>

MoonInfo moonForDate( int y, int m, int d ) {
    // More accurate moon phase calculation
    // Based on an astronomical algorithm with accuracy to days

    // Calculate Julian Date Number
    if ( m < 3 ) {
        y--;
        m += 12;
    }

    int a = y / 100;
    int b = 2 - a + ( a / 4 );

    long jd = ( long )( 365.25 * ( y + 4716 ) ) +
              ( long )( 30.6001 * ( m + 1 ) ) +
              d + b - 1524;

    // Calculate moon phase
    // Reference new moon: 6 January 2000, 18:14 UTC (JD 2451550.26)
    double daysSinceNew = jd - 2451550.26;

    // Lunar cycle is 29.53058867 days
    double lunationCycle = 29.53058867;
    double currentLunation = daysSinceNew / lunationCycle;

    // Position in current cycle (0.0 - 1.0)
    double phasePosition = currentLunation - floor( currentLunation );

    return {int(phasePosition*8+0.5)%8, phasePosition*lunationCycle,
            (1.0-cos(6.283185307179586*phasePosition))/2.0, phasePosition<0.5};
}

int getMoonPhase(int y,int m,int d){
    return moonForDate(y,m,d).phase;
}

const char *moonName(int phase){
    static const char *names[]={"New Moon","Waxing Crescent","First Quarter","Waxing Gibbous",
                                "Full Moon","Waning Gibbous","Last Quarter","Waning Crescent"};
    return names[phase];
}
