# HDMICecHalFactory Documentation

## Overview
`HDMICecHalFactory` is a static factory class that selects and constructs the HDMI CEC HAL backend at runtime.

It returns an `IHDMICecHal` implementation based on whether the HDMI CEC AIDL service is available through Android Binder:
- If available: returns `HDMICecAidlHAL`
- If unavailable: returns `HDMICecRdkVHAL` (legacy backend)

This keeps backend selection centralized and transparent to callers.

## Purpose
The class exists to:
- Decouple caller logic from backend-specific construction details
- Support dual-stack operation (AIDL and legacy) without caller changes
- Gracefully fall back to legacy operation when Binder or AIDL service is not present
- Cache the discovered backend type to avoid repeated service discovery overhead

## Location
- Header: `ccec/src/factoryImpl/HDMICecHalFactory.h`
- Implementation: `ccec/src/factoryImpl/HDMICecHalFactory.cpp`

## Public API
### `static std::unique_ptr<IHDMICecHal> Create()`
Creates and returns a concrete `IHDMICecHal` backend:
- Calls internal `isAidlServiceAvailable()`
- Returns `HDMICecAidlHAL` when AIDL service exists
- Otherwise returns `HDMICecRdkVHAL`

## Internal Behavior
### Backend type state
`HDMICecHalFactory` maintains static cached state:
- `UNKNOWN` (not yet resolved)
- `AIDL`
- `LEGACY`

The first resolution determines the backend and caches it in `mBackendType`.
Subsequent checks return quickly from cache.

### AIDL service availability check
`isAidlServiceAvailable()` follows this flow:
1. Return cached result when `mBackendType` is already `AIDL` or `LEGACY`
2. Check Binder availability using `isServiceManagerAvailable()`
3. Get default `IServiceManager`
4. Enumerate Binder services with `listServices()`
5. Compare each service name with `IHdmiCec::serviceName()`
6. If matched, cache `AIDL`; otherwise cache `LEGACY`

The factory excludes the ServiceManager entry (`"manager"`) from discovered service counting.

## Class Diagram
```mermaid
classDiagram
    class IHDMICecHal {
        <<interface>>
        +open(int* handle) int
        +close(int handle) int
        +setRxCallback(int, HdmiCecRxCallback_t, void*) int
        +setTxCallback(int, HdmiCecTxCallback_t, void*) int
        +tx(int, const unsigned char*, int, int*) int
        +txAsync(int, const unsigned char*, int) int
        +addLogicalAddress(int, int) int
        +removeLogicalAddress(int, int) int
        +getLogicalAddress(int, int*) int
        +getPhysicalAddress(int, unsigned int*) int
        +skipFrameOfUnsupportedLength(size_t) bool
        +emulateAckForPollFrames(const unsigned char*, int) bool
    }

    class HDMICecHalFactory {
        -BackendType mBackendType
        -isAidlServiceAvailable() bool
        +Create() std::unique_ptr~IHDMICecHal~
    }

    class HDMICecAidlHAL
    class HDMICecRdkVHAL

    HDMICecAidlHAL ..|> IHDMICecHal
    HDMICecRdkVHAL ..|> IHDMICecHal
    HDMICecHalFactory ..> IHDMICecHal : creates
    HDMICecHalFactory ..> HDMICecAidlHAL : selects when AIDL available
    HDMICecHalFactory ..> HDMICecRdkVHAL : fallback to legacy
```

## Architecture Diagram
```mermaid
flowchart TD
    A[Caller / HDMI CEC module] --> B[HDMICecHalFactory::Create]
    B --> C{isAidlServiceAvailable}

    C -->|Cache says AIDL| D[Instantiate HDMICecAidlHAL]
    C -->|Cache says LEGACY| E[Instantiate HDMICecRdkVHAL]

    C -->|UNKNOWN| F[isServiceManagerAvailable]
    F -->|No| E
    F -->|Yes| G[defaultServiceManager]
    G -->|null| E
    G --> H[listServices]
    H --> I{IHdmiCec::serviceName found}
    I -->|Yes| D
    I -->|No| E

    D --> J[Binder AIDL service path]
    E --> K[Legacy C HAL path]
```

## Design Notes
- Factory method is static, so no object construction is required for selection.
- Return type `std::unique_ptr<IHDMICecHal>` ensures ownership clarity and polymorphic usage.
- Availability logic prefers resilience: any discovery failure defaults to legacy backend.
- Logging in the implementation provides runtime observability for backend resolution decisions.

## Expected Runtime Outcomes
- Devices with Binder + registered HDMI CEC AIDL service use AIDL backend.
- Devices without Binder support or without HDMI CEC AIDL registration use legacy backend.
- After first decision, backend checks become O(1) via cached enum state.
