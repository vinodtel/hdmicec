#include "AidlHAL.h"

#include <vector>

#if __has_include(<binder/IServiceManager.h>) && \
    __has_include(<binder/ProcessState.h>) && \
    __has_include(<utils/String16.h>) && \
    __has_include(<com/rdk/hal/hdmicec/IHdmiCec.h>) && \
    __has_include(<com/rdk/hal/hdmicec/IHdmiCecController.h>) && \
    __has_include(<com/rdk/hal/hdmicec/IHdmiCecEventListener.h>) && \
    __has_include(<com/rdk/hal/hdmicec/BnHdmiCecEventListener.h>) && \
    __has_include(<com/rdk/hal/hdmicec/SendMessageStatus.h>) && \
    __has_include(<com/rdk/hal/hdmicec/State.h>)
#define HDMI_CEC_HAS_AIDL 1
#include <binder/IServiceManager.h>
#include <binder/ProcessState.h>
#include <utils/String16.h>
#include <com/rdk/hal/hdmicec/IHdmiCec.h>
#include <com/rdk/hal/hdmicec/IHdmiCecController.h>
#include <com/rdk/hal/hdmicec/IHdmiCecEventListener.h>
#include <com/rdk/hal/hdmicec/BnHdmiCecEventListener.h>
#include <com/rdk/hal/hdmicec/SendMessageStatus.h>
#include <com/rdk/hal/hdmicec/State.h>
#else
#define HDMI_CEC_HAS_AIDL 0
#endif

#if HDMI_CEC_HAS_AIDL
using android::String16;
using android::defaultServiceManager;
using android::interface_cast;
using android::sp;
using namespace com::rdk::hal::hdmicec;

namespace {

int mapSendStatus(SendMessageStatus status)
{
    if (status == SendMessageStatus::ACK_STATE_0) {
        return HDMI_CEC_IO_SENT_AND_ACKD;
    }
    if (status == SendMessageStatus::ACK_STATE_1) {
        return HDMI_CEC_IO_SENT_BUT_NOT_ACKD;
    }
    return HDMI_CEC_IO_SENT_FAILED;
}

class AidlEventListener : public BnHdmiCecEventListener {
public:
    explicit AidlEventListener(AidlHAL::Impl *impl)
        : mImpl(impl)
    {
    }

    android::binder::Status onMessageReceived(const std::vector<uint8_t> &message) override;
    android::binder::Status onStateChanged(State oldState, State newState) override;
    android::binder::Status onMessageSent(const std::vector<uint8_t> &message, SendMessageStatus status) override;

private:
    AidlHAL::Impl *mImpl;
};

} // namespace
#endif

class AidlHAL::Impl {
public:
    Impl()
        : handle(0)
        , rxCallback(nullptr)
        , rxCallbackData(nullptr)
        , txCallback(nullptr)
        , txCallbackData(nullptr)
    {
    }

    HDMI_CEC_STATUS open(
        int *outHandle,
        HdmiCecRxCallback_t newRxCallback,
        void *newRxCallbackData,
        HdmiCecTxCallback_t newTxCallback,
        void *newTxCallbackData);
    HDMI_CEC_STATUS close();
    HDMI_CEC_STATUS tx(const unsigned char *buf, int len, int *result);
    HDMI_CEC_STATUS txAsync(const unsigned char *buf, int len);
    HDMI_CEC_STATUS getLogicalAddress(int *logicalAddress);
    HDMI_CEC_STATUS getPhysicalAddress(unsigned int *physicalAddress);
    HDMI_CEC_STATUS addLogicalAddress(int logicalAddress);
    HDMI_CEC_STATUS removeLogicalAddress(int logicalAddress);

    int handle;
    HdmiCecRxCallback_t rxCallback;
    void *rxCallbackData;
    HdmiCecTxCallback_t txCallback;
    void *txCallbackData;

#if HDMI_CEC_HAS_AIDL
    sp<IHdmiCec> service;
    sp<IHdmiCecController> controller;
    sp<IHdmiCecEventListener> eventListener;

    HDMI_CEC_STATUS ensureService();
#endif
};

#if HDMI_CEC_HAS_AIDL
android::binder::Status AidlEventListener::onMessageReceived(const std::vector<uint8_t> &message)
{
    if (mImpl != nullptr && mImpl->rxCallback != nullptr && !message.empty()) {
        mImpl->rxCallback(mImpl->handle, mImpl->rxCallbackData, const_cast<unsigned char *>(message.data()), message.size());
    }
    return android::binder::Status::ok();
}

android::binder::Status AidlEventListener::onStateChanged(State oldState, State newState)
{
    (void) oldState;
    (void) newState;
    return android::binder::Status::ok();
}

