#include <thread>
// #include <winsock.h>

#include "../include/common.h"
#include "../include/RESPParser.h"
#include "../include/commands.h"
#include "../include/redisstore.h"
#include "../include/config.h"

// #define CONFIG_FILE "../util/config.json"

class RObject;
std::atomic<bool> shutdown_requested{false};

void periodic_snapshot() {

    while (true) {
        redis_save({"save"});
        std::this_thread::sleep_for(std::chrono::minutes(redis::GlobalConfig.snapshot_period));
    }

}

void process_request(const std::vector<std::string> & req, int client_fd) {
    if (req.empty()) return;

    if (req[0] == "COMMAND") {
        constexpr const char* response = "*1\r\n$4\r\nPING\r\n";
        write_exact(client_fd, response, std::strlen(response));
    }
    else {
        redis_func_type redis_func = get_redis_func(req[0]);
        auto output = redis_func(req);
        if (!output) {
                throw RedisServerError("Redis cmd failed to return a valid Robject");
        }
        const std::string response = output->serialize();
        write_exact(client_fd, response.c_str(), response.size());
    }
}

void handle_client(int client_fd) {
    RESPParser parser(client_fd);

    try {
        while (!shutdown_requested.load()) {
            auto req = parser.read_new_request();
            if (req.empty()) {
                throw RedisServerError("Read empty request");
            }

            req[0] = to_lower(req[0]);
            process_request(req, client_fd);

            if (shutdown_requested.load()) {
                break;
            }
        }
    }
    catch (const std::exception& e) {
        std::cerr << "Client error: " << e.what() << std::endl;
    }

    if (close(client_fd) == -1) {
        perror("close");
    }
}

int setup_server() {
    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if(server_fd == -1){
        die("socket");
    }

    int reuse = 1;
    if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char *>(&reuse), sizeof(reuse)) == -1) {
        die("setsockopt");
    }

    sockaddr_in server_addr{};
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(redis::GlobalConfig.port);
    server_addr.sin_addr.s_addr = INADDR_ANY;

    if (bind(server_fd, reinterpret_cast<sockaddr*>(&server_addr), sizeof(server_addr)) == -1) {
        die("bind");
    }
    if (listen(server_fd, SOMAXCONN) == -1) {
        die("listen");
    }

    std::cout << "Server listening on port" << redis::GlobalConfig.port << std::endl;

    return server_fd;
}

void handle_clients(int server_fd) {
    std::vector<std::thread> clients_threads;

    while (!shutdown_requested.load()) {
        sockaddr_in client_addr{};
        socklen_t client_addr_len = sizeof(client_addr);

        int client_fd = accept(server_fd, reinterpret_cast<sockaddr*>(&client_addr), &client_addr_len);
        if(client_fd < 0){

            if (shutdown_requested.load()) {
                break;
            }

            perror("accept");
            continue;
        }

        clients_threads.emplace_back(handle_client, client_fd);


    }

    for (auto& thread : clients_threads) {
        if (thread.joinable()) {
            thread.join();
        }
    }
}

int main() {

    if (!redis::read_config()) {
        std::cerr << "Config Error" << std::endl;
        return EXIT_FAILURE;
    }

    if (!RedisStore::instance().restore()) {
        std::cout<<"State restoration failed"<<std::endl;
    }
    else {
        std::cout<<"previous stata resotred"<<std::endl;
    }


    std::thread snapshot_thread(periodic_snapshot);

    int server_fd = setup_server();
    handle_clients(server_fd);


    if (close(server_fd) == -1) {
        perror("close");
    }

    snapshot_thread.join();
    RedisStore::delInstance();
    return EXIT_SUCCESS;
}