#include "FilterBase.h"

namespace ip {
    static void grayscaleWorker(ImageBuffer& image, int startY, int endY)
    {
        for (int y = startY; y < endY; y++)
        {
            std::uint8_t* row = image.rowPtr(y);

            for (int x = 0; x < image.width(); x++)
            {
                std::uint8_t* pixel =
                    row + x * ImageBuffer::CHANNELS;

                std::uint8_t r = pixel[2];
                std::uint8_t g = pixel[1];
                std::uint8_t b = pixel[0];

                std::uint8_t gray = static_cast<std::uint8_t>(0.299 * r +0.587 * g +0.114 * b);

                pixel[0] = gray;
                pixel[1] = gray;
                pixel[2] = gray;
            }
        }
    }

    void GrayscaleFilter::apply(ImageBuffer& image)
    {
        unsigned int threadCount = std::thread::hardware_concurrency();

        if (threadCount == 0)
        {
            threadCount = 4;
        }
        threadCount = std::min<unsigned int>(threadCount, image.height());

        std::vector<std::thread> workers;

        int blockSize = image.height() / threadCount;

        for (unsigned int i = 0; i < threadCount; ++i)
        {
            int startY = i * blockSize;

            int endY = (i == threadCount - 1) ? image.height() : startY + blockSize;

            workers.emplace_back(grayscaleWorker, std::ref(image), startY, endY);
        }

        for (auto& worker : workers)
        {
            worker.join();
        }
    }

    static void brightnessWorker(ImageBuffer& image,int startY,int endY,int value)
    {
        for (int y = startY; y < endY; y++)
        {
            auto row = image.rowPtr(y);

            for (int x = 0; x < image.width(); x++)
            {
                auto p = row + x * ImageBuffer::CHANNELS;

                for (int i = 0; i < ImageBuffer::CHANNELS; i++)
                {
                    p[i] = static_cast<std::uint8_t>(std::clamp(static_cast<int>(p[i]) + value, 0, 255));
                }
            }
        }
    }

    void BrightnessFilter::apply(ImageBuffer& image)
    {
        unsigned int threadCount = std::thread::hardware_concurrency();

        if (threadCount == 0) {
            threadCount = 4;
        }
        threadCount = std::min<unsigned int>(threadCount, image.height());

        std::vector<std::thread> workers;

        int blockSize = image.height() / threadCount;

        for (unsigned int i = 0; i < threadCount; i++) {
            int startY = i * blockSize;

            int endY = (i == threadCount - 1) ? image.height() : startY + blockSize;

            workers.emplace_back(brightnessWorker, std::ref(image), startY, endY, value);
        }

        for (auto& worker : workers) {
            worker.join();
        }
    }

    static void contrastWorker(ImageBuffer& image,int startY,int endY,double factor)
    {
        auto adjust = [&](int v)
            {
                return std::clamp(static_cast<int>((v - 128) * factor + 128), 0, 255);
            };

        for (int y = startY; y < endY; y++)
        {
            auto row = image.rowPtr(y);

            for (int x = 0; x < image.width(); ++x)
            {
                auto p = row + x * ImageBuffer::CHANNELS;

                p[0] = static_cast<std::uint8_t>(adjust(p[0]));
                p[1] = static_cast<std::uint8_t>(adjust(p[1]));
                p[2] = static_cast<std::uint8_t>(adjust(p[2]));
            }
        }
    }

    void ContrastFilter::apply(ImageBuffer& image)
    {
        unsigned int threadCount = std::thread::hardware_concurrency();

        if (threadCount == 0) {
            threadCount = 4;
        }
        threadCount = std::min<unsigned int>(threadCount, image.height());

        std::vector<std::thread> workers;

        int blockSize = image.height() / threadCount;

        for (unsigned int i = 0; i < threadCount; i++) {
            int startY = i * blockSize;

            int endY = (i == threadCount - 1) ? image.height() : startY + blockSize;

            workers.emplace_back(contrastWorker, std::ref(image), startY, endY, factor);
        }

        for (auto& worker : workers) {
            worker.join();
        }
    }

