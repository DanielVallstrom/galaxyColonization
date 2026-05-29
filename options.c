// Module for handling command line options.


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


#include "options.h"
#include "common.h"
#include "galCol.h"

// To do: Switch from getopt to Argp?
#ifndef NoGetopt
#include <getopt.h>
#endif

#include <stdbool.h>
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <assert.h>


#ifndef galColVersion
#define galColVersion "<no version number available>"
#endif


// Prints the --help message.
static void printHelpMessage( GalColInstance * gci )
{
    Settings * s = gci->settings;
    Galaxy   * g = gci->galaxy;

    fprintf( 
stdout,
"\nUsage: galaxyColonization [options] [<nrOfSites>]\n"
"Test colonization algorithm w.r.t. colonization time.\n"
"If nr-of-sites is set but the radius isn't, then the radius will be set to\n"
"an appropriate value, aiming to get Milky Way like density.\n"
           );

    fprintf( 
stdout,
"\nOptions, with defaults in [ ]:\n"
"For more on what the options mean, see galCol.h.\n"
           );

    fprintf( 
stdout,
"  --help                  Print this message.\n"
           );

    fprintf(
stdout,
"  --center-bias <unsigned int>\n"
"                          Set the center bias when picking a random site.\n"
"                          Should be >= 1. [%u]\n"
"  -d --siteDensity <float>\n"
"                          Set the site density, i.e sites per square or\n"
"                          cube. [%g]\n"
"  --galaxy-type <unsigned int>\n"
"                          Set the type. 0 means spiral. 1 means polar\n"
"                          random. [%u]\n"
"  --more-even-galaxy <float>\n"
"                          Set problitiy. With this probability, sites will\n" "                          be generated more non-center concentrated. [%g]\n"
"  -n --nr-of-sites <unsigned int>\n"
"                          Set the number of sites in the galaxy to be\n"
"                          colonized. [%llu]\n"
"  --nr-of-probes <unsigned int>\n"
"                          Set the number of probes a site has available\n"
"                          at the start. [%u]\n"
"  --print-galaxy[=no|yes] Print galaxy if possible. [%s]\n"
"  --print-options         Print option settings and then quit.\n"
"                             E.g., to fine-tune the verbosity, run e.g.\n"
"                          './galaxyColonization -v3 --print-options'\n"
"                          and then tune the printed verbosity vector.\n"
"  --random-site <float>\n"
"                          Set problitiy. With this probability, sites will\n" "                          be generated randomly. [%g]\n"
"  -q --quiet --silent     Run silently; only print error messages.\n",
s->centerBias,
s->siteDensity,
s->galaxyType,
s->moreEvenGal,
(unsigned long long int)g->nrOfSites,
s->nrOfProbes,
(s->verbosityVector & GalColVerbosity_printGalaxy) ? "yes" : "no",
s->randomSite
           );

    fprintf(
stdout,
"  -r --radius <unsigned int>\n"
"                          Set galaxy radius. [%lu]\n",
(unsigned long int)g->radius
           );

    fprintf(
stdout,
"  -s --seed <seed>        Set the seed. [current time]\n"
           );

    fprintf(
stdout,

"  -v --verbose [level]    Set verbosity level (0-9). No arg means 8. [4]\n"
"  --verbosity-vector <unsigned integer>\n"
"                          Set the verbosity vector. [%#llx]\n"
"                          The integer can be bin (0b), hex (0x), octal (0) or"
                                                                           "\n"
"                          plain decimal.\n"
"  --version               Print the version number.\n"
"  -z --use-z-coordinates[=no|yes]\n"
"                          Set galaxy's 3D flag. No arg means yes. [%s]\n"
"  --z-radius <unsigned int>\n"
"                          Set galaxy z-radius. [%u]\n",
(unsigned long long int) s->verbosityVector,
g->useZCoords ? "yes" : "no",
(unsigned int) g->zRadius
           );

    fprintf(
stdout,
"\nFor more on what the options mean, see galCol.h.\n"
           );

    fprintf(
stdout,
"\nGalaxyColonization is open source licensed under the Reciprocal Public License,\n"
"version 1.1; Copyright (C) 2019 Daniel Vallstrom.\n"
           );

    fprintf(
stdout,
"\nSend bug reports, feedback, etc. to daniel.vallstrom@gmail.com.\n\n"
           );
}


