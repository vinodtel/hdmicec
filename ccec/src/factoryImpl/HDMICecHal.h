#ifndef HDMI_CEC_HAL_H
#define HDMI_CEC_HAL_H

#include "../../../hdmi_cec_driver.h"

class HDMICecHal {
public:
    virtual ~HDMICecHal() = default;
    virtual HDMI_CEC_STATUS Open(
        int *handle,
        HdmiCecRxCallback_t rxCallback,
        void *rxCallbackData,
        HdmiCecTxCallback_t txCallback,
        void *txCallbackData) = 0;
    virtual HDMI_CEC_STATUS Close(int handle) = 0;
    virtual HDMI_CEC_STATUS Tx(int handle, const unsigned char *buf, int len, int *result) = 0;
    virtual HDMI_CEC_STATUS TxAsync(int handle, const unsigned char *buf, int len) = 0;
    virtual HDMI_CEC_STATUS GetLogicalAddress(int handle, int *logicalAddress) = 0;
    virtual HDMI_CEC_STATUS GetPhysicalAddress(int handle, unsigned int *physicalAddress) = 0;
    virtual HDMI_CEC_STATUS AddLogicalAddress(int handle, int logicalAddress) = 0;
    virtual HDMI_CEC_STATUS RemoveLogicalAddress(int handle, int logicalAddress) = 0;
};

#endif // HDMI_CEC_HAL_H
