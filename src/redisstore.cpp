#include "../include/redisstore.h"

#include <fstream>
#include <filesystem>
#include <list>

std::unordered_map<std::string, ValueEntry> RedisStore::data_;
std::unordered_map<std::string, std::deque<std::string>> RedisStore::list_map_;

RedisStore& RedisStore::instance() {
        std::lock_guard<std::mutex> lock(instance_mutex_);
        if (!instance_) {
                instance_ = std::unique_ptr<RedisStore>(new RedisStore());
        }
        return *instance_;
}

void RedisStore::delInstance() {
        std::lock_guard<std::mutex> lock(instance_mutex_);
        if (instance_) {
                instance_->clear();
                instance_.reset();
        }
}

void RedisStore::clear() {
        {
                std::unique_lock<std::shared_mutex> lock(data_mutex_);
                data_.clear();
        }
        {
                std::unique_lock<std::shared_mutex> lock(list_mutex_);
                list_map_.clear();
        }
}

void RedisStore::set(const std::string& key,
        const std::string& value, const std::time_t expiryEpoch) {
        std::unique_lock<std::shared_mutex> lock(data_mutex_);
        data_[key] = {value, expiryEpoch};
}

static std::time_t now_epoch() {
        auto now = std::chrono::system_clock::now();
        return std::chrono::system_clock::to_time_t(now);
}

bool RedisStore::get(const std::string& key, std::string& value) const {
        bool remove_key = false;
        {
                std::shared_lock<std::shared_mutex> lock(data_mutex_);
                auto it = data_.find(key);
                if (it!=data_.end()) {
                        if (it->second.expiry_epoch > now_epoch()) {
                                value = it->second.value;
                                return true;
                        }
                        else {
                                remove_key = true;
                        }
                }
        }
        if (remove_key) {
                std::unique_lock<std::shared_mutex> lock(data_mutex_);
                data_.erase(key);
        }
        return false;
}

bool RedisStore::exists(const std::string &key) const {
        static std::string temp;
        bool in_data = get(key, temp);

        std::shared_lock<std::shared_mutex> lock(list_mutex_);
        auto it = list_map_.find(key);
        bool in_list = (it != list_map_.end());

        return in_data || in_list;
}

int RedisStore::erase(const std::string& key) {
        std::unique_lock<std::shared_mutex> lock_data(data_mutex_);
        int removed = data_.erase(key);
        if (removed) return removed;

        std::unique_lock<std::shared_mutex> lock_list(list_mutex_);

        return list_map_.erase(key);
}

int RedisStore::incr(const std::string& key, bool reverse) {
        std::unique_lock<std::shared_mutex> lock_data(data_mutex_);
        auto it = data_.find(key);
        if (it != data_.end() && it->second.expiry_epoch > now_epoch()) {
                int64_t int_val = 0;
                try {
                        int_val = std::stoll(it->second.value);
                } catch (...) {
                        throw;
                }

                int delta = reverse ? -1 : 1;
                int_val += delta;

                it->second.value = std::to_string(int_val);
                return static_cast<int>(int_val);
        }
        else {
                int val = reverse ? -1 : 1;
                data_[key] = {std::to_string(val), LLONG_MAX};
                return val;
        }
        return -1;
}

int RedisStore::lpush(const std::string& key,
        const std::vector<std::string>& vals, bool reverse) {
        std::unique_lock<std::shared_mutex> lock(list_mutex_);

        auto& list = list_map_[key];
        for (const auto& val : vals) {
                if (reverse) {
                        list.push_back(val);
                }
                else {
                        list.push_front(val);
                }
        }
        return static_cast<int>(list.size());
}

std::vector<std::string> RedisStore::lrange(const std::string& key, int start, int end) {
        std::shared_lock<std::shared_mutex> lock(list_mutex_);
        auto it = list_map_.find(key);
        if (it == list_map_.end()) return {};

        const auto& list = it->second;
        int size = static_cast<int>(list.size());

        if (start < 0) {
                start += size;
        }
        if (end < 0) {
                end += size;
        }

        if (start < 0) {
                start = 0;
        }

        if (end >= size) {
                end = size - 1;
        }
        if (start > end) {
                return {};
        }

        return {list.begin() + start, list.begin() + end + 1};
}

void to_json(nlohmann::json& j, const ValueEntry& v) {
        j = nlohmann::json{{"value", v.value}, {"expiry_epoch", v.expiry_epoch}};
}

void from_json(const nlohmann::json& j, ValueEntry& v) {
        j.at("value").get_to(v.value);
        j.at("expiry_epoch").get_to(v.expiry_epoch);
}

bool RedisStore::dump() {
        try {
                nlohmann::json json;
                {
                        std::shared_lock<std::shared_mutex> lock_data(data_mutex_);
                        std::shared_lock<std::shared_mutex> lock_list(list_mutex_);
                        json["data"] = data_;
                        json["list_data"] = list_map_;
                }
                auto state = std::filesystem::current_path()/STATEFILE;
                std::ofstream outputFile(state);
                outputFile << json.dump(4);
        }
        catch (...) {
                return false;
        }
        return true;
}

bool RedisStore::restore() {
        try {
                std::unique_lock<std::shared_mutex> lock_data(data_mutex_);
                std::shared_lock<std::shared_mutex> lock_list(list_mutex_);

                auto state = std::filesystem::current_path()/STATEFILE;
                std::ifstream inputtFile(state);
                nlohmann::json json = nlohmann::json::parse(inputtFile);

                if (json.contains("data")) {
                        data_ = json["data"].get<DataMap>();
                }
                else {
                        throw RedisServerError("could not find data map");
                }

                if (json.contains("list_data")) {
                        list_map_ = json["list_data"].get<ListMap>();
                }
                else {
                        throw RedisServerError("could not find list map");
                }
        }
        catch (...) {
                return false;
        }
        return true;
}

void RedisStore::requestShutdown() {
        shutdown_requested.store(true);
}

bool RedisStore::shutdownRequested() const {
        return shutdown_requested.load();
}