// Sets the verbosity level.
static void setVerbosityLevel( GalColInstance * gci, unsigned int vl )
{
    GalColVerbosityVector vv = 0;

    switch ( vl )
    {

    // All cases are fall-throughs:

    default:

    case 9: case 8:
        vv |= GalColVerbosity_asciiPrintGalaxy;
    case 7:
        vv |= GalColVerbosity_printInfo;
        vv |= GalColVerbosity_printTime;
    case 6:
        vv |= GalColVerbosity_printGalaxy;
    case 5:
        vv |= GalColVerbosity_printSeed;
    case 4:
    case 3:
        vv |= GalColVerbosity_printResult;
    case 2:
    case 1:
        vv |= GalColVerbosity_printErrors;
    case 0:

        break;
    }

    gci->settings->verbosityVector = vv;
}


// Prints option settings.
static void printSettings( GalColInstance * gci )
{
    Settings * s = gci->settings;
    Galaxy * g   = gci->galaxy;

    printf(
"  --center-bias=%u"
"  --nr-of-probes=%u"
"  --galaxy-type=%u"
"  --more-even-galaxy=%g"
"  --nr-of-sites=%llu"
"  --print-galaxy=%s"
"  --radius=%lu"
"  --random-site=%g"
"  --site-density=%g"
"  --use-z-coordinates=%s",
(unsigned int)s->centerBias,
(unsigned int)s->nrOfProbes,
s->galaxyType,
s->moreEvenGal,
(unsigned long long int)g->nrOfSites,
(s->verbosityVector & GalColVerbosity_printGalaxy) ? "yes" : "no",
(unsigned long int)g->radius,
s->randomSite,
s->siteDensity,
g->useZCoords ? "yes" : "no"
          );

    printf(
"  --verbosity-vector=%#llx"
"  --z-radius=%u",
(unsigned long long int) s->verbosityVector,
(unsigned int) g->zRadius
          );

    putc( '\n', stdout );
}


