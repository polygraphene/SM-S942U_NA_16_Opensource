////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//Copyright (c) 2024 Qualcomm Innovation Center, Inc. All rights reserved.
//SPDX-License-Identifier: BSD-3-Clause-Clear
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#ifndef __FDAPI_H__
#define __FDAPI_H__

#include <string>
#include <dirent.h>
#include <vector>
#include "qfdserviceinterface.h"
#ifdef __cplusplus
extern "C" {
#endif // __cplusplus

typedef int (*CallbackFunction)();

QFDSInterface           m_qfdsInterface;
QFDSHandle              m_pQFDSHandle;
QFDSQueryData           m_qfdsQueryData;
QFDSInitializeData      m_qfdsInitializeData;
uint32_t m_FDFrameWidth;
uint32_t m_FDFrameHeight;
uint32_t m_FDFrameStride;
uint32_t m_FDFrameScanline;
uint8_t m_bufferIndex;
uint64_t m_requestID = 1;


#ifdef __cplusplus
}
#endif // __cplusplus
#endif // #ifndef __FDAPI_H__