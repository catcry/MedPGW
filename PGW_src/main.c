#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>
#include <ctype.h>
#include <nodebase.h>
#include <lookup_library.h>

#include "constants.h"
#include "cutilities.h"
#include "lstables.h"
#include "main.h"

/* Lookup parameters */
int time_previous_LT_reload;
int rtg_grp_sent = 0;
int fg_rtg_grp_sent = 0;


/* ----------------------------------------------------- */
/*          MANDATORY PROCEDURES                         */
/* ----------------------------------------------------- */

void init (void)
{
  DIAG (MIN_INFO, "init(): Entering...");

  const char * Lookup_Server;

  Lookup_Server = nb_get_parameter_string ("Lookup.LookupServer");
  if (!Lookup_Server[0])
  {
    nb_msg1 ("LS001", "LookupServer");
    nb_abort();
  }
  DIAG (LOGICAL_INFO, "init(): LookupServer name is %s", Lookup_Server);

  nb_load_library ("server_lookup");
  if (ls_initialize())
  {
    nb_abort();
  }

  DIAG (LOGICAL_INFO, "init(): Calling init_lookup_tables()");
  init_lookup_tables(Lookup_Server);

  time_previous_LT_reload = time(NULL);
  

  DIAG (MIN_INFO, "init(): Exiting...");
}

