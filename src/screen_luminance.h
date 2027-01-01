/**
 * @file src/screen_luminance.h
 * @brief How bright and dark a client's screen gets.
 */
#pragma once

// standard includes
#include <cstdint>

namespace video {
  /** What a client's screen shows of HDR video, in the units of HDR10's static metadata. */
  struct screen_luminance_t {
    std::uint32_t peak {};  ///< The brightest a small part of the picture may be, in cd/m².
    std::uint32_t frame_average {};  ///< The brightest a whole picture may be, in cd/m²; 0 when unknown.
    std::uint32_t min {};  ///< The darkest, in 0.0001 cd/m²; 0 when unknown or black.

    bool operator==(const screen_luminance_t &) const = default;
  };
}  // namespace video
