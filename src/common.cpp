#include "../include/common.h"

void die(const char *message) {
    perror(message);
    exit(EXIT_FAILURE);
}

std::string to_lower(const std::string& str) {

    std::string result = str;

    std::transform(result.begin(), result.end(), result.begin(),
        [](unsigned char c) {return std::tolower(c); });

    return result;

}

int recv_exact(int fd, char *buffer, size_t length) {
    while (length > 0) {

        ssize_t bytesRead = recv(fd, buffer, length, 0);

        if (bytesRead <= 0) {
            perror("recv");
            return -1;
        }

        assert((size_t)bytesRead <= length);

        length -= (size_t)bytesRead;
        buffer += (size_t)bytesRead;
    }
    return 0;
}

int write_exact(int fd, const char *buffer, size_t length) {
    while (length > 0) {

        ssize_t bytesWritten = write(fd, buffer, length);

        if (bytesWritten <= 0) {
            perror("send");
            return -1;
        }

        assert((size_t)bytesWritten <= length);

        length -= (size_t)bytesWritten;
        buffer += (size_t)bytesWritten;

    }

    return 0;
}