void process (void)
{
  Fields_t input_fields;
  OutputRecord_t outputRecord;
  rtg_grp_sent = 0;
  fg_rtg_grp_sent = 0;
  
  char servingNodeAddressList[100][15];
  int servingNodeAddressCount=0;

  memset(&outputRecord, 0, sizeof(outputRecord));
  memset(servingNodeAddressList, 0, sizeof(servingNodeAddressList));

  DIAG (MIN_INFO, "process(): Entering... Reading all needed fields");
  read_values(&input_fields);
  
  /*************************************************
  *              Common Validation #1              *
  *************************************************/
  DIAG (MIN_INFO, "process(): Applying Common Validation rules #1.");

  char rej_msg[500];
  int found_servingNodeAddress = 0;
  int I_RECORD_TYPE = atoi(input_fields[RECORD_TYPE]);

  if (I_RECORD_TYPE != PGW)
  {
    DIAG (MIN_INFO, "process(): Filtering record as recordType is different from %d  -> '%s'", PGW, input_fields[RECORD_TYPE]);
    return;
  }
  
    DIAG (MIN_INFO, "process(): Processing PGW record...");

        handle_LAC_fields (I_RECORD_TYPE, input_fields[USER_LOCATION_INFORMATION], &outputRecord);
        // EL_CELL_ID
        if (outputRecord.EL_PGW_ECI[0] != '\0') {
          strcpy (outputRecord.EL_CELL_ID, outputRecord.EL_PGW_ECI);
        } else if (outputRecord.EL_PGW_CI[0] != '\0') {
          strcpy (outputRecord.EL_CELL_ID, outputRecord.EL_PGW_CI);
        }  else if (outputRecord.EL_PGW_SAC[0] != '\0') {
          strcpy (outputRecord.EL_CELL_ID, outputRecord.EL_PGW_SAC);
        }	
		  DIAG (MIN_INFO, "process(): Common Validation #1 rules passed. Conversions rules started.");
  
  	  /************************************************
  *				Common Filteration					*
  *************************************************/
	outputRecord.EL_PAY_TYPE[0] = '\0';
	if((strcmp(input_fields[CHARGING_CHARECTERISTICS],"0800") == 0))
	{
		strcpy(outputRecord.EL_PAY_TYPE,"0");		
	}
	else if((strcmp(input_fields[CHARGING_CHARECTERISTICS],"0400") == 0))
	{
		strcpy(outputRecord.EL_PAY_TYPE,"1");		
	}
	else
	{
		DIAG (MIN_INFO, "process(): Filtering record as paytype is not normal or prepaid %d  -> '%s'", PGW, input_fields[CHARGING_CHARECTERISTICS]);
		return;
	}
    servingNodeAddressCount=0;
	int duration = 0;
    while (i_next("servingNodeAddress") == NB_OK)
    {
      DIAG (DETAILED_INFO, "process(): Reading iPBinV4Address in the current servingNodeAddress block");
      i_enter();
      while (i_next("iPBinV4Address") == NB_OK)
      {
        const char *iPBinV4Address_tmp = i_get("");         
        if (strlen(iPBinV4Address_tmp) > 0)
        {
          convert_ip_address(iPBinV4Address_tmp, servingNodeAddressList[servingNodeAddressCount], 0, 1);
          found_servingNodeAddress = 1;
        }
        servingNodeAddressCount++;
      }
      i_exit();
    }
    if (found_servingNodeAddress == 0)
    {
      DIAG (MIN_INFO, "process(): Rejecting record as servingNodeAddress is missing");
      nb_reject("MISSING_FIELDS", "Serving Node Address missing for PGW CDR");
      return;
    }     
    
  /*************************************************
  *              Validations and Filtering         *
  *************************************************/
  DIAG (MIN_INFO, "process(): Applying Validation and Filtering rules.");

  // I_SERVED_IMSI (PGW):
  
  if ((input_fields[SERVED_IMSI][0] == '0' || input_fields[SERVED_IMSI][0] == '\0' ||
        strlen(input_fields[SERVED_IMSI]) > 15) )
  {
    DIAG (DETAILED_INFO, "process(): Validation failed for field SERVED_IMSI. Value is '%s'", input_fields[SERVED_IMSI]);
    sprintf(rej_msg, "Invalid IMSI number: %s", input_fields[SERVED_IMSI]);
    rej_record(rej_msg, "INVALID_FIELD");
	return;	
  }
  
  
  // I_ACCESS_POINT_NAME_NI:

  // let's clean the apn first
  clean_apn(input_fields[ACCESS_POINT_NAME_NI], outputRecord.I_APN_NI);

  if (outputRecord.I_APN_NI[0] == '\0')
  {
    DIAG (DETAILED_INFO, "process(): Validation failed for field ACCESS_POINT_NAME_NI, which is missing or empty");
        rej_record("Access Point Name missing", "MISSING_FIELDS");
		return;
  } 

  //End
  
   /*************************************************
  *              Conversions                       *
  *************************************************/
 strcpy(outputRecord.EL_SERVED_PDP_ADDRESS_IPV6, i_get("servedPDPPDNAddress.iPAddress.iPBinV6Address"));
 strcpy(outputRecord.EL_SERVED_PDP_ADDRESS_IPV4, i_get("servedPDPPDNAddress.iPAddress.iPBinV4Address"));

  strcpy(outputRecord.EL_PGW_ADDRESS_IPV4, i_get("pGWAddress.iPBinV4Address"));
  strcpy(outputRecord.EL_PGW_ADDRESS_IPV6, i_get("pGWAddress.iPBinV6Address"));
  strcpy(outputRecord.EL_SERVING_NODE_ADDRESS_IPV4, i_get("servingNodeAddress.iPBinV4Address"));
  strcpy(outputRecord.EL_SERVING_NODE_ADDRESS_IPV6, i_get("servingNodeAddress.iPBinV6Address"));

  strcpy(outputRecord.EL_PGW_PLMN_ID, i_get("pGWPLMNIdentifier"));
  strcpy(outputRecord.EL_SERVING_NODE_PLMN_ID, i_get("servingNodePLMNIdentifier"));
  strcpy(outputRecord.EL_SERVED_LOCATION, i_get("userLocationInformation"));

  strcpy(outputRecord.EL_MS_TIME_ZONE, i_get("mSTimeZone"));
  strcpy(outputRecord.EL_CHARGING_ID, i_get("chargingID"));
  strcpy(outputRecord.EL_CHARGING_SELECTION_MODE, i_get("chChSelectionMode"));
  strcpy(outputRecord.EL_APN_SELECTION_MODE, i_get("apnSelectionMode"));

  strcpy(outputRecord.EL_DYNAMIC_ADDRESS_FLAG, i_get("dynamicAddressFlag"));
  strcpy(outputRecord.EL_CHANGE_CONDITION, i_get("listOfTrafficVolumes.ChangeOfCharCondition.changeCondition"));

  strcpy(outputRecord.EL_PDPPDN_TYPE, i_get("pdpPDNType"));

  strcpy(outputRecord.EL_CAUSE_FOR_REC_CLOSING, i_get("causeForRecClosing"));
  
  strcpy(outputRecord.EL_DIAGNOSTICS, i_get("diagnostics.manufacturerSpecificCause"));
  strcpy(outputRecord.EL_RECORD_SEQUENCE_NUMBER, i_get("recordSequenceNumber"));
  strcpy(outputRecord.EL_NODE_ID, i_get("nodeID"));
  strcpy(outputRecord.EL_SERVING_NODE_TYPE, i_get("servingNodeType.ServingNodeType"));
  
  // QOS
  char tmp_qci[10],tmp_arp[10],tmp_bw_ul[10],tmp_bw_dl[10],tmp_br_ul[10],tmp_br_dl[10];
  
  strcpy(tmp_qci, i_get("listOfTrafficVolumes.ChangeOfCharCondition.ePCQoSInformation.qCI"));
  strcpy(tmp_arp, i_get("listOfTrafficVolumes.ChangeOfCharCondition.ePCQoSInformation.aRP"));
  strcpy(tmp_bw_ul, i_get("listOfTrafficVolumes.ChangeOfCharCondition.ePCQoSInformation.maxRequestedBandwithUL"));
  strcpy(tmp_bw_dl, i_get("listOfTrafficVolumes.ChangeOfCharCondition.ePCQoSInformation.maxRequestedBandwithDL"));
  strcpy(tmp_br_ul, i_get("listOfTrafficVolumes.ChangeOfCharCondition.ePCQoSInformation.guaranteedBitrateUL"));
  strcpy(tmp_br_dl, i_get("listOfTrafficVolumes.ChangeOfCharCondition.ePCQoSInformation.guaranteedBitrateDL"));

  strcat(outputRecord.EL_QOS, tmp_qci); strcat(outputRecord.EL_QOS, ";");
  strcat(outputRecord.EL_QOS, tmp_arp); strcat(outputRecord.EL_QOS, ";");
  strcat(outputRecord.EL_QOS, tmp_bw_ul); strcat(outputRecord.EL_QOS, ";");
  strcat(outputRecord.EL_QOS, tmp_bw_dl); strcat(outputRecord.EL_QOS, ";");
  strcat(outputRecord.EL_QOS, tmp_br_ul); strcat(outputRecord.EL_QOS, ";");
  strcat(outputRecord.EL_QOS, tmp_br_dl);
  
   // EL_ROAM FLAG Start
    int j = 0;       
    strcpy(outputRecord.EL_ROAM, "0");
	char EL_IP_TYPE[20];	
	int tmp_sgsn_found = 0;
	EL_IP_TYPE[0] = '\0';
    while (j < servingNodeAddressCount)
    {
      DIAG (MIN_INFO, "process(): Searching for a match in lookup table LT_SGSNIP_LIST with servingNodeAddressList '%s'", servingNodeAddressList[j]);
	  
      if (fav_lookup(LT_SGSNIP_LIST, servingNodeAddressList[j], EL_IP_TYPE) == TRUE)
      {
		  tmp_sgsn_found = 1;		  
          break;
      }
      j++;
    }	
	if(strncmp(EL_IP_TYPE,"International",3) == 0)
	{
		strcpy(outputRecord.EL_ROAM, "1"); 
	}
	else
	{
		strcpy(outputRecord.EL_ROAM, "0"); 
	}	
    DIAG (MIN_INFO, "process(): Final value for EL_ROAM is '%s'", outputRecord.EL_ROAM); 
   // EL_ROAM FLAG End

   // EL_SUBSCRIBER_MSISDN Start
   char servedMSISDN[15];
   strcpy(servedMSISDN,input_fields[SERVED_MSISDN]);

   strcpy(outputRecord.EL_SUBSCRIBER_MSISDN, "0");
   
   if (strncmp("+", servedMSISDN, strlen("+")) == 0)
    {
        if (strncmp("+98", servedMSISDN, strlen("+98")) == 0)
        {
            strcpy(outputRecord.EL_SUBSCRIBER_MSISDN, &(servedMSISDN[1]));
        }
        else if (strncmp("+19", servedMSISDN, strlen("+19")) == 0)
        {
            strcpy(outputRecord.EL_SUBSCRIBER_MSISDN, &(servedMSISDN[3]));

        }
        else
        {
            strcpy(outputRecord.EL_SUBSCRIBER_MSISDN, &(servedMSISDN[1]));
            char double_zero[17] = "00";
	        strcat(&double_zero,&outputRecord.EL_SUBSCRIBER_MSISDN);
	        strcpy(outputRecord.EL_SUBSCRIBER_MSISDN, &double_zero);

        }
    }
    else
    {

        if (strncmp("19",servedMSISDN , strlen("19")) == 0)
        {
            strcpy(outputRecord.EL_SUBSCRIBER_MSISDN, &(servedMSISDN[2]));

        }
        else
        {
            strcpy(outputRecord.EL_SUBSCRIBER_MSISDN, servedMSISDN);

        }
    }
   
	   DIAG (MIN_INFO, "process(): Final value for EL_SUBSCRIBER_MSISDN is '%s'", outputRecord.EL_SUBSCRIBER_MSISDN);
   
   //EL_SUBSCRIBER_MSISDN End
	// EL_MVNE FLAG Start
	outputRecord.EL_MVNE_FLAG[0]  = '\0';	
	
	fav2key_lookup(LT_MVNE_LOOKUP, "432", outputRecord.EL_SUBSCRIBER_MSISDN,outputRecord.EL_MVNE_FLAG);	//change

	memset(MVNE,'\0',sizeof(MVNE));
	strcpy(MVNE,outputRecord.EL_MVNE_FLAG);

	// EL_MVNE_FLAG End
		int tmp_rat;
	 tmp_rat = atoi(input_fields[RAT_TYPE]);
	 

	   
outputRecord.EL_RAT_TYPE[0] = '\0';


  if (tmp_rat == 1)
  {
    strcpy(outputRecord.EL_RAT_TYPE, "30");
  }  
  else if(tmp_rat == 2)
  {
    strcpy(outputRecord.EL_RAT_TYPE, "20");
  }
  else if(tmp_rat == 3)
  {
    strcpy(outputRecord.EL_RAT_TYPE, "90");
  }
  else if(tmp_rat == 4)
  {
    strcpy(outputRecord.EL_RAT_TYPE, "00");
  }
  else if(tmp_rat == 5)
  {
    strcpy(outputRecord.EL_RAT_TYPE, "31");
  }
  else if(tmp_rat == 6)
  {
    strcpy(outputRecord.EL_RAT_TYPE, "40");	
  }
  else
  {
	strcpy(outputRecord.EL_RAT_TYPE, "01");
  }

  DIAG (MIN_INFO, "process(): rATType is '%s' => EL_RAT_TYPE is '%s'", input_fields[RAT_TYPE], outputRecord.EL_RAT_TYPE);

  strcpy(outputRecord.EL_LOCAL_SEQ_NO, i_get("localSequenceNumber"));	

    char timeOfFirstUsageCurrent[16];
    char timeOfLastUsageCurrent[16];
	char timestamp_rg[16];
	long int tmp_uplink = 0;
	long int	tmp_downlink = 0;
	long int total_volume = 0;
  
  //cc for downlink long int format
  char *end;

    unsigned int epoch_firstusage_curr = 0;
    unsigned int epoch_lastusage_curr = 0;    
    // END     
    
    timeOfFirstUsageCurrent[0] = '\0';
    timeOfLastUsageCurrent[0] = '\0';
	timestamp_rg[0] = '\0';  

	// GIVIAN 
	int CountOfServiceEvent = 0;
	int CountOfChangeOfServiceConditions = 0;
	int partial_count = 0;
	char * ascii_partial_count[4];
	char * SCountOfServiceEvet[20];
	ServiceEventBlock_t SrvBlkArray[20];
	memset(&SrvBlkArray,0,sizeof(SrvBlkArray));
	
	while (i_next("recordExtensions") == NB_OK) 
   		{	
			i_enter(); 
			while (i_next("serviceList") == NB_OK)
				{	
					i_enter(); 
				 while (i_next("ServiceEvent") == NB_OK) 
			 		 {
				 		 i_enter(); 
						  
						  partial_count = CountOfServiceEvent + 1;
						  strcpy(SrvBlkArray[CountOfServiceEvent].partialCount, itoa(ascii_partial_count,partial_count));
						  strcpy(SrvBlkArray[CountOfServiceEvent].serviceCode, i_get("serviceCode"));
				  		  strcpy(SrvBlkArray[CountOfServiceEvent].url, i_get("url"));
				 
				 		  CountOfServiceEvent = CountOfServiceEvent + 1;
				 		  i_exit();
			 		 }
			 			 i_exit();
					}
			 i_exit();
		}
	sprintf(outputRecord.EL_PARTIAL_COUNT, "%d", CountOfServiceEvent);
	// GIVIAN	

  //   5G Block - Begin
 while (i_next("listOfRANSecondaryRATUsageReports") == NB_OK)
    {
                timestamp_rg[0] = '\0';
      i_enter();
      while (i_next("RANSecondaryRATUsageReport") == NB_OK)
      {
        i_enter();
        const char * ratingGroup = ""; //Error Posibile
                strcpy(outputRecord.EL_PACKAGES,ratingGroup);
        DIAG(DETAILED_INFO, "process(): Entered in RANSecondaryRATUsageReport container.");
        DIAG(MIN_INFO, "process(): Searching for a match in lookup table LT_RATING_MODE with rating_group '%s'", ratingGroup);
                outputRecord.EL_MODE[0]  = '\0';
        if (fav5keyR2_lookup(LT_RATING_MODE,outputRecord.EL_RAT_TYPE,ratingGroup,outputRecord.EL_PAY_TYPE,outputRecord.I_APN_NI,EL_IP_TYPE,outputRecord.EL_MODE,outputRecord.EL_DISC_MODE) == TRUE)
        {
          DIAG(MIN_INFO, "process(): match in lookup table LT_RATING_MODE with rating_group Found");
        } else {
            DIAG(DETAILED_INFO, "process(): No match on LT_RATING_MODE - therefore this is billable");
                        strcpy(outputRecord.EL_MODE,"NORMAL");
                        strcpy(outputRecord.EL_DISC_MODE,"0");
        }


        convert_time(timeOfFirstUsageCurrent, i_get("rANStartTime"));
        convert_time(timeOfLastUsageCurrent, i_get("rANEndTime"));
        DIAG(DETAILED_INFO, "process(): Current Service timeOfFirstUsage is '%s'", timeOfFirstUsageCurrent);
        DIAG(DETAILED_INFO, "process(): Current Service timeOfLastUsage is '%s'", timeOfLastUsageCurrent);

        time_t tmp_epoch_firstusage_curr = convert_to_epoch(timeOfFirstUsageCurrent);
        epoch_firstusage_curr = (unsigned int) tmp_epoch_firstusage_curr;
        time_t tmp_epoch_lastusage_curr = convert_to_epoch(timeOfLastUsageCurrent);
        epoch_lastusage_curr = (unsigned int) tmp_epoch_lastusage_curr;
        duration = epoch_lastusage_curr - epoch_firstusage_curr;
                sprintf(outputRecord.EL_DURATION, "%d", duration);
  strcpy(timestamp_rg,i_get("rANStartTime"));
  if ((timestamp_rg[0] == '\0' || check_date(timestamp_rg) == 0 || check_time(timestamp_rg) == 0))
  {
    DIAG (DETAILED_INFO, "process(): Validation failed for field TIME OF FIRST USAGE. Erroneous TIME OF FIRST USAGE '%s'", timestamp_rg);
    sprintf(rej_msg, "Erroneous Record Opening Time %s", timestamp_rg);
      rej_record(rej_msg, "INVALID_FIELD");
          return;
        }
  else
  {
      strcpy(outputRecord.EL_START_TIMESTAMP, i_get("rANStartTime"));
          strcpy(outputRecord.EL_STOP_TIMESTAMP, i_get("rANEndTime"));

          strcpy(outputRecord.EL_RECORD_OPENING_TIME,convert_tstamp(timestamp_rg));
          strncpy (outputRecord.EL_CALL_DATE, &outputRecord.EL_RECORD_OPENING_TIME[0], 8);
          strncpy (outputRecord.EL_CALL_TIME, &outputRecord.EL_RECORD_OPENING_TIME[8], 6);
          convert_faa_time(outputRecord.EL_FAA_TIME,outputRecord.EL_RECORD_OPENING_TIME);
  }


                        tmp_uplink = 0; tmp_downlink = 0; total_volume = 0;
                        //tmp_uplink = atoi(i_get("dataVolumeUplink"));
                        tmp_uplink = strtol(i_get("dataVolumeUplink"), &end, 10); //cc long int
                        //tmp_downlink = atoi(i_get("dataVolumeDownlink"));
                        tmp_downlink = strtol(i_get("dataVolumeDownlink"), &end, 10); //cc long int
                        total_volume = tmp_uplink + tmp_downlink;
                        sprintf(outputRecord.EL_UPLINK_VOLUME, "%ld", tmp_uplink);
                        sprintf(outputRecord.EL_5G_UPLINK_VOLUME, "%ld", tmp_uplink);
                        sprintf(outputRecord.EL_DOWNLINK_VOLUME, "%ld", tmp_downlink);
                        sprintf(outputRecord.EL_5G_DOWNLINK_VOLUME, "%ld", tmp_downlink);
                        sprintf(outputRecord.EL_CHARGEABLE_UNITS, "%ld", total_volume);
                        sprintf(EL_5G_FLAG, "%s", "1");
                        sprintf(outputRecord.EL_PARTIAL_FLAG, "%s", "1");
                        sprintf(outputRecord.EL_PARTIAL_COUNT, "%s", "1");
                        sprintf(outputRecord.EL_SECONDARY_RAT, "%s", "50");
                        memset(outputRecord.EL_URL,'\0',sizeof(outputRecord.EL_URL));
                        memset(outputRecord.EL_MODE,'\0',sizeof(outputRecord.EL_MODE));
                        memset(outputRecord.EL_SERVICE_CODE,'\0',sizeof(outputRecord.EL_SERVICE_CODE));

                        create_output_record(input_fields, "COMMON_BLN_OUT", &outputRecord);
                        create_output_record(input_fields, "FAA_OUT", &outputRecord);
                        fg_rtg_grp_sent = fg_rtg_grp_sent + 1;
			memset(outputRecord.EL_UPLINK_VOLUME,'\0',sizeof(outputRecord.EL_UPLINK_VOLUME));
			memset(outputRecord.EL_DOWNLINK_VOLUME,'\0',sizeof(outputRecord.EL_DOWNLINK_VOLUME));
			memset(EL_5G_FLAG,'\0',sizeof(EL_5G_FLAG));
			//memset(outputRecord.EL_RAT_TYPE,'\0',sizeof(outputRecord.EL_RAT_TYPE));
        i_exit();
      }
      i_exit();
    }
//5G Block changes -End

	   
	while (i_next("listOfServiceData") == NB_OK)
    {
		timestamp_rg[0] = '\0';  
      i_enter();           
      while (i_next("ChangeOfServiceConditions") == NB_OK) 
      {
        i_enter();		
        const char * ratingGroup = i_get("ratingGroup");
		strcpy(outputRecord.EL_PACKAGES,ratingGroup);
        DIAG(DETAILED_INFO, "process(): Entered in ChangeOfServiceCondition container.");                        
        DIAG(MIN_INFO, "process(): Searching for a match in lookup table LT_RATING_MODE with rating_group '%s'", ratingGroup);
		outputRecord.EL_MODE[0]  = '\0';		
        if (fav5keyR2_lookup(LT_RATING_MODE,outputRecord.EL_RAT_TYPE,ratingGroup,outputRecord.EL_PAY_TYPE,outputRecord.I_APN_NI,EL_IP_TYPE,outputRecord.EL_MODE,outputRecord.EL_DISC_MODE) == TRUE)
        {
          DIAG(MIN_INFO, "process(): match in lookup table LT_RATING_MODE with rating_group Found");
        } else {            
            DIAG(DETAILED_INFO, "process(): No match on LT_RATING_MODE - therefore this is billable");
			strcpy(outputRecord.EL_MODE,"NORMAL");
			strcpy(outputRecord.EL_DISC_MODE,"0");
        }
		
        // Do all the conversions for the current rating group first
        convert_time(timeOfFirstUsageCurrent, i_get("timeOfFirstUsage"));
        convert_time(timeOfLastUsageCurrent, i_get("timeOfLastUsage"));
        DIAG(DETAILED_INFO, "process(): Current Service timeOfFirstUsage is '%s'", timeOfFirstUsageCurrent);
        DIAG(DETAILED_INFO, "process(): Current Service timeOfLastUsage is '%s'", timeOfLastUsageCurrent);
        
        time_t tmp_epoch_firstusage_curr = convert_to_epoch(timeOfFirstUsageCurrent);
        epoch_firstusage_curr = (unsigned int) tmp_epoch_firstusage_curr;
        time_t tmp_epoch_lastusage_curr = convert_to_epoch(timeOfLastUsageCurrent);
        epoch_lastusage_curr = (unsigned int) tmp_epoch_lastusage_curr;
        duration = epoch_lastusage_curr - epoch_firstusage_curr;
		sprintf(outputRecord.EL_DURATION, "%d", duration);
		
		  // I_RECORD_OPENING_TIME :
  strcpy(timestamp_rg,i_get("timeOfFirstUsage"));
  if ((timestamp_rg[0] == '\0' || check_date(timestamp_rg) == 0 || check_time(timestamp_rg) == 0))
  {
    DIAG (DETAILED_INFO, "process(): Validation failed for field TIME OF FIRST USAGE. Erroneous TIME OF FIRST USAGE '%s'", timestamp_rg);
    sprintf(rej_msg, "Erroneous Record Opening Time %s", timestamp_rg);
      rej_record(rej_msg, "INVALID_FIELD");
	  return;
  }
  else
  {
      strcpy(outputRecord.EL_START_TIMESTAMP, i_get("timeOfFirstUsage"));
	  strcpy(outputRecord.EL_STOP_TIMESTAMP, i_get("timeOfLastUsage"));
	  strcpy(outputRecord.EL_SERVICE_IDENTIFIER, i_get("serviceIdentifier"));
	  
	  strcpy(outputRecord.EL_RECORD_OPENING_TIME,convert_tstamp(timestamp_rg));
	  strncpy (outputRecord.EL_CALL_DATE, &outputRecord.EL_RECORD_OPENING_TIME[0], 8);
	  strncpy (outputRecord.EL_CALL_TIME, &outputRecord.EL_RECORD_OPENING_TIME[8], 6);
	  convert_faa_time(outputRecord.EL_FAA_TIME,outputRecord.EL_RECORD_OPENING_TIME);
  }
		
		
			tmp_uplink = 0;	tmp_downlink = 0; total_volume = 0;
			//tmp_uplink = atoi(i_get("datavolumeFBCUplink"));
			//tmp_downlink = atoi(i_get("datavolumeFBCDownlink"));
      tmp_uplink = strtol(i_get("datavolumeFBCUplink"),&end, 10);  //cc long int
			tmp_downlink = strtol(i_get("datavolumeFBCDownlink"), &end, 10);  //cc long int
			total_volume = tmp_uplink + tmp_downlink;
			sprintf(outputRecord.EL_UPLINK_VOLUME, "%ld", tmp_uplink);
			sprintf(outputRecord.EL_DOWNLINK_VOLUME, "%ld", tmp_downlink);
			sprintf(outputRecord.EL_CHARGEABLE_UNITS, "%ld", total_volume);			

			//GIVIAN
			strcpy(outputRecord.EL_PARTIAL_FLAG, SrvBlkArray[CountOfChangeOfServiceConditions].partialCount);
			strcpy(outputRecord.EL_SERVICE_CODE, SrvBlkArray[CountOfChangeOfServiceConditions].serviceCode);
			strcpy(outputRecord.EL_URL, SrvBlkArray[CountOfChangeOfServiceConditions].url);
			
			CountOfChangeOfServiceConditions = CountOfChangeOfServiceConditions + 1;
			//GIVIAN
			create_output_record(input_fields, "COMMON_BLN_OUT", &outputRecord);
			create_output_record(input_fields, "FAA_OUT", &outputRecord);
			rtg_grp_sent = rtg_grp_sent + 1;		            			
        i_exit();
      }
      i_exit();
    }


  if (rtg_grp_sent == 0 ) {
	        tmp_uplink = 0;
			tmp_downlink = 0;
			total_volume = 0;
			timestamp_rg[0] = '\0'; 
			//tmp_uplink = atoi(i_get("listOfTrafficVolumes.ChangeOfCharCondition.dataVolumeGPRSUplink"));
			//tmp_downlink = atoi(i_get("listOfTrafficVolumes.ChangeOfCharCondition.dataVolumeGPRSDownlink"));	
      tmp_uplink = strtol(i_get("listOfTrafficVolumes.ChangeOfCharCondition.dataVolumeGPRSUplink"), &end, 10); //cc long int
			tmp_downlink = strtol(i_get("listOfTrafficVolumes.ChangeOfCharCondition.dataVolumeGPRSDownlink"), &end, 10); //cc long int      		
			total_volume = tmp_uplink + tmp_downlink;
			sprintf(outputRecord.EL_UPLINK_VOLUME, "%ld", tmp_uplink);
			sprintf(outputRecord.EL_DOWNLINK_VOLUME, "%ld", tmp_downlink);			
			sprintf(outputRecord.EL_CHARGEABLE_UNITS, "%ld", total_volume);
			strcpy(outputRecord.EL_DURATION, i_get("duration"));
			strcpy(timestamp_rg,i_get("recordOpeningTime"));
			if ((timestamp_rg[0] == '\0' || check_date(timestamp_rg) == 0 || check_time(timestamp_rg) == 0))
			{
				DIAG (DETAILED_INFO, "process(): Validation failed for field recordOpeningTime. Erroneous TIME OF FIRST USAGE '%s'", timestamp_rg);
				sprintf(rej_msg, "Erroneous Record Opening Time %s", timestamp_rg);
				rej_record(rej_msg, "INVALID_FIELD");
				return;
			}
			else
			{
				strcpy(outputRecord.EL_START_TIMESTAMP,timestamp_rg);
				strcpy(outputRecord.EL_RECORD_OPENING_TIME,convert_tstamp(timestamp_rg));
				strncpy (outputRecord.EL_CALL_DATE, &outputRecord.EL_RECORD_OPENING_TIME[0], 8);
				strncpy (outputRecord.EL_CALL_TIME, &outputRecord.EL_RECORD_OPENING_TIME[8], 6);
				convert_faa_time(outputRecord.EL_FAA_TIME,outputRecord.EL_RECORD_OPENING_TIME);
			}			            
			strcpy(outputRecord.EL_MODE,"NORMAL");
			strcpy(outputRecord.EL_DISC_MODE,"0");

			copy_input_output();
			create_output_record(input_fields, "COMMON_BLN_OUT", &outputRecord);
			create_output_record(input_fields, "FAA_OUT", &outputRecord);
			//DIAG (DETAILED_INFO, "process(): No Rating GRP present so Record Filtered" );
			return;
  }
  copy_input_output();
  DIAG (DETAILED_INFO, "process(): All done for current PGW record.. exiting", I_RECORD_TYPE == PGW ? "PGW" : "SGW");
}

