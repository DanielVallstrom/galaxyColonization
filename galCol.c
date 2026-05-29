// Calculate a plan for galaxy colonization. And test how good it is.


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


#include "galCol.h"
#include "common.h"
#include "compilerMacros.h"

#include <stdlib.h>
#include <stdio.h>
#include <time.h>
#include <math.h>
#include <assert.h>
#include <string.h>
#include <float.h>


// For floating point comparisons in assertions. What should it be? Maybe it
// could be 0 when the numbers are calculated in the same manner?
//   We'll define it large to be on the safe side, since having it large
// should not make any practical difference.
#define EpsilonCmp (0.00001)


// Returns an empty galaxy, with coordinates arrays NULL.
GalColInstance * galCol_newInstance(void)
{
    GalColInstance * gci = malloc( sizeof(GalColInstance) );

    if ( gci == NULL )
    {
        fprintf( stderr, "\nError: not enough memory.\n\n" );

        return NULL;
    }


    // Set up the settings part. ----------------------------

    gci->settings = malloc( sizeof(Settings) );

    if ( gci->settings == NULL )
    {
        fprintf( stderr, "\nError: not enough memory.\n\n" );

        return NULL;
    }

    gci->settings->verbosityVector = 3;
    gci->settings->verbosityVector |= GalColVerbosity_printSeed;

    gci->settings->seed = time(NULL);
    srand(gci->settings->seed);

    gci->settings->nrOfProbes  = MaxNrOfProbes;
    gci->settings->siteDensity = MilkyWayDensity;

    gci->settings->centerBias = CenterBias;

    gci->settings->nrOfSpiralArms = NrOfMilkyWayArms;
    gci->settings->galaxyType = GalaxyType_spiral;

    gci->settings->moreEvenGal = 0.2;
    gci->settings->randomSite  = 0.02;


    // Set up the galaxy part. ------------------------------

    gci->galaxy = malloc( sizeof(Galaxy) );

    if ( gci->galaxy == NULL )
    {
        fprintf( stderr, "\nError: not enough memory.\n\n" );

        return NULL;
    }

    gci->galaxy->nrOfSites  = 8000;
    gci->galaxy->nrOfSitesOrig = gci->galaxy->nrOfSites;

    gci->galaxy->zRadius    = 6;
    gci->galaxy->useZCoords = true;

    // Allocated later, elsewhere.
    //gci->galaxy->x = NULL;
    //gci->galaxy->y = NULL;
    gci->galaxy->xy = NULL;
    gci->galaxy->paths = NULL;
    gci->galaxy->aux = NULL;
    gci->galaxy->nrOfLocalSites = NULL;
    gci->galaxy->z = NULL;
    gci->galaxy->nrOfProbes = NULL;
    gci->galaxy->pathLengths = NULL;

    gci->galaxy->radius = galCol_appropriateRadius(gci->galaxy->nrOfSites,gci);
    gci->settings->nrOfProbes = galCol_appropriateNrOfProbes(gci);

    return gci;
}


// Returns an appropriate radius for a number of sites, so that the
// radius gives the site density d=gci->settings->siteDensity.
//   d = n / (pi * r^2),  or  d = n / (pi * r^2 * galaxyThickness)
Dist galCol_appropriateRadius( SiteN nrOfSites, GalColInstance * gci )
{
    if ( !gci->galaxy->useZCoords  ||  ( gci->galaxy->zRadius == 0 ) )
    {
        return sqrtl( (long double)nrOfSites /
                      ( 3.14159 * gci->settings->siteDensity ) ) ;
    }
    else
    {
        return sqrtl( (long double)nrOfSites /
                      ( 3.14159 * 2*gci->galaxy->zRadius *
                      gci->settings->siteDensity ) ) ;
    }
}


// Returns an appropriate number of probes available at the outset.
ProbeN galCol_appropriateNrOfProbes( GalColInstance * gci )
{
    double p = (double)gci->galaxy->radius / 30;

    if ( gci->galaxy->useZCoords  &&  gci->galaxy->zRadius >= 2 )
    {
        p *= (double)gci->galaxy->zRadius / 2;
    }

    p = min( MaxNrOfProbes, p );

    return max( p, 2 );
}


// Allocates coordinate arrays. Returns true iff it failed.
bool galCol_allocCoords( GalColInstance * gci )
{
    Galaxy * g = gci->galaxy;

    //g->x = malloc( sizeof(Coord)  *     g->nrOfSites );
    //g->y = malloc( sizeof(Coord)  *     g->nrOfSites );
    g->xy  = malloc( sizeof(Coord)  * 2 * g->nrOfSites );

    if ( g->useZCoords )
    {
        g->z = malloc( sizeof(ZCoord) * g->nrOfSites );
    }

    if ( ( g->xy == NULL )  ||  ( g->useZCoords && ( g->z == NULL ) ) )
    {
        return true;
    }

    return false;
}



// Populate a galaxy, randomly.
//   The center will be left empty by an offset of Offset.
void galCol_populateGalaxyRandom( GalColInstance * gci )
{
    // Generate a random distance and a random xy-angle, and a random z-angle
    // when used.

    Galaxy * g = gci->galaxy;

    SiteN nrOfSites = g->nrOfSites;

    Coord * gxy    = g->xy;
    Coord * gxyEnd = gxy + 2 * nrOfSites;

    Dist r1 = g->radius + 1 - Offset;

    Dist d;

    double a;  // xy-angle


    if ( !(g->useZCoords) )
    {
        while ( gxy != gxyEnd )
        {
            // Generate a random distance.
            d = Offset + randomN(r1);

            // Generate random xy-angle.
            a = RandomAngle();

            *gxy = cos(a) * d;
            gxy++;
            *gxy = sin(a) * d;
            gxy++;
        }
    }
    else
    {
        ZCoord * gz  = g->z;
        Dist     rz  = g->zRadius;
        Dist     dz1 = 2 * rz + 1;

        while ( gxy != gxyEnd )
        {
            // Generate a random distance.
            d = Offset + randomN(r1);

            // Generate random xy-angle.
            a = RandomAngle();

            *gxy = cos(a) * d;
            gxy++;
            *gxy = sin(a) * d;
            gxy++;

            // Generate random z-value.
            *gz = randomN(dz1) - rz;
            gz++;
        }
    }  


    #if AssertionLevel >= 4  &&  !defined(NDEBUG)  &&  Offset >= 2
    if ( !(g->useZCoords) )
    {
        gxy = g->xy;
        while ( gxy != gxyEnd )
        {
            assert( gxy[0] != 0  ||  gxy[1] != 0 );
            gxy += 2;
        }
    }
    #endif


    return;
}



