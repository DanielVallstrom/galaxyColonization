// For printing a galaxy. Uses OpenGL and Freeglut.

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


#include "printGal.h"
#include "common.h"

#ifdef PrintGalaxy
#include <GL/freeglut.h>
#endif

#include <stdio.h>


// The radius of what's ascii-printed.
#define AsciiRadius 72


// Prints the center of the galaxy using ascii.
void asciiPrintGalaxy( GalColInstance * gci )
{
    Galaxy * g = gci->galaxy;
    SiteN nrOfSites = g->nrOfSites;
    Coord * gxyEnd = g->xy + 2*nrOfSites;
    bool useZCoords = g->useZCoords;

    Coord xStart = max( -AsciiRadius,     -(Coord)(g->radius) );
    Coord xEnd   = min( AsciiRadius+1,    g->radius + 1 );
    Coord yStart = min( AsciiRadius,      (Coord)(g->radius) );
    Coord yEnd   = max( -(AsciiRadius+1), -( g->radius + 1 ) );

    // Just return if the sites are very many.
    if ( nrOfSites > 100000 )
    {
        printf( "Too many sites for the galaxy to be ascii-printed. Use\n"
                "Freeglut and OpenGL instead.\n" ); 

        return;
    }


    // Print all coordinates if there are very few sites.
    if ( nrOfSites < 10 )
    {
        if (!useZCoords)
        {
            for( Site i = 0; i != nrOfSites; i++ )
            {
                printf( "(%i,%i) ", xCoord(g->xy,i), yCoord(g->xy,i) );
            }
        }
        else
        {
            ZCoord * gz = g->z;

            for( Site i = 0; i != nrOfSites; i++ )
            {
                printf( "(%i,%i,%i) ", xCoord(g->xy,i), yCoord(g->xy,i),
                                       gz[i] );
            }
        }

        putchar('\n');
    }


    printf( "(%i, %i)...(%i, %i)\n", xStart, yStart, xEnd-1, yStart );
    printf( "          ,\n" );
    printf( "(%i,%i)...(%i,%i)\n", xStart, yEnd+1, xEnd-1, yEnd+1 );


    for ( Coord y = yStart; y != yEnd; y-- )
    {
        for ( Coord x = xStart; x != xEnd; x++ )
        {
            // See if there is a site with coordinates (x,y).
            Coord * gxy = g->xy;
            while ( ( gxy != gxyEnd )  &&
                    ( ( *gxy != x )  ||  ( gxy[1] != y ) ) )
            {
                gxy+=2;
            }

            if ( gxy != gxyEnd )
            {
                if ( !useZCoords )
                {
                    if ( x == 0  &&  y == 0 )
                    {
                        putchar(';');
                    }
                    else
                    {
                        putchar('.');
                    }
                }
                else
                {   // There might be other sites with the same (x,y).
                    // Those are ignored here though.
                    Site i = ( gxy - g->xy ) / 2;
                    ZCoord z = g->z[i];
                    if ( z >= 5 )
                    {
                        putchar('*');
                    }
                    else if ( z >= 2 )
                    {
                        putchar('+');
                    }
                    else if ( z <= -5 )
                    {
                        putchar('.');
                    }
                    else if ( z <= -2 )
                    {
                        putchar('o');
                    }
                    else
                    {
                        putchar('O');
                    }
                }
            }
            else  // No site with coordinates (x,y).
            {
                if ( x == 0  &&  y == 0 )
                {
                    putchar(',');
                }
                else
                {
                    putchar(' ');
                }
            }
        }

        putchar('\n');
    }

    return;
}


// Prints the galaxy using Freeglut and OpenGL.
//   Returns true iff something went wrong.
bool printGalaxy( GalColInstance * gci )
{
    #ifdef PrintGalaxy
    Galaxy * g = gci->galaxy;
    SiteN nrOfSites = g->nrOfSites;
    Coord * gxy     = g->xy;
    //Coord * gxyEnd = g->xy + 2*nrOfSites;
    bool useZCoords = g->useZCoords  &&  ( g->zRadius != 0 );


    // Just return if the sites are very many.
    if ( nrOfSites > 10000000 )  // ??
    {
        printf( "Too many sites for the galaxy to be printed.\n" ); 

        return 0;  // 1?
    }


    if (!useZCoords)
    {   // 2d printing
        for( Site i = 0; i != nrOfSites; i++ )
        {
            // Print ( xCoord(gxy,i), yCoord(gxy,i) ).

        }

    }
    else  // 3d printing
    {
        ZCoord * gz = g->z;

        for( Site i = 0; i != nrOfSites; i++ )
        {
            // Print ( xCoord(gxy,i), yCoord(gxy,i), gz[i] ).

        }

    }

    #else

    printf( "Graphically printing the galaxy failed. Make sure OpenGL and \n"
            "Freeglut are installed, and compile with printing enabled \n"
            "(have PRINTGALAXY defined to 'true'; do e.g.\n"
            "make clean; make gccprint).\n"
"OpenGL printing isn't yet implemented though!\n" );

    #endif

    return false;
}


