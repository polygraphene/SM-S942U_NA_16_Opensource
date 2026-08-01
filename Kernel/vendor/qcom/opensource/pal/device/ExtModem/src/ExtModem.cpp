/*
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 */

#define LOG_TAG "PAL: ExtModem"
#include "ExtModem.h"
#include "ResourceManager.h"
#include "Device.h"
#include "kvh2xml.h"
#include "Stream.h"
#include "Session.h"

extern "C" void CreateExtModemDevice(struct pal_device *device,
                                    const std::shared_ptr<ResourceManager> rm,
                                    std::shared_ptr<Device> *dev) {
    *dev = ExtModem::getInstance(device, rm);

}

std::shared_ptr<Device> ExtModem::objRx = nullptr;
std::shared_ptr<Device> ExtModem::objTx = nullptr;

std::shared_ptr<Device> ExtModem::getInstance(struct pal_device *device,
                                              std::shared_ptr<ResourceManager> Rm)
{
    if (device->id == PAL_DEVICE_OUT_EXT_MODEM) {
        if (!objRx) {
            std::lock_guard<std::mutex> lock(Device::mInstMutex);
            if (!objRx) {
                PAL_INFO(LOG_TAG, "creating instance for %d", device->id);
                std::shared_ptr<Device> sp(new ExtModem(device, Rm));
                objRx = sp;
            }
        }
        return objRx;
    } else {
        if (!objTx) {
            std::lock_guard<std::mutex> lock(Device::mInstMutex);
            if (!objTx) {
                PAL_INFO(LOG_TAG, "creating instance for %d", device->id);
                std::shared_ptr<Device> sp(new ExtModem(device, Rm));
                objTx = sp;
            }
        }
        return objTx;
    }
}


ExtModem::ExtModem(struct pal_device *device, std::shared_ptr<ResourceManager> Rm) :
Device(device, Rm)
{

}

ExtModem::~ExtModem()
{

}