// Populate a spiral galaxy, randomly.
//   The center will be left empty by an offset of Offset.
// We'll generate the galaxy as described here, with minor adaptions and
// alterations (avoiding division by 0 e.g.):
/*
https://itinerantgames.tumblr.com/post/78592276402/a-2d-procedural-galaxy-
with-c
*/
void galCol_populateGalaxySpiral( GalColInstance * gci )
{
    // Generate a random distance and a random xy-angle, and a random z-angle
    // when used.

    Galaxy   * g = gci->galaxy;
    Settings * s = gci->settings;

    SiteN nrOfSites = g->nrOfSites;

    Coord * gxy    = g->xy;
    Coord * gxyEnd = gxy + 2 * nrOfSites;

    ZCoord * gz  = g->z;

    double radius = g->radius;
    uint32_t r1   = g->radius + 1 - Offset;

    uint8_t nrOfArms = s->nrOfSpiralArms;

    double armSep = 2 * PI / nrOfArms;

    bool useZ = g->useZCoords;

    ZCoord rz  = g->zRadius;
    uint32_t dz1 = 2 * rz + 1;

    double armWidth = 0.5;  // The width of the spiral arms.

    uint32_t rotationFactor = 5;

    while ( gxy != gxyEnd )
    {
        // Generate a random distance.
        double d = Offset + randomN(r1);

        if ( !( RandomD() <= s->moreEvenGal ) )
        {
            d = (d/radius)*(d/radius) * radius;  // Use this suggestion??
        }

        assert( d <= g->radius + EpsilonCmp );

        double a; // The xy-angle.

        // Generate random xy-angle.
        if ( RandomD() <= s->randomSite )
        {
            // Generate a completely random xy-angle.
            a = RandomAngle();
        }
        else
        {
            // Generate a random spiral angle.

            double arm = randomN(nrOfArms) * armSep;

            double b   = RandomD()*armWidth - armWidth/2;  // Angle within arm.
                   b   = b * ( radius / (d+0.001) );  // d can be 0.
            double bSqSigned = b*b;
            if (b<0) bSqSigned = -1 * bSqSigned;

            double rotation = (d/radius) * rotationFactor;

            a = arm + bSqSigned + rotation;
        }

        // Convert into gxy.
        *gxy = cos(a) * d;
        assert( *gxy <= g->radius );
        assert( -1*(Coord)(g->radius) <= *gxy );
        gxy++;
        *gxy = sin(a) * d;
        assert( *gxy <= g->radius );
        assert( -1*(Coord)(g->radius) <= *gxy );
        gxy++;

        // Generate random z-value.
        if (useZ)
        {
            *gz = (ZCoord)randomN(dz1) - rz;
            gz++;
        }
    }

    return;
}



// Returns the site closest to the galaxy center of centerBias many random
// sites.
Site galCol_randomSite( GalColInstance * gci )
{
    Galaxy * g = gci->galaxy;

    SiteN nrOfSites = g->nrOfSites;

    Coord * gxy  = g->xy;
    ZCoord * gz  = g->z;

    bool useZ = g->useZCoords;

    SiteN centerBias = max(gci->settings->centerBias,1);

    // The site closest to the center so far.
    Site minSite = UndefSite;

    // The squared distance to the center for site minSite.
    SiteN minSiteCenterDistSq = Site_Max;

    do
    {
        Site i = randomN(nrOfSites);

        SiteN xd = abs( xCoord(gxy,i) );
        SiteN yd = abs( yCoord(gxy,i) );
        SiteN zd;
        if (useZ) zd = abs( gz[i] );

        SiteN dSq = xd*xd + yd*yd;
        if (useZ) dSq += zd*zd;

        if ( dSq < minSiteCenterDistSq )
        {
            minSite = i;
            minSiteCenterDistSq = dSq;
        }

        centerBias--;
    }
    while ( centerBias != 0 );

    return minSite;
}


// The aux array default size will be multiplied by this value. Should be
// 1. For testing. Larger values do improve the "hashing", but 1 is fine.
#define AuxSize 1


// Returns k' iff (xj,yj) is equal to site k' that's in the first n positions
// in e starting in k. Otherwise returns UndefSite.
static inline Site
siteInList( Coord xj, Coord yj, Site * e, Site k, Coord n, Coord * gxy0 )
{
    for ( ; n != 0; n--, k=e[k] )
    {
        if ( xCoord(gxy0,k) == xj  &&  yCoord(gxy0,k) == yj )
        {
            return k;
        }
    }

    return UndefSite;
}

// Returns k' iff (xj,yj,zj) is equal to site k' that's in the first n
// positions in e starting in k. Otherwise returns UndefSite.
static inline Site
siteInListZ( Coord xj, Coord yj, ZCoord zj, Site * e, Site k, Coord n,
             Coord * gxy0, ZCoord * gz0 )
{
    for ( ; n != 0; n--, k=e[k] )
    {
        if ( xCoord(gxy0,k) == xj  &&  yCoord(gxy0,k) == yj  &&  gz0[k] == zj )
        {
            return k;
        }
    }

    return UndefSite;
}