    static void thresholdWorker(ImageBuffer& image,int startY,int endY,int threshold)
    {
        for (int y = startY; y < endY; y++)
        {
            auto row = image.rowPtr(y);

            for (int x = 0; x < image.width(); x++)
            {
                auto p = row + x * ImageBuffer::CHANNELS;

                int gray =
                    static_cast<int>( 0.299 * p[2] +0.587 * p[1] +0.114 * p[0]);

                if (gray > threshold)
                {
                    p[0] = 255;
                    p[1] = 255;
                    p[2] = 255;
                }
                else
                {
                    p[0] = 0;
                    p[1] = 0;
                    p[2] = 0;
                }
            }
        }
    }

    void ThresholdFilter::apply(ImageBuffer& image)
    {
        unsigned int threadCount = std::thread::hardware_concurrency();

        if (threadCount == 0) {
            threadCount = 4;
        }
        threadCount = std::min<unsigned int>(threadCount, image.height());

        std::vector<std::thread> workers;

        int blockSize = image.height() / threadCount;

        for (unsigned int i = 0; i < threadCount; i++) {
            int startY = i * blockSize;

            int endY = (i == threadCount - 1) ? image.height() : startY + blockSize;

            workers.emplace_back(thresholdWorker, std::ref(image), startY, endY, threshold);
        }

        for (auto& worker : workers) {
            worker.join();
        }
    }

    static void applyKernelWorker(ImageBuffer& image, const ImageBuffer& source, const int kernel[3][3], int divisor, int startY, int endY)
    {
        const int width = image.width();

        for (int y = startY; y < endY; y++)
        {
            for (int x = 1; x < width - 1; x++)
            {
                int sumR = 0;
                int sumG = 0;
                int sumB = 0;

                for (int ky = -1; ky <= 1; ky++)
                {
                    for (int kx = -1; kx <= 1; kx++)
                    {
                        const int weight =
                            kernel[ky + 1][kx + 1];

                        const std::uint8_t* pixel = source.rowPtr(y + ky) + (x + kx) * ImageBuffer::CHANNELS;

                        sumR += pixel[2] * weight;
                        sumG += pixel[1] * weight;
                        sumB += pixel[0] * weight;
                    }
                }

                sumR /= divisor;
                sumG /= divisor;
                sumB /= divisor;

                sumR = std::clamp(sumR, 0, 255);
                sumG = std::clamp(sumG, 0, 255);
                sumB = std::clamp(sumB, 0, 255);

                std::uint8_t* dst = image.rowPtr(y) + x * ImageBuffer::CHANNELS;

                dst[2] = static_cast<std::uint8_t>(sumR);
                dst[1] = static_cast<std::uint8_t>(sumG);
                dst[0] = static_cast<std::uint8_t>(sumB);
            }
        }
    }

    static void applyKernelMT(ImageBuffer& image, const int kernel[3][3], int divisor, unsigned int threadCount)
    {
        threadCount = std::min<unsigned int>(threadCount, image.height());

        ImageBuffer source = image;

        const int height = image.height();

        std::vector<std::thread> workers;


        int blockSize = (height - 2) / threadCount;

        for (unsigned int i = 0; i < threadCount; i++)
        {
            int startY = 1 + i * blockSize;

            int endY = (i == threadCount - 1) ? (height - 1) : startY + blockSize;

            workers.emplace_back(applyKernelWorker, std::ref(image), std::ref(source), kernel, divisor, startY,endY);
        }

        for (auto& t : workers) {
            t.join();
        }

    }

    void BlurFilter::apply(ImageBuffer& image)
    {
        static const int kernel[3][3] =
        {
            {1,1,1},
            {1,1,1},
            {1,1,1}
        };

        applyKernelMT(image, kernel, 9, std::thread::hardware_concurrency());
    }

