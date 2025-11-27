#ifndef __LSTABLES_H
#define __LSTABLES_H

#include "constants.h"

/* The used lookup tables */

lstable_t LT_RATING_MODE;
lstable_t LT_SGSNIP_LIST;
lstable_t LT_MVNE_LOOKUP;

const char * Table_Names[256]; 

void init_lookup_tables(const char* ls);
void reload_lookup_tables(void);
int fav_lookup(lstable_t table, const char* value, char* retval );
int favR3_lookup( lstable_t table, const char* value, char* retval, char* retval2, char* retval3 );
int fav2key_lookup( lstable_t table, const char* value1,const char* value2, char* retval );
int fav2keyR2_lookup( lstable_t table, const char* value1,const char* value2, char* retval, char* retval2 );
int fav3keyR2_lookup( lstable_t table, const char* value1, const char* value2, const char* value3, char* retval, char* retval2 );
int fav4keyR1_lookup( lstable_t table, const char* value1, const char* value2, const char* value3, const char* value4, char* retval );
int fav4keyR2_lookup( lstable_t table, const char* value1, const char* value2, const char* value3, const char* value4, char* retval1, char* retval2 );
int fav5keyR2_lookup( lstable_t table, const char* value1, const char* value2, const char* value3, const char* value4, const char* value5, char* retval1,char* retval2);
#endif

