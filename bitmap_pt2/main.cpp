#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

struct Pixel {
    int R;
    int G;
    int B;
    double Y;
};

using Histogram = std::array<unsigned long long, 256>;

struct Statistics {
    double mean;
    double median;
};

struct WhiteBalanceResult {
    std::array<double, 3> means;
    std::array<double, 3> gains;
    std::array<Statistics, 3> correctedChannels;
};

unsigned int read_u16(const std::vector<unsigned char>& data, std::size_t pos) {
    return data[pos] | (static_cast<unsigned int>(data[pos + 1]) << 8);
}

unsigned int read_u32(const std::vector<unsigned char>& data, std::size_t pos) {
    return data[pos] |
           (static_cast<unsigned int>(data[pos + 1]) << 8) |
           (static_cast<unsigned int>(data[pos + 2]) << 16) |
           (static_cast<unsigned int>(data[pos + 3]) << 24);
}

int read_i32(const std::vector<unsigned char>& data, std::size_t pos) {
    return static_cast<int>(read_u32(data, pos));
}

Statistics get_statistics(const Histogram& histogram, std::size_t count) {
    unsigned long long sum = 0;
    for (int value = 0; value < 256; ++value) {
        sum += value * histogram[value];
    }

    auto value_at_rank = [&histogram](std::size_t rank) {
        std::size_t seen = 0;
        for (int value = 0; value < 256; ++value) {
            seen += histogram[value];
            if (seen > rank) return value;
        }
        return 255;
    };

    const int lower = value_at_rank((count - 1) / 2);
    const int upper = value_at_rank(count / 2);
    return {static_cast<double>(sum) / count, (lower + upper) / 2.0};
}

int clamp_to_byte(double value) {
    return static_cast<int>(std::clamp(std::lround(value), 0L, 255L));
}

class Bitmap {
public:
    explicit Bitmap(const std::string& path) {
        std::ifstream file(path, std::ios::binary | std::ios::ate);
        if (!file) throw std::runtime_error("Cannot open file: " + path);

        const auto file_size = file.tellg();
        if (file_size < 54) throw std::runtime_error("BMP file is too small or incomplete.");

        std::vector<unsigned char> data(static_cast<std::size_t>(file_size));
        file.seekg(0);
        file.read(reinterpret_cast<char*>(data.data()), static_cast<std::streamsize>(data.size()));
        if (!file || data[0] != 'B' || data[1] != 'M') {
            throw std::runtime_error("The file is not a valid BMP file.");
        }

        const unsigned int pixel_offset = read_u32(data, 10);
        const int file_width = read_i32(data, 18);
        const int file_height = read_i32(data, 22);
        const unsigned int planes = read_u16(data, 26);
        const unsigned int bits_per_pixel = read_u16(data, 28);
        const unsigned int compression = read_u32(data, 30);

        if (file_width <= 0 || file_height == 0 || planes != 1) {
            throw std::runtime_error("BMP dimensions or color planes are invalid.");
        }
        if ((bits_per_pixel != 24 && bits_per_pixel != 32) || compression != 0) {
            throw std::runtime_error("Use an uncompressed 24-bit or 32-bit BMP file.");
        }

        width = static_cast<std::size_t>(file_width);
        height = static_cast<std::size_t>(file_height < 0 ? -static_cast<long long>(file_height) : file_height);
        top_down = file_height < 0;
        const std::size_t bytes_per_pixel = bits_per_pixel / 8;
        const std::size_t row_size = ((width * bytes_per_pixel + 3) / 4) * 4;

        if (pixel_offset > data.size() || height > (data.size() - pixel_offset) / row_size) {
            throw std::runtime_error("BMP pixel data is incomplete.");
        }

        pixels.reserve(width * height);
        for (std::size_t y = 0; y < height; ++y) {
            const std::size_t stored_y = top_down ? y : height - 1 - y;
            const std::size_t row_start = pixel_offset + stored_y * row_size;
            for (std::size_t x = 0; x < width; ++x) {
                const std::size_t pos = row_start + x * bytes_per_pixel;
                Pixel pixel{data[pos + 2], data[pos + 1], data[pos], 0.0};
                pixel.Y = 0.2126 * pixel.R + 0.7152 * pixel.G + 0.0722 * pixel.B;
                pixels.push_back(pixel);
            }
        }
    }

