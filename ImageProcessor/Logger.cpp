#include "Logger.h"

#include <chrono>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>

namespace fs = std::filesystem;

namespace ip
{

    void Logger::write(const FilterLog& log)
    {
        // log 叼泛配府 积己
        fs::create_directories("log");

        auto now = std::chrono::system_clock::now();
        std::time_t currentTime = std::chrono::system_clock::to_time_t(now);

        std::tm localTime{};

#ifdef _WIN32
        localtime_s(&localTime, &currentTime);
#else
        localtime_r(&currentTime, &localTime);
#endif

        // yyyy-mm-dd.log
        std::ostringstream fileName;
        fileName << "log/" << std::put_time(&localTime, "%Y-%m-%d") << ".log";

        std::ofstream logFile(fileName.str(), std::ios::app);

        if (!logFile)
        {
            return;
        }

        logFile << "[" << std::put_time(&localTime, "%Y-%m-%d %H:%M:%S") << "] "
            << "Filter=" << log.filterName << " Time=" << std::fixed << std::setprecision(3) << log.elapsedMs << "ms"
            << " Param={" << log.parameter << "}"
            << " Result=" << (log.success ? "SUCCESS" : "FAIL") << '\n';
    }

    void Logger::writeMessage(const std::string& message)
    {
        // log 叼泛配府 积己
        fs::create_directories("log");

        auto now = std::chrono::system_clock::now();
        std::time_t currentTime =
            std::chrono::system_clock::to_time_t(now);

        std::tm localTime{};

#ifdef _WIN32
        localtime_s(&localTime, &currentTime);
#else
        localtime_r(&currentTime, &localTime);
#endif

        // yyyy-mm-dd.log
        std::ostringstream fileName;
        fileName << "log/"<< std::put_time(&localTime, "%Y-%m-%d")<< ".log";

        std::ofstream logFile(fileName.str(), std::ios::app);

        if (!logFile){
            return;
        }

        logFile << "["<< std::put_time(&localTime,"%Y-%m-%d %H:%M:%S")<< "] " << message<< '\n';
    }

} // namespace ip