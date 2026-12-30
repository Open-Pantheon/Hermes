/**
 * @file src/webtransport_pause.h
 * @brief Holds back GameStream media while Hestia plays it over WebTransport.
 */
#pragma once

#include <atomic>
#include <cstdint>

namespace stream {

  /**
   * Control message type of the pause, client to host. Hestia sends it only
   * after a launch reply with `hestiaWebTransportPause`. Its one byte has a bit
   * for each track: 1 pauses the GameStream copy, 0 sends it again.
   */
  constexpr std::uint16_t media_pause_type = 0x5508;

  /**
   * Which GameStream tracks are paused.
   *
   * The control thread applies the client's messages. The video and audio
   * threads end the pause when WebTransport stops.
   */
  class media_pause_t {
  public:
    static constexpr std::uint8_t video = 1;
    static constexpr std::uint8_t audio = 2;

    /// Pause these tracks and send the others again.
    /// @return Whether video comes back, which takes a new keyframe.
    bool set(std::uint8_t tracks) {
      return _paused.exchange(tracks & (video | audio)) & ~tracks & video;
    }

    /// Whether to hold back this GameStream picture. After a pause that lasts
    /// until a keyframe. Only the video thread calls it.
    bool hold_video(bool keyframe) {
      _video_held = (_paused & video) || (_video_held && !keyframe);
      return _video_held;
    }

    bool hold_audio() const {
      return _paused & audio;
    }

  private:
    std::atomic<std::uint8_t> _paused {0};
    bool _video_held {false};
  };

}  // namespace stream
