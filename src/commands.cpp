#include "../include/commands.h"

#include "config.h"
#include"../include/redisstore.h"


std::unordered_map<std::string, redis_func_type> cmd_map = {
    {"ping", redis_ping},
    {"echo", redis_echo},
    {"set", redis_set},
    {"get", redis_get},
    {"exists", redis_exists},
    {"del", redis_del},
    {"incr", redis_incr},
    {"decr", redis_decr},
    {"lpush", redis_lpush},
    {"rpush", redis_rpush},
    {"lrange", redis_lrange},
    {"save", redis_save},
    {"config", redis_config},
    {"quit", redis_quit}
};

redis_func_type get_redis_func(const std::string& cmd_name) {
    auto it = cmd_map.find(cmd_name);
    if (it != cmd_map.end()) {
        return it->second;
    }
    throw std::invalid_argument(cmd_name + " not found!");
}

cmd_ret_type redis_ping(const std::vector<std::string>& req) {
    if(req.empty() || req[0] != "ping"){
        throw RedisServerError("Bad Input");
    }

    if(req.size() > 2){
        return std::make_unique<redis::Error>("wrong number of arguments");
    }

    if(req.size() == 2){
        return std::make_unique<redis::SimpleString>("PONG");
    }

    return std::make_unique<redis::BulkString>(req[1]);
}

cmd_ret_type redis_echo(const std::vector<std::string>& req) {
    if(req.empty() || req[0] != "echo"){
        throw RedisServerError("Bad Input");
    }

    if(req.size() != 2){
        return std::make_unique<redis::Error>("wrong number of arguments");
    }

   return std::make_unique<redis::SimpleString>(req[1]);
}

cmd_ret_type redis_set(const std::vector<std::string>& req) {
    if (req.empty() || req[0] != "set") {
        throw RedisServerError("Bad Input");
    }

    if (req.size() < 3) {
        return std::make_unique<redis::Error>("wrong number of arguments");
    }

    std::time_t expiry_epoch = LONG_MAX;
    int i = 3;

    while (i < req.size()) {
        std::string opt = to_lower(req[i++]);
        if (i >= req.size()) {
            return std::make_unique<redis::Error>("wrong number of arguments");
        }

        try{
            if (opt == "ex") {
                expiry_epoch = std::time(nullptr) + std::stol(req[i]);
            }
            else if (opt == "px") {
                expiry_epoch = std::time(nullptr) + std::stoi(req[i])/1000;
            }
            else if (opt == "exat") {
                expiry_epoch = std::stoi(req[i]);
            }
            else {
                return std::make_unique<redis::Error>("error in the syntax");
            }
        }
        catch (...) {
            return std::make_unique<redis::Error>("error, value is not an integer or out of range");
        }
        i++;
    }

    RedisStore::instance().set(req[1], req[2], expiry_epoch);
    return std::make_unique<redis::SimpleString>("OK");
}

cmd_ret_type redis_get(const std::vector<std::string>& req) {
    if (req.empty() || req[0] != "get") {
        throw RedisServerError("Bad Input");
    }

    if (req.size() != 2) {
        return std::make_unique<redis::Error>("wrong number of arguments");
    }

    std::string output;
    if (!RedisStore::instance().get(req[1], output)) {
        return std::make_unique<redis::NullString>();
    }
    return std::make_unique<redis::SimpleString>(output);
}

cmd_ret_type redis_exists(const std::vector<std::string>& req) {
    if (req.empty() || req[0] != "exists") {
        throw RedisServerError("Bad Input");
    }

    if (req.size() < 2) {
        return std::make_unique<redis::Error>("wrong number of arguments");
    }

    int count = 0;
    for (size_t i = 1; i<req.size(); i++) {
        if (RedisStore::instance().exists(req[i])) {
            count ++;
        }
    }
    return std::make_unique<redis::Integer>(count);
}

cmd_ret_type redis_del(const std::vector<std::string>& req) {
    if (req.empty() || req[0] != "del") {
        throw RedisServerError("Bad Input");
    }

    if (req.size() < 2) {
        return std::make_unique<redis::Error>("wrong number of arguments");
    }

    int count = 0;
    for (size_t i = 1; i<req.size(); i++) {
        count += RedisStore::instance().erase(req[i]);
    }

    return std::make_unique<redis::Integer>(count);
}