void add_block(char* prefix)
{
	DIAG (MIN_INFO, "add_block() ...%s", prefix);
	char currPrefix[200];
	int arrayCounter = 1;
	i_enter();
	while(i_next(""))
	{
		DIAG (MIN_INFO, "add_block() current item...%s isblock:%d", currPrefix, i_is_block(""));
		strcpy(currPrefix, prefix);
		if(i_is_block(""))
		{
			if((strcmp(currPrefix, "listOfServiceData") == 0 && strcmp(i_get_field_name(),"ChangeOfServiceConditions")== 0) ||
			(strcmp(currPrefix, "recordExtensions") == 0 && strcmp(i_get_field_name(),"ServiceEvent")== 0))
			{
				char blockPrefix[200];
				sprintf(blockPrefix, "%s%d", currPrefix, arrayCounter);
				add_block(blockPrefix);
				arrayCounter++;
			}
			else
			{
				add_block(currPrefix);
			}
		}
		else
		{
			strcat(currPrefix, i_get_field_name());
			DIAG (MIN_INFO, "add_block() add field...%s ... %s", currPrefix,i_get(""));
			o_add_field(currPrefix, i_get(""));
		}
	}
	i_exit();
}
void copy_input_output (void) 
{ 
  nb_new_record(); 
  audit_out_type("DWH_OUT");
  i_address(".");
  while(i_next(""))
  {
  	if(i_is_block(""))
  	{
  		add_block(i_get_field_name());
  	}
  	else
  	{
  		o_add_field(i_get_field_name(), i_get(""));
  	}
  }
   nb_write_record ("DWH_OUT");
}

