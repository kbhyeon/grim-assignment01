#pragma once

#include <iostream>
#include <array>
#include <algorithm>
#include <memory>
#include <vector>
#include <sstream>
#include <thread>
#include <vector>
#include "ImageBuffer.h"
#include "Exceptions.h"

namespace ip {


    class FilterBase {
    public:
        virtual void apply(ImageBuffer& image) = 0;  // 순수 가상 함수

        virtual ~FilterBase() = default;
        virtual std::string name() const = 0;
    };

    class GrayscaleFilter : public FilterBase {
    public:
        void apply(ImageBuffer& image) override;
        std::string name() const override {
            return "grayscale";
        }
    };

    class BrightnessFilter : public FilterBase {
        int value;

    public:
        BrightnessFilter(int v) : value(v) {}

        void apply(ImageBuffer& image) override;
        std::string name() const override {
            return "brightness";
        }
    };

    class ContrastFilter : public FilterBase {
        double factor;

    public:
        ContrastFilter(double c) : factor(c) {}

        void apply(ImageBuffer& image) override;
        std::string name() const override {
            return "contrast";
        }
    };

    class ThresholdFilter : public FilterBase {
        int threshold;

    public:
        ThresholdFilter(int t) : threshold(t) {}

        void apply(ImageBuffer& image) override;
        std::string name() const override {
            return "threshold";
        }
    };

    class BlurFilter : public FilterBase {
    public:
        void apply(ImageBuffer& image) override;
        std::string name() const override {
            return "blur";
        }
    };

    class SharpenFilter : public FilterBase {
    public:
        void apply(ImageBuffer& image) override;
        std::string name() const override {
            return "sharpen";
        }
    };

    class HistogramFilter : public FilterBase {
    public:
        struct HistogramResult {
            std::array<int, 256> histogram{};
            long long brightnessSum = 0;
            int minBrightness = 255;
            int maxBrightness = 0;
        };
        void apply(ImageBuffer& image) override;
        std::string name() const override {
            return "histogram";
        }
    };

    class CropFilter : public FilterBase
    {
    private:
        int m_startX;
        int m_startY;
        int m_cropWidth;
        int m_cropHeight;
    public:
        CropFilter(int startX,int startY,int cropWidth,int cropHeight)
            :m_startX(startX), m_startY(startY), m_cropWidth(cropWidth),m_cropHeight(cropHeight) {}

        void apply(ImageBuffer& image) override;
        std::string name() const override {
            return "crop";
        }

    };

    class ResizeFilter : public FilterBase {
    private:
        int m_newWidth;
        int m_newHeight;
    public:
        ResizeFilter(int newWidth,int newHeight) :m_newWidth(newWidth),m_newHeight(newHeight) {}

        void apply(ImageBuffer& image) override;
        std::string name() const override {
            return "resize";
        }
    };

    class VerticalFlipFilter : public FilterBase {
    public:
        void apply(ImageBuffer& image) override;
        std::string name() const override {
            return "vflip";
        }
    };

    class HorizontalFlipFilter : public FilterBase {
    public:
        void apply(ImageBuffer& image) override;
        std::string name() const override {
            return "hflip";
        }
    };
}