android::binder::Status AidlEventListener::onMessageSent(const std::vector<uint8_t> &message, SendMessageStatus status)
{
    (void) message;
    if (mImpl != nullptr && mImpl->txCallback != nullptr) {
        mImpl->txCallback(mImpl->handle, mImpl->txCallbackData, mapSendStatus(status));
    }
    return android::binder::Status::ok();
}

HDMI_CEC_STATUS AidlHAL::Impl::ensureService()
{
    if (service != nullptr) {
        return HDMI_CEC_IO_SUCCESS;
    }

    android::ProcessState::self()->startThreadPool();

    sp<android::IServiceManager> serviceManager = defaultServiceManager();
    if (serviceManager == nullptr) {
        return HDMI_CEC_IO_GENERAL_ERROR;
    }

    service = interface_cast<IHdmiCec>(
        serviceManager->getService(String16(IHdmiCec::serviceName().c_str())));
    return service != nullptr ? HDMI_CEC_IO_SUCCESS : HDMI_CEC_IO_GENERAL_ERROR;
}
#endif

HDMI_CEC_STATUS AidlHAL::Impl::open(
    int *outHandle,
    HdmiCecRxCallback_t newRxCallback,
    void *newRxCallbackData,
    HdmiCecTxCallback_t newTxCallback,
    void *newTxCallbackData)
{
    if (outHandle == nullptr) {
        return HDMI_CEC_IO_INVALID_ARGUMENT;
    }

#if HDMI_CEC_HAS_AIDL
    HDMI_CEC_STATUS status = ensureService();
    if (status != HDMI_CEC_IO_SUCCESS) {
        return status;
    }

    rxCallback = newRxCallback;
    rxCallbackData = newRxCallbackData;
    txCallback = newTxCallback;
    txCallbackData = newTxCallbackData;

    eventListener = new AidlEventListener(this);

    sp<IHdmiCecController> newController;
    android::binder::Status binderStatus = service->open(eventListener, &newController);
    if (!binderStatus.isOk() || newController == nullptr) {
        eventListener = nullptr;
        return HDMI_CEC_IO_GENERAL_ERROR;
    }

    controller = newController;
    handle = 1;
    *outHandle = handle;
    return HDMI_CEC_IO_SUCCESS;
#else
    (void) newRxCallback;
    (void) newRxCallbackData;
    (void) newTxCallback;
    (void) newTxCallbackData;
    (void) outHandle;
    return HDMI_CEC_IO_OPERATION_NOT_SUPPORTED;
#endif
}

HDMI_CEC_STATUS AidlHAL::Impl::close()
{
#if HDMI_CEC_HAS_AIDL
    if (service != nullptr && controller != nullptr) {
        bool result = false;
        android::binder::Status binderStatus = service->close(controller, &result);
        controller = nullptr;
        eventListener = nullptr;
        handle = 0;
        return binderStatus.isOk() ? HDMI_CEC_IO_SUCCESS : HDMI_CEC_IO_GENERAL_ERROR;
    }

    handle = 0;
    eventListener = nullptr;
    return HDMI_CEC_IO_SUCCESS;
#else
    return HDMI_CEC_IO_OPERATION_NOT_SUPPORTED;
#endif
}

HDMI_CEC_STATUS AidlHAL::Impl::tx(const unsigned char *buf, int len, int *result)
{
#if HDMI_CEC_HAS_AIDL
    if (controller == nullptr || buf == nullptr || len <= 0 || result == nullptr) {
        return HDMI_CEC_IO_INVALID_ARGUMENT;
    }

    std::vector<uint8_t> message(buf, buf + len);
    SendMessageStatus sendStatus;
    android::binder::Status binderStatus = controller->sendMessage(message, &sendStatus);
    if (!binderStatus.isOk()) {
        return HDMI_CEC_IO_GENERAL_ERROR;
    }

    *result = mapSendStatus(sendStatus);
    return sendStatus == SendMessageStatus::BUSY ? HDMI_CEC_IO_SENT_FAILED : HDMI_CEC_IO_SUCCESS;
#else
    (void) buf;
    (void) len;
    (void) result;
    return HDMI_CEC_IO_OPERATION_NOT_SUPPORTED;
#endif
}

HDMI_CEC_STATUS AidlHAL::Impl::txAsync(const unsigned char *buf, int len)
{
#if HDMI_CEC_HAS_AIDL
    int result = HDMI_CEC_IO_SUCCESS;
    return tx(buf, len, &result);
#else
    (void) buf;
    (void) len;
    return HDMI_CEC_IO_OPERATION_NOT_SUPPORTED;
#endif
}

