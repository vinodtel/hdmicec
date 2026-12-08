/*
 * If not stated otherwise in this file or this component's LICENSE file the
 * following copyright and licenses apply:
 *
 * Copyright 2026 RDK Management
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 * http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include "HalFactoryUtility.h"

#include <string>
#include <unordered_map>

#include <binder/IServiceManager.h>
#include <com/rdk/hal/hdmicec/IHdmiCec.h>

#include "ServiceManagerCheck.h"
#include "HDMICecAidlHAL.h"
#include "HDMICecRdkVHAL.h"
#include "ccec/Util.hpp"

using namespace com::rdk::hal::hdmicec;

std::unordered_map<std::string, HalFactoryUtility::BackendType> HalFactoryUtility::mBackendType;
bool HalFactoryUtility::mServiceManagerAvailable = false;

bool HalFactoryUtility::isAidlServiceAvailable(const android::String16 &expectedServiceName)
{
    const std::string serviceName = android::String8(expectedServiceName).string();
    auto backendTypeIt = mBackendType.find(serviceName);
    if (backendTypeIt != mBackendType.end()) {
        return backendTypeIt->second == BackendType::AIDL;
    }

    if (!mServiceManagerAvailable) {
        mServiceManagerAvailable = isServiceManagerAvailable();
    }

    if (mServiceManagerAvailable) {
        backendTypeIt = mBackendType.emplace(serviceName, BackendType::UNKNOWN).first;
        const android::sp<android::IServiceManager> serviceManager = android::defaultServiceManager();
        const bool available = serviceManager != nullptr && serviceManager->checkService(expectedServiceName) != nullptr;
        backendTypeIt->second = available ? BackendType::AIDL : BackendType::LEGACY;
        return available;
    }
    return false;
}

std::unique_ptr<IHDMICecHal> HalFactoryUtility::Create()
{
    CCEC_LOG(LOG_INFO, "HalFactoryUtility::Create invoked\r\n");

    try {
        if (HalFactoryUtility::isAidlServiceAvailable(android::String16(IHdmiCec::serviceName().c_str()))) {
            CCEC_LOG(LOG_INFO, "HalFactoryUtility: Aidl Service is available — using HDMICecAidlHAL\r\n");
            return std::make_unique<HDMICecAidlHAL>();
        }
    } catch (...) {
        CCEC_LOG(LOG_ERROR, "HalFactoryUtility: Exception thrown while creating AIDL HAL,\r\n");
    }

    CCEC_LOG(LOG_INFO, "HalFactoryUtility: Aidl Service is not available — using legacy HDMICecRdkVHAL\r\n");
    return std::make_unique<HDMICecRdkVHAL>();
}