void control (void) { }

void commit (void)
{
  rtg_grp_sent = 0;
  fg_rtg_grp_sent = 0;
}

void rollback (void) { }

void schedule (void) { }

void timer (void)
{
  /* Lookup tables' reload every 90 seconds*/
  if (time(NULL) - time_previous_LT_reload >= 90)
  {
    DIAG(DETAILED_INFO, "timer(): More than 90 seconds have passed. Time to reload lookup tables");
    reload_lookup_tables();
    time_previous_LT_reload = time(NULL);
  }
}

void pause (void)
{

}

void request (void)
{

}

void resume (void)
{

}

void flush (void)
{
}

void end (void)
{
}

/* -----------------------------------------------------
 *          Other functions
 * ----------------------------------------------------- */

void read_values (Fields_t * field_values)
{
  const char * fieldname;
  int i=0;

  while ((fieldname = Field_Names[i]))
  {
    (*field_values)[i] = i_get(fieldname);
    DIAG (DETAILED_INFO, "read_values(): Input field %s has value '%s'", fieldname, (*field_values)[i]);
    i++;
  }
}

void rej_record(char *msg_rej, char *rej_storage)
{

    DIAG (DETAILED_INFO, "rej_record(): Rejecting record");
    nb_reject(rej_storage, msg_rej);    
}

