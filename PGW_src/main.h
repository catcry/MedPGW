/*
 * main.h
 *
 *  Created on: 06 Feb 2018
 *      Author: cpt2s2e
 */

#ifndef MAIN_H_
#define MAIN_H_


typedef struct OutputRecord
{
  char I_APN_NI[80]; // An input field which is modified by the BLN
  char EL_SUBSCRIBER_MSISDN[15];
  char EL_RAT_TYPE[1];
  char EL_ROAM[1];
  char EL_PGW_CI[6];
  char EL_PGW_LAC[6];
  char EL_PGW_SAC[6];
  char EL_PGW_RAC[6];
  char EL_PGW_ECI[10];
  char EL_PGW_TAC[6];
  unsigned long uliOctet1; // User location info first octet - controls output of several fields
  char EL_TRUNC_PGW_ECI[6];
  char EL_TRUNC_PGW_CI[6];
  char EL_TRUNC_PGW_SAC[6];  
  char EL_SERVED_PDP_ADDRESS_IPV4[40];
  char EL_SERVED_PDP_ADDRESS_IPV6[40];
  char EL_TRUNC_LOCATION[30];  
  char EL_CELL_ID[10];	    
  char EL_MODE[30];
  char EL_DISC_MODE[30];
  char EL_PACKAGES[30];
  char EL_LOCAL_SEQ_NO[20];
  char EL_DURATION[20];
  char EL_PAY_TYPE[2];
  char EL_CHARGEABLE_UNITS[50];
  char EL_MVNE_FLAG[5];
  char EL_RECORD_OPENING_TIME[15];
  char EL_CALL_DATE[9];
  char EL_CALL_TIME[7];
  char EL_FAA_TIME[19];
  char EL_PGW_ADDRESS_IPV4[15];
  char EL_PGW_ADDRESS_IPV6[40];
  char EL_SERVING_NODE_ADDRESS_IPV4[15];
  char EL_SERVING_NODE_ADDRESS_IPV6[40];
  char EL_PGW_PLMN_ID[6];
  char EL_SERVING_NODE_PLMN_ID[6];
  char EL_MS_TIME_ZONE[8];
  char EL_CHARGING_ID[10];
  char EL_CHARGING_SELECTION_MODE[4];
  char EL_APN_SELECTION_MODE[4];
  char EL_DYNAMIC_ADDRESS_FLAG[4];
  char EL_CHANGE_CONDITION[4];
  char EL_QOS[20];
  char EL_CAUSE_FOR_REC_CLOSING[4];
  char EL_DIAGNOSTICS[4];
  char EL_RECORD_SEQUENCE_NUMBER[10];
  char EL_NODE_ID[20];
  char EL_SERVING_NODE_TYPE[4];
  char EL_PDPPDN_TYPE[6];
  char EL_UPLINK_VOLUME[15];
  char EL_DOWNLINK_VOLUME[15];
  char EL_START_TIMESTAMP[20];
  char EL_STOP_TIMESTAMP[20];
  char EL_SERVED_LOCATION[30];
  char EL_SERVICE_IDENTIFIER[10];
   //GIVIAN
  char EL_PARTIAL_FLAG[3];
  char EL_PARTIAL_COUNT[3];
  char EL_SERVICE_CODE[20];
  char EL_URL[1200];
  //GIVIAN
  char EL_SECONDARY_RAT[3];
  char EL_5G_UPLINK_VOLUME[15];
  char EL_5G_DOWNLINK_VOLUME[15];
} OutputRecord_t;

//GIVIAN
typedef struct ServiceEventBlock
{
  char partialCount[3];
  char serviceCode[20]; 
  char url[500];

} ServiceEventBlock_t;
//GIVIAN

/* Functions */
void read_values(Fields_t * field_values);
void rej_record(char *msg_rej, char *rej_record);
void decode_uli(user_loc_info_t * octets, const char * value);
void concat_and_conv(char *final_value, char *octet_a, char *octet_b);
void concat_and_conv_three(char *final_value, char *octet_a, char *octet_b, char *octet_c);
void special_conv_ECI(char *final_value, char *oct_a, char *oct_b, char *oct_c, char *oct_d);
void convert_time(char * final_value, const char * orig_value);
void convert_faa_time(char * final_value, const char * orig_value);
time_t convert_to_epoch(const char *time_str);
void handle_LAC_fields (int I_RECORD_TYPE, const char *userLocationInformation, OutputRecord_t *outputRecordP);
void create_output_record(Fields_t input_fields, char * outputLink, OutputRecord_t *outputRecordP);
char* substring(int startIndex);
void add_block(char* prefix);
void copy_input_output (void);
char MVNE[10]={'\0'};
char EL_5G_FLAG[2]={'\0'};
#endif /* MAIN_H_ */
