#ifndef __CUTILITIES_H
#define __CUTILITIES_H

/***********************************************************************

cutilities.h

This module contains common utility functions

***********************************************************************/
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <ctype.h>
#include <stdarg.h>
#include <time.h>

#include <nodebase.h>

/* Diagnostic message printing macro */
#define DIAGNOSTIC(level, ...) if (level <= DIAG_LEVEL) { nb_diagnostic ("APP", DIAG_LEVEL, print_msg (__VA_ARGS__)); }
	
void convert_ip_address(const char * input, char * converted, int padded, int dotted);

void flat_ip_address(const char * input, char * converted);	

void clean_apn(const char * input, char * converted);

int isSpaceString( const char* s );

int isFString( const char* s );

int isEmpty( const char* s );

int isNumeric( const char* s );

int isHexString( const char* s );

char *convert_tstamp(const char *orig_value);

void unixtimeToStr ( time_t unix_time, char * ret );

int check_date( const char* datestring);

int check_time( const char* datestring);

void strip_f_chars(const char * input, char * converted);

void truncate_string_right(char *source, char *dest, int trunc_length);

char *itoa(char * asciiVal, int intVal);

int hex_string_to_ascii(const char *source, char *dest);

#endif