// Parse the command line options.
//   Returns 0 iff everything went fine and you should continue on.
// Returns 1 iff there was an error. Returns > 1 for e.g. --help and you
// should stop.
//   If nr-of-sites is set but the radius isn't, then the radius will be set to
// an appropriate value.
//   If nr-of-probes isn't set, then it will be set to an appropriate value.
static int parseCommandLineOptions( GalColInstance * gci,
                                    int argC, char * * argV )
{
    #ifndef NoGetopt

    // Tells whether or not the number of sites has been specified.
    bool nrOfSitesIsSet = false;

    // Tells whether or not the radius has been specified.
    bool radiusIsSet = false;

    // Tells whether or not the number of probes has been specified.
    bool nrOfProbesIsSet = false;

    {
        int c;

        int optionIndex;   // Never used.

        static struct option longOptions[] =
        {
            { "site-density",           required_argument, NULL, 'd' },
            { "nr-of-sites",            required_argument, NULL, 'n' },
            { "quiet",                  no_argument,       NULL, 'q' },
            { "silent",                 no_argument,       NULL, 'q' },
            { "radius",                 required_argument, NULL, 'r' },
            { "seed",                   required_argument, NULL, 's' },
            { "verbose",                optional_argument, NULL, 'v' },
            { "use-z-coordinates",      optional_argument, NULL, 'z' },
            { "help",                   no_argument,       NULL, CHAR_MAX+1 },
            { "version",                no_argument,       NULL, CHAR_MAX+2 },
            { "print-galaxy",           optional_argument, NULL, CHAR_MAX+3 },
            { "print-options",          no_argument,       NULL, CHAR_MAX+4 },
            { "verbosity-vector",       required_argument, NULL, CHAR_MAX+5 },
            { "nr-of-probes",           required_argument, NULL, CHAR_MAX+6 },
            { "z-radius",               required_argument, NULL, CHAR_MAX+7 },
            { "center-bias",            required_argument, NULL, CHAR_MAX+8 },
            { "galaxy-type",            required_argument, NULL, CHAR_MAX+9 },
            { "more-even-galaxy",       required_argument, NULL, CHAR_MAX+10 },
            { "random-site",            required_argument, NULL, CHAR_MAX+11 },
            { 0, 0, 0, 0 }
        };

        while ( true )
        {
            c = getopt_long( argC, argV, "d:n:qr:s:v::z::",
                             longOptions, &optionIndex );

            if ( c == -1 )
            {
                break;
            }

            switch ( c )
            {
            case 'd':
                {
                    double value;

                    if ( readReal( optarg, &value ) )
                    {
                        fprintf( stderr,
                                 "\nError: the argument to command line "
                                 "options -d and --site-density\n"
                                 "must be a real on form '1.2', '3.' or '4'. "
                                 "You supplied %s.\n\n", optarg );

                        return 1;
                    }
 
                    gci->settings->siteDensity = value;
                }

                break;

            case 'n':
                {
                    unsigned long long int n;

                    if ( readULLInt( optarg, &n ) )
                    {
                        fprintf( stderr,
                                 "\nError: the argument to command line "
                                 "options -n and --nr-of-sites must be an\n"
                                 "unsigned long integer. "
                                 "You supplied %s.\n\n", optarg );

                        return 1;
                    }

                    gci->galaxy->nrOfSites = n;
                    gci->galaxy->nrOfSitesOrig = n;
                    nrOfSitesIsSet = true;
                }

                break;

            case 'q':
                gci->settings->verbosityVector = 0;

                break;

            case 'r':
                {
                    unsigned long long int radius;

                    if ( readULLInt( optarg, &radius ) )
                    {
                        fprintf( stderr,
                                 "\nError: the argument to command line "
                                 "options -r and --radius must be an\n"
                                 "unsigned long integer. "
                                 "You supplied %s.\n\n", optarg );

                        return 1;
                    }

                    gci->galaxy->radius = radius;
                    radiusIsSet = true;
                }

                break;

            case 's':
                {
                    unsigned long long int seed;

                    if ( readULLInt( optarg, &seed ) )
                    {
                        fprintf( stderr,
                                 "\nError: the argument to command line "
                                 "options -s and --seed must be an\n"
                                 "unsigned long integer. "
                                 "You supplied %s.\n\n", optarg );

                        return 1;
                    }

                    gci->settings->seed = seed;
                    srand(gci->settings->seed);
                }

                break;

            case 'v':
                if ( optarg )
                {
                    unsigned int vl;

                    if ( readUInt( optarg, &vl ) )
                    {
                        fprintf( stderr,
                                 "\nError: the argument to command line "
                                 "options -v and --verbose must be an\n"
                                 "unsigned integer. "
                                 "You supplied %s.\n\n", optarg );

                        return 1;
                    }

                    setVerbosityLevel( gci, vl );
                }
                else
                {
                    //gci->settings->verbosityVector = 0xffffffffffffffff;
                    setVerbosityLevel( gci, 8 );
                }

                break;

            case 'z':
                if ( optarg )
                {
                    if ( strcmp( optarg, "no" ) == 0 )
                    {
                        gci->galaxy->useZCoords = false;
                    }
                    else if ( strcmp( optarg, "yes" ) == 0 )
                    {
                        gci->galaxy->useZCoords = true;
                    }
                    else
                    {
                        fprintf( stderr,
                                 "\nError: the argument to command line "
                                 "option --use-z-coordinates must be\n"
                                 "no or yes. You supplied %s.\n\n", optarg );

                        return 1;
                    }
                }
                else
                {
                        gci->galaxy->useZCoords = true;
                }

                break;

            case CHAR_MAX+1:
                printHelpMessage(gci);

                return 2;

            case CHAR_MAX+2:
                printf( "galaxyColonization %s\n", galColVersion );

                return 2;

            case CHAR_MAX+3:
                if ( optarg )
                {
                    if ( strcmp( optarg, "no" ) == 0 )
                    {
                        gci->settings->verbosityVector &= 
                            ~GalColVerbosity_printGalaxy;
                    }
                    else if ( strcmp( optarg, "yes" ) == 0 )
                    {
                        gci->settings->verbosityVector |= 
                            GalColVerbosity_printGalaxy;
                    }
                    else
                    {
                        fprintf( stderr,
                                 "\nError: the argument to command line "
                                 "option --print-galaxy must be\n"
                                 "no or yes. You supplied %s.\n\n", optarg );

                        return 1;
                    }
                }
                else
                {
                        gci->settings->verbosityVector |= 
                            GalColVerbosity_printGalaxy;
                }

                break;

            case CHAR_MAX+4:
                printSettings( gci );

                return 2;

            case CHAR_MAX+5:
                {
                    unsigned long long int vv;

                    if ( readULLIntBase( optarg, &vv ) )
                    {
                        fprintf( stderr,
                                 "\nError: the argument to command line "
                                 "option --verbosity-vector must be\n"
                                 "an integer on form '0b1101', '0xd' "
                                 "'015' or '13'. "
                                 "You supplied %s.\n\n", optarg );

                        return 1;
                    }
 
                    gci->settings->verbosityVector = vv;
                }

                break;

            case CHAR_MAX+6:
                {
                    unsigned int n;

                    if ( readUInt( optarg, &n ) )
                    {
                        fprintf( stderr,
                                 "\nError: the argument to command line "
                                 "option --nr-of-probes must be an\n"
                                 "unsigned integer. "
                                 "You supplied %s.\n\n", optarg );

                        return 1;
                    }

                    gci->settings->nrOfProbes = n;
                    nrOfProbesIsSet = true;
                }

                break;

            case CHAR_MAX+7:
                {
                    unsigned int radius;

                    if ( readUInt( optarg, &radius ) )
                    {
                        fprintf( stderr,
                                 "\nError: the argument to command line "
                                 "option --z-radius must be an\n"
                                 "unsigned integer. "
                                 "You supplied %s.\n\n", optarg );

                        return 1;
                    }

                    gci->galaxy->zRadius = radius;
                }

                break;

            case CHAR_MAX+8:
                {
                    unsigned int centerBias;

                    if ( readUInt( optarg, &centerBias ) )
                    {
                        fprintf( stderr,
                                 "\nError: the argument to command line "
                                 "option --center-bias must be an\n"
                                 "unsigned integer. "
                                 "You supplied %s.\n\n", optarg );

                        return 1;
                    }

                    gci->settings->centerBias = centerBias;
                }

                break;

            case CHAR_MAX+9:
                {
                    unsigned int type;

                    if ( readUInt( optarg, &type ) )
                    {
                        fprintf( stderr,
                                 "\nError: the argument to command line "
                                 "option --galaxy-type must be an\n"
                                 "unsigned integer. "
                                 "You supplied %s.\n\n", optarg );

                        return 1;
                    }

                    gci->settings->galaxyType = type;
                }

                break;

            case CHAR_MAX+10:
                {
                    double value;

                    if ( readReal( optarg, &value ) )
                    {
                        fprintf( stderr,
                                 "\nError: the argument to command line "
                                 "option --more-even-galaxy\n"
                                 "must be a real on form '0.2', '1.' or '0'. "
                                 "You supplied %s.\n\n", optarg );

                        return 1;
                    }
 
                    gci->settings->moreEvenGal = value;
                }

                break;

            case CHAR_MAX+11:
                {
                    double value;

                    if ( readReal( optarg, &value ) )
                    {
                        fprintf( stderr,
                                 "\nError: the argument to command line "
                                 "option --random-site\n"
                                 "must be a real on form '0.2', '1.' or '0'. "
                                 "You supplied %s.\n\n", optarg );

                        return 1;
                    }
 
                    gci->settings->randomSite = value;
                }

                break;

            default:
                fprintf( stderr, "\nError: getopt returned %d.\n", c );

                return 1;
            }
        }
    }


    // Handle leftover arguments. If no nr-of-sites has been specified, the
    // first leftover argument is assumed to be that value.
    if ( optind < argC )
    {
        if ( !nrOfSitesIsSet )
        {
            unsigned long long int n;

            if ( readULLInt( argV[optind], &n ) )
            {
                fprintf( stderr, "\nError: the argument to command line "
                                 "options -n and --nr-of-sites must be an\n"
                                 "unsigned long integer. "
                                 "You supplied %s.\n\n", argV[optind] );

                return 1;
            }

            gci->galaxy->nrOfSites = n;
            gci->galaxy->nrOfSitesOrig = n;
            nrOfSitesIsSet = true;

            optind++;
        }
        
        // Any additional argument is an error.
        if ( optind != argC )
        {
            fprintf( stderr, "\nError: non-option argv elements:\n" );

            for ( ; optind != argC; optind++ )
            {
                fprintf( stderr, "  %s\n", argV[optind]);
            }

            fprintf( stderr, "See galaxyColonization --help.\n\n" );

            return 1;
        }
    }


    // If radius hasn't been set but, set it to an appropriate value.
    if ( !radiusIsSet )
    {
        gci->galaxy->radius = galCol_appropriateRadius( gci->galaxy->nrOfSites,
                                                        gci );
    }

    // If nr-of-probes hasn't been set, set it to an appropriate value.
    if ( !nrOfProbesIsSet )
    {
        gci->settings->nrOfProbes = galCol_appropriateNrOfProbes(gci);
    }


    #endif // #ifndef NoGetopt

    return 0;
}


// Returns 0 iff everything went fine and you should continue on.
// Returns 1 iff there was an error. Returns > 1 for e.g. --help and you
// should stop.
//   If nr-of-sites is set but the radius isn't, then the radius will be set to
// an appropriate value.
int options_parseCommandLineOptions( GalColInstance * gci,
                                     int argC, char * * argV )
{
    int result = parseCommandLineOptions( gci, argC, argV );

    #ifndef NoGetopt

    // Reset getopt so that more calls to options_parseCommandLineOptions
    // can be made. An alternative would be to set optind to 1 at the start
    // of parseCommandLineOptions. Best would be though to dump getopt
    // altogether and write something good instead!!
    optind = 1;  // Is this enough???

    #endif // #ifndef NoGetopt

    return result;
}