cmd_ret_type redis_incr(const std::vector<std::string>& req) {
    if (req.empty() || req[0] != "incr") {
        throw RedisServerError("Bad Input");
    }

    if (req.size() != 2) {
        return std::make_unique<redis::Error>("wrong number of arguments");
    }

    try {
        int64_t val = RedisStore::instance().incr(req[1], false);
        return std::make_unique<redis::Integer>(val);
    }
    catch (...) {
        return std::make_unique<redis::Error>("error, value is not an integer or out of range");
    }
}

cmd_ret_type redis_decr(const std::vector<std::string>& req) {
    if (req.empty() || req[0] != "decr") {
        throw RedisServerError("Bad Input");
    }

    if (req.size() != 2) {
        return std::make_unique<redis::Error>("wrong number of arguments");
    }

    try {
        int64_t val = RedisStore::instance().incr(req[1],true);
        return std::make_unique<redis::Integer>(val);
    }
    catch (...) {
        return std::make_unique<redis::Error>("error, value is not an integer or out of range");
    }
}

cmd_ret_type redis_lpush(const std::vector<std::string>& req) {
    if (req.empty() || req[0] != "lpush") {
        throw RedisServerError("Bad Input");
    }

    if (req.size() < 3) {
        return std::make_unique<redis::Error>("wrong number of arguments");
    }

    std::vector<std::string> vals(req.begin() + 2, req.end());
    int res = RedisStore::instance().lpush(req[1], vals, false);
    return std::make_unique<redis::Integer>(res);
}

cmd_ret_type redis_rpush(const std::vector<std::string>& req) {
    if (req.empty() || req[0] != "rpush") {
        throw RedisServerError("Bad Input");
    }

    if (req.size() < 3) {
        return std::make_unique<redis::Error>("wrong number of arguments");
    }

    std::vector<std::string> vals(req.begin() + 2, req.end());
    int res = RedisStore::instance().lpush(req[1], vals, true);
    return std::make_unique<redis::Integer>(res);
}

cmd_ret_type redis_lrange(const std::vector<std::string>& req) {
    if (req.empty() || req[0] != "lrange") {
        throw RedisServerError("Bad Input");
    }

    if (req.size() != 4) {
        return std::make_unique<redis::Error>("wrong number of arguments");
    }

    int64_t start, end;
    try {
        start = std::stoll(req[2]);
        end   = std::stoll(req[3]);
    }
    catch (...) {
        return std::make_unique<redis::Error>("error, value is not a number");
    }

    auto res = RedisStore::instance().lrange(req[1], start, end);
    auto arr = std::make_unique<redis::Array>();

    for (const auto& str: res) {
        arr->add_element(std::make_unique<redis::BulkString>(str));
    }
    return arr;
}

cmd_ret_type redis_save(const std::vector<std::string>& req) {
    if (req.empty() || req[0] != "save") {
        throw RedisServerError("Bad Input");
    }

    if (req.size() > 1) {
        return std::make_unique<redis::Error>("wrong number of arguments");
    }

    if (RedisStore::instance().dump()) {
        return std::make_unique<redis::SimpleString>("OK");
    }

    return std::make_unique<redis::Error>("Could not save");
}

cmd_ret_type redis_config_get(const std::vector<std::string>& req) {

    auto arr = std::make_unique<redis::Array>();
    arr->add_element(std::make_unique<redis::BulkString>("900"));
    arr->add_element(std::make_unique<redis::BulkString>("1"));
    return arr;

}

cmd_ret_type redis_config(const std::vector<std::string>& req) {
    if (req.empty() || req[0] != "config") {
        throw RedisServerError("Bad Input");
    }

    return redis_config_get(req);
}

cmd_ret_type redis_quit(const std::vector<std::string>& req) {
    if (req.empty() || req[0] != "quit") {
        throw RedisServerError("Bad Input");
    }

    if (req.size() > 1) {
        return std::make_unique<redis::Error>("wrong number of arguments");
    }

    if (!RedisStore::instance().dump()) {
        return std::make_unique<redis::Error>("ERR Failed to save state");
    }

    RedisStore::instance().requestShutdown();

    return std::make_unique<redis::SimpleString>("OK: shutting down");
}