void decode_uli(user_loc_info_t * octets, const char * value)
{
  octets->octet_1[0] = value[0];
  octets->octet_1[1] = value[1];

  octets->octet_2[0] = value[2];
  octets->octet_2[1] = value[3];

  octets->octet_3[0] = value[4];
  octets->octet_3[1] = value[5];

  octets->octet_4[0] = value[6];
  octets->octet_4[1] = value[7];

  octets->octet_5[0] = value[8];
  octets->octet_5[1] = value[9];

  octets->octet_6[0] = value[10];
  octets->octet_6[1] = value[11];

  octets->octet_7[0] = value[12];
  octets->octet_7[1] = value[13];

  octets->octet_8[0] = value[14];
  octets->octet_8[1] = value[15];
  if(strlen(value) > 16)
  {
    octets->octet_9[0] = value[16];
    octets->octet_9[1] = value[17];
    
    octets->octet_10[0] = value[18];
    octets->octet_10[1] = value[19];
    
    octets->octet_11[0] = value[20];
    octets->octet_11[1] = value[21];
    
    octets->octet_12[0] = value[22];
    octets->octet_12[1] = value[23];
    
    octets->octet_13[0] = value[24];
    octets->octet_13[1] = value[25];
    
    
    octets->octet_1[2] = '\0';
    octets->octet_2[2] = '\0';
    octets->octet_3[2] = '\0';
    octets->octet_4[2] = '\0';
    octets->octet_5[2] = '\0';
    octets->octet_6[2] = '\0';
    octets->octet_7[2] = '\0';
    octets->octet_8[2] = '\0';
    octets->octet_9[2] = '\0';
    octets->octet_10[2] = '\0';
    octets->octet_11[2] = '\0';
    octets->octet_12[2] = '\0';
    octets->octet_13[2] = '\0';
  }
}

void concat_and_conv(char *final_value, char *octet_a, char *octet_b)
{
  char tmp_value[5];

  tmp_value[0] = octet_a[0];
  tmp_value[1] = octet_a[1];
  tmp_value[2] = octet_b[0];
  tmp_value[3] = octet_b[1];
  tmp_value[4] = '\0';

  sprintf(final_value, "%lu", strtol(tmp_value, 0, 16));
}

void concat_and_conv_three(char *final_value, char *octet_a, char *octet_b, char *octet_c)
{
  char tmp_value[7];

  tmp_value[0] = octet_a[0];
  tmp_value[1] = octet_a[1];
  tmp_value[2] = octet_b[0];
  tmp_value[3] = octet_b[1];
  tmp_value[4] = octet_c[0];
  tmp_value[5] = octet_c[1];
  tmp_value[6] = '\0';

  sprintf(final_value, "%lu", strtol(tmp_value, 0, 16));
}

