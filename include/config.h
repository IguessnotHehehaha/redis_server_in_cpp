#pragma once

#include "../include/common.h"

#define CONFIG_FILE "util/config.json"

namespace redis {
    struct config {
        int port;
        std::string stateFile;
        int snapshot_period;
    };
    extern config GlobalConfig;
    bool read_config();
}