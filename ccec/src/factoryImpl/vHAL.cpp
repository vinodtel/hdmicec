#include "vHAL.h"

#include "../../../hdmi_cec_driver.h"

HDMI_CEC_STATUS vHAL::Open(
    int *handle,
    HdmiCecRxCallback_t rxCallback,
    void *rxCallbackData,
    HdmiCecTxCallback_t txCallback,
    void *txCallbackData)
{
    HDMI_CEC_STATUS status = HdmiCecOpen(handle);
    if (status != HDMI_CEC_IO_SUCCESS) {
        return status;
    }

    HdmiCecSetRxCallback(*handle, rxCallback, rxCallbackData);
    HdmiCecSetTxCallback(*handle, txCallback, txCallbackData);
    return HDMI_CEC_IO_SUCCESS;
}

HDMI_CEC_STATUS vHAL::Close(int handle)
{
    return HdmiCecClose(handle);
}

HDMI_CEC_STATUS vHAL::Tx(int handle, const unsigned char *buf, int len, int *result)
{
    return HdmiCecTx(handle, buf, len, result);
}

HDMI_CEC_STATUS vHAL::TxAsync(int handle, const unsigned char *buf, int len)
{
    return HdmiCecTxAsync(handle, buf, len);
}

HDMI_CEC_STATUS vHAL::GetLogicalAddress(int handle, int *logicalAddress)
{
    return HdmiCecGetLogicalAddress(handle, logicalAddress);
}

HDMI_CEC_STATUS vHAL::GetPhysicalAddress(int handle, unsigned int *physicalAddress)
{
    return HdmiCecGetPhysicalAddress(handle, physicalAddress);
}

HDMI_CEC_STATUS vHAL::AddLogicalAddress(int handle, int logicalAddress)
{
    return HdmiCecAddLogicalAddress(handle, logicalAddress);
}

HDMI_CEC_STATUS vHAL::RemoveLogicalAddress(int handle, int logicalAddress)
{
    return HdmiCecRemoveLogicalAddress(handle, logicalAddress);
}
