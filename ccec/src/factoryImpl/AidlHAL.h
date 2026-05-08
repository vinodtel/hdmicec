#ifndef AIDL_HAL_H
#define AIDL_HAL_H

#include "HDMICecHal.h"

#include <memory>

class AidlHAL : public HDMICecHal {
public:
    AidlHAL();
    ~AidlHAL() override;

    HDMI_CEC_STATUS Open(
        int *handle,
        HdmiCecRxCallback_t rxCallback,
        void *rxCallbackData,
        HdmiCecTxCallback_t txCallback,
        void *txCallbackData) override;
    HDMI_CEC_STATUS Close(int handle) override;
    HDMI_CEC_STATUS Tx(int handle, const unsigned char *buf, int len, int *result) override;
    HDMI_CEC_STATUS TxAsync(int handle, const unsigned char *buf, int len) override;
    HDMI_CEC_STATUS GetLogicalAddress(int handle, int *logicalAddress) override;
    HDMI_CEC_STATUS GetPhysicalAddress(int handle, unsigned int *physicalAddress) override;
    HDMI_CEC_STATUS AddLogicalAddress(int handle, int logicalAddress) override;
    HDMI_CEC_STATUS RemoveLogicalAddress(int handle, int logicalAddress) override;

private:
    class Impl;
    std::unique_ptr<Impl> mImpl;
};

#endif // AIDL_HAL_H
