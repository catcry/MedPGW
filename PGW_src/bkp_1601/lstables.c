#include "lstables.h"

#include <nodebase.h>
#include <lookup_library.h>

#include <stdio.h>
#include <string.h>
#include <stdlib.h>

lstable_t init_lookup_table( char* Lookup_Server, const char* name )
{
  /* ls_lookup_get_table for some reason expects a non-const char* */
  char* _name = strdup( name );

  int handle = ls_lookup_get_table(Lookup_Server, _name);
  if ( handle == -1 ) {
    DIAG(MIN_INFO, "init_lookup_table(): Call to ls_lookup_get_table for '%s' failed", name );
    nb_abort();
    return -1; /* to avoid compiler warnings */
  }
  else if ( handle > 255 ) {
    DIAG(MIN_INFO, "init_lookup_table(): Internal error: Call to ls_lookup_get_table returned %d", handle );
    nb_abort();
    return -1;
  }
  Table_Names[handle] = name;
  free( _name );
  return handle;
}

void init_lookup_tables( const char* Lookup_Server )
{
  /* ls_lookup_get_table for some reason expects a non-const char* */
  char* _Lookup_Server = strdup( Lookup_Server ); 
  
  
  LT_RATING_MODE = init_lookup_table( _Lookup_Server, "LT_RATING_MODE" );
  LT_SGSNIP_LIST = init_lookup_table( _Lookup_Server, "LT_SGSNIP_LIST" );
  LT_MVNE_LOOKUP = init_lookup_table( _Lookup_Server, "LT_MVNE_LOOKUP" );

  free( _Lookup_Server );
}

void reload_table(lstable_t table)
{
  DIAG(DETAILED_INFO, "reload_table(): Reloading table %d ('%s')", table, Table_Names[table]);
  if ( ls_reload_table( table ) == -1 ) {
    DIAG(MIN_INFO, "reload_table(): Failed to reload table %d ('%s')", table, Table_Names[table]);
  }
  else {
    DIAG(LOGICAL_INFO, "reload_table(): Table %d ('%s') successfully reloaded", table, Table_Names[table]);
  }
}

/* Reload the used lookup tables */
/* Arguments: */
/*    array:  constains the handles to used lookup tables */

/* Return value: */
/*    none */
void reload_lookup_tables(void)
{
  DIAG(LOGICAL_INFO, "reload_lookup_tables(): Attempting to reload all tables");
  reload_table(LT_RATING_MODE);
  reload_table(LT_MVNE_LOOKUP);
  reload_table(LT_SGSNIP_LIST);
}


/*
 * min doc: If retval is 0, the looked up value is ignored
 * If retval is not 0 it will after that point to a char* with the result
 */

int fav_lookup( lstable_t table, const char* value, char* retval )
{
  static char _value[256];
  //static const char* lsresult;
  const char * name = Table_Names[table];
  DIAG(DETAILED_INFO, "fav_lookup(): Looking up value %s in table %d ('%s')", value, table, name);

  strcpy( _value, value );
  //lsresult = ls_lookup( table, _value );
  ls_lookup( table, _value );

  if ( nb_error() ) {
    /* Error occured during lookup */
    DIAG(MIN_INFO, "fav_lookup(): ls_lookup function call for table %d ('%s') produced an error.", table, name);
    nb_abort();
  }

  if ( get_ls_match_length() != 0 ) {
    /* Match found */
	if(retval) strcpy(retval, ls_lookup_value(1));
    DIAG(DETAILED_INFO, "fav_lookup(): found a match for value '%s' in table %d ('%s') and retval is", value, table, name,retval);
    return TRUE;
  }    
  /* Match not found */
  DIAG(DETAILED_INFO, "fav_lookup() no match found for value '%s' in table %d ('%s')", value, table, name);
  return FALSE;
}

int favR3_lookup( lstable_t table, const char* value, char* retval, char* retval2, char* retval3 )
{
  static char _value[256];
  //static const char* lsresult;
  const char * name = Table_Names[table];
  DIAG(DETAILED_INFO, "favR3_lookup(): Looking up value %s in table %d ('%s')", value, table, name);
  strcpy( _value, value );
  //lsresult = ls_lookup( table, _value );
  ls_lookup( table, _value );
  
  if ( nb_error() ) {
    /* Error occured during lookup */
    DIAG(MIN_INFO, "favR3_lookup(): ls_lookup function call for table %d ('%s') produced an error.", table, name);
    nb_abort();
  }

  if ( get_ls_match_length() != 0 ) {
    /* Match found */
    DIAG(DETAILED_INFO, "favR3_lookup(): found a match for value '%s' in table %d ('%s')", value, table, name);
//    if ( retval ) *retval = lsresult;
    strcpy(retval, ls_lookup_value(1));
    strcpy(retval2, ls_lookup_value(2));
    strcpy(retval3, ls_lookup_value(3));
    DIAG(DETAILED_INFO, "favR3_lookup(): return value '%s' and length of match '%s'", retval, retval2);
    return TRUE;
  }
   
  /* Match not found */
  DIAG(DETAILED_INFO, "favR3_lookup() no match found for value '%s' in table %d ('%s')", value, table, name);
  return FALSE;
}