void special_conv_ECI(char *final_value, char *oct_a, char *oct_b, char *oct_c, char *oct_d)
{
  char tmp_value[7];

  tmp_value[0] = oct_a[1];
  tmp_value[1] = oct_b[0];
  tmp_value[2] = oct_b[1];
  tmp_value[3] = oct_c[0];
  tmp_value[4] = oct_c[1];
  tmp_value[5] = oct_d[0];
  tmp_value[6] = oct_d[1];
  tmp_value[7] = '\0';

  sprintf(final_value, "%lu", strtol(tmp_value, 0, 16));
}

void convert_time(char * final_value, const char * orig_value)
{
  if (strlen(orig_value) > 0)
  {
    final_value[0] = '2';
    final_value[1] = '0';
    final_value[2] = orig_value[0];
    final_value[3] = orig_value[1];
    final_value[4] = orig_value[2];
    final_value[5] = orig_value[3];
    final_value[6] = orig_value[4];
    final_value[7] = orig_value[5];    
    final_value[8] = orig_value[6];
    final_value[9] = orig_value[7];
    final_value[10] = orig_value[8];
    final_value[11] = orig_value[9];
    final_value[12] = orig_value[10];
    final_value[13] = orig_value[11];
    final_value[14] = '\0';
  }
}

/* This function converts a timestamp in format YYYYMMDDHH24MISS into epoch in seconds.
*
* Arguments:
*   Timestamp in format YYYYMMDD HH24MISS.
* Return values:
*   Epoch time in seconds.
*/
time_t convert_to_epoch(const char *time_str)
{
    DIAG (DETAILED_INFO, "convert_to_epoch(): entered the function with TimeString '%s'",time_str);

    time_t epoch;
    struct tm time_struct;

    char datetime[20] = "";
    strcpy(datetime,time_str);
    sscanf(datetime,"%4d%2d%2d %2d%2d%2d", &time_struct.tm_year, &time_struct.tm_mon, &time_struct.tm_mday, &time_struct.tm_hour, &time_struct.tm_min, &time_struct.tm_sec);

    time_struct.tm_mon  -= 1;
    time_struct.tm_year -= 1900;
    time_struct.tm_isdst = -1;
    epoch = mktime(&time_struct);
    DIAG (DETAILED_INFO,"convert_to_epoch(): epoch = %ld", epoch);

    DIAG (DETAILED_INFO,"convert_to_epoch(): returning...");

    return epoch;
}


void handle_LAC_fields (int I_RECORD_TYPE, const char *userLocationInformation, OutputRecord_t *outputRecordP)
{
    user_loc_info_t uli_octets;

    // Decode User Location Information

    /* The input field is 13 octets, 26 chars, so the value 1862f208133362f208030f6b01
       is decoded here as follows:

      octet order   1    2    3    4    5    6     7     8     9    10    11    12    13
                   -----------------------------------------------------------------------
      char order   0-1  2-3  4-5  6-7  8-9 10-11 12-13 14-15 16-17 18-19 20-21 22-23 24-25
                   -----------------------------------------------------------------------
      value        1 8  6 2  f 2  0 8  1 3  3  3  6  2  f  2  0  8  0  3  0  f  6  b  0  1
    */

    decode_uli(&uli_octets, userLocationInformation);

    DIAG (DETAILED_INFO, "handle_LAC_fields(): First octet is '%s'.", uli_octets.octet_1);

    outputRecordP->uliOctet1 = strtol(uli_octets.octet_1, 0, 16);
    DIAG (DETAILED_INFO, "create_output_record(): Bit 1 in the first Octet is 0x%x", outputRecordP->uliOctet1);
    if  (I_RECORD_TYPE == PGW)
    {
      if ((outputRecordP->uliOctet1 & 1) == 1) //outputRecordP->uliOctet1 bits xxx1
      {
        concat_and_conv(outputRecordP->EL_PGW_CI, uli_octets.octet_7, uli_octets.octet_8);
        truncate_string_right(outputRecordP->EL_PGW_CI, outputRecordP->EL_TRUNC_PGW_CI, 5);

        concat_and_conv(outputRecordP->EL_PGW_LAC, uli_octets.octet_5, uli_octets.octet_6);
        DIAG (DETAILED_INFO, "create_output_record(): Value for EL_PGW_CI is '%s' EL_PGW_LAC is '%s'", outputRecordP->EL_PGW_CI, outputRecordP->EL_PGW_LAC);
      }
      else if ((outputRecordP->uliOctet1 & 2) == 2) // xxxx xx1x
      {
        concat_and_conv(outputRecordP->EL_PGW_SAC, uli_octets.octet_7, uli_octets.octet_8);
        truncate_string_right(outputRecordP->EL_PGW_SAC, outputRecordP->EL_TRUNC_PGW_SAC, 5);

        concat_and_conv(outputRecordP->EL_PGW_LAC, uli_octets.octet_5, uli_octets.octet_6);
        DIAG (DETAILED_INFO, "create_output_record(): Value for EL_PGW_SAC is '%s' EL_PGW_LAC is '%s'", outputRecordP->EL_PGW_SAC, outputRecordP->EL_PGW_LAC);
      }
      else if ((outputRecordP->uliOctet1 & 4) == 4) // xxxx x1xx
      {
        concat_and_conv(outputRecordP->EL_PGW_RAC, uli_octets.octet_7, uli_octets.octet_8);
        DIAG (DETAILED_INFO, "create_output_record(): Value for EL_PGW_RAC is '%s' EL_PGW_LAC is '%s'", outputRecordP->EL_PGW_RAC, outputRecordP->EL_PGW_LAC);
        concat_and_conv(outputRecordP->EL_PGW_LAC, uli_octets.octet_5, uli_octets.octet_6);
      }
      else if ((outputRecordP->uliOctet1 & 8) == 8 && (outputRecordP->uliOctet1 & 16) == 0) // bits xxx0 1xxx
      {
        concat_and_conv(outputRecordP->EL_PGW_TAC, uli_octets.octet_5, uli_octets.octet_6);
        DIAG (DETAILED_INFO, "create_output_record(): Value for EL_PGW_TAC is '%s' EL_PGW_ECI is left empty", outputRecordP->EL_PGW_TAC);
      }
      else if ((outputRecordP->uliOctet1 & 8) == 0 && (outputRecordP->uliOctet1 & 16) == 16) // bits xxx1 0xxx
      {
        special_conv_ECI(outputRecordP->EL_PGW_ECI, uli_octets.octet_5, uli_octets.octet_6, uli_octets.octet_7, uli_octets.octet_8);
        truncate_string_right(outputRecordP->EL_PGW_ECI, outputRecordP->EL_TRUNC_PGW_ECI, 5);
        DIAG (DETAILED_INFO, "create_output_record(): Value for EL_PGW_ECI is '%s' EL_PGW_TAC is left empty", outputRecordP->EL_PGW_ECI);
      }
      else if ((outputRecordP->uliOctet1 & 24) == 24) // bits xxx1 1xxx
      {
        concat_and_conv(outputRecordP->EL_PGW_TAC, uli_octets.octet_5, uli_octets.octet_6);
        special_conv_ECI(outputRecordP->EL_PGW_ECI, uli_octets.octet_10, uli_octets.octet_11, uli_octets.octet_12, uli_octets.octet_13);
        truncate_string_right(outputRecordP->EL_PGW_ECI, outputRecordP->EL_TRUNC_PGW_ECI, 5);
        DIAG (DETAILED_INFO, "create_output_record(): Value for EL_PGW_TAC is '%s' EL_PGW_ECI is '%s'", outputRecordP->EL_PGW_TAC, outputRecordP->EL_PGW_ECI);
      }

        /*// EL_TRUNC_LOCATION
        if (outputRecordP->EL_TRUNC_PGW_ECI[0] != '\0') {
          strcpy (outputRecordP->EL_TRUNC_LOCATION, outputRecordP->EL_TRUNC_PGW_ECI);
        } else if (outputRecordP->EL_TRUNC_PGW_CI[0] != '\0') {
          strcpy (outputRecordP->EL_TRUNC_LOCATION, outputRecordP->EL_TRUNC_PGW_CI);
        } else if (outputRecordP->EL_TRUNC_PGW_SAC[0] != '\0') {
          strcpy (outputRecordP->EL_TRUNC_LOCATION, outputRecordP->EL_TRUNC_PGW_SAC);
        }*/
		/*** SEGMATEK 21-Oct-2019 Modify EL_MS_LOCATION***/
		char temp[5];
		char convString[7];
		memset(temp, 0, sizeof(temp));
		memset(convString, 0, sizeof(convString));
		sprintf(temp,"%c%c%c",uli_octets.octet_2[1], uli_octets.octet_2[0],uli_octets.octet_3[1]);
		strcpy(outputRecordP->EL_TRUNC_LOCATION, temp );
		DIAG (DETAILED_INFO, "starting EL_TRUNC_LOCATION preparation %s", outputRecordP->EL_TRUNC_LOCATION);
		strcat(outputRecordP->EL_TRUNC_LOCATION, uli_octets.octet_4 );
		DIAG (DETAILED_INFO, "octet_4 EL_TRUNC_LOCATION preparation %s", outputRecordP->EL_TRUNC_LOCATION);
		if(strncmp(uli_octets.octet_1, "00",2) == 0 || strncmp(uli_octets.octet_1, "01",2) ==0)
		{
			concat_and_conv(convString, uli_octets.octet_5, uli_octets.octet_6);
			DIAG (DETAILED_INFO, "finished converting octets 5-6 %s", convString);
			strcat(outputRecordP->EL_TRUNC_LOCATION,convString);
			DIAG (DETAILED_INFO, "octet_5-6 EL_TRUNC_LOCATION preparation %s", outputRecordP->EL_TRUNC_LOCATION);
			memset(convString, 0, sizeof(convString));
			concat_and_conv(convString, uli_octets.octet_7, uli_octets.octet_8);
			DIAG (DETAILED_INFO, "finished converting octets 7-8 %s", convString);
			strcat(outputRecordP->EL_TRUNC_LOCATION,convString);
			DIAG (DETAILED_INFO, "octet_8-7 EL_TRUNC_LOCATION preparation %s", outputRecordP->EL_TRUNC_LOCATION);
		}
		else if(strncmp(uli_octets.octet_1, "18",2) == 0)
		{
			memset(convString, 0, sizeof(convString));
			concat_and_conv_three(convString, uli_octets.octet_10, uli_octets.octet_11, uli_octets.octet_12);
			DIAG (DETAILED_INFO, "finished converting octets 10-11-12 %s", convString);
			strcat(outputRecordP->EL_TRUNC_LOCATION,convString);
			DIAG (DETAILED_INFO, "octet_10-11-12 EL_TRUNC_LOCATION preparation %s", outputRecordP->EL_TRUNC_LOCATION);
			strcat(outputRecordP->EL_TRUNC_LOCATION, uli_octets.octet_13 );
			DIAG (DETAILED_INFO, "octet_13 EL_TRUNC_LOCATION preparation %s", outputRecordP->EL_TRUNC_LOCATION);
		}
    }

}

