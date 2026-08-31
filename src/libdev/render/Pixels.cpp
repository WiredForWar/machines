#include "render/Pixels.hpp"

#include <SDL3_image/SDL_image.h>

#include <algorithm>

#include <cstddef>

namespace Ren
{

Pixels readImage(const std::string& path)
{
    SDL_Surface* loaded = IMG_Load(path.c_str());
    if (!loaded)
        return {};

    // Whatever the file held, hand it back in the one layout everything here expects.
    SDL_Surface* rgba = SDL_ConvertSurface(loaded, SDL_PIXELFORMAT_RGBA32);
    SDL_DestroySurface(loaded);
    if (!rgba)
        return {};

    Pixels pixels{ .width = rgba->w, .height = rgba->h };
    pixels.rgba.resize(static_cast<std::size_t>(rgba->w) * rgba->h * 4);

    // A surface's rows are padded to its pitch, which the caller's are not.
    const auto* from = static_cast<const unsigned char*>(rgba->pixels);
    for (int y = 0; y != rgba->h; ++y)
    {
        std::copy_n(
            from + static_cast<std::size_t>(y) * rgba->pitch,
            static_cast<std::size_t>(rgba->w) * 4,
            pixels.rgba.data() + static_cast<std::size_t>(y) * rgba->w * 4);
    }

    SDL_DestroySurface(rgba);

    return pixels;
}

namespace PixelsImpl
{
namespace
{

// Wraps the rows in an SDL surface without copying them, so they have to outlive
// the result.
SDL_Surface* asSdlSurface(const Pixels& pixels)
{
    // SDL_PIXELFORMAT_RGBA32 selects the byte-order-correct format on both
    // little and big endian systems.
    return SDL_CreateSurfaceFrom(
        pixels.width,
        pixels.height,
        SDL_PIXELFORMAT_RGBA32,
        const_cast<unsigned char*>(pixels.rgba.data()),
        pixels.width * 4);
}

} // namespace
} // namespace PixelsImpl

std::vector<unsigned char> encodePng(const Pixels& pixels)
{
    if (pixels.isEmpty())
        return {};

    SDL_Surface* surface = PixelsImpl::asSdlSurface(pixels);
    if (! surface)
        return {};

    std::vector<unsigned char> png;

    SDL_IOStream* stream = SDL_IOFromDynamicMem();
    if (stream && IMG_SavePNG_IO(surface, stream, false))
    {
        const Sint64 size = SDL_GetIOSize(stream);
        if (size > 0 && SDL_SeekIO(stream, 0, SDL_IO_SEEK_SET) == 0)
        {
            png.resize(static_cast<std::size_t>(size));
            if (SDL_ReadIO(stream, png.data(), png.size()) != png.size())
                png.clear();
        }
    }

    if (stream)
        SDL_CloseIO(stream);

    SDL_DestroySurface(surface);

    return png;
}

} // namespace Ren