int fav2key_lookup( lstable_t table, const char* value1,const char* value2, char* retval )
{
  static char apustring[256];
  //static const char* lsresult;
  const char * name = Table_Names[table];
  DIAG(DETAILED_INFO, "fav_lookup(): Looking up values %s,%s in table %d ('%s')", value1,value2, table, name);
  strcpy(apustring,value1);
  strcat(apustring,",");
  strcat(apustring,value2);
  /*strcpy( _value1, value1 );
    strcpy( _value2, value2 );*/
  ls_lookup( table, apustring );

  if ( nb_error() ) {
    /* Error occured during lookup */
    DIAG(MIN_INFO, "fav_lookup(): ls_lookup function call for table %d ('%s') produced an error.", table, name);
    nb_abort();
  }

  if ( get_ls_match_length() != 0 ) {
    /* Match found */
    DIAG(DETAILED_INFO, "fav_lookup(): found a match for value '%s' in table %d ('%s')", apustring, table, name);
    //if ( retval ) *retval = lsresult;
	if ( retval ) strcpy(retval, ls_lookup_value(1));
    return TRUE;
  }
    
  /* Match not found */
  DIAG(DETAILED_INFO, "fav_lookup() no match found for value '%s' in table %d ('%s')", apustring, table, name);
  return FALSE;
}

int fav2keyR2_lookup( lstable_t table, const char* value1,const char* value2, char* retval, char* retval2 )
{
  static char apustring[256];
  //static const char* lsresult;
  const char * name = Table_Names[table];
  DIAG(DETAILED_INFO, "fav_lookup(): Looking up values %s,%s in table %d ('%s')", value1,value2, table, name);
  strcpy(apustring,value1);
  strcat(apustring,",");
  strcat(apustring,value2);
  /*strcpy( _value1, value1 );
    strcpy( _value2, value2 );*/
  //lsresult = ls_lookup( table, apustring );
  ls_lookup( table, apustring );

  if ( nb_error() ) {
    /* Error occured during lookup */
    DIAG(MIN_INFO, "fav_lookup(): ls_lookup function call for table %d ('%s') produced an error.", table, name);
    nb_abort();
  }

  if ( get_ls_match_length() != 0 ) {
    /* Match found */
    DIAG(DETAILED_INFO, "fav_lookup(): found a match for value '%s' in table %d ('%s')", apustring, table, name);
//    if ( retval ) *retval = lsresult;
    strcpy(retval, ls_lookup_value(1));
    sprintf(retval2,"%d", get_ls_match_length());
    DIAG(DETAILED_INFO, "fav_lookup(): return value '%s' and length of match '%s'", retval, retval2);
    return TRUE;
  }
   
  /* Match not found */
  DIAG(DETAILED_INFO, "fav_lookup() no match found for value '%s' in table %d ('%s')", apustring, table, name);
  return FALSE;
}

/* it searches 3 keys and gives the return value and the size of the ls_lookup_value(-1)
   which is the second last key field eventually found in the table*/
int fav3keyR2_lookup( lstable_t table, const char* value1, const char* value2, const char* value3, char* retval, char* retval2 )
{
  static char apustring[256];
  //static const char* lsresult;
  const char * name = Table_Names[table];
  DIAG(DETAILED_INFO, "fav_lookup(): Looking up values %s,%s,%s in table %d ('%s')", value1,value2,value3, table, name);
  strcpy(apustring,value1);
  strcat(apustring,",");
  strcat(apustring,value2);
  strcat(apustring,",");
  strcat(apustring,value3);
  //lsresult = ls_lookup( table, apustring );
  ls_lookup( table, apustring );

  if ( nb_error() )
  {
    /* Error occured during lookup */
    DIAG(MIN_INFO, "fav_lookup(): ls_lookup function call for table %d ('%s') produced an error.", table, name);
    nb_abort();
  }

  if ( get_ls_match_length() != 0 )
  {
    DIAG(DETAILED_INFO, "fav_lookup(): found a match for value '%s' in table %d ('%s')", apustring, table, name);
    strcpy(retval, ls_lookup_value(1));
    strcpy(retval2, ls_lookup_value(2));
    //sprintf(retval2,"%d", strlen(ls_lookup_value(-1)));
    //DIAG(DETAILED_INFO, "fav_lookup(): return value '%s' and length of match '%s'", retval, retval2);
    DIAG(DETAILED_INFO, "fav_lookup(): return values are '%s' and '%s'", retval, retval2);
    return TRUE;
  }
   
  /* Match not found */
  DIAG(DETAILED_INFO, "fav_lookup() no match found for value '%s' in table %d ('%s')", apustring, table, name);
  return FALSE;
}