    void SharpenFilter::apply(ImageBuffer& image)
    {
        static const int kernel[3][3] =
        {
            { 0,-1, 0},
            {-1, 5,-1},
            { 0,-1, 0}
        };

        applyKernelMT(image, kernel, 1, std::thread::hardware_concurrency());
    }

    static void histogramWorker(ImageBuffer& image, int startY, int endY, HistogramFilter::HistogramResult& result)
    {
        for (int y = startY; y < endY; y++)
        {
            std::uint8_t* row = image.rowPtr(y);

            for (int x = 0; x < image.width(); x++)
            {
                std::uint8_t* pixel = row + x * ImageBuffer::CHANNELS;

                int gray = static_cast<int>(0.299 * pixel[2] + 0.587 * pixel[1] + 0.114 * pixel[0]);

                result.histogram[gray]++;

                result.brightnessSum += gray;

                if (gray < result.minBrightness) {
                    result.minBrightness = gray;
                }

                if (gray > result.maxBrightness) {
                    result.maxBrightness = gray;
                }
            }
        }
    }

    void HistogramFilter::apply(ImageBuffer& image)
    {
        unsigned int threadCount = std::thread::hardware_concurrency();

        if (threadCount == 0)
        {
            threadCount = 4;
        }
        threadCount = std::min<unsigned int>(threadCount, image.height());

        std::vector<std::thread> workers;

        std::vector<HistogramResult> results(threadCount);

        int blockSize = image.height() / threadCount;

        for (unsigned int i = 0; i < threadCount; i++)
        {
            int startY = i * blockSize;

            int endY = (i == threadCount - 1) ? image.height() : startY + blockSize;

            workers.emplace_back(histogramWorker, std::ref(image), startY, endY, std::ref(results[i]));
        }

        for (auto& worker : workers)
        {
            worker.join();
        }

        HistogramResult finalResult;

        for (const auto& result : results)
        {
            finalResult.brightnessSum += result.brightnessSum;

            finalResult.minBrightness = std::min(finalResult.minBrightness, result.minBrightness);

            finalResult.maxBrightness = std::max(finalResult.maxBrightness, result.maxBrightness);

            for (int i = 0; i < 256; i++)
            {
                finalResult.histogram[i] += result.histogram[i];
            }
        }

        double averageBrightness = static_cast<double>(finalResult.brightnessSum) / (image.width() * image.height());

        std::cout << "\n===== Histogram Analysis =====" << std::endl;
        std::cout << "Width : " << image.width() << std::endl;
        std::cout << "Height : " << image.height() << std::endl;
        std::cout << "Average Brightness : " << averageBrightness << std::endl;
        std::cout << "Min Brightness : " << finalResult.minBrightness << std::endl;
        std::cout << "Max Brightness : " << finalResult.maxBrightness << std::endl;
        std::cout << "\n===== Histogram =====" << std::endl;

        for (int i = 0; i < 256; i++)
        {
            std::cout << i << " : " << finalResult.histogram[i] << std::endl;
        }
    }


    void CropFilter::apply(ImageBuffer& image)
    {
        ImageBuffer cropped(m_cropWidth, m_cropHeight);
        for (int y = 0; y < m_cropHeight; y++)
        {
            std::memcpy(cropped.rowPtr(y), image.rowPtr(m_startY + y) + m_startX * ImageBuffer::CHANNELS, m_cropWidth * ImageBuffer::CHANNELS);
        }
        image = std::move(cropped);
    }

    static void resizeWorker(const ImageBuffer& srcImage, ImageBuffer& dstImage, int startY, int endY)
    {
        const double scaleX = static_cast<double>(srcImage.width()) / dstImage.width();

        const double scaleY = static_cast<double>(srcImage.height()) / dstImage.height();

        for (int y = startY; y < endY; y++)
        {
            for (int x = 0; x < dstImage.width(); x++)
            {
                int srcX = static_cast<int>(x * scaleX);
                int srcY = static_cast<int>(y * scaleY);

                if (srcX >= srcImage.width()) {
                    srcX = srcImage.width() - 1;
                }

                if (srcY >= srcImage.height()) {
                    srcY = srcImage.height() - 1;
                }

                const std::uint8_t* src = srcImage.rowPtr(srcY) + srcX * ImageBuffer::CHANNELS;

                std::uint8_t* dst = dstImage.rowPtr(y) + x * ImageBuffer::CHANNELS;

                dst[0] = src[0];
                dst[1] = src[1];
                dst[2] = src[2];
            }
        }
    }

