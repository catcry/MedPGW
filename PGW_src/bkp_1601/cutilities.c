/***********************************************************************

cutilities.c

This module contains common utility functions

***********************************************************************/

#include "cutilities.h"
#include "constants.h"

void convert_ip_address(const char * input, char * converted, int padded, int dotted)
{
	char ip1[3];
  int i = 0;
  DIAG (DETAILED_INFO, "convert_ip_address(): IP address hex original value is '%s' ", input); 
  
  int offset[4] = { 0, 2, 4, 6 }; 

  long tmp_ip_long;
  char tmp_ip[4];
  
  *converted = '\0';
  while (i < 4)
  {
    sscanf(input+offset[i], "%2s", ip1);
    tmp_ip_long = strtol(ip1,0,16);
    
    if (padded)
    {
      sprintf(tmp_ip,"%03lu", tmp_ip_long);
    }
    else
    {
      sprintf(tmp_ip,"%lu", tmp_ip_long);
    }
    
    strcat(converted,tmp_ip);

    i++;
    if (i != 4 && dotted)
    {	
      strcat(converted,".");
    }
  }
  
  DIAG (DETAILED_INFO, "convert_ip_address(): Converted value is '%s' ", converted);
}

void flat_ip_address(const char * input, char * converted)
{
  DIAG (DETAILED_INFO, "flat_ip_address(): Entering.");
  
  char * tmp_input = strdup(input);
  char tmp_ip[4];
  int padLen;
  
  *converted = '\0';
  
  DIAG (DETAILED_INFO, "flat_ip_address(): IP address original value is '%s' ", input); 
  
  char ip[] = ".";
  char *result = NULL;
  result = strtok( tmp_input, ip );
  while( result != NULL ) {
    padLen = 3 - strlen(result); // Calc Padding length
    
    if (padLen == 0)
    {
      sprintf(tmp_ip, "%s", result); // No Padding
    }
    else {
      sprintf(tmp_ip, "%*s%s", padLen, "0", result); // LEFT Padding
    }
    
    DIAG (DETAILED_INFO, "flat_ip_address(): converted byte '%s' ", tmp_ip); 
    strcat(converted, tmp_ip);
    result = strtok( NULL, ip );
  }

  DIAG (DETAILED_INFO, "flat_ip_address(): Converted value is '%s' ", converted);
	DIAG (DETAILED_INFO, "flat_ip_address(): Exiting.");
}

void clean_apn(const char * input, char * converted)
{
	while (* input)
  {
    if (isalnum(*input) || (*input) == '.')
    {
      //DIAG (DETAILED_INFO, "clean_apn(): Copying character '%c' to converted value.", *input);
      *converted = *input;
      converted++;
    } 
    input++;
  }
  *converted = '\0';
}

int isSpaceString( const char* s )
{
  while ( *s )
    if ( ! isspace((int)(*(s++))) ) return 0;
  return 1;
}

int isFString( const char* s )
{
  while ( *s ) {
    if ( *s != 'F' && *s != 'f' ) return 0;
    s++;
  }
  return 1;
}

int isEmpty( const char* s )
{
  return (isSpaceString(s) || isFString(s) );
}

int isNumeric( const char* s )
{
  while ( *s )
    if ( ! isdigit((int)(*(s++))) ) return 0;
  return 1;
}

int isHexString( const char* s )
{
  while ( *s )
    if ( ! isxdigit((int)(*(s++))) ) return 0;
  return 1;
}

char *convert_tstamp(const char *orig_value)
{
  static char tstamp[15];
  
  DIAG(DETAILED_INFO, "convert_tstamp(): Converting date format from YYMMDDhhmmssShhmm to YYYYMMDDhhmiss. Input value is '%s'", orig_value);
  
  tstamp[0] = '2';
  tstamp[1] = '0';
  strncpy(tstamp+2, orig_value, 12);
  tstamp[14] = 0;
  
  DIAG(DETAILED_INFO, "convert_tstamp(): Converted value is '%s'", tstamp);
  
  return tstamp;
}