int fav4keyR1_lookup( lstable_t table, const char* value1, const char* value2, const char* value3, const char* value4, char* retval )
{
  static char apustring[256];
  //static const char* lsresult;
  const char * name = Table_Names[table];
  DIAG(DETAILED_INFO, "fav4keyR1_lookup(): Looking up values %s,%s,%s,%s in table %d ('%s')", value1,value2,value3,value4, table, name);
  strcpy(apustring,value1);
  strcat(apustring,",");
  strcat(apustring,value2);
  strcat(apustring,",");
  strcat(apustring,value3);
  strcat(apustring,",");
  strcat(apustring,value4);
  //lsresult = ls_lookup( table, apustring );
  ls_lookup( table, apustring );

  if ( nb_error() )
  {
    /* Error occured during lookup */
    DIAG(MIN_INFO, "fav4keyR1_lookup(): ls_lookup function call for table %d ('%s') produced an error.", table, name);
    nb_abort();
  }

  if ( get_ls_match_length() != 0 )
  {
    DIAG(DETAILED_INFO, "fav4keyR1_lookup(): found a match for value '%s' in table %d ('%s')", apustring, table, name);
    strcpy(retval, ls_lookup_value(1));
    DIAG(DETAILED_INFO, "fav4keyR1_lookup(): return value is '%s'", retval);
    return TRUE;
  }
   
  /* Match not found */
  DIAG(DETAILED_INFO, "fav4keyR1_lookup() no match found for value '%s' in table %d ('%s')", apustring, table, name);
  return FALSE;
}

int fav4keyR2_lookup( lstable_t table, const char* value1, const char* value2, const char* value3, const char* value4, char* retval1, char* retval2 )
{
  static char apustring[256];
  //static const char* lsresult;
  const char * name = Table_Names[table];
  DIAG(DETAILED_INFO, "fav4keyR2_lookup(): Looking up values %s,%s,%s,%s in table %d ('%s')", value1,value2,value3,value4, table, name);
  strcpy(apustring,value1);
  strcat(apustring,",");
  strcat(apustring,value2);
  strcat(apustring,",");
  strcat(apustring,value3);
  strcat(apustring,",");
  strcat(apustring,value4);
  //lsresult = ls_lookup( table, apustring );
  ls_lookup( table, apustring );

  if ( nb_error() )
  {
    /* Error occured during lookup */
    DIAG(MIN_INFO, "fav4keyR2_lookup(): ls_lookup function call for table %d ('%s') produced an error.", table, name);
    nb_abort();
  }

  if ( get_ls_match_length() != 0 )
  {
    DIAG(DETAILED_INFO, "fav4keyR2_lookup(): found a match for value '%s' in table %d ('%s')", apustring, table, name);
    strcpy(retval1, ls_lookup_value(1));
    strcpy(retval2, ls_lookup_value(2));
    DIAG(DETAILED_INFO, "fav4keyR2_lookup(): return values are '%s' and '%s'", retval1, retval2);
    return TRUE;
  }
   
  /* Match not found */
  DIAG(DETAILED_INFO, "fav4keyR2_lookup() no match found for value '%s' in table %d ('%s')", apustring, table, name);
  return FALSE;
}

int fav5keyR2_lookup( lstable_t table, const char* value1, const char* value2, const char* value3, const char* value4, const char* value5, char* retval1,char* retval2)
{
  static char apustring[256];
  //static const char* lsresult;
  const char * name = Table_Names[table];
  DIAG(DETAILED_INFO, "fav5keyR1_lookup(): Looking up values %s,%s,%s,%s,%s in table %d ('%s')", value1,value2,value3,value4,value5,table, name);
  strcpy(apustring,value1);
  strcat(apustring,",");
  strcat(apustring,value2);
  strcat(apustring,",");
  strcat(apustring,value3);
  strcat(apustring,",");
  strcat(apustring,value4);
    strcat(apustring,",");
  strcat(apustring,value5);
  //lsresult = ls_lookup( table, apustring );
  ls_lookup( table, apustring );

  if ( nb_error() )
  {
    /* Error occured during lookup */
    DIAG(MIN_INFO, "fav5keyR2_lookup(): ls_lookup function call for table %d ('%s') produced an error.", table, name);
    nb_abort();
  }

  if ( get_ls_match_length() != 0 )
  {
    DIAG(DETAILED_INFO, "fav5keyR2_lookup(): found a match for value '%s' in table %d ('%s')", apustring, table, name);
    strcpy(retval1, ls_lookup_value(1));
	strcpy(retval2, ls_lookup_value(2));
    DIAG(DETAILED_INFO, "fav5keyR2_lookup(): return values are '%s' and '%s'", retval1,retval2);
    return TRUE;
  }
   
  /* Match not found */
  DIAG(DETAILED_INFO, "fav5keyR2_lookup() no match found for value '%s' in table %d ('%s')", apustring, table, name);
  return FALSE;
}