// Sorts the galaxy with respect to the distance to site i (which then becomes
// site 0). Returns 1 iff an allocation error occurred.
//   Sites with the same coordinates as an other site k will be removed (and
// assumed to be colonized locally, from k, say). This may lower nrOfSites.
//   Bucket-sorting is used and the sorting should take linear time.
//   Note: The exact distance is never used, only that sqrt is monotone. 
// Therefor sqrt should just be removed!! And double for distances
// should be replaced with DistSq or CoordSq. See galCol_plan for how it should
// be done. (This function was a bit experimental and ended up a bit messy. It
// should be cleaned up.)
bool galCol_sortGalaxy( GalColInstance * gci, Site i )
{
    // We'll use arrays from the Galaxy struct (and used in the colonization
    // algorithm anyway):
    // An array, b, with buckets.
    // An array, e, with equivalent classes with roughly the same distance to
    // i. The first element, j, in an equivalence class, is from the bucket
    // array. e[j] is the second element, e[e[j]] is the third ...

    Galaxy * g = gci->galaxy;

    SiteN nrOfSites = g->nrOfSites;

    Coord * gxy    = g->xy;
    Coord * gxy0   = g->xy;
    Coord * gxyEnd = gxy + 2 * nrOfSites;

    ZCoord * gz  = g->z;
    ZCoord * gz0 = g->z;

    Coord xi = xCoord(gxy,i);
    Coord yi = yCoord(gxy,i);

    Dist xd;  // x distance
    Dist yd;  // y distance

    double d;  //   distance

    Site * b;  // Buckets. For sorting.
    Site * e;  // Equivalent classes. For sites in the same bucket.

    Site j = 0;  // Current site tested. j == (gxy-gxy0)/2.

    // Just less than the length of the bucket array.
    double bSize = AuxSize*2*nrOfSites - (double)0.0001;
    Site bj;   // Bucket for j.

    // Keeps track of how many site duplicates that are found.
    //SiteN nrOfDuplicates = 0;  // Use nrOfSitesOrig-nrOfSites instead.

    // The square root of the max distance.
    double maxDistSqRt;

    // The max distance.
    double maxDist;

    // Root-scaling of the buckets is used if this is true. Otherwise linear
    // scaling is used. If i is close to the center, and the sites are    
    // quadratically biased towards the center (w.r.t. distance, note (so
    // "doubly quadratically" biased)), we'll use root-scaling.
    bool rootScaling = gci->settings->galaxyType == GalaxyType_spiral  &&
                       gci->settings->moreEvenGal < 0.3  &&
                       sqrt( (CoordSq)xi*xi + (CoordSq)yi*yi ) <=
                       0.009 * g->radius;

    SiteN bucketLoad  = 0;  // For collecting stats.
    #if AssertionLevel >= 2
    SiteN bucketComps = 0;  // For collecting stats.
    #endif

    // Allocate the path array if it's NULL.
    if ( g->paths == NULL )
    {
        Site * a = malloc( sizeof(SiteN) * nrOfSites );
        g->paths = a;

        if ( g->paths == NULL )
        {
            return true;
        }

        for ( Site * aEnd = a + nrOfSites; a != aEnd; a++ )
        {
            *a = UndefSite;
        }
    }

    // Allocate the aux array if it's NULL.
    if ( g->aux == NULL )
    {
        Site * a = malloc( sizeof(SiteN) * AuxSize*2*nrOfSites );
        g->aux   = a;

        if ( g->aux == NULL )
        {
            return true;
        }

        for ( Site * aEnd = a + AuxSize*2*nrOfSites; a != aEnd; a++ )
        {
            *a = UndefSite;
        }
    }


    // Allocate new xy and z arrays. They will be copied into at the end.
    //   They are allocated here to be used in the meantime so that gxyNew can
    // hold the length of a segment of sites with equal distances to i:
    // gxyNew[j] == m iff m sites follow with the same distance to i as j has.

    Coord  * gxyNew = calloc( 2 * nrOfSites, sizeof(Coord) );
    ZCoord * gzNew  = NULL;

    if ( g->useZCoords )
    {
        gzNew = malloc( sizeof(ZCoord) * nrOfSites );
    }

    if ( ( gxyNew == NULL )  ||  ( g->useZCoords && ( gzNew == NULL ) ) )
    {
        return true;
    }


    // Number of local sites at a site. The local sites are removed
    // from the xy-coordinates array.
    LocalSitesN * nrOfLocalSites = calloc( nrOfSites, sizeof(LocalSitesN) );
    if ( nrOfLocalSites == NULL )
    {
        return true;
    }


    e = g->paths;
    b = g->aux;

    if ( !(g->useZCoords) )
    {
        maxDist     = g->radius + sqrt( (CoordSq)xi*xi + (CoordSq)yi*yi );
        maxDistSqRt = sqrt(maxDist);

        while ( gxy != gxyEnd )
        {
            Coord xj = *gxy;  // gxy points to xj
            xd = xj - xi;
            gxy++;

            Coord yj = *gxy;
            yd = yj - yi;
            gxy++;

            d = sqrt( (CoordSq)xd*xd + (CoordSq)yd*yd );

            // Find an appropriate bucket, bj, for d (and the current site j).
            // If rootScaling is true, we'll scale the distance for the
            // buckets, giving shorter distances (quadratically) finer
            // granularity (since they are likely to be quadratically many
            // more). 
            bj = rootScaling ? (SiteN)( ( sqrt(d) / maxDistSqRt ) * bSize )  :
                               (SiteN)( (      d  / maxDist     ) * bSize );
            assert( ( ( sqrt(d) / maxDistSqRt ) * bSize ) >= 0 );
            assert( ( (      d  / maxDist     ) * bSize ) >= 0 );
            assert( bj < AuxSize * 2 * g->nrOfSitesOrig );

            // Insert j into the bucket.
            //   We'll keep the buckets sorted too. This ought to be fine
            // since the buckets should be small. If not, one should insert
            // j in the first place (e[j] = b[bj]; b[bj] = j) and sort it out
            // afterwards.
            //   Tests confirm that the buckets are indeed small (bucketComps
            // is small), also for the 3d case.
            if ( b[bj] != UndefSite )
            {
                bucketLoad++;

                assert( e[j] == UndefSite );

                Site k = b[bj];

                Coord xk = xCoord(gxy0,k);
                Coord yk = yCoord(gxy0,k);

                xd = xk - xi;
                yd = yk - yi;

                double dk = sqrt( (CoordSq)xd*xd + (CoordSq)yd*yd );

                if ( d <= dk )
                {
                    if ( d == dk )
                    {
                        Site kk = k;  // This is a bit of a hack.
                        // Check if j is a duplicate of a site further on.
                        if ( xj == xk  &&  yj == yk  ||
                             gxyNew[k] != 0  &&
                             (kk=siteInList( xj, yj, e, e[k], gxyNew[k],
                                             gxy0 )) != UndefSite )
                        {
                            // Remove duplicate j by just not inserting it.
                            //nrOfDuplicates++;
                            nrOfSites--;
                            gxy0[2*j] = UndefCoord;  // Unnecessary.

                            // kk will colonize j.
                            nrOfLocalSites[kk]++;

                            // One could try to insert one of the 3 other
                            // sites with the exact same distance as j.
                            // Do that?? (E.g. if i==(0,0) and j==(1,1), then
                            // try (1,-1), (-1,1), and (-1,-1).)
                        }
                        else
                        {
                            // Mark that there are gxyNew[k]+1 sites with
                            // equal distance to i from j.
                            gxyNew[j] = gxyNew[k]+1;

                            e[j] = k;
                            b[bj] = j;
                        }
                    }
                    else
                    {
                        e[j] = k;
                        b[bj] = j;
                    }
                }
                else
                {
                    if ( e[k] == UndefSite )
                    {
                        e[k] = j;
                    }
                    else
                    {
                        Site kPrev;  // k's previous value.
                        do
                        {
                            kPrev = k;
                            k = e[k];

                            xk = xCoord(gxy0,k);
                            yk = yCoord(gxy0,k);

                            xd = xk - xi;
                            yd = yk - yi;

                            dk = sqrt( (CoordSq)xd*xd + (CoordSq)yd*yd );

                            #if AssertionLevel >= 2
                            bucketComps++;
                            #endif
                        }
                        while ( d>dk && e[k]!=UndefSite );

                        if ( d>dk )
                        {
                            assert( e[k] == UndefSite );
                            e[k] = j;
                        }
                        else
                        {
                            if ( d == dk )
                            {
                                Site kk = k;  // This is a bit of a hack.
                                // Check if j is a duplicate of a site further
                                // on.
                                if ( xj == xk  &&  yj == yk  ||
                                     gxyNew[k] != 0  &&
                                     (kk=siteInList( xj, yj, e, e[k],
                                                     gxyNew[k], gxy0 )) !=
                                     UndefSite )
                                {
                                    // Remove duplicate j by just not
                                    // inserting it.
                                    //nrOfDuplicates++;
                                    nrOfSites--;
                                    gxy0[2*j] = UndefCoord;  // Unnecessary.

                                    // kk will colonize j.
                                    nrOfLocalSites[kk]++;
                                }
                                else
                                {
                                    // Mark that there are gxyNew[k]+1 sites
                                    // with equal distance to i from j.
                                    gxyNew[j] = gxyNew[k]+1;

                                    e[kPrev] = j;
                                    e[j] = k;
                                 }
                            }
                            else
                            {
                                e[kPrev] = j;
                                e[j] = k;
                            }
                        }
                    }
                }
            }
            else  // if ( b[bj] != UndefSite )
            {
                b[bj] = j;
            }

            j++;
        }
    }
    else  // useZCoords
    {
        ZCoord zi = gz0[i];
        Dist zd;  // z distance

        // The below max distance could be slightly larger than the exact
        // max. But it won't matter much.
        maxDist     = sqrt( (CoordSq)(g->radius)  * g->radius +
                            (CoordSq)(g->zRadius) * g->zRadius ) +
                      sqrt( (CoordSq)xi*xi + (CoordSq)yi*yi + (CoordSq)zi*zi );
        maxDistSqRt = sqrt(maxDist);

        while ( gxy != gxyEnd )
        {
            Coord xj = *gxy;  // gxy points to xj
            xd = xj - xi;
            gxy++;

            Coord yj = *gxy;
            yd = yj - yi;
            gxy++;

            zd = *gz - zi;  // gz points to zj
            assert( gz - gz0 == j );
            gz++;

            d = sqrt( (CoordSq)xd*xd + (CoordSq)yd*yd + (CoordSq)zd*zd );

            // Find an appropriate bucket, bj, for d (and the current site j).
            // If rootScaling is true, we'll scale the distance for the
            // buckets, giving shorter distances (quadratically) finer
            // granularity (since they are likely to be quadratically many
            // more). 
            bj = rootScaling ? (SiteN)( ( sqrt(d) / maxDistSqRt ) * bSize )  :
                               (SiteN)( (      d  / maxDist     ) * bSize );
            assert( ( ( sqrt(d) / maxDistSqRt ) * bSize ) >= 0 );
            assert( ( (      d  / maxDist     ) * bSize ) >= 0 );
            assert( bj < AuxSize * 2 * g->nrOfSitesOrig );

            // Insert j into the bucket.
            //   We'll keep the buckets sorted too. This ought to be fine
            // since the buckets should be small. If not, one should insert
            // j in the first place (e[j] = b[bj]; b[bj] = j) and sort it out
            // afterwards.
            //   Tests confirm that the buckets are indeed small (bucketComps
            // is small), also for the 3d case.
            if ( b[bj] != UndefSite )
            {
                bucketLoad++;

                assert( e[j] == UndefSite );

                Site k = b[bj];

                Coord xk = xCoord(gxy0,k);
                Coord yk = yCoord(gxy0,k);

                xd = xk - xi;
                yd = yk - yi;
                zd = gz0[k] - zi;

                double dk = sqrt( (CoordSq)xd*xd + (CoordSq)yd*yd +
                                  (CoordSq)zd*zd );

                if ( d <= dk )
                {
                    if ( d == dk )
                    {
                        Site kk = k;  // This is a bit of a hack.
                        // Check if j is a duplicate of a site further on.
                        if ( xj == xk  &&  yj == yk  &&  gz0[j] == gz0[k]  ||
                             gxyNew[k] != 0  &&
                             (kk=siteInListZ( xj, yj, gz0[j], e, e[k],
                                              gxyNew[k], gxy0, gz0 )) !=
                             UndefSite )
                        {
                            // Remove duplicate j by just not inserting it.
                            //nrOfDuplicates++;
                            nrOfSites--;
                            gxy0[2*j] = UndefCoord;  // Unnecessary.

                            // kk will colonize j.
                            nrOfLocalSites[kk]++;

                            // One could try to insert one of the 7 other
                            // sites with the exact same distance as j.
                            // Do that?? (E.g. if i==(0,0,0) and j==(1,1,1),
                            // then try (1,1,-1), (1,-1,1), (1,-1,-1),
                            // (-1,1,1), (-1,1,-1), (-1,-1,1), and (-1,-1,-1).)
                        }
                        else
                        {
                            // Mark that there are gxyNew[k]+1 sites with
                            // equal distance to i from j.
                            gxyNew[j] = gxyNew[k]+1;

                            e[j] = k;
                            b[bj] = j;
                        }
                    }
                    else
                    {
                        e[j] = k;
                        b[bj] = j;
                    }
                }
                else
                {
                    if ( e[k] == UndefSite )
                    {
                        e[k] = j;
                    }
                    else
                    {
                        Site kPrev;  // k's previous value.
                        do
                        {
                            kPrev = k;
                            k = e[k];

                            xk = xCoord(gxy0,k);
                            yk = yCoord(gxy0,k);

                            xd = xk - xi;
                            yd = yk - yi;
                            zd = gz0[k] - zi;

                            dk = sqrt( (CoordSq)xd*xd + (CoordSq)yd*yd +
                                       (CoordSq)zd*zd );

                            #if AssertionLevel >= 2
                            bucketComps++;
                            #endif
                        }
                        while ( d>dk && e[k]!=UndefSite );

                        if ( d>dk )
                        {
                            assert( e[k] == UndefSite );
                            e[k] = j;
                        }
                        else
                        {
                            if ( d == dk )
                            {
                                Site kk = k;  // This is a bit of a hack.
                                // Check if j is a duplicate of a site further
                                // on.
                                if ( xj == xk  &&  yj == yk  &&
                                     gz0[j] == gz0[k]  ||
                                     gxyNew[k] != 0  &&
                                     (kk=siteInListZ( xj, yj, gz0[j], e, e[k],
                                                      gxyNew[k], gxy0,
                                                      gz0 )) != UndefSite )
                                {
                                    // Remove duplicate j by just not
                                    // inserting it.
                                    //nrOfDuplicates++;
                                    nrOfSites--;
                                    gxy0[2*j] = UndefCoord;  // Unnecessary.

                                    // kk will colonize j.
                                    nrOfLocalSites[kk]++;
                                }
                                else
                                {
                                    // Mark that there are gxyNew[k]+1 sites
                                    // with equal distance to i from j.
                                    gxyNew[j] = gxyNew[k]+1;

                                    e[kPrev] = j;
                                    e[j] = k;
                                 }
                            }
                            else
                            {
                                e[kPrev] = j;
                                e[j] = k;
                            }
                        }
                    }
                }
            }
            else
            {
                b[bj] = j;
            }

            j++;
        }
    }


    // Print result.
    if ( gci->settings->verbosityVector & GalColVerbosity_printResult )
    {
        if ( !(g->useZCoords) )
        {
            printf( "Site 0: (%i,%i)\n", xi, yi );
            printf( "Fraction of max distance: %g\n",
                    sqrt( (CoordSq)xi*xi + (CoordSq)yi*yi )  /  g->radius );
        }
        else
        {
            printf( "Site 0: (%i,%i,%i)\n", xi, yi, g->z[i] );
            printf( "XY fraction of xy max distance: %g\n",
                    sqrt( (CoordSq)xi*xi + (CoordSq)yi*yi )  /  g->radius );
        }
    }

    // Print info.
    if ( gci->settings->verbosityVector & GalColVerbosity_printInfo )
    {
        printf( "Root scaling: %u\n", rootScaling );
        printf( "Bucket load: %u\n", bucketLoad );
        printf( "Number of locally colonized sites: %u\n",
                g->nrOfSitesOrig - nrOfSites );
        #if AssertionLevel >= 2
        printf( "Bucket comparisons: %u\n", bucketComps );
        #endif
    }


    // Allocate nrOfProbes. It will be set up next.
    g->nrOfProbes = malloc( sizeof(ProbeN) * nrOfSites );

    if ( g->nrOfProbes == NULL )
    {
        return true;
    }

    // Allocate nrOfLocalSites. It will be set up next.
    g->nrOfLocalSites = malloc( sizeof(LocalSitesN) * nrOfSites );

    if ( g->nrOfLocalSites == NULL )
    {
        return true;
    }

    // We'll copy in the sites in distance order.
    //   We will at the same time handle nrOfLocalSites and nrOfProbes.

    SiteN bjEnd = AuxSize * 2 * g->nrOfSitesOrig;

    // Go through the buckets.
    Site p = 0;  // Sites for probes.
    ProbeN nrOfProbes0 = gci->settings->nrOfProbes;
    for ( j = 0, bj = 0, p = 0; bj != bjEnd; bj++ )
    {
        if ( b[bj] != UndefSite )
        {
            Site k = b[bj];

            gxyNew[j] = xCoord(gxy0,k);
            j++;
            gxyNew[j] = yCoord(gxy0,k);
            j++;

            // Update nrOfProbes. k maps to p. p will colonize local sites,
            // but will also subsume local sites' probes.
            g->nrOfProbes[p] = nrOfProbes0 +
                               nrOfLocalSites[k] * nrOfProbes0 - 
                               nrOfLocalSites[k];
            g->nrOfLocalSites[p] = nrOfLocalSites[k];
            p++;

            for ( k = e[k]; k!=UndefSite; k = e[k] )
            {
                gxyNew[j] = xCoord(gxy0,k);
                j++;
                gxyNew[j] = yCoord(gxy0,k);
                j++;

                g->nrOfProbes[p] = nrOfProbes0 +
                                   nrOfLocalSites[k] * nrOfProbes0 - 
                                   nrOfLocalSites[k];
                g->nrOfLocalSites[p] = nrOfLocalSites[k];
                p++;
            }
        }
    }

    assert( p ==   nrOfSites );
    assert( j == 2*nrOfSites );
    assert( gxyNew[0] == xi );
    assert( gxyNew[1] == yi );

    if ( g->useZCoords )
    {
        // Go through the buckets.
        for ( j = 0, bj = 0; bj != bjEnd; bj++ )
        {
            if ( b[bj] != UndefSite )
            {
                Site k = b[bj];

                gzNew[j] = gz0[k];
                j++;

                for ( k = e[k]; k!=UndefSite; k = e[k] )
                {
                    gzNew[j] = gz0[k];
                    j++;
                }
            }
        }

        assert( j == nrOfSites );
        assert( gzNew[0] == gz0[i] );
    }


    // Update g.
    g->xy = gxyNew;
    g->z  = gzNew;
    g->nrOfSites = nrOfSites;


    // Check that the sites are sorted.
    //   Note: The exact distance is never used, only that sqrt is monotone. 
    // Therefor sqrt should just be removed! And double for distances
    // should be replaced with DistSq.
    //   Also collects stats on nrOfLocalSites.
    #if AssertionLevel >= 4  &&  !defined(NDEBUG)
    {
        Coord x0 = xCoord(gxyNew,0);
        Coord y0 = yCoord(gxyNew,0);
        Coord z0;

        // nrOfSitesWithNLocals[n] will hold the number of sites that has n
        // local sites.
        Site * nrOfSitesWithNLocals = g->paths;

        // There are no sites with more local sites than maxLocals.
        SiteN maxLocals = 0;

        memset( nrOfSitesWithNLocals, 0, nrOfSites * sizeof(Site));

        bool useZCoords = g->useZCoords;

        if (useZCoords)
        {
            z0 = gzNew[0];
        }

        DistSq dPrev = 0;  // The distance to site 0 for site k-1.

        nrOfSitesWithNLocals[g->nrOfLocalSites[0]]++;
        maxLocals = max( maxLocals, g->nrOfLocalSites[0] );

        for ( Site k = 1; k != nrOfSites; k++ )
        {
            DistSq dk;

            Dist xdk = xCoord(gxyNew,k) - x0;
            Dist ydk = yCoord(gxyNew,k) - y0;

            if (!useZCoords)
            {
                dk = /*sqrt*/( (CoordSq)xdk*xdk + (CoordSq)ydk*ydk );
            }
            else
            {
                ZDist zdk = gzNew[k] - z0;

                dk = /*sqrt*/( (CoordSq)xdk*xdk + (CoordSq)ydk*ydk +
                               (CoordSq)zdk*zdk );
            }

            assert ( dPrev <= dk );

            dPrev = dk;

            nrOfSitesWithNLocals[g->nrOfLocalSites[k]]++;
            maxLocals = max( maxLocals, g->nrOfLocalSites[k] );
        }

        // Print local sites info.
        if ( gci->settings->verbosityVector & GalColVerbosity_printInfo )
        {
            printf( "Number of local colonizations (at the same "
                    "coordinates):\n" );
            for ( Site k = 0; k != maxLocals+1; k++ )
            {
                printf( "%u: %u\n", k, nrOfSitesWithNLocals[k] );
            }
        }
    }
    #endif


    // Free old, unsorted, coordinate arrays.  And other local arrays.
    free(gxy0);
    if (g->useZCoords) free(gz0);
    free(nrOfLocalSites);


    return false;
}


