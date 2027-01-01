/**
 * @file tests/unit/test_screen_luminance.cpp
 * @brief Test what a launch reads about the brightness of the client's screen.
 */
#include "../tests_common.h"

#include <optional>

#include <src/nvhttp.h>
#include <src/rtsp.h>

namespace {
  using video::screen_luminance_t;

  std::optional<screen_luminance_t> luminance(const nvhttp::args_t &client_args) {
    crypto::named_cert_t device {};
    device.name = "screen-luminance-test";
    device.uuid = "screen-luminance-test";

    nvhttp::args_t args {{"rikey", "00112233445566778899aabbccddeeff"}, {"rikeyid", "1"}, {"hdrMode", "1"}};
    args.insert(client_args.begin(), client_args.end());
    return nvhttp::make_launch_session(false, false, args, &device)->screen_luminance;
  }
}  // namespace

TEST(ScreenLuminanceTest, ReadsWhatTheClientSays) {
  EXPECT_EQ(
    luminance({{"hdrMaxLuminance", "1300"}, {"hdrMaxFrameAverageLuminance", "800"}, {"hdrMinLuminance", "5"}}),
    (screen_luminance_t {1300, 800, 5})
  );
  EXPECT_EQ(luminance({{"hdrMaxLuminance", "600"}}), (screen_luminance_t {600, 0, 0}));
}

TEST(ScreenLuminanceTest, NothingWithoutAPeak) {
  EXPECT_EQ(luminance({}), std::nullopt);
  EXPECT_EQ(luminance({{"hdrMaxFrameAverageLuminance", "800"}, {"hdrMinLuminance", "5"}}), std::nullopt);
  for (const auto *peak : {"", "0", "-600", "600.5", "600 ", " 600", "0x258", "99999999999", "bright"}) {
    SCOPED_TRACE(peak);
    EXPECT_EQ(luminance({{"hdrMaxLuminance", peak}}), std::nullopt);
  }
}

TEST(ScreenLuminanceTest, AnUnreadableDetailLeavesThePeak) {
  EXPECT_EQ(
    luminance({{"hdrMaxLuminance", "600"}, {"hdrMaxFrameAverageLuminance", "-1"}, {"hdrMinLuminance", "0.005"}}),
    (screen_luminance_t {600, 0, 0})
  );
}
