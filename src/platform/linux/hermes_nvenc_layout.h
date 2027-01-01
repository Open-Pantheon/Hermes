#pragma once

#include <cstdint>
#include <drm_fourcc.h>

namespace platf::kms {
  // Only the measured NVIDIA block-linear SDR scanout. Linear Hermes dumb
  // buffers still require CPU copy to avoid corruption on NVIDIA EGL import.
  constexpr bool nvenc_tiled_layout(std::uint32_t fourcc, std::uint64_t modifier,
                                    std::uint32_t planes, std::uint32_t offset,
                                    std::uint32_t pitch, int width, bool pq) {
    return !pq && (fourcc == DRM_FORMAT_ARGB8888 || fourcc == DRM_FORMAT_XBGR2101010) &&
           modifier == 0x0300000000606010ULL &&
           planes == 1 && offset == 0 && width > 0 && pitch >= 4ULL * width;
  }
}
