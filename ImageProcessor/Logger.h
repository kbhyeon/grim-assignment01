#pragma once
#include <string>
#include <fstream>
#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>
#include <filesystem>


namespace ip
{

    struct FilterLog
    {
        std::string filterName;
        double elapsedMs = 0.0;
        std::string parameter;
        bool success = false;
    };

    class Logger
    {
    public:
        static void write(const FilterLog& log);
        static void writeMessage(const std::string& message);
    };

} // namespace ip