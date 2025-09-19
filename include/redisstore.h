#include "../include/common.h"

#include <shared_mutex>
#include <deque>
#include <nlohmann/json.hpp>

#define STATEFILE "util/state.json"

struct ValueEntry {
    std::string value;
    std::time_t expiry_epoch;
};

class RedisStore {
public:
    using DataMap = std::unordered_map<std::string, ValueEntry>;
    using ListMap = std::unordered_map<std::string, std::deque<std::string>>;

    static RedisStore& instance();

    ~RedisStore() = default;

    static void delInstance();

    void set(const std::string& key, const std::string& value,
        const std::time_t expiry_epoch = LONG_MAX);

    bool get(const std::string& ket, std::string& value) const;

    bool exists(const std::string& key) const;

    int erase(const std::string& key);

    int incr(const std::string& key, bool reverse = false);

    int lpush(const std::string& key,
        const std::vector<std::string> & val, bool reverse = true);

    std::vector<std::string> lrange(const std::string& key, int start, int end);

    bool dump();

    bool restore();

    void clear();

    void requestShutdown();
    bool shutdownRequested() const;

    RedisStore(const RedisStore &) = delete;
    RedisStore& operator = (const RedisStore&) = delete;

private:
    RedisStore() = default;

    inline static std::unique_ptr<RedisStore> instance_{};
    inline static std::mutex instance_mutex_;

    static DataMap data_;
    static ListMap list_map_;

    mutable std::shared_mutex data_mutex_;
    mutable std::shared_mutex list_mutex_;

};