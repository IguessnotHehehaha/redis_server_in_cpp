#pragma once
#include "../include/common.h"

inline constexpr const char* NULL_BULK_STRING = "NULL";
inline constexpr  std::size_t READ_CACHE_MAX = 8192;
inline constexpr std::size_t ITEM_LEN_MAX = 512 * 1024 * 1024;

class RESPParser {
public:

    explicit RESPParser(int fd): read_fd_(fd){}

    RESPParser(const RESPParser&) = delete;
    RESPParser& operator=(const RESPParser&) = delete;

    RESPParser(RESPParser&&) noexcept = default;
    RESPParser& operator=(RESPParser&&) noexcept = default;

    ~RESPParser() = default;

    [[nodiscard]] std::vector<std::string> read_new_request();

private:
    int read_fd_{-1};
    std::string read_cache_;

    [[nodiscard]] bool validate_array_size(const std::string& size_item) const;
    [[nodiscard]] bool validate_bstr_size(const std::string& size_item) const;
    [[nodiscard]] bool validate_crlf(const std::string& bstr) const;

    bool cache_has_valid_item(std :: string* item);
    void update_cache();

    [[nodiscard]] std::string read_from_fd(std::size_t n_bytes);

    [[nodiscard]] std::string read_next_item();
};
