// Module containing the main-function for galaxyColonization.
// galaxyColonization tests a galaxy colonization algorithm. E.g. colonization
// time is tested.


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
#include "options.h"
#include "common.h"
#include "printGal.h"

#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
#include <time.h>


// Prints various info.
static void printInfo( GalColInstance * gci )
{
    Settings * s = gci->settings;
    Galaxy   * g = gci->galaxy;

    printf(
"nr-of-probes=%u"
"  nr-of-sites=%llu"
"  print-galaxy=%s"
"  radius=%lu\n"
"site-density=%g"
"  use-z-coordinates=%s",
(unsigned int)s->nrOfProbes,
(unsigned long long int)g->nrOfSites,
(s->verbosityVector & GalColVerbosity_printGalaxy) ? "yes" : "no",
(unsigned long int)g->radius,
s->siteDensity,
g->useZCoords ? "yes" : "no"
          );

    printf(
"  verbosity-vector=%#llx\n",
(unsigned long long int) s->verbosityVector
          );

    if (g->useZCoords)
    {
        printf(
"z-radius=%u",
(unsigned int) g->zRadius
              );
    }

    putc( '\n', stdout );
}
 

int main( int argc, char * * argv )
{
    // For measuring cpu time used.
    clock_t clockStart = clock();

    GalColInstance * gci = galCol_newInstance();

    if ( gci == NULL )
    {
        fprintf( stderr, "Error: not enough memory\n" );

        return 1;
    }

    // Used for various calls.
    int result;

    // Read the command line options.
    {
        result = options_parseCommandLineOptions( gci, argc, argv );

        if ( result > 0 )
        {
            return result;
        }
    }

    // Allocate coordinate arrays.
    if ( galCol_allocCoords( gci ) )
    {
        if ( gci->settings->verbosityVector & GalColVerbosity_printErrors )
        {
            fprintf( stderr, "Error: not enough memory\n" );
        }

        return 1;
    }

    // Print seed
    if ( gci->settings->verbosityVector & GalColVerbosity_printSeed )
    {
        printf( "seed: %lu\n", gci->settings->seed );
    }


    // Print various info.
    if ( gci->settings->verbosityVector & GalColVerbosity_printInfo )
    {
        printInfo(gci);
    }


    // Populate the galaxy.
    if ( gci->settings->galaxyType == GalaxyType_spiral )
    {
        galCol_populateGalaxySpiral(gci);
    }
    else
    {
        galCol_populateGalaxyRandom(gci);
    }


    // ASCII-print the galaxy.
    if ( gci->settings->verbosityVector & GalColVerbosity_asciiPrintGalaxy )
    {
        asciiPrintGalaxy(gci);
    }

    // Print the galaxy.
    if ( gci->settings->verbosityVector & GalColVerbosity_printGalaxy )
    {
        printGalaxy(gci);
    }


    // Sort the sites w.r.t. the distance to a random colonization 
    // start site. Also remove sites with the same coordinates as an other
    // site.
    if ( galCol_sortGalaxy( gci, galCol_randomSite(gci) ) )
    {
        if ( gci->settings->verbosityVector & GalColVerbosity_printErrors )
        {
            fprintf( stderr, "Error: not enough memory\n" );
        }

        return 1;
    }


    // Save current time.
    if ( gci->settings->verbosityVector & GalColVerbosity_printTime )
    {
	clockStart = clock();
    }

    // Make a colonization plan, using start site 0.
    if ( galCol_planEndFst(gci) )
    {
        if ( gci->settings->verbosityVector & GalColVerbosity_printErrors )
        {
            fprintf( stderr, "Error: not enough memory\n" );
        }

        return 1;
    }

    // Print cpu time used.
    if ( gci->settings->verbosityVector & GalColVerbosity_printTime )
    {
        printf( "cpu time used, in seconds: %g\n",
                (double)(clock()-clockStart) / CLOCKS_PER_SEC );
    }


    galCol_testPlan(gci);


    return 0;
}