// Site 0 is defined as colonized.
#define IsColonized(k)  ( pathLengths[k] != UndefDist )
#define IsActive(k)  ( IsColonized(k)  &&  nrOfProbes[k] != 0 )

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
//   Note: The exact distance is never used, only that sqrt is monotone. 
// Therefor sqrt is removed. And double for distances is replaced with 
// a square integer type. Type double is used for colonization path distances
// though.
bool galCol_plan( GalColInstance * gci )
{
    Galaxy * g = gci->galaxy;

    SiteN nrOfSites = g->nrOfSites;

    Coord * gxy = g->xy;
    ZCoord * gz = g->z;

    ProbeN * nrOfProbes = g->nrOfProbes;

    Site minUncol = 1;  // The smallest sites yet uncolonized.

    // The smallest colonized site that still has probes to colonize with.
    Site minActive = 0;

    Site maxActive = 0;  // The largest colonized site that has probes.

    // The path distances.
    double * pathLengths;

    Site * distSq0 = g->aux;  // Squared distances to site 0.

    // Will contain the colonization, in order, starting with 0. So colOrder[1]
    // is the site colonized first, and colOrder[nrOfSites-1] is the site
    // colonized last.
    Site * colOrder = g->aux + nrOfSites;

    // Colonization paths, pointing in the opposite direction.
    Site * paths = g->paths;

    //LocalSitesN * nrOfLocalSites = g->nrOfLocalSites;

    bool useZ = g->useZCoords;


    // Allocate pathLengths.
    if ( g->pathLengths == NULL )
    {
        pathLengths = malloc( sizeof(double) * nrOfSites );

        if ( pathLengths == NULL )
        {
            return true;
        }

        g->pathLengths = pathLengths;
    }
    else
    {
        pathLengths = g->pathLengths;
    }


    // Initialize arrays.
    for ( Site i = 0; i != nrOfSites; i++ )
    {
        pathLengths[i] = UndefDist;
        paths[i] = UndefSite;
    }
    pathLengths[0] = 0;


    // Set the first site in the colonization order to 0.
    *colOrder = 0;
    colOrder++;


    // Set up distSq0.
    {
        Coord x0 = xCoord(gxy,0);
        Coord y0 = yCoord(gxy,0);
        Coord z0;
        if (useZ) z0 = gz[0];

        for ( Site n = 0; n != nrOfSites; n++ )
        {
            SiteN xd = abs( xCoord(gxy,n) - x0 );
            SiteN yd = abs( yCoord(gxy,n) - y0 );
            SiteN zd;
            if (useZ) zd = abs( gz[n] - z0 );

            distSq0[n] = xd*xd + yd*yd;
            if (useZ) distSq0[n] += zd*zd;
        }
    }


    // Colonize all sites.
    //Site j = UndefSite;  // See below.
    while ( minUncol != nrOfSites )
    {
        // Find next colonization (i,j): i is to colonize j.

        double minDist = DBL_MAX;  // min distance found so far.
        Site i = UndefSite;  // (i,j) is the end of the shortest colonization
        Site j = UndefSite;  // found so far.
        Site m = minActive;  // For i search.
        Site n;              // For j search.

        do  // Go through active sites, for i.
        {
            // Make sure that m is active.
            if ( IsActive(m) )
            {
                Coord xm = xCoord(gxy,m);
                Coord ym = yCoord(gxy,m);
                ZCoord zm;
                if (useZ) zm = gz[m];

                n = minUncol;
                do  // Go through uncolonized sites, for j.
                {
                    // See if we can abort this j search; if all remaining
                    // sites are too far away from site 0, we can break. And
                    // the distance from site 0 to site n is a lower bound.
                    if ( sqrt( distSq0[n] ) >= minDist )
                    {
                        break;
                    }

                    // Make sure that n is uncolonized.
                    if ( !IsColonized(n) )
                    {
                        SiteN xd = abs(xCoord(gxy,n)-xm);
                        SiteN yd = abs(yCoord(gxy,n)-ym);
                        SiteN zd;
                        if (useZ) zd = abs(gz[n]-zm);

                        SiteN mnDistSq = xd*xd + yd*yd;
                        if (useZ) mnDistSq += zd*zd;

                        assert( pathLengths[m] + sqrt(mnDistSq) + EpsilonCmp >=
                                sqrt( distSq0[n] ) );

                        // Check if (m,n) colonization is smaller than (i,j).
                        if ( pathLengths[m] + sqrt(mnDistSq) < minDist )
                        {
                            i = m;
                            j = n;
                            minDist = pathLengths[m] + sqrt(mnDistSq);
                        }
                    }

                    n++;
                }
                while ( n != nrOfSites );
            }

            m++;
        }
        while ( m <= maxActive );


        // Colonize j from i.

        *colOrder = j;
        colOrder++;

        assert( nrOfProbes[i] > 0 );
        nrOfProbes[i]--;

        paths[j] = i;
        pathLengths[j] = minDist;
        assert( minDist + EpsilonCmp >= sqrt( distSq0[j] ) );

        // Update minActive w.r.t. j.
        if Unlikely( j < minActive  &&  nrOfProbes[j] != 0  )
        {
            minActive = j;
        }

        // Update minActive w.r.t. i.
        if ( nrOfProbes[i] == 0  &&  minActive == i )
        {
            // Increment minActive to the next active site.
            do
            {
                minActive++;
            }
            while ( !IsActive(minActive) );
        }

        // Update maxActive w.r.t. j. And then w.r.t. i.
        if ( j > maxActive  &&  nrOfProbes[j] != 0 )
        {
            maxActive = j;
        }
        else if Unlikely( i == maxActive  &&  nrOfProbes[i] == 0 )
        {
            // Decrement maxActive to previous active site.
            do
            {
                maxActive--;
            }
            while ( !IsActive(maxActive) );
        }

        // Update minUncol.
        if ( j == minUncol )
        {
            // Increase minUncol to the next uncolonized site.
            do
            {
                minUncol++;
            }
            while ( minUncol != nrOfSites  &&  IsColonized(minUncol) );
        }
    }

    assert( paths[0] == UndefSite );
    //paths[0] = j;  // The site with longest path.

    assert( colOrder == g->aux + 2*nrOfSites );

    return false;
}


