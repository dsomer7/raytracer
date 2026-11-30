#pragma once

#include "image.h"

#include <string>

// Writes the image as a PNG file. Throws std::runtime_error if the file can't be written.
void write_png(const std::string& path, const image& img);
