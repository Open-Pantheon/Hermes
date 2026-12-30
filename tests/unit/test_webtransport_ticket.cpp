/**
 * @file tests/unit/test_webtransport_ticket.cpp
 * @brief New WebTransport tickets for a live stream.
 */
#include "../tests_common.h"

#include <cstring>
#include <src/webtransport_ticket.h>

using namespace std::literals;

TEST(WebTransportTicket, TheAnswerIsLittleEndianWithoutPadding) {
  stream::media_ticket_t offer;
  offer.port = 48003;
  offer.longest_frame_gap_ms = 1000;
  offer.ticket.fill(0xab);

  std::array<std::uint8_t, sizeof(offer)> bytes;
  std::memcpy(bytes.data(), &offer, sizeof(offer));
  std::array<std::uint8_t, 22> expected {0x83, 0xbb, 0xe8, 0x03, 0x00, 0x00};
  std::fill(expected.begin() + 6, expected.end(), 0xab);
  EXPECT_EQ(bytes, expected);
}

TEST(WebTransportTicket, ASessionCannotAskAllTheTime) {
  stream::media_ticket_limit_t limit;
  const auto now = std::chrono::steady_clock::now();
  EXPECT_TRUE(limit.allow(now));
  EXPECT_FALSE(limit.allow(now + 1s));
  // Requests that got nothing do not push the next ticket back.
  EXPECT_FALSE(limit.allow(now + 1999ms));
  EXPECT_TRUE(limit.allow(now + 2s));
  EXPECT_FALSE(limit.allow(now + 3s));
}
