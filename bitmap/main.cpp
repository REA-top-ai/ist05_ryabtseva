#include <cstdint>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

std::uint16_t read_u16(const std::vector<std::uint8_t>& data, std::size_t offset) {
    if (offset + 2 > data.size()) {
        throw std::runtime_error("BMP header is truncated.");
    }
    return static_cast<std::uint16_t>(data[offset]) |
           (static_cast<std::uint16_t>(data[offset + 1]) << 8);
}

std::uint32_t read_u32(const std::vector<std::uint8_t>& data, std::size_t offset) {
    if (offset + 4 > data.size()) {
        throw std::runtime_error("BMP header is truncated.");
    }
    return static_cast<std::uint32_t>(data[offset]) |
           (static_cast<std::uint32_t>(data[offset + 1]) << 8) |
           (static_cast<std::uint32_t>(data[offset + 2]) << 16) |
           (static_cast<std::uint32_t>(data[offset + 3]) << 24);
}

std::int32_t read_i32(const std::vector<std::uint8_t>& data, std::size_t offset) {
    return static_cast<std::int32_t>(read_u32(data, offset));
}

struct Pixel {
    int red;
    int green;
    int blue;
};

class Bitmap {
public:
    explicit Bitmap(const std::string& path) {
        std::ifstream file(path, std::ios::binary | std::ios::ate);
        if (!file) {
            throw std::runtime_error("Cannot open file: " + path);
        }

        const auto end = file.tellg();
        if (end < 0) {
            throw std::runtime_error("Cannot determine file size.");
        }
        const auto length = static_cast<std::uint64_t>(end);
        if (length > std::numeric_limits<std::size_t>::max()) {
            throw std::runtime_error("File is too large for this system.");
        }
        data_.resize(static_cast<std::size_t>(length));
        file.seekg(0);
        if (!data_.empty() && !file.read(reinterpret_cast<char*>(data_.data()), static_cast<std::streamsize>(data_.size()))) {
            throw std::runtime_error("Could not read the whole file.");
        }

        if (data_.size() < 54 || data_[0] != 'B' || data_[1] != 'M') {
            throw std::runtime_error("The file is not a valid BMP file.");
        }

        file_size_ = read_u32(data_, 2);
        pixel_offset_ = read_u32(data_, 10);
        dib_size_ = read_u32(data_, 14);
        if (dib_size_ < 40 || 14ULL + dib_size_ > data_.size()) {
            throw std::runtime_error("Unsupported or incomplete BMP DIB header.");
        }

        width_ = read_i32(data_, 18);
        height_ = read_i32(data_, 22);
        planes_ = read_u16(data_, 26);
        bits_per_pixel_ = read_u16(data_, 28);
        compression_ = read_u32(data_, 30);
        image_size_ = read_u32(data_, 34);
        x_pixels_per_meter_ = read_i32(data_, 38);
        y_pixels_per_meter_ = read_i32(data_, 42);
        colors_used_ = read_u32(data_, 46);
        important_colors_ = read_u32(data_, 50);

        if (width_ <= 0 || height_ == 0 || height_ == std::numeric_limits<std::int32_t>::min()) {
            throw std::runtime_error("BMP dimensions are invalid.");
        }
        if (planes_ != 1 || (bits_per_pixel_ != 24 && bits_per_pixel_ != 32) || compression_ != 0) {
            throw std::runtime_error("Only uncompressed 24-bit and 32-bit BMP files are supported.");
        }
        if (pixel_offset_ > data_.size()) {
            throw std::runtime_error("Pixel data offset is outside the file.");
        }

        width_abs_ = static_cast<std::uint64_t>(width_);
        height_abs_ = static_cast<std::uint64_t>(height_ < 0 ? -static_cast<std::int64_t>(height_) : height_);
        const std::uint64_t bytes_per_pixel = bits_per_pixel_ / 8;
        if (width_abs_ > (std::numeric_limits<std::uint64_t>::max() - 3) / bytes_per_pixel) {
            throw std::runtime_error("BMP row size is too large.");
        }
        row_stride_ = ((width_abs_ * bytes_per_pixel + 3) / 4) * 4;
        if (height_abs_ > (std::numeric_limits<std::uint64_t>::max() - pixel_offset_) / row_stride_ ||
            static_cast<std::uint64_t>(pixel_offset_) + height_abs_ * row_stride_ > data_.size()) {
            throw std::runtime_error("BMP pixel data is incomplete.");
        }
    }

