#pragma once
#include "Core.h"

struct Image
{
    ~Image();

    void LoadImageFromFile(const std::string& path, bool flip = true);
    void LoadImage16FromFile(const std::string& path, bool flip = true);
    void NormalizeRange16();

    char* Bytes = nullptr;
    int Width;
    int Height;
};