#pragma once
#include "ConnectionState.hpp"
#include <string>

namespace comm {

class IConnectionObserver {
public:
    virtual ~IConnectionObserver() = default;
    virtual void onStateChanged(ConnectionState newState)  = 0;
    virtual void onError(const std::string& description)  = 0;
};

} // namespace comm
