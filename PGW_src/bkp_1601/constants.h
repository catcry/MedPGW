#ifndef __CONSTANTS_H
#define __CONSTANTS_H

#define MIN_INFO 10
#define LOGICAL_INFO 50
#define DETAILED_INFO 90

#define FALSE 0
#define TRUE  1

/* Indexes for input fields */
#define RECORD_TYPE                      0
#define RAT_TYPE                         1
#define SERVED_IMSI                      2
#define RECORD_OPENING_TIME              3 
#define ACCESS_POINT_NAME_NI             4
#define USER_LOCATION_INFORMATION        5
#define TIME_OF_REPORT                   6
#define CHANGE_TIME                      7
#define USER_LOCATION_INFORMATION_SGW    8
#define PDP_TYPE                         9
#define SERVING_PLMN_ID                 10
#define PGW_PLMN_ID                     11
#define SERVED_MSISDN					12
#define DURATION					13
#define SERVED_IMEI					14
#define NODE_ID					15
#define CHARGING_CHARECTERISTICS	16

/* Record types */
#define PGW 85

typedef struct user_loc_info
{
  char octet_1[3];
  char octet_2[3];
  char octet_3[3];
  char octet_4[3];
  char octet_5[3];
  char octet_6[3];
  char octet_7[3];
  char octet_8[3];
  char octet_9[3];
  char octet_10[3];
  char octet_11[3];
  char octet_12[3];
  char octet_13[3];
} user_loc_info_t; 


typedef const char* Fields_t[50];

typedef int lstable_t;

extern const char * Field_Names[50];

#endif
