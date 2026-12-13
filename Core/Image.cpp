#include "Image.h"
#include <stb/stb_image.h>
#include <algorithm>

Image::~Image()
{
    if(Bytes != nullptr)
    {
        delete[] Bytes;
        Bytes = nullptr;
    }
}

void Image::LoadImageFromFile(const std::string& path, bool flip)
{
    int channels;

    stbi_set_flip_vertically_on_load(flip);
    Bytes = reinterpret_cast<char*>(stbi_load(path.c_str(), &Width, &Height, &channels, STBI_rgb_alpha));
    if (!Bytes)
    {
        LOG(Error, "Image : Failed to load image " + path);
        return;        
    }

    LOG(Debug, "Image : Loaded image " + path);
}

void Image::LoadImage16FromFile(const std::string& path, bool flip)
{
    int channels;

    stbi_set_flip_vertically_on_load(flip);
    Bytes = reinterpret_cast<char*>(stbi_load_16(path.c_str(), &Width, &Height, &channels, STBI_grey));
    if (!Bytes)
    {
        LOG(Error, "Image : Failed to load 16 bits image " + path);
        return;
    }

    LOG(Debug, "Image : Loaded 16 bits image " + path);
}

void Image::NormalizeRange16()
{
    if (!Bytes)
        return;

    uint16_t* pixels = reinterpret_cast<uint16_t*>(Bytes);
    size_t count = static_cast<size_t>(Width) * Height;

    auto [minIt, maxIt] = std::minmax_element(pixels, pixels + count);
    uint16_t minValue = *minIt;
    uint16_t maxValue = *maxIt;
    LOG(Debug, "Image : Normalizing range [" + std::to_string(minValue) + ", " + std::to_string(maxValue) + "]");

    if (maxValue <= minValue)
        return;

    float scale = 65535.0f / static_cast<float>(maxValue - minValue);
    for (size_t i = 0; i < count; i++)
        pixels[i] = static_cast<uint16_t>((pixels[i] - minValue) * scale + 0.5f);
}
