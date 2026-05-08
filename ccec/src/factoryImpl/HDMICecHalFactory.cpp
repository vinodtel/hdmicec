#include "HDMICecHalFactory.h"

#include "AidlHAL.h"
#include "vHAL.h"

#include <cstdlib>
#include <string>

namespace {

bool parseBoolFlag(const char *value)
{
    if (value == nullptr) {
        return false;
    }

    const std::string flag(value);
    return flag == "1" || flag == "true" || flag == "TRUE" || flag == "yes" || flag == "YES";
}

} // namespace

std::unique_ptr<HDMICecHal> HDMICecHalFactory::Create()
{
    return Create(parseBoolFlag(std::getenv("aidl_hal_available")));
}

std::unique_ptr<HDMICecHal> HDMICecHalFactory::Create(bool aidl_hal_available) {
    if (aidl_hal_available) {
        return std::unique_ptr<HDMICecHal>(new AidlHAL());
    }

    return std::unique_ptr<HDMICecHal>(new vHAL());
}
