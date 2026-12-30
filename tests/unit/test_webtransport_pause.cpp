/**
 * @file tests/unit/test_webtransport_pause.cpp
 * @brief Pausing the GameStream copy of media that plays over WebTransport.
 */
#include "../tests_common.h"

#include <src/webtransport_pause.h>

using stream::media_pause_t;

TEST(WebTransportPause, NothingIsHeldWithoutAPause) {
  media_pause_t pause;
  EXPECT_FALSE(pause.hold_video(false));
  EXPECT_FALSE(pause.hold_audio());
  // Nothing was paused, so nothing needs a keyframe.
  EXPECT_FALSE(pause.set(0));
}

TEST(WebTransportPause, EachTrackPausesByItself) {
  media_pause_t pause;
  EXPECT_FALSE(pause.set(media_pause_t::audio));
  EXPECT_FALSE(pause.hold_video(false));
  EXPECT_TRUE(pause.hold_audio());

  EXPECT_FALSE(pause.set(media_pause_t::video));
  EXPECT_TRUE(pause.hold_video(false));
  EXPECT_FALSE(pause.hold_audio());
}

TEST(WebTransportPause, VideoComesBackWithAKeyframe) {
  media_pause_t pause;
  pause.set(media_pause_t::video | media_pause_t::audio);
  EXPECT_TRUE(pause.hold_video(true)) << "A keyframe does not end the pause";

  EXPECT_TRUE(pause.set(0));
  EXPECT_FALSE(pause.hold_audio());
  EXPECT_TRUE(pause.hold_video(false)) << "The client has no picture that this one builds on";
  EXPECT_FALSE(pause.hold_video(true));
  EXPECT_FALSE(pause.hold_video(false));
}

TEST(WebTransportPause, OnlyTheFirstEndAsksForAKeyframe) {
  media_pause_t pause;
  pause.set(media_pause_t::video);
  EXPECT_TRUE(pause.set(0));
  EXPECT_FALSE(pause.set(0));
}

TEST(WebTransportPause, UnknownBitsPauseNothing) {
  media_pause_t pause;
  EXPECT_FALSE(pause.set(0xfc));
  EXPECT_FALSE(pause.hold_video(false));
  EXPECT_FALSE(pause.hold_audio());
}
