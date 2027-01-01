/**
 * @file tests/unit/platform/test_virtual_display_luminance.cpp
 * @brief Test the HDR limits in the EDID of a real Hermes-KMS output.
 *
 * It connects a monitor, which the desktop of the machine would use. Opt in on
 * a machine without one, such as a virtual machine with the driver loaded.
 */
#include "../../tests_common.h"

#ifdef __linux__

#include <array>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#include <src/config.h>
#include <src/nvhttp.h>
#include <src/platform/linux/virtual_display.h>
#include <src/process.h>

namespace {
  /// The peak, frame average and minimum codes of CTA-861's HDR static metadata.
  using codes_t = std::array<int, 3>;
  constexpr codes_t no_hdr {-1, -1, -1};

  /** What the EDID on `connector` says; zeros where it leaves a value out. */
  codes_t edid_luminance(const std::string &connector) {
    for (const auto &entry : std::filesystem::directory_iterator("/sys/class/drm")) {
      const auto name = entry.path().filename().string();
      if (!name.starts_with("card") || !name.ends_with('-' + connector)) {
        continue;
      }
      std::ifstream file {entry.path() / "edid", std::ios::binary};
      const std::vector<unsigned char> edid {std::istreambuf_iterator<char> {file}, {}};
      for (std::size_t block = 128; block + 128 <= edid.size(); block += 128) {
        if (edid[block] != 2) {
          continue;
        }
        for (std::size_t at = block + 4; at < block + edid[block + 2]; at += 1 + (edid[at] & 0x1f)) {
          const int length = edid[at] & 0x1f;
          if (edid[at] >> 5 == 7 && length >= 3 && edid[at + 1] == 6) {
            const auto code = [&](int index) {
              return length > 3 + index ? edid[at + 4 + index] : 0;
            };
            return {code(0), code(1), code(2)};
          }
        }
      }
    }
    return no_hdr;
  }
}  // namespace

TEST(VirtualDisplayLuminance, FollowsTheScreenOfTheClient) {
  if (!std::getenv("HERMES_KMS_TEST_OUTPUT")) {
    GTEST_SKIP() << "Set HERMES_KMS_TEST_OUTPUT=1 to opt into connecting a Hermes-KMS output";
  }
  const auto original = config::video.virtual_display_backend;
  const auto original_display = proc::proc.display_name;
  auto restore = util::fail_guard([&]() {
    proc::proc.display_name = original_display;
    config::video.virtual_display_backend = original;
  });
  config::video.virtual_display_backend = "hermes_kms";
  ASSERT_EQ(VDISPLAY::openVDisplayDevice(), VDISPLAY::DRIVER_STATUS::OK);
  auto close_device = util::fail_guard([]() {
    VDISPLAY::closeVDisplayDevice();
  });

  const auto guid = uuid_util::uuid_t::generate();
  const video::screen_luminance_t phone {1000, 500, 50};
  const auto name = VDISPLAY::createVirtualDisplay("luminance", "luminance", 1280, 720, 60000, guid, std::nullopt, VDISPLAY::virtual_display_layout_e::extend, false, true, phone);
  ASSERT_FALSE(name.empty());
  auto remove_display = util::fail_guard([&]() {
    VDISPLAY::removeVirtualDisplay(guid);
  });
  const auto connector = VDISPLAY::getHermesKmsConnectorName(name);
  ASSERT_FALSE(connector.empty());

  // 50 * 2^(code / 32) cd/m², rounded down; and a hundredth of the peak times
  // (code / 255)², rounded up.
  const codes_t phones {138, 106, 6};
  EXPECT_EQ(edid_luminance(connector), phones);

  // Another mode, as when the client's differs from the one it was made with.
  VDISPLAY::changeDisplaySettings(name.c_str(), 1920, 1080, 60000, 100);
  EXPECT_EQ(edid_luminance(connector), phones);

  // Exercise the shared display path used by both /launch and /resume.
  proc::proc.display_name = name;
  const auto resume = [](const char *device, nvhttp::args_t args) {
    crypto::named_cert_t client {};
    client.name = device;
    client.uuid = device;
    args.insert({{"rikey", "00112233445566778899aabbccddeeff"}, {"rikeyid", "1"}, {"mode", "1280x720x60"}, {"scaleFactor", "100"}, {"hdrMode", "1"}});
    const auto session = nvhttp::make_launch_session(false, false, args, &client);
    return nvhttp::follow_client_on_shared_display(*session);
  };

  EXPECT_EQ(resume("tv", {{"hdrMaxLuminance", "600"}}), "");
  EXPECT_EQ(edid_luminance(connector), (codes_t {114, 0, 0}));

  EXPECT_EQ(resume("tablet", {{"hdrMaxLuminance", "500"}, {"hdrMaxFrameAverageLuminance", "500"}}), "");
  EXPECT_EQ(edid_luminance(connector), (codes_t {106, 0, 0}));

  // The tablet's peak and minimum survive even when its average shares the peak's code.
  EXPECT_EQ(resume("tablet", {{"hestiaWebTransportMedia", "1"}, {"hdrMaxLuminance", "500"}, {"hdrMaxFrameAverageLuminance", "499"}, {"hdrMinLuminance", "5"}}), "");
  EXPECT_EQ(edid_luminance(connector), (codes_t {106, 0, 3}));

  EXPECT_EQ(resume("phone", {{"hdrMaxLuminance", "1000"}, {"hdrMaxFrameAverageLuminance", "500"}, {"hdrMinLuminance", "50"}}), "");
  EXPECT_EQ(edid_luminance(connector), phones);

  EXPECT_EQ(resume("unknown", {}), "");
  const auto own = edid_luminance(connector);
  EXPECT_NE(own, no_hdr);
  EXPECT_NE(own, phones);

  // An SDR client never gets a monitor with HDR here, where Hermes sets it up alone.
  VDISPLAY::configureVirtualDisplayHdr(name, false, phone);
  EXPECT_EQ(edid_luminance(connector), no_hdr);
}

#endif
