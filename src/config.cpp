#include <filesystem>
#include <fstream>
#include <nlohmann/json.hpp>
#include "../include/config.h"

namespace fs = std::filesystem;

redis::config redis::GlobalConfig;

bool redis::read_config() {
     fs::path cfg_path = fs::absolute("util/config.json");

     std::cout<<"looking for config at: "<<cfg_path.string()<<std::endl;

     std::ifstream config_file(cfg_path);

     if (!config_file.is_open()) {
          std::cerr<<"failed to open config file"<<std::endl;
          return false;
     }

     try {
          nlohmann::json json = nlohmann::json::parse(config_file);

          if (!json.contains("snapshot_period")) {
               std::cerr<<"config snapshot period not found"<<std::endl;
               return false;
          }

          redis::GlobalConfig.snapshot_period = json["snapshot_period"];

          if (!json.contains("port")) {
               std::cerr<<"port not found"<<std::endl;
               return false;
          }
           redis::GlobalConfig.port = json["port"];

          return true;
     }
     catch (const nlohmann::json::parse_error& e) {
          std::cerr<<"json parse error: " <<e.what()<<std::endl;
          return false;
     }
     catch (const std::exception& e) {
          std::cerr<<"Unexpected error occurred "<<e.what()<<std::endl;
          return false;
     }
}
