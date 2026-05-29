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


#ifndef printGal_H
#define printGal_H


#include "galCol.h"

#include <stdbool.h>


// Prints the galaxy using Freeglut and OpenGL.
//   Returns true iff something went wrong.
bool printGalaxy( GalColInstance * gci );


// Prints the center of the galaxy using ascii.
void asciiPrintGalaxy( GalColInstance * gci );


#endif // printGal_H