void diag_output_record (int level, OutputRecord_t *outputRecordP)
{
    if (level > app_diagnostic_level)
        return; // The current node setting app_diagnostic_level is below the level of this message
    DIAG (DETAILED_INFO, "diag_output_record(): I_APN_NI %s", outputRecordP->I_APN_NI);
    DIAG (DETAILED_INFO, "diag_output_record(): EL_ROAM %s",outputRecordP->EL_ROAM);
    DIAG (DETAILED_INFO, "diag_output_record(): EL_PGW_CI %s",outputRecordP->EL_PGW_CI);
    DIAG (DETAILED_INFO, "diag_output_record(): EL_PGW_LAC %s",outputRecordP->EL_PGW_LAC);
    DIAG (DETAILED_INFO, "diag_output_record(): EL_PGW_SAC %s",outputRecordP->EL_PGW_SAC);
    DIAG (DETAILED_INFO, "diag_output_record(): EL_PGW_RAC %s",outputRecordP->EL_PGW_RAC);
    DIAG (DETAILED_INFO, "diag_output_record(): EL_PGW_ECI %s", outputRecordP->EL_PGW_ECI);
    DIAG (DETAILED_INFO, "diag_output_record(): EL_PGW_TAC %s", outputRecordP->EL_PGW_TAC);
    DIAG (DETAILED_INFO, "diag_output_record(): EL_TRUNC_PGW_ECI %s", outputRecordP->EL_TRUNC_PGW_ECI);
    DIAG (DETAILED_INFO, "diag_output_record(): EL_TRUNC_PGW_CI %s", outputRecordP->EL_TRUNC_PGW_CI);
    DIAG (DETAILED_INFO, "diag_output_record(): EL_TRUNC_PGW_SAC %s", outputRecordP->EL_TRUNC_PGW_SAC);
    DIAG (DETAILED_INFO, "diag_output_record(): EL_TRUNC_LOCATION %s", outputRecordP->EL_TRUNC_LOCATION);    
    DIAG (DETAILED_INFO, "diag_output_record(): EL_SERVED_PDP_ADDRESS_IPV4 %s", outputRecordP->EL_SERVED_PDP_ADDRESS_IPV4);  
}