// Makes a colonization plan, using start site 0.
//   Same as galCol_plan above except that we'll search for a good end Site j
// to colonize, before searching for a site i to colonize from. This seems to
// be slightly faster than the above.
bool galCol_planEndFst( GalColInstance * gci )
{
    Galaxy * g = gci->galaxy;

    SiteN nrOfSites = g->nrOfSites;

    Coord * gxy = g->xy;
    ZCoord * gz = g->z;

    ProbeN * nrOfProbes = g->nrOfProbes;

    Site minUncol = 1;  // The smallest sites yet uncolonized.

    // The smallest colonized site that still has probes to colonize with.
    Site minActive = 0;

    Site maxActive = 0;  // The largest colonized site that has probes.

    // The path distances.
    double * pathLengths;

    Site * distSq0 = g->aux;  // Squared distances to site 0.

    // Will contain the colonization, in order, starting with 0. So colOrder[1]
    // is the site colonized first, and colOrder[nrOfSites-1] is the site
    // colonized last.
    Site * colOrder = g->aux + nrOfSites;

    // Colonization paths, pointing in the opposite direction.
    Site * paths = g->paths;

    //LocalSitesN * nrOfLocalSites = g->nrOfLocalSites;

    bool useZ = g->useZCoords;


    // Allocate pathLengths.
    if ( g->pathLengths == NULL )
    {
        pathLengths = malloc( sizeof(double) * nrOfSites );

        if ( pathLengths == NULL )
        {
            return true;
        }

        g->pathLengths = pathLengths;
    }
    else
    {
        pathLengths = g->pathLengths;
    }


    // Initialize arrays.
    for ( Site i = 0; i != nrOfSites; i++ )
    {
        pathLengths[i] = UndefDist;
        paths[i] = UndefSite;
    }
    pathLengths[0] = 0;


    // Set the first site in the colonization order to 0.
    *colOrder = 0;
    colOrder++;


    // Set up distSq0.
    {
        Coord x0 = xCoord(gxy,0);
        Coord y0 = yCoord(gxy,0);
        ZCoord z0;
        if (useZ) z0 = gz[0];

        for ( Site n = 0; n != nrOfSites; n++ )
        {
            SiteN xd = abs( xCoord(gxy,n) - x0 );
            SiteN yd = abs( yCoord(gxy,n) - y0 );
            SiteN zd;
            if (useZ) zd = abs( gz[n] - z0 );

            distSq0[n] = xd*xd + yd*yd;
            if (useZ) distSq0[n] += zd*zd;
        }
    }


    // Colonize all sites.
    //Site j = UndefSite;  // See below.
    while ( minUncol != nrOfSites )
    {
        // Find next colonization (i,j): i is to colonize j.

        double minDist = DBL_MAX;  // min distance found so far.
        Site i = UndefSite;  // (i,j) is the end of the shortest colonization
        Site j = UndefSite;  // found so far.
        Site m;              // For i search.
        Site n = minUncol;   // For j search.

        do  // Go through uncolonized sites, for j.
        {
            // See if we can abort this j search; if all remaining
            // sites are too far away from site 0, we can break. And
            // the distance from site 0 to site n is a lower bound.
            if ( sqrt( distSq0[n] ) >= minDist )
            {
                break;
            }

            // Make sure that n is uncolonized.
            if ( !IsColonized(n) )
            {
                Coord xn = xCoord(gxy,n);
                Coord yn = yCoord(gxy,n);
                Coord zn;
                if (useZ) zn = gz[n];

                m = minActive;
                do  // Go through active sites, for i.
                {
                    // Make sure that m is active.
                    if ( IsActive(m) )
                    {
                        SiteN xd = abs(xCoord(gxy,m)-xn);
                        SiteN yd = abs(yCoord(gxy,m)-yn);
                        SiteN zd;
                        if (useZ) zd = abs(gz[m]-zn);

                        SiteN mnDistSq = xd*xd + yd*yd;
                        if (useZ) mnDistSq += zd*zd;

                        assert( pathLengths[m] + sqrt(mnDistSq) + EpsilonCmp >=
                                sqrt( distSq0[n] ) );

                        // Check if (m,n) colonization is smaller than (i,j).
                        if ( pathLengths[m] + sqrt(mnDistSq) < minDist )
                        {
                            i = m;
                            j = n;
                            minDist = pathLengths[m] + sqrt(mnDistSq);
                        }
                    }

                    m++;
                }
                while ( m <= maxActive );
            }

            n++;
        }
        while ( n != nrOfSites );


        // Colonize j from i.

        *colOrder = j;
        colOrder++;

        assert( nrOfProbes[i] > 0 );
        nrOfProbes[i]--;

        paths[j] = i;
        pathLengths[j] = minDist;
        assert( minDist + EpsilonCmp >= sqrt( distSq0[j] ) );

        // Update minActive w.r.t. j.
        if Unlikely( j < minActive  &&  nrOfProbes[j] != 0  )
        {
            minActive = j;
        }

        // Update minActive w.r.t. i.
        if ( nrOfProbes[i] == 0  &&  minActive == i )
        {
            // Increment minActive to the next active site.
            do
            {
                minActive++;
            }
            while ( !IsActive(minActive) );
        }

        // Update maxActive w.r.t. j. And then w.r.t. i.
        if ( j > maxActive  &&  nrOfProbes[j] != 0 )
        {
            maxActive = j;
        }
        else if Unlikely( i == maxActive  &&  nrOfProbes[i] == 0 )
        {
            // Decrement maxActive to previous active site.
            do
            {
                maxActive--;
            }
            while ( !IsActive(maxActive) );
        }

        // Update minUncol.
        if ( j == minUncol )
        {
            // Increase minUncol to the next uncolonized site.
            do
            {
                minUncol++;
            }
            while ( minUncol != nrOfSites  &&  IsColonized(minUncol) );
        }
    }

    assert( paths[0] == UndefSite );
    //paths[0] = j;  // The site with longest path.

    assert( colOrder == g->aux + 2*nrOfSites );

    return false;
}



