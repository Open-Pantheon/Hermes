#pragma once

#include <cstdint>
#include <drm_fourcc.h>

namespace platf::kms {
  // Single-plane 32-bit RGB / packed 10-bit RGB formats that NVENC can import
  // directly through EGL when scanned out with a non-linear modifier. Linear
  // Hermes-KMS buffers stay on the CPU-copy path because NVIDIA's EGL import
  // of system-memory linear DMA-BUFs reads wrong pages.
  constexpr bool nvenc_tiled_fourcc(std::uint32_t fourcc) {
    switch (fourcc) {
      case DRM_FORMAT_XRGB8888:
      case DRM_FORMAT_ARGB8888:
      case DRM_FORMAT_XBGR8888:
      case DRM_FORMAT_ABGR8888:
      case DRM_FORMAT_XRGB2101010:
      case DRM_FORMAT_ARGB2101010:
      case DRM_FORMAT_XBGR2101010:
      case DRM_FORMAT_ABGR2101010:
        return true;
      default:
        return false;
    }
  }

  constexpr bool nvenc_tiled_layout(std::uint32_t fourcc, std::uint64_t modifier,
                                    std::uint32_t planes, std::uint32_t offset,
                                    std::uint32_t pitch, int width, bool pq) {
    return !pq && nvenc_tiled_fourcc(fourcc) &&
           modifier != DRM_FORMAT_MOD_LINEAR && modifier != DRM_FORMAT_MOD_INVALID &&
           planes == 1 && offset == 0 && width > 0 &&
           pitch >= 4ULL * static_cast<std::uint64_t>(width);
  }
}