void create_output_record(Fields_t input_fields, char * outputLink, OutputRecord_t *outputRecordP)
{    
    DIAG (DETAILED_INFO, "create_output_record(): Writing output record for %s", outputLink);
    diag_output_record(DETAILED_INFO, outputRecordP);
    // creating output records
    nb_new_record();    
	if(strcmp(outputLink,"FAA_OUT") == 0)
	{
		audit_in_type("FAA_OUT");
		audit_out_type("FAA_OUT");
		o_add_field("A_NETWORK","MCI");
		o_add_field("TYPE","5");
		o_add_field("A_NUMBER",input_fields[SERVED_MSISDN]);
		o_add_field("B_NUMBER","");
		o_add_field("CALLTIME",outputRecordP->EL_FAA_TIME);
		o_add_field("DURATION", outputRecordP->EL_DURATION);
		o_add_field("A_CELLID", outputRecordP->EL_CELL_ID);
		if(strcmp(outputRecordP->EL_RAT_TYPE,"20") == 0)
		{
			o_add_field("RATTYPE","2");    
		}
		else if((strcmp(outputRecordP->EL_RAT_TYPE,"30") == 0) || strcmp(outputRecordP->EL_RAT_TYPE,"31") == 0)
		{
			o_add_field("RATTYPE","3");    
		}
		else if(strcmp(outputRecordP->EL_RAT_TYPE,"40") == 0)
		{
			o_add_field("RATTYPE","4");    
		}
		else
		{
			o_add_field("RATTYPE","");
		}		
	}
	else
	{
		audit_in_type("pGWRecord");
		audit_out_type("pGWRecord");
		o_add_field("EL_SEQUENCE_NUMBER",outputRecordP->EL_LOCAL_SEQ_NO);
		if(strcmp(EL_5G_FLAG,"1") == 0)
			o_add_field("EL_CALL_RECORD_TYPE","G");
		else
			o_add_field("EL_CALL_RECORD_TYPE","9");
      o_add_field("EL_SUBSCRIBER_IMSI", input_fields[SERVED_IMSI]);	
    //printf("IMSI is %s", i_get("servedIMSI"));
		//printf("IMSI1 is %s",input_fields[SERVED_IMSI]);
		//o_add_field("EL_SUBSCRIBER_IMSI", i_get("servedIMSI"));
		o_add_field("EL_SWITCH_TAG","");
		o_add_field("EL_SUBSCRIBER_MSISDN",outputRecordP->EL_SUBSCRIBER_MSISDN);//change
		o_add_field("EL_IMEI",input_fields[SERVED_IMEI]);
		o_add_field("EL_PACKAGES",outputRecordP->EL_PACKAGES);
		o_add_field("EL_MODE",outputRecordP->EL_MODE);
		o_add_field("EL_DISC_MODE",outputRecordP->EL_DISC_MODE);
		o_add_field("EL_SERVED_PDP_ADDRESS_IPV4",outputRecordP->EL_SERVED_PDP_ADDRESS_IPV4);
		o_add_field("EL_SERVED_PDP_ADDRESS_IPV6",outputRecordP->EL_SERVED_PDP_ADDRESS_IPV6);
		o_add_field("EL_BASIC_SERVICE", "70");	
		if(strcmp(EL_5G_FLAG,"1") == 0)
			o_add_field("EL_RAT_TYPE", "50");
		else
			o_add_field("EL_RAT_TYPE", outputRecordP->EL_RAT_TYPE);
		o_add_field("EL_CALL_DATE", outputRecordP->EL_CALL_DATE);
		o_add_field("EL_CALL_TIME", outputRecordP->EL_CALL_TIME);
		o_add_field("EL_CALL_DURATION", outputRecordP->EL_DURATION);
		o_add_field("EL_MS_LOCATION",outputRecordP->EL_TRUNC_LOCATION);
		o_add_field("EL_CHARGEABLE_UNITS",outputRecordP->EL_CHARGEABLE_UNITS);
		o_add_field("EL_CHARGED_ITEM","X");
		o_add_field("EL_TOTAL_CHARGE","");	
		o_add_field("EL_CHARGE_AMOUNT_1","");
		o_add_field("EL_CHARGE_AMOUNT_2","");
		o_add_field("EL_CHARGE_AMOUNT_3","000000000");
		o_add_field("EL_MSCID",outputRecordP->I_APN_NI);
		o_add_field("EL_PAY_TYPE",outputRecordP->EL_PAY_TYPE);
		o_add_field("EL_ROAMING_FLAG",outputRecordP->EL_ROAM); 
		//o_add_field("EL_MVNE_FLAG",outputRecordP->EL_MVNE_FLAG); 
		o_add_field("EL_MVNE_FLAG",MVNE); 
		o_add_field("EL_UPLINK_VOLUME",outputRecordP->EL_UPLINK_VOLUME); 
		o_add_field("EL_DOWNLINK_VOLUME",outputRecordP->EL_DOWNLINK_VOLUME); 
		o_add_field("EL_PGW_ADDRESS_IPV4",outputRecordP->EL_PGW_ADDRESS_IPV4); 
		o_add_field("EL_PGW_ADDRESS_IPV6",outputRecordP->EL_PGW_ADDRESS_IPV6); 
		o_add_field("EL_SERVING_NODE_ADDRESS_IPV4",outputRecordP->EL_SERVING_NODE_ADDRESS_IPV4); 
		o_add_field("EL_SERVING_NODE_ADDRESS_IPV6",outputRecordP->EL_SERVING_NODE_ADDRESS_IPV6); 
		o_add_field("EL_PGW_PLMN_ID",outputRecordP->EL_PGW_PLMN_ID); 
		o_add_field("EL_SERVING_NODE_PLMN_ID",outputRecordP->EL_SERVING_NODE_PLMN_ID); 
		o_add_field("EL_CHARGING_ID",outputRecordP->EL_CHARGING_ID); 
		o_add_field("EL_CHARGING_SELECTION_MODE",outputRecordP->EL_CHARGING_SELECTION_MODE); 
		o_add_field("EL_APN_SELECTION_MODE",outputRecordP->EL_APN_SELECTION_MODE); 
		o_add_field("EL_DYNAMIC_ADDRESS_FLAG",outputRecordP->EL_DYNAMIC_ADDRESS_FLAG); 
		o_add_field("EL_CHANGE_CONDITION",outputRecordP->EL_CHANGE_CONDITION); 
		o_add_field("EL_QOS",outputRecordP->EL_QOS); 
		o_add_field("EL_CAUSE_FOR_REC_CLOSING",outputRecordP->EL_CAUSE_FOR_REC_CLOSING); 
		o_add_field("EL_DIAGNOSTICS",outputRecordP->EL_DIAGNOSTICS); 
		o_add_field("EL_RECORD_SEQUENCE_NUMBER",outputRecordP->EL_RECORD_SEQUENCE_NUMBER); 
		o_add_field("EL_NODE_ID",outputRecordP->EL_NODE_ID); 
		o_add_field("EL_SERVING_NODE_TYPE",outputRecordP->EL_SERVING_NODE_TYPE);
		o_add_field("EL_PDPPDN_TYPE",outputRecordP->EL_PDPPDN_TYPE); 
		o_add_field("EL_MS_TIME_ZONE",outputRecordP->EL_MS_TIME_ZONE); 
		o_add_field("EL_START_TIMESTAMP",outputRecordP->EL_START_TIMESTAMP);
		o_add_field("EL_STOP_TIMESTAMP",outputRecordP->EL_STOP_TIMESTAMP);
		o_add_field("EL_SERVED_LOCATION",outputRecordP->EL_SERVED_LOCATION);
		o_add_field("EL_SERVICE_IDENTIFIER",outputRecordP->EL_SERVICE_IDENTIFIER);
		
		o_add_field("EL_PARTIAL_FLAG",outputRecordP->EL_PARTIAL_FLAG); 
		o_add_field("EL_PARTIAL_COUNT",outputRecordP->EL_PARTIAL_COUNT);
		o_add_field("EL_SERVICE_CODE",outputRecordP->EL_SERVICE_CODE);
		o_add_field("EL_URL",outputRecordP->EL_URL);
		o_add_field("EL_SECONDARY_RAT",outputRecordP->EL_SECONDARY_RAT);
		o_add_field("EL_5G_UPLINK_VOLUME",outputRecordP->EL_5G_UPLINK_VOLUME);
		o_add_field("EL_5G_DOWNLINK_VOLUME",outputRecordP->EL_5G_DOWNLINK_VOLUME);

	}										
    nb_write_record (outputLink);
}

void convert_faa_time(char * final_value, const char * orig_value)
{
  if (strlen(orig_value) > 0)
  {
    final_value[0] = orig_value[0];
    final_value[1] = orig_value[1];
    final_value[2] = orig_value[2];
    final_value[3] = orig_value[3];
	final_value[4] = '-';
    final_value[5] = orig_value[4];
    final_value[6] = orig_value[5];
	final_value[7] = '-';
    final_value[8] = orig_value[6];
    final_value[9] = orig_value[7];
	final_value[10] = ' ';
    final_value[11] = orig_value[8];
    final_value[12] = orig_value[9];
	final_value[13] = ':';
    final_value[14] = orig_value[10];
    final_value[15] = orig_value[11];
	final_value[16] = ':';
	final_value[17] = orig_value[12];
    final_value[18] = orig_value[13];
    final_value[19] = '\0';
  }
}
