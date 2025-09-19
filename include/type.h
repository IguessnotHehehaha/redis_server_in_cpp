#include "../include/common.h"

namespace redis {

    class RObject {

    public:
        virtual ~RObject() {};
        virtual std::string prefix() = 0;
        virtual std::string serialize() = 0;
        static std::string CRLF;
    };

    class SimpleString : public RObject {

    private:
        std::string str;

    public:
        explicit SimpleString(const std::string& input) {
            str = input;
        }
        std::string prefix() override {
            return "+";
        }
        std::string serialize() override {
            return prefix() + str + CRLF;
        }
    };

    class Error : public RObject {

    private:
        std::string str;

    public:
        explicit Error(const std::string& input) {
            str = input;
        }
        std::string prefix() override {
            return "-";
        }
        std::string serialize() override {
            return prefix() + str + CRLF;
        }
    };

    class Integer : public RObject {

    private:
        int val;

    public:
        explicit Integer(int input) {
            val = input;
        }

        std::string prefix() override{
            return ":";
        }

        std::string serialize() override{
            return prefix() + std::to_string(val) + CRLF;
        }
    };

    class BulkString : public RObject {
    private:
        std::string str;

    public:
        explicit BulkString(const std::string& input) {
            str = input;
        }

        std::string prefix() override{
            return "$";
        }

        std::string serialize() override{
            return prefix() + std::to_string(str.size())
            + CRLF + str + CRLF;
        }
    };

    class NullString : public RObject {

    private:
        std::string str;

    public:
        NullString() {
            str = "-1";
        }
        std::string prefix() override {
            return "$";
        }
        std::string serialize() override {
            return prefix() + str + CRLF;
        }
    };

    class Array : public RObject {

    private:
        std::vector<std::unique_ptr<RObject>> array;

    public:
        Array(){}
        std::string prefix() override {
            return "*";
        }
        std::string serialize() override {
            std::string res = prefix() +
                std::to_string(array.size()) + CRLF;
            for (const auto& it: array) {
                res += it->serialize();
            }
            return res;
        }

        void add_element(std::unique_ptr<RObject> element) {
            array.emplace_back(std::move(element));
        }

        Array(const Array&) = delete;
        Array& operator=(const Array&) = delete;
    };
}