    Pixel GetPixel(int x, int y) const {
        if (x < 0 || y < 0 || static_cast<std::size_t>(x) >= width || static_cast<std::size_t>(y) >= height) {
            throw std::out_of_range("Pixel coordinates are outside the image.");
        }
        return pixels[static_cast<std::size_t>(y) * width + static_cast<std::size_t>(x)];
    }

    Histogram GetHistogram(char channel) const {
        Histogram histogram{};
        channel = static_cast<char>(std::toupper(static_cast<unsigned char>(channel)));

        for (const Pixel& pixel : pixels) {
            int value;
            if (channel == 'R') value = pixel.R;
            else if (channel == 'G') value = pixel.G;
            else if (channel == 'B') value = pixel.B;
            else if (channel == 'Y') value = static_cast<int>(std::lround(pixel.Y));
            else throw std::invalid_argument("Channel must be R, G, B, or Y.");
            ++histogram[static_cast<std::size_t>(value)];
        }
        return histogram;
    }

    Statistics EstimateExposure() const {
        return get_statistics(GetHistogram('Y'), pixels.size());
    }

    WhiteBalanceResult EstimateWhiteBalance() const {
        WhiteBalanceResult result{};
        for (const Pixel& pixel : pixels) {
            result.means[0] += pixel.R;
            result.means[1] += pixel.G;
            result.means[2] += pixel.B;
        }

        for (double& mean : result.means) mean /= pixels.size();
        const double target = std::max({result.means[0], result.means[1], result.means[2]});
        for (int i = 0; i < 3; ++i) {
            result.gains[i] = result.means[i] == 0 ? 1 : target / result.means[i];
        }

        Histogram red{};
        Histogram green{};
        Histogram blue{};
        for (const Pixel& pixel : pixels) {
            ++red[clamp_to_byte(pixel.R * result.gains[0])];
            ++green[clamp_to_byte(pixel.G * result.gains[1])];
            ++blue[clamp_to_byte(pixel.B * result.gains[2])];
        }
        result.correctedChannels[0] = get_statistics(red, pixels.size());
        result.correctedChannels[1] = get_statistics(green, pixels.size());
        result.correctedChannels[2] = get_statistics(blue, pixels.size());
        return result;
    }

    std::size_t GetWidth() const { return width; }
    std::size_t GetHeight() const { return height; }

    std::vector<Pixel> pixels;

private:
    std::size_t width{};
    std::size_t height{};
    bool top_down{};
};

int main(int argc, char** argv) {
    const std::string path = argc > 1 ? argv[1] : "image.bmp";
    try {
        const Bitmap bitmap(path);
        std::cout << std::fixed << std::setprecision(2);
        std::cout << "Image size: " << bitmap.GetWidth() << " x " << bitmap.GetHeight() << " pixels\n";

        const Statistics exposure = bitmap.EstimateExposure();
        std::cout << "Exposure from Y histogram:\n"
                  << "  Mean: " << exposure.mean << '\n'
                  << "  Median: " << exposure.median << "\n\n";

        std::cout << "Original histograms (mean / median):\n";
        for (char channel : {'Y', 'R', 'G', 'B'}) {
            const Statistics stats = get_statistics(bitmap.GetHistogram(channel), bitmap.pixels.size());
            std::cout << "  " << channel << ": " << stats.mean << " / " << stats.median << '\n';
        }

        const WhiteBalanceResult balance = bitmap.EstimateWhiteBalance();
        std::cout << "\nWhite balance:\n"
                  << "  Original means R/G/B: " << balance.means[0] << " / "
                  << balance.means[1] << " / " << balance.means[2] << '\n'
                  << "  Gains R/G/B: " << balance.gains[0] << " / "
                  << balance.gains[1] << " / " << balance.gains[2] << '\n'
                  << "  Corrected histograms (mean / median):\n";
        for (int i = 0; i < 3; ++i) {
            std::cout << "    " << "RGB"[i] << ": " << balance.correctedChannels[i].mean
                      << " / " << balance.correctedChannels[i].median << '\n';
        }
    } catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << '\n';
        return 1;
    }
    return 0;
}
