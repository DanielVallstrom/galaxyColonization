// Module planning a galaxy colonization. And testing how good it is.


/*
    Copyright (C) 2019 Daniel Vallstrom. All rights reserved.

    Unless explicitly acquired and licensed from Licensor under a license
    other than the Reciprocal Public License ("RPL"), the contents of this
    file are subject to the RPL Version 1.1, or subsequent versions as
    allowed by the RPL, and You may not copy or use this file in either
    source code or executable form, except in compliance with the terms
    and conditions of the RPL.

    You should be able to find a copy of the RPL (the "License") in a file
    named LICENSE that should come along with this file; if not, write to
    daniel.vallstrom@gmail.com.

    All software distributed under the License is provided in the hope
    that it will be useful, but WITHOUT ANY WARRANTY; without even the
    implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
    PURPOSE. See the License for more details.
*/


#ifndef galColPlan_H
#define galColPlan_H


#include <stdbool.h>
#include <stdint.h>


// Milky Way's thin disc is about 1 kly.
#define MilkyWayThickness 1000

// Sites per cube ly in the Milky Way: 250*10^9 / (pi*r^2*MilkyWayThickness)
//   d = n / (pi * r^2),  or  d = n / (pi * r^2 * galaxyThickness)
//   See: https://en.wikipedia.org/wiki/Milky_Way#Size_and_mass
#define MilkyWayDensity ( (double)250000000000 /                             \
                          (3.14159*50000*50000*MilkyWayThickness) )

// Sites will have this offset from the galaxy center.
//   To get no (0,0) site, this needs to be at least sqrt(2). However, a site
// at (0,0) is fine and doesn't seem unrealistic.
#define Offset 1

// The maximum number of probes a site has at the outset, no matter the size
// of the galaxy.
#define MaxNrOfProbes 1000

// When generating a random site, the closest one to the center of this
// many random sites will be picked, by default. Used for generating a random
// colonization start site.
#define CenterBias 5


// The Milky Way has four more prominent arms and at least two smaller arms.
//   What value to use here?
#define NrOfMilkyWayArms 6


// Types. -------------------------------------------------------------


// The sites in a galaxy.
typedef uint32_t Site;
typedef Site SiteN;

// The maximum value of the type SiteN.
#define SiteN_Max UINT32_MAX

// The maximum value of the type Site.
#define Site_Max SiteN_Max

// An undefined site.
#define UndefSite SiteN_Max

// An undefined distance.
#define UndefDist (-1.0)

// The number of probes a site can make.
//   The type should probably be as small as possible.
typedef uint16_t Probe;
typedef Probe ProbeN;
#define ProbeN_Max UINT16_MAX
#define UndefProbe ProbeN_Max

// Coordinates in a Cartesian coordinate system.
//   The type should be as small as possible while still allowing enough
// granularity considering the number of sites.
typedef int32_t Coord;

// The maximum value of the type Coord.
#define Coord_Max INT32_MAX

// An undefined coordinate. Not really used.
#define UndefCoord Coord_Max

// Z-coordinates.
typedef int8_t ZCoord;

// Distances in the galaxy, between sites. Same as Coord.
typedef int32_t Dist;

// Z radiuses.
typedef int8_t ZDist;

// For squared distances in the galaxy. uint32_t is probably safe.
typedef int32_t DistSq;

// For squared coordinates in the galaxy. Signed. int32_t is probably safe.
// This is a bit ugly and messy.
typedef int32_t CoordSq;

// For counting the number of local sites a site has.
typedef uint8_t LocalSitesN;


typedef struct Galaxy_
{
    SiteN nrOfSites;      // Includes the start site, 0.
    SiteN nrOfSitesOrig;  // The number of sites before sites were removed.

    // Galaxy radius. (From the center of the galaxy, not from 0.
    // The galaxy isn't recentered on 0.)
    Dist radius;

    // The radius (half the thickness) of the disc.
    ZDist zRadius;

    bool useZCoords;  // True iff z-coordinates are used.

    // E.g. (x[0],y[0],z[0]) is the position of the start site, 0.
    //Coord * x;   // All x-coordinates. 
    //Coord * y;   // All y-coordinates.

    // x and y coordinates are paired together in an array.
    // (xy[2*i],xy[2*i+1],z[i]) is the position of site i.
    Coord * xy;

    // An array used for various things, in particular galaxy colonization
    // paths. nrOfSitesOrig elements.
    Site * paths;

    // An auxiliary array, used for various things, e.g. bucket-sorting.
    // 2*nrOfSitesOrig elements.
    //   After a galCol_plan call, it will contain path distances and
    // distances to site 0. See galCol_plan.
    Site * aux;

    // The number of local sites, with the same coordinates, a site has.
    LocalSitesN * nrOfLocalSites;

    ZCoord * z;  // All z-coordinates.

    // The number of probes a site has available (currently).
    ProbeN * nrOfProbes;

    double * pathLengths;  // The lengths of the paths.

} Galaxy;


