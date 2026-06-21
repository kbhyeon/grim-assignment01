/**
 * @file main.cpp
 * @brief ImageProcessor 진입점 — 지원자가 작성해야 할 파일입니다.
 *
 * BMP 입출력과 커맨드라인 파싱은 제공된 코드가 처리합니다.
 * 본 과제에서 작성해야 할 것은 단 하나입니다:
 *
 *     ▶ 이미지 처리 필터 2개 이상 구현 + main 의 TODO 위치에 연결
 *
 * 또한 일관된 컨벤션과 예외 처리, 메모리 안정성도 함께 평가됩니다.
 */

#include "BmpParser.h"
#include "CommandLineParser.h"
#include "ImageBuffer.h"
#include "Exceptions.h"

#include <iostream>

 // TODO: 본인이 구현한 필터 헤더를 include 하세요.
 // #include "GrayscaleFilter.h"
 // #include "ThresholdFilter.h"
 // ...
#include "FilterBase.h"
#include "Logger.h"

int main(int argc, char* argv[]) {
    try {
        // ── CLI 인자 파싱 (제공된 코드) ─────────────────────────
        const ip::ProgramOptions options = ip::CommandLineParser::parse(argc, argv);
        // ── BMP 로드 (제공된 코드) ──────────────────────────────
        ip::ImageBuffer image = ip::BmpParser::loadFromFile(options.inputPath);
        std::cout << "Loaded: " << image.width() << " x " << image.height() << "\n";

        // ───────────────────────────────────────────────────────
        // TODO: options.filterName 에 따라 적절한 필터를 생성하고
        //       image 에 적용하세요.
        //
        //   예시 코드 (참고용):
        //
        //     if (options.filterName == "grayscale") {
        //         GrayscaleFilter filter;
        //         filter.apply(image);
        //     }
        //     else if (options.filterName == "threshold:128") {
        //         ThresholdFilter filter(128);
        //         filter.apply(image);
        //     }
        //     else {
        //         throw ip::FilterError("Unknown filter: " + options.filterName);
        //     }
        //
        //   ※ 가산점 항목:
        //     - 추상 클래스(FilterBase) 기반 다형성 설계
        //     - 필터 파이프라인 체인 (CLI 옵션 확장 필요)
        //     - 멀티쓰레드 처리
        //     - 로그 파일 출력 (CLI 옵션 확장 필요)
        // ───────────────────────────────────────────────────────
        // ↓ 여기에 필터 적용 코드를 작성하세요.

        std::vector<std::unique_ptr<ip::FilterBase>> pipeline;
        std::stringstream ss(options.filterName);
        std::string token;
        std::string filterName;
        ip::FilterLog log;
        log.parameter = "";

        while (std::getline(ss, token, ','))
        {
            filterName = token;
            std::string valueStr;

            auto pos = token.find(':');
            if (pos != std::string::npos)
            {
                filterName = token.substr(0, pos);
                valueStr = token.substr(pos + 1);
            }

            if (filterName == "grayscale")
            {
                pipeline.push_back(std::make_unique<ip::GrayscaleFilter>());
            }
            else if (filterName == "brightness")
            {
                int value = std::stoi(valueStr);
                log.parameter = valueStr;
                pipeline.push_back(std::make_unique<ip::BrightnessFilter>(value));
            }
            else if (filterName == "contrast")
            {
                double factor = std::stod(valueStr);
                log.parameter = valueStr;
                pipeline.push_back(std::make_unique<ip::ContrastFilter>(factor));
            }
            else if (filterName == "threshold")
            {
                int threshold = std::stoi(valueStr);
                log.parameter = valueStr;
                pipeline.push_back(std::make_unique<ip::ThresholdFilter>(threshold));
            }
            else if (filterName == "blur")
            {
                pipeline.push_back(std::make_unique<ip::BlurFilter>());
            }
            else if (filterName == "sharpen")
            {
                pipeline.push_back(std::make_unique<ip::SharpenFilter>());
            }
            else if (filterName == "vflip")
            {
                pipeline.push_back(std::make_unique<ip::VerticalFlipFilter>());
            }
            else if (filterName == "hflip")
            {
                pipeline.push_back(std::make_unique<ip::HorizontalFlipFilter>());
            }
            else if (filterName == "resize")
            {
                log.parameter = valueStr;
                std::stringstream paramStream(valueStr);
                std::string part;
                std::vector<int> params;

                while (std::getline(paramStream, part, ':')){
                    params.push_back(std::stoi(part));
                }

                if (params.size() != 2){
                    throw ip::ArgumentError(
                        "resize requires width:height");
                }

                pipeline.push_back(
                    std::make_unique<ip::ResizeFilter>(params[0], params[1]));
            }
            else if (filterName == "crop")
            {
                log.parameter = valueStr;
                std::stringstream paramStream(valueStr);
                std::string part;
                std::vector<int> params;

                while (std::getline(paramStream, part, ':')){
                    params.push_back(std::stoi(part));
                }

                if (params.size() != 4){
                    throw ip::ArgumentError("crop requires startX:startY:width:height");
                }

                pipeline.push_back(std::make_unique<ip::CropFilter>(params[0],params[1],params[2],params[3]));
            }
            else if (filterName == "histogram")
            {
                pipeline.push_back(std::make_unique<ip::HistogramFilter>());
            }
            else
            {
                throw ip::FilterError("Unknown filter: " + token);
            }
            
        }
        for (auto& filter : pipeline)
        {
            ip::FilterLog log;
            log.filterName = filter->name(); // 또는 직접 매핑

            auto start = std::chrono::steady_clock::now();

            bool success = true;
            try {
                filter->apply(image);
            }
            catch (...) {
                success = false;
            }

            auto end = std::chrono::steady_clock::now();

            log.elapsedMs =
                std::chrono::duration<double, std::milli>(end - start).count();

            log.success = success;

            ip::Logger::write(log);
        }

        // ── BMP 저장 (제공된 코드) ──────────────────────────────
        ip::BmpParser::saveToFile(options.outputPath, image);
        std::cout << "Saved:  " << options.outputPath << "\n";
        return 0;
    }
    catch (const ip::ArgumentError& e) {
        std::cerr << e.what() << "\n\n";
        ip::CommandLineParser::printUsage(argc > 0 ? argv[0] : "ImageProcessor");
        ip::Logger::writeMessage(std::string("ArgumentError: ") + e.what());
        return 4;
    }
    catch (const ip::BmpParseError& e) {
        std::cerr << e.what() << std::endl;
        ip::Logger::writeMessage(std::string("BmpParseError: ") + e.what());
        return 2;
    }
    catch (const ip::FilterError& e) {
        std::cerr << e.what() << std::endl;
        ip::Logger::writeMessage(std::string("FilterError: ") + e.what());
        return 3;
    }
    catch (const std::exception& e) {
        std::cerr << "Unexpected error: " << e.what() << std::endl;
        ip::Logger::writeMessage(std::string("Unexpected error: ") + e.what());
        return 1;
    }
}
