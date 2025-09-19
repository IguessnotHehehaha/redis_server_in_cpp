#include "../include/RESPParser.h"

#include <stdexcept>
#include <charconv>
#include <cctype>

std::string RESPParser::read_from_fd(std::size_t n_bytes) {
    std::string buffer(n_bytes, '\0');

    int bytes_read = ::recv(read_fd_, buffer.data(), static_cast<int> (n_bytes), 0);
    if (bytes_read <= 0) {
        throw SystemCallFailure("recv failed!");
    }

    buffer.resize(bytes_read);
    return buffer;
}

bool RESPParser::cache_has_valid_item(std::string *item) {
    auto pos = read_cache_.find("\r\n");
    if (pos == std::string::npos) {
        return false;
    }

    item->append(read_cache_, 0, pos + 2);
    read_cache_.erase(0, pos + 2);

    return true;
}

void RESPParser::update_cache() {
    read_cache_ += read_from_fd(READ_CACHE_MAX);
}

std::string RESPParser::read_next_item() {
    std::string item;

    while (!cache_has_valid_item(&item)) {
        if (item.size() > ITEM_LEN_MAX) {
            throw IncorrectProtocol("Item length is too big");
        }
        update_cache();
    }

    return item;
}

bool RESPParser::validate_array_size(const std::string& size_item) const {

    if (size_item.size() < 4) {
        return false;
    }

    if (size_item.front() != '*') {
        return false;
    }

    if (!validate_crlf(size_item)) {
        return false;
    }

    for (std::size_t i = 1; i + 2 < size_item.size(); ++i) {
        if (!std::isdigit(static_cast<unsigned char>(size_item[i]))) {
            return false;
        }
    }

    return true;
}

bool RESPParser::validate_bstr_size(const std::string& size_item) const {

    if (size_item.size() < 4) {
        return false;
    }

    if (size_item.front() != '$') {
        return false;
    }

    if (!validate_crlf(size_item)) {
        return false;
    }

    for (std::size_t i = 1; i + 2 < size_item.size(); ++i) {
        if (!std::isdigit(static_cast<unsigned char>(size_item[i]))) {
            return false;
        }
    }

    return true;
}

bool RESPParser::validate_crlf(const std::string& bstr) const {
    return bstr.size() >= 2 && bstr[bstr.size() - 2] == '\r' && bstr[bstr.size() - 1] == '\n';
}


std::vector<std::string> RESPParser::read_new_request() {

    std::string arr_size_item = read_next_item();
    if (!validate_array_size(arr_size_item)) {
        throw IncorrectProtocol("Bad array size");
    }

    int array_size{};
    std::string num_str = arr_size_item.substr(1, arr_size_item.size() - 3);
    auto [ptr, ec] = std::from_chars(num_str.data(),
        num_str.data() + num_str.size(), array_size);
    if (ec != std::errc{}) {
        throw IncorrectProtocol("Invalid array size");
    }

    std::vector<std::string> req;
    req.reserve(array_size);

    for (int i = 0; i < array_size; ++i) {
        std::string bstr_size_item = read_next_item();
        if (!validate_bstr_size(bstr_size_item)) {
            throw IncorrectProtocol("Bad array size");
        }

        int bstr_size{};
        std::string bnum_str = bstr_size_item.substr(1, bstr_size_item.size() - 3);
        auto [bptr, bec] = std::from_chars(bnum_str.data(),
            bnum_str.data() + bnum_str.size(), bstr_size);
        if (bec != std::errc{}) {
            throw IncorrectProtocol("Invalid bulk string size");
        }

        if (bstr_size == -1) {
            req.emplace_back(NULL_BULK_STRING);
            continue;
        }

        if (bstr_size < -1) {
            throw IncorrectProtocol("Bulk string size < -1");
        }

        std::string bstr_item = read_next_item();
        if (!validate_crlf(bstr_item)) {
            throw IncorrectProtocol("Bulk string not terminated by CRLF");
        }

        std::string bstr = bstr_item.substr(0, bstr_item.size() - 2);
        if (static_cast<int>(bstr.size()) != bstr_size) {
            throw IncorrectProtocol("Bulk string size mismatch");
        }

        req.push_back(std::move(bstr));
    }
    return  req;
}