// ( xCoord(gxy,i), yCoord(gxy,i) ) is the coordinates for site i.
#define xCoord(gxy,i) (gxy[2*(i)  ])
#define yCoord(gxy,i) (gxy[2*(i)+1])


// Each bit in a verbosity vector decides if some particular info should be
// printed when appropriate. See below for what each bit means.
typedef uint64_t GalColVerbosityVector;

#define GalColVerbosity_printErrors       ( (GalColVerbosityVector)1 << 0 )
#define GalColVerbosity_printResult       ( (GalColVerbosityVector)1 << 1 )
#define GalColVerbosity_printGalaxy       ( (GalColVerbosityVector)1 << 2 )
#define GalColVerbosity_printSeed         ( (GalColVerbosityVector)1 << 3 )
#define GalColVerbosity_printInfo         ( (GalColVerbosityVector)1 << 4 )
#define GalColVerbosity_asciiPrintGalaxy  ( (GalColVerbosityVector)1 << 5 )
#define GalColVerbosity_printTime         ( (GalColVerbosityVector)1 << 6 )


#define GalaxyType_spiral 0
#define GalaxyType_random 1


// Structure containing settings.
typedef struct Settings_
{
    // A bit vector where each bit determines if some particular info should be
    // printed. 0 means quiet.
    GalColVerbosityVector verbosityVector;

    // The current seed. The default is time(NULL).
    unsigned long int seed;

    // The number of probes a site has available at the start.
    ProbeN nrOfProbes;

    // The site density, i.e. the number of sites per square, or per qube if
    // z-coordinates are used. Guessed Milky Way density is the default.
    double siteDensity;

    // When generating a random site, the closest one to the center of this
    // many random sites will be picked. Used for generating a random 
    // colonization start site.
    SiteN centerBias;

    // The number of spiral arms the galaxy has.
    uint8_t nrOfSpiralArms;

    // The galaxy type generated. 0 means spiral and is the default. 1 is
    // polarly random sites. See above.
    uint8_t galaxyType;

    // With this probability, sites will be generated more non-center 
    // concentrated in the spiral case.
    double moreEvenGal;

    // With this probability, sites will be generated randomly.
    double randomSite;
    
} Settings;


// The main structure containing everything.
typedef struct GalColInstance_
{
    Settings * settings;

    Galaxy * galaxy;

} GalColInstance;


// Returns an empty galaxy, with coordinates arrays NULL.
GalColInstance * galCol_newInstance(void);


// Allocates coordinate arrays.
bool galCol_allocCoords( GalColInstance * gci );


// Returns an appropriate radius for a number of sites.
Dist galCol_appropriateRadius( SiteN nrOfSites, GalColInstance * gci );

// Returns an appropriate number of probes available at the outset.
ProbeN galCol_appropriateNrOfProbes( GalColInstance * gci );


// Populate a galaxy with sites, randomly.
//   The center will be left empty by an offset of Offset.
void galCol_populateGalaxyRandom( GalColInstance * gci );

// Populate a spiral galaxy with sites, randomly.
//   The center will be left empty by an offset of Offset.
void galCol_populateGalaxySpiral( GalColInstance * gci );


// Returns the site closest to the galaxy center of centerBias many random
// sites.
Site galCol_randomSite( GalColInstance * gci );


// Sorts the galaxy with respect to the distance to site i (which then becomes
// site 0). Returns 1 iff an allocation error occurred.
//   Sites with the same coordinates as an other site k will be removed (and
// assumed to be colonized locally, from k, say). This may lower nrOfSites.
//   Should take linear time.
bool galCol_sortGalaxy( GalColInstance * gci, Site i );


// Makes a colonization plan, using start site 0.
//   g->paths will contain the colonization paths. g->paths[0] is undefined.
//   g->pathLength will contain the lengths of the paths.
//   g->aux will contain the squared distances to site 0.
//   g->aux+nrOfSites will contain the colonization, in order, starting with
// 0. So (g->aux+nrOfSites)[1] is the site colonized first, and
// (g->aux+nrOfSites)[nrOfSites-1] is the site colonized last (ignoring locally
// colonized sites).
//   For a description of the algorithm used, see appendix B in:
/*
https://www.researchgate.net/publication/325473488_Ethical_Progression_How_to_Live_What_to_Consider_Right_What_Old_
Societies_and_Super-AIs_Are_Like_and_Why_We_Don't_See_Them
*/
bool galCol_plan( GalColInstance * gci );

// Makes a colonization plan, using start site 0.
//   Same as galCol_plan above except that we'll search for a good end Site j
// to colonize, before searching for a site i to colonize from. This seems to
// be slightly faster than the above.
bool galCol_planEndFst( GalColInstance * gci );


// Tests how good a colonization plan is by comparing it to the best possible
// colonization where site 0 colonizes all other sites, e.g. in terms of speed.
void galCol_testPlan( GalColInstance * gci );


#endif // galColPlan_H