/* convert epoch to YYYYMMDDHHMISS */
void unixtimeToStr ( time_t unix_time, char * ret )
{
  struct tm *t_time;

  if (unix_time == 0)
  {
    unix_time = time(NULL);
  }
  t_time = localtime(&unix_time);

  /* Construct time string */
  sprintf(ret, "%04d%02d%02d%02d%02d%02d", (t_time->tm_year+1900),
    (t_time->tm_mon+1), t_time->tm_mday, t_time->tm_hour, t_time->tm_min, t_time->tm_sec);
}

int check_date( const char* datestring)
{
  DIAG(DETAILED_INFO, "check_date(): Checking date. Input value is '%s'. Format is YYMMDDhhmmssShhmm", datestring );
  
  static char DATE[7];
  static char Y[5];
  static char M[3];
  static char D[3];
  int day, month, year;
  static unsigned char days[] = {31,29,31,30,31,30,31,31,30,31,30,31};
  
  if (strlen(datestring) < 17) return 0;
  
  strncpy( DATE, datestring, 6 ); DATE[6] = 0;
  
  if (! isNumeric(DATE)) return 0;
  
  Y[0] = '2'; Y[1] = '0'; strncpy( Y+2, datestring, 2 ); Y[4] = 0; datestring += 2;
  strncpy( M, datestring, 2 ); M[2] = 0; datestring += 2;
  strncpy( D, datestring, 2 ); D[2] = 0;
  
  year = atoi(Y);
  month = atoi(M);
  day = atoi(D);
  
  if (day > days[month-1] ) return 0;
  if (month > 12) return 0;
  
  if (day == 29 && month == 2)
  {
    return ( (year%4==0 && year%100!=0) || year%400==0 );
  }

  DIAG(DETAILED_INFO, "check_date(): Check passed");
  return 1;
}

int check_time( const char* datestring)
{
  DIAG(DETAILED_INFO, "check_time(): Checking time. Input value is '%s'. Format is YYMMDDhhmmssShhmm", datestring );
  
  static char TIME[7];
  static char h[3];
  static char m[3];
  static char s[3];
  int hour, min, sec;
  
  datestring += 6;
  
  strncpy( TIME, datestring, 6 ); TIME[6] = 0;
  
  if (! isNumeric(TIME)) return 0;
  
  strncpy( h, datestring, 2 ); h[2] = 0; datestring += 2;
  strncpy( m, datestring, 2 ); m[2] = 0; datestring += 2;
  strncpy( s, datestring, 2 ); s[2] = 0; datestring += 2;
  
  hour = atoi(h);
  min  = atoi(m);
  sec  = atoi(s);
  
  if (sec > 59 || min > 59 || hour > 23) return 0;
  
  DIAG(DETAILED_INFO, "check_time(): Check passed");
  return 1;
}

void strip_f_chars(const char * input, char * converted)
{
  int step = -1;
  int i;
  for (i = 0; i < strlen(input); ++i)
  {
    if ( input[i] != 'F' && input[i] != 'f' )
    {
      converted[++step] = input[i];
    }
  }
  converted[++step] = '\0';
  DIAG(DETAILED_INFO, "strip_f_chars(): Value is: '%s'.",converted);
}

void truncate_string_right(char *source, char *dest, int trunc_length)
{
    int source_length = strlen(source);
    int start_pos = 0;
    
    if (source_length >= trunc_length) {
        start_pos = source_length - trunc_length;
    }
    strncpy (dest, &source[start_pos], trunc_length);
}

/* Converts integer value to ascii in the supplied asciiVal buffer.
 * Also returns the pointer to the buffer to allow inline use as a parameter to another function.
 * E.g.     o_add_field("EL_DOWNLINK_AM", itoa(totalVolumes.AfterMidnightDownLinkTotal));
 */
char *itoa(char * asciiVal, int intVal)
{
	sprintf (asciiVal, "%d", intVal);
	return (asciiVal);
}

int hex_string_to_ascii(const char *source, char *dest)
{
	int i, j;
	char buf[3];
	int scannedValue;

	for (i=0, j=0; i < strlen(source);) {
		buf[0] = source[i];
		buf[1] = source[i+1];
		buf[2] = '\0';

		if (sscanf (buf, "%x", &scannedValue) != 1) {
			return (-1);
		}
		dest[j] = (char) scannedValue;

		i += 2;
		j++;
	}
	dest[j] = '\0';

	DIAG(DETAILED_INFO, "hex_string_to_ascii(): Covnerted '%s' to '%s'", source, dest);
	return(0);
}