    Pixel get_pixel(std::uint64_t x, std::uint64_t y) const {
        if (x >= width_abs_ || y >= height_abs_) {
            throw std::runtime_error("Pixel coordinate is outside the image.");
        }
        // Positive BMP heights are stored bottom-up; negative heights are top-down.
        const std::uint64_t stored_y = height_ > 0 ? height_abs_ - 1 - y : y;
        const std::uint64_t bytes_per_pixel = bits_per_pixel_ / 8;
        const std::uint64_t offset = pixel_offset_ + stored_y * row_stride_ + x * bytes_per_pixel;
        return Pixel{data_[offset + 2], data_[offset + 1], data_[offset]};
    }

    void print_header() const {
        std::cout << "BMP header\n"
                  << "Signature: BM\n"
                  << "File size: " << file_size_ << " bytes\n"
                  << "Pixel data offset: " << pixel_offset_ << " bytes\n"
                  << "DIB header size: " << dib_size_ << " bytes\n"
                  << "Width: " << width_ << " px\n"
                  << "Height: " << height_ << " px" << (height_ < 0 ? " (top-down)\n" : " (bottom-up)\n")
                  << "Color planes: " << planes_ << '\n'
                  << "Bits per pixel: " << bits_per_pixel_ << '\n'
                  << "Compression: " << compression_ << " (BI_RGB)\n"
                  << "Image data size: " << image_size_ << " bytes\n"
                  << "Horizontal resolution: " << x_pixels_per_meter_ << " px/m\n"
                  << "Vertical resolution: " << y_pixels_per_meter_ << " px/m\n"
                  << "Palette colors: " << colors_used_ << '\n'
                  << "Important colors: " << important_colors_ << "\n\n";
    }

    void print_corners() const {
        const auto right = width_abs_ - 1;
        const auto bottom = height_abs_ - 1;
        print_pixel("Top-left", get_pixel(0, 0));
        print_pixel("Top-right", get_pixel(right, 0));
        print_pixel("Bottom-left", get_pixel(0, bottom));
        print_pixel("Bottom-right", get_pixel(right, bottom));
    }

private:
    static void print_pixel(const char* name, Pixel pixel) {
        std::cout << name << ": R: " << pixel.red
                  << " G: " << pixel.green
                  << " B: " << pixel.blue << '\n';
    }

    std::vector<std::uint8_t> data_;
    std::uint32_t file_size_{};
    std::uint32_t pixel_offset_{};
    std::uint32_t dib_size_{};
    std::int32_t width_{};
    std::int32_t height_{};
    std::uint16_t planes_{};
    std::uint16_t bits_per_pixel_{};
    std::uint32_t compression_{};
    std::uint32_t image_size_{};
    std::int32_t x_pixels_per_meter_{};
    std::int32_t y_pixels_per_meter_{};
    std::uint32_t colors_used_{};
    std::uint32_t important_colors_{};
    std::uint64_t width_abs_{};
    std::uint64_t height_abs_{};
    std::uint64_t row_stride_{};
};

} // namespace

int main(int argc, char** argv) {
    const std::string path = argc > 1 ? argv[1] : "image.bmp";
    try {
        const Bitmap bitmap(path);
        bitmap.print_header();
        bitmap.print_corners();
    } catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << '\n';
        return 1;
    }
    return 0;
}


