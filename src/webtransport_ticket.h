/**
 * @file src/webtransport_ticket.h
 * @brief New WebTransport tickets for a stream that fell back to GameStream.
 */
#pragma once

#include <array>
#include <chrono>
#include <cstdint>
#include <optional>

#include <boost/endian/buffers.hpp>

namespace stream {

  /// Control message type of Hestia's request for a new ticket. It is empty.
  constexpr std::uint16_t media_ticket_request_type = 0x5509;
  /// Control message type of the host's answer, a media_ticket_t.
  constexpr std::uint16_t media_ticket_type = 0x550A;

  /// The same offer as in the launch reply.
  struct media_ticket_t {
    boost::endian::little_uint16_buf_t port;
    boost::endian::little_uint32_buf_t longest_frame_gap_ms;
    std::array<std::uint8_t, 16> ticket;
  };

  static_assert(sizeof(media_ticket_t) == 22);

  /// Spaces the tickets of one session. Only the control thread uses it.
  class media_ticket_limit_t {
  public:
    static constexpr std::chrono::seconds interval {2};

    /// @return Whether this request may get a ticket.
    bool allow(std::chrono::steady_clock::time_point now) {
      if (_last && now - *_last < interval) {
        return false;
      }
      _last = now;
      return true;
    }

  private:
    std::optional<std::chrono::steady_clock::time_point> _last;
  };

}  // namespace stream
