#pragma once

#include "ResourceManager.h"

class DeadlockDetector {
public:
    static DeadlockResult detect(const ResourceManager& manager);
};
