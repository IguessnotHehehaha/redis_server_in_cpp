#pragma once

#include <cstdio>
#include <cstdlib>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <iostream>
#include <cstring>
#include <sstream>
#include <cassert>
#include <unistd.h>
#include <vector>
#include <boost/asio.hpp>
#include <chrono>
#include <string>
#include <atomic>

extern std::atomic<bool> shutdown_requested;

void die(const char* message);

int recv_exact(int fd, const char* buffer, size_t length);

int write_exact(int fd, const char* buffer, size_t length);

std::string to_lower(const std::string& str);

class IncorrectProtocol: public std::runtime_error {
public:
    explicit IncorrectProtocol(const char* message): std::runtime_error(message) {}
};

class SystemCallFailure : public std::runtime_error {
public:
    explicit SystemCallFailure(const char* message): std::runtime_error(message) {}
};

class RedisServerError: public std::runtime_error {
public:
    explicit RedisServerError(const char* message): std::runtime_error(message) {}
};