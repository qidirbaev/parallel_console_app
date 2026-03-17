#pragma once
// ============================================================================
//  ppm_writer.h — PPM P6 (binary) image file writer
// ============================================================================
#include <fstream>
#include <iostream>
#include <string>

// ---------------------------------------------------------------------------
//  write_ppm — writes an RGB pixel buffer to a PPM P6 binary file
//  pixel_data: row-major RGB buffer, size = width * height * 3
// ---------------------------------------------------------------------------
inline bool write_ppm(const std::string &filename,
                      const unsigned char *pixel_data, int width, int height) {
  std::ofstream file(filename, std::ios::binary);
  if (!file.is_open()) {
    std::cerr << "[ERROR] Could not open file for writing: " << filename
              << std::endl;
    return false;
  }

  // PPM P6 header
  file << "P6\n" << width << " " << height << "\n255\n";

  // Write raw RGB data
  file.write(reinterpret_cast<const char *>(pixel_data),
             static_cast<std::streamsize>(width) * height * 3);

  file.close();
  std::cout << "  >> Image written: " << filename << " (" << width << "x"
            << height << ")" << std::endl;
  return true;
}
