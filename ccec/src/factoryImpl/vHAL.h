#ifndef V_HAL_H
#define V_HAL_H

#include "HDMICecHal.h"

class vHAL : public HDMICecHal {
public:
    bool HdmiCecOpen() override;
};

#endif // V_HAL_H