// Tests how good a colonization plan is by comparing it to the best possible
// colonization where site 0 colonizes all other sites, e.g. in terms of speed.
void galCol_testPlan( GalColInstance * gci )
{
    Galaxy * g = gci->galaxy;

    SiteN nrOfSites = g->nrOfSites;

    // The path distances.
    double * pathLengths = g->pathLengths;

    Site * distSq0 = g->aux;  // Squared distances to site 0.

    // Contains the colonization, in order, starting with 0. So colOrder[1]
    // is the site colonized first, and colOrder[nrOfSites-1] is the site
    // colonized last.
    Site * colOrder = g->aux+nrOfSites;

    // Colonization paths, pointing in the opposite direction.
    Site * paths = g->paths;

    LocalSitesN * nrOfLocalSites = g->nrOfLocalSites;

    // The end site of the longest path. I.e. the site colonized last.
    Site maxPathEnd = colOrder[nrOfSites-1];

    double maxPath = pathLengths[maxPathEnd]; // Length of longest path.

    bool useZ = g->useZCoords;


    if ( gci->settings->verbosityVector & GalColVerbosity_printInfo )
    {
        if ( !useZ )
        {
            printf( "Last colonized site, %u: (%i,%i)\n",
                    maxPathEnd, xCoord(g->xy,maxPathEnd),
                                yCoord(g->xy,maxPathEnd) );
        }
        else
        {
            printf( "Last colonized site, %u: (%i,%i,%i)\n",
                    maxPathEnd, xCoord(g->xy,maxPathEnd),
                                yCoord(g->xy,maxPathEnd), g->z[maxPathEnd] );
        }
    }
 
    if ( gci->settings->verbosityVector & GalColVerbosity_printResult )
    {
        printf( "Longest colonization path: %g\n", maxPath );
        printf( "Straight line distance from site 0 to last colonized site:"
                " %g\n",
                sqrt(distSq0[maxPathEnd]) );
        printf( "Their fraction: %g\n", maxPath / sqrt(distSq0[maxPathEnd]) );
    }


}