    void ResizeFilter::apply(ImageBuffer& image)
    {
        if (m_newWidth <= 0 || m_newHeight <= 0)
        {
            throw ip::FilterError("Invalid resize dimensions");
        }

        ImageBuffer resized(m_newWidth, m_newHeight);

        unsigned int threadCount = std::thread::hardware_concurrency();

        if (threadCount == 0)
        {
            threadCount = 4;
        }
        threadCount = std::min<unsigned int>(threadCount, image.height());

        std::vector<std::thread> workers;

        int blockSize = m_newHeight / threadCount;

        for (unsigned int i = 0; i < threadCount; i++)
        {
            int startY = i * blockSize;

            int endY = (i == threadCount - 1) ? m_newHeight : startY + blockSize;

            workers.emplace_back(resizeWorker, std::cref(image), std::ref(resized), startY, endY);
        }

        for (auto& worker : workers)
        {
            worker.join();
        }

        image = std::move(resized);
    }

    static void verticalFlipWorker(ImageBuffer& image, int startY, int endY)
    {
        const int height = image.height();
        const std::size_t rowSize = image.rowStride();

        std::vector<std::uint8_t> temp(rowSize);

        for (int y = startY; y < endY; y++)
        {
            std::uint8_t* topRow = image.rowPtr(y);

            std::uint8_t* bottomRow = image.rowPtr(height - 1 - y);

            std::memcpy(temp.data(), topRow, rowSize);

            std::memcpy(topRow, bottomRow, rowSize);

            std::memcpy(bottomRow, temp.data(), rowSize);
        }
    }

    void VerticalFlipFilter::apply(ImageBuffer& image)
    {
        unsigned int threadCount = std::thread::hardware_concurrency();

        if (threadCount == 0)
        {
            threadCount = 4;
        }
        threadCount = std::min<unsigned int>(threadCount, image.height());

        const int swapCount = image.height() / 2;

        int blockSize = swapCount / threadCount;

        std::vector<std::thread> workers;

        for (unsigned int i = 0; i < threadCount; i++)
        {
            int startY = i * blockSize;

            int endY = (i == threadCount - 1) ? swapCount : startY + blockSize;

            workers.emplace_back(verticalFlipWorker, std::ref(image), startY, endY);
        }

        for (auto& worker : workers)
        {
            worker.join();
        }
    }

    static void horizontalFlipWorker(ImageBuffer& image, int startY, int endY)
    {
        const int width = image.width();

        for (int y = startY; y < endY; y++)
        {
            std::uint8_t* row = image.rowPtr(y);

            for (int x = 0; x < width / 2; x++)
            {
                std::uint8_t* left = row + x * ImageBuffer::CHANNELS;

                std::uint8_t* right = row + (width - 1 - x) * ImageBuffer::CHANNELS;

                for (int c = 0; c < ImageBuffer::CHANNELS; c++)
                {
                    std::swap(left[c], right[c]);
                }
            }
        }
    }

    void HorizontalFlipFilter::apply(ImageBuffer& image)
    {
        unsigned int threadCount = std::thread::hardware_concurrency();

        if (threadCount == 0) {
            threadCount = 4;
        }
        threadCount = std::min<unsigned int>(threadCount, image.height());

        std::vector<std::thread> workers;

        int blockSize = image.height() / threadCount;

        for (unsigned int i = 0; i < threadCount; i++) {
            int startY = i * blockSize;

            int endY = (i == threadCount - 1) ? image.height() : startY + blockSize;

            workers.emplace_back(horizontalFlipWorker, std::ref(image), startY, endY);
        }

        for (auto& worker : workers) {
            worker.join();
        }
    }
}