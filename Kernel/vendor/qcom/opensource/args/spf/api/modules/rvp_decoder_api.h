#ifndef _RVP_DECODER_API_H_
#define _RVP_DECODER_API_H_
/*==============================================================================
 @file  rvp_decoder_api.c
 @brief RVP Decoder Module
==============================================================================*/
// clang-format off
// clang-format on

/*==============================================================================
   Include Files
==============================================================================*/

#include "media_fmt_api.h"
#include "common_enc_dec_api.h"

/** @h2xml_title1           {RVP Decoder Module API}
    @h2xml_title_agile_rev  {RVP Decoder Module API}
    @h2xml_title_date       {March, 2023} */

/*==============================================================================
   Constants
==============================================================================*/

/* Input port ID of RVP module */
#define RVP_DEC_DATA_INPUT_PORT 0x2

/* Output port ID of RVP module */
#define RVP_DEC_DATA_OUTPUT_PORT 0x1

/* Max number of input ports of RVP module */
#define RVP_DEC_DATA_MAX_INPUT_PORTS 0x1

/* Max number of output ports of RVP module */
#define RVP_DEC_DATA_MAX_OUTPUT_PORTS 0x1

/* Stack size of RVP module */
#define RVP_DEC_STACK_SIZE 4096

/*==============================================================================
		   Parameters
==============================================================================*/
/* Structure definition for Parameter */
#define PARAM_ID_RVP_DEC_CONFIG  0xF700103B
/* Structure payload for: PARAM_ID_RVP_DEC_CONFIG*/
/** @h2xmlp_parameter	{"PARAM_ID_RVP_DEC_CONFIG", PARAM_ID_RVP_DEC_CONFIG}
    @h2xmlp_description {- Configures the RVP Decoder.\n 
                         -}
    @h2xmlp_toolPolicy  {Calibration}*/
#include "spf_begin_pack.h"
		struct param_id_rvp_dec_config
		{
			  int32_t mode; 	 
			  /**< @h2xmle_description {Specifies the OEM RVP mode \n}
				   @h2xmle_rangeList   {"disable"=0;
                                       "default mode"=1;
                                       "...tbd"=2; 
                                       "...tbd"=3}
				   @h2xmle_default	   {1} 
				   @h2xmle_policy      {Basic}*/
		}
#include "spf_end_pack.h"
		;
		typedef struct param_id_rvp_dec_config param_id_rvp_dec_config_t;
		

/*==============================================================================
   Module
==============================================================================*/
/**
 * Module ID for RVP decoder.
 * Encodes to data of format-id = MEDIA_FMT_ID_RVP
 */
#define MODULE_ID_RVP_DEC 0xF7001039

/**
    @h2xmlm_module              {"MODULE_ID_RVP_DEC", MODULE_ID_RVP_DEC}
    @h2xmlm_displayName         {"RVP Decoder"}
    @h2xmlm_description         {This module is used as the rvp decoder.\n
                                 - This module has only one input and one output port.\n
                                 - Decodes data to format-id = MEDIA_FMT_ID_PCM\n
                                 - Supports following params:\n
                                 -- PARAM_ID_PCM_OUTPUT_FORMAT_CFG\n
                                 -- param_id_rvp_dec_config_t \n
                                 - Supported Input Media Format:\n
                                 -- Data Format input: CAPI_DEINTERLEAVED_RAW_COMPRESSED\n
                                 -- Data Format input(alt): CAPI_RAW_COMPRESSED\n
                                 - Supported output Media Format\n
                                 -- Data Format output: MEDIA_FMT_ID_PCM\n
                                 -- Sample rates : 16KHz(default mode)\n
                                 -- Number of channels : 1\n
                                 -- Bit Width : 16(default_mode)\n
                                 }
    @h2xmlm_dataMaxInputPorts   {RVP_DEC_DATA_MAX_INPUT_PORTS}
    @h2xmlm_dataMaxOutputPorts  {RVP_DEC_DATA_MAX_OUTPUT_PORTS}
    @h2xmlm_dataInputPorts      {IN=RVP_DEC_DATA_INPUT_PORT}
    @h2xmlm_dataOutputPorts     {OUT=RVP_DEC_DATA_OUTPUT_PORT}
    @h2xmlm_supportedContTypes {APM_CONTAINER_TYPE_GC}
    @h2xmlm_stackSize           {RVP_DEC_STACK_SIZE}
    @h2xmlm_toolPolicy          {Calibration}
    @{                          <-- Start of the Module -->
    @h2xml_Select               {"param_id_pcm_output_format_cfg_t"}
    @h2xmlm_InsertParameter
    @h2xml_Select               {param_id_pcm_output_format_cfg_t::fmt_id}
    @h2xmle_rangeList           {"Media format ID of RVP dec"=MEDIA_FMT_ID_PCM}
    @h2xmle_default             {0}
    @h2xml_Select               {"payload_pcm_output_format_cfg_t"}
    @h2xmlm_InsertStructure
    @h2xml_Select               {"param_id_rvp_dec_config_t"}
    @h2xmlm_InsertParameter
    @}                          <-- End of the Module -->
*/

#endif //_RVP_DECODER_API_H_