HDMI_CEC_STATUS AidlHAL::Impl::getLogicalAddress(int *logicalAddress)
{
    if (logicalAddress == nullptr) {
        return HDMI_CEC_IO_INVALID_ARGUMENT;
    }

#if HDMI_CEC_HAS_AIDL
    HDMI_CEC_STATUS status = ensureService();
    if (status != HDMI_CEC_IO_SUCCESS) {
        return status;
    }

    std::vector<int32_t> addresses;
    android::binder::Status binderStatus = service->getLogicalAddresses(&addresses);
    if (!binderStatus.isOk()) {
        return HDMI_CEC_IO_GENERAL_ERROR;
    }

    *logicalAddress = addresses.empty() ? 0 : addresses[0];
    return HDMI_CEC_IO_SUCCESS;
#else
    return HDMI_CEC_IO_OPERATION_NOT_SUPPORTED;
#endif
}

HDMI_CEC_STATUS AidlHAL::Impl::getPhysicalAddress(unsigned int *physicalAddress)
{
    if (physicalAddress == nullptr) {
        return HDMI_CEC_IO_INVALID_ARGUMENT;
    }

    *physicalAddress = 0;
    return HDMI_CEC_IO_OPERATION_NOT_SUPPORTED;
}

HDMI_CEC_STATUS AidlHAL::Impl::addLogicalAddress(int logicalAddress)
{
#if HDMI_CEC_HAS_AIDL
    if (controller == nullptr) {
        return HDMI_CEC_IO_NOT_OPENED;
    }

    std::vector<int32_t> addresses(1, logicalAddress);
    bool result = false;
    android::binder::Status binderStatus = controller->addLogicalAddresses(addresses, &result);
    if (!binderStatus.isOk()) {
        return HDMI_CEC_IO_GENERAL_ERROR;
    }

    return result ? HDMI_CEC_IO_SUCCESS : HDMI_CEC_IO_LOGICALADDRESS_UNAVAILABLE;
#else
    (void) logicalAddress;
    return HDMI_CEC_IO_OPERATION_NOT_SUPPORTED;
#endif
}

HDMI_CEC_STATUS AidlHAL::Impl::removeLogicalAddress(int logicalAddress)
{
#if HDMI_CEC_HAS_AIDL
    if (controller == nullptr) {
        return HDMI_CEC_IO_NOT_OPENED;
    }

    std::vector<int32_t> addresses(1, logicalAddress);
    bool result = false;
    android::binder::Status binderStatus = controller->removeLogicalAddresses(addresses, &result);
    if (!binderStatus.isOk()) {
        return HDMI_CEC_IO_GENERAL_ERROR;
    }

    return result ? HDMI_CEC_IO_SUCCESS : HDMI_CEC_IO_NOT_ADDED;
#else
    (void) logicalAddress;
    return HDMI_CEC_IO_OPERATION_NOT_SUPPORTED;
#endif
}

AidlHAL::AidlHAL()
    : mImpl(new Impl())
{
}

AidlHAL::~AidlHAL() = default;

HDMI_CEC_STATUS AidlHAL::Open(
    int *handle,
    HdmiCecRxCallback_t rxCallback,
    void *rxCallbackData,
    HdmiCecTxCallback_t txCallback,
    void *txCallbackData)
{
    return mImpl->open(handle, rxCallback, rxCallbackData, txCallback, txCallbackData);
}

HDMI_CEC_STATUS AidlHAL::Close(int handle)
{
    (void) handle;
    return mImpl->close();
}

HDMI_CEC_STATUS AidlHAL::Tx(int handle, const unsigned char *buf, int len, int *result)
{
    (void) handle;
    return mImpl->tx(buf, len, result);
}

HDMI_CEC_STATUS AidlHAL::TxAsync(int handle, const unsigned char *buf, int len)
{
    (void) handle;
    return mImpl->txAsync(buf, len);
}

HDMI_CEC_STATUS AidlHAL::GetLogicalAddress(int handle, int *logicalAddress)
{
    (void) handle;
    return mImpl->getLogicalAddress(logicalAddress);
}

HDMI_CEC_STATUS AidlHAL::GetPhysicalAddress(int handle, unsigned int *physicalAddress)
{
    (void) handle;
    return mImpl->getPhysicalAddress(physicalAddress);
}

HDMI_CEC_STATUS AidlHAL::AddLogicalAddress(int handle, int logicalAddress)
{
    (void) handle;
    return mImpl->addLogicalAddress(logicalAddress);
}

HDMI_CEC_STATUS AidlHAL::RemoveLogicalAddress(int handle, int logicalAddress)
{
    (void) handle;
    return mImpl->removeLogicalAddress(logicalAddress);
}
