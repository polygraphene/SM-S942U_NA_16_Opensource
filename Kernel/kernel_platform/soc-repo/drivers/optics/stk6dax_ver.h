/**
 * @file stk6dax_ver.h
 *
 * Copyright (c) 2020, Sensortek.
 * All rights reserved.
 *
 ******************************************************************************/

/*==============================================================================

	Change Log:

	EDIT HISTORY FOR FILE

	Nov 20 2024 STK - 1.0.0
      - First Draft Version
      - Basic Function
      - Flicker 1Hz (1024 data bytes)
      - Add all channel max gain define
	  - Add Dummy UV Process
  ============================================================================*/

#ifndef _STK6DAX_VER_H
#define _STK6DAX_VER_H

// 32-bit version number represented as major[31:16].minor[15:8].rev[7:0]
#define STK6DAX_MAJOR        1
#define STK6DAX_MINOR        0
#define STK6DAX_REV          0
#define VERSION_STK6DAX  ((STK6DAX_MAJOR<<16) | (STK6DAX_MINOR<<8) | STK6DAX_REV)
#define DRIVER_VERSION  "1.0.0"

#endif //_STK6DAX_VER_H