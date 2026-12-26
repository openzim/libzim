/*
 * Copyright (C) 2021 Matthieu Gautier <mgautier@kymeria.fr>
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License as
 * published by the Free Software Foundation; either version 2 of the
 * License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but
 * is provided AS IS, WITHOUT ANY WARRANTY; without even the implied
 * warranty of MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE, and
 * NON-INFRINGEMENT.  See the GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin St, Fifth Floor, Boston, MA  02110-1301 USA
 *
 */

#include "../src/tools.h"

#include "gtest/gtest.h"
#include <sstream>
#include <string>

#if defined(ENABLE_XAPIAN)
  #include <future>
  #include <unicode/unistr.h>
#endif

namespace {
  TEST(Tools, wordCount) {
    ASSERT_EQ(zim::countWords(""), 0U);
    ASSERT_EQ(zim::countWords("   "), 0U);
    ASSERT_EQ(zim::countWords("One"), 1U);
    ASSERT_EQ(zim::countWords("One Two Three"), 3U);
    ASSERT_EQ(zim::countWords("  One  "), 1U);
    ASSERT_EQ(zim::countWords("One    Two Three   "), 3U);
    ASSERT_EQ(zim::countWords("One.Two\tThree"), 2U);
  }


  TEST(Tools, parseIllustrationPathToSize) {
    ASSERT_EQ(zim::parseIllustrationPathToSize("Illustration_0x0@1"), 0U);
    ASSERT_EQ(zim::parseIllustrationPathToSize("Illustration_1x1@1"), 1U);
    ASSERT_EQ(zim::parseIllustrationPathToSize("Illustration_01x01@1"), 1U);
    ASSERT_EQ(zim::parseIllustrationPathToSize("Illustration_64x64@1"), 64U);
    ASSERT_EQ(zim::parseIllustrationPathToSize("Illustration_128x128@1"), 128U);
    ASSERT_EQ(zim::parseIllustrationPathToSize("Illustration_1024x1024@1"), 1024U);
    ASSERT_THROW(zim::parseIllustrationPathToSize("Illsration_64x64@1"), std::runtime_error);
    ASSERT_THROW(zim::parseIllustrationPathToSize("Illstration_"), std::runtime_error);
    ASSERT_THROW(zim::parseIllustrationPathToSize("Illustration_64x@1"), std::runtime_error);
    ASSERT_THROW(zim::parseIllustrationPathToSize("Illustration_64x"), std::runtime_error);
    ASSERT_THROW(zim::parseIllustrationPathToSize("Illustration_64x64"), std::runtime_error);
    ASSERT_THROW(zim::parseIllustrationPathToSize("Illustration_64x64@1.5"), std::runtime_error);
    ASSERT_THROW(zim::parseIllustrationPathToSize("Illustration_128x64@1"), std::runtime_error);
    ASSERT_THROW(zim::parseIllustrationPathToSize("Illustration_-32x-32@1"), std::runtime_error);
    ASSERT_THROW(zim::parseIllustrationPathToSize("Illustration_ 64x64@1"), std::runtime_error);
    ASSERT_THROW(zim::parseIllustrationPathToSize("Illustration_64x 64@1"), std::runtime_error);
    ASSERT_THROW(zim::parseIllustrationPathToSize("Illustration_ 64x 64@1"), std::runtime_error);
    ASSERT_THROW(zim::parseIllustrationPathToSize("Illustration_1 28x1 28@1"), std::runtime_error);
  }

  TEST(Tools, stripMimeParameters) {
    // Basic MIME types without parameters - should be unchanged
    ASSERT_EQ(zim::stripMimeParameters("text/html"), "text/html");
    ASSERT_EQ(zim::stripMimeParameters("application/json"), "application/json");
    ASSERT_EQ(zim::stripMimeParameters("image/png"), "image/png");

    // Empty string
    ASSERT_EQ(zim::stripMimeParameters(""), "");

    // MIME types with simple parameters - should strip parameter
    ASSERT_EQ(zim::stripMimeParameters("text/html;charset=utf-8"), "text/html");
    ASSERT_EQ(zim::stripMimeParameters("text/plain;charset=us-ascii"), "text/plain");

    // MIME types with space before semicolon - should trim trailing whitespace
    ASSERT_EQ(zim::stripMimeParameters("text/html ;charset=utf-8"), "text/html");
    ASSERT_EQ(zim::stripMimeParameters("text/html  ;charset=utf-8"), "text/html");
    ASSERT_EQ(zim::stripMimeParameters("text/html\t;charset=utf-8"), "text/html");

    // Multiple parameters
    ASSERT_EQ(zim::stripMimeParameters("text/html;charset=utf-8;boundary=something"), "text/html");

    // Edge case: only whitespace before semicolon
    ASSERT_EQ(zim::stripMimeParameters(" ;charset=utf-8"), "");
    ASSERT_EQ(zim::stripMimeParameters("  ;charset=utf-8"), "");
    ASSERT_EQ(zim::stripMimeParameters("\t;charset=utf-8"), "");

    // Edge case: semicolon at start
    ASSERT_EQ(zim::stripMimeParameters(";charset=utf-8"), "");

    // Edge case: just a semicolon
    ASSERT_EQ(zim::stripMimeParameters(";"), "");
  }

  TEST(Tools, readValuesmap) {
    const std::map<std::string, int> expected = {{"title", 0}, {"wordcount", 1}};
    ASSERT_EQ(zim::read_valuesmap("title:0;wordcount:1"), expected);
    ASSERT_EQ(zim::read_valuesmap(""), (std::map<std::string, int>()));

    // Malformed entries are skipped
    ASSERT_EQ(zim::read_valuesmap("title:0;bogus;wordcount:1"), expected);
    ASSERT_EQ(zim::read_valuesmap(":"), (std::map<std::string, int>()));
    ASSERT_EQ(zim::read_valuesmap("title:"), (std::map<std::string, int>()));
  }

#if defined(ENABLE_XAPIAN)
  TEST(Tools, removeAccents) {
    using namespace std::string_literals;
    ASSERT_EQ(zim::removeAccents("bépoàǹ"), "bepoan");
    EXPECT_EQ(zim::removeAccents("É\0À"s), "e\0a"s);
    std::ostringstream ss;
    // Create 2 and half batches (3 boundaries) of 4kb.
    // Each boundary has its property:
    // - A 4 bytes chars being cut by the boundary
    // - A "é" stored in NDF form when the "e" is before the boundary and the "´" is after
    // - Nothing special
    for(auto j=0; j<1023; j++) {
      ss << "bépo";
    }
    ss << "bép𩸽";
    for(auto j=0; j<1023; j++) {
      ss << "bépo";
    }
    ss << "bép" << "e" << "\xcc\x81";
    for (auto j=0; j<512; j++) {
      ss << "bépo";
    }
    auto accentedString(ss.str());
    // Check the input at the batch boundaries, which are measured in UTF-16 code units.
    icu::UnicodeString ustring(accentedString.c_str(), "utf8");

    // Test input data.
    // "bépo" is 4 chars
    ASSERT_EQ(ustring.getChar32Limit(0), 0);
    ASSERT_EQ(ustring.getChar32Limit(1), 1);
    ASSERT_EQ(ustring.getChar32Limit(2), 2);
    ASSERT_EQ(ustring.getChar32Limit(3), 3);
    ASSERT_EQ(ustring.getChar32Limit(4), 4);
    // 𩸽 is in the middle of a boundary
    ASSERT_EQ(ustring.getChar32Limit(4*1024-1), 4*1024-1);
    ASSERT_EQ(ustring.getChar32Limit(4*1024), 4*1024+1);
    ASSERT_EQ(ustring.getChar32Limit(4*1024+1), 4*1024+1);
    // Because of 𩸽 at first boundary, second boundary will search at (4*1024+1) + 4*1024 so 8*1024+1
    ASSERT_EQ(ustring.getChar32Limit(8*1024), 8*1024);
    ASSERT_EQ(ustring.getChar32Limit(8*1024+1), 8*1024+1);
    ASSERT_EQ(ustring.getChar32Limit(8*1024+2), 8*1024+2);
    // boundary is in the middle of "e´"
    EXPECT_EQ(ustring[8*1024-1], 'p'); // boundary - 2
    EXPECT_EQ(ustring[8*1024], 'e'); // boundary - 1
    EXPECT_EQ(ustring[8*1024+1], 0x0301); // boundary. Unicode symbol for '´' (utf16: 0x0301, utf8 : 0xCC 0x81)
    EXPECT_EQ(ustring[8*1024+2], 'b'); // boundary + 1
    EXPECT_EQ(ustring[8*1024+3], 233 /*ascii code for é*/); // boundary + 2
    ss.str("");
    for(auto j=0; j<1023; j++) {
      ss << "bepo";
    }
    ss << "bep𩸽";
    for(auto j=0; j<1023; j++) {
      ss << "bepo";
    }
    ss << "bep" << "e";
    for (auto j=0; j<512; j++) {
      ss << "bepo";
    }
    auto unaccentedString(ss.str());
    ASSERT_EQ(zim::removeAccents(accentedString), unaccentedString);

    const auto checkAccents = [&] {
      for (int i = 0; i < 16; ++i) {
        if (zim::removeAccents("BÉPOÀǸ") != "bepoan" ||
            zim::removeAccents(accentedString) != unaccentedString) {
          return false;
        }
      }
      return true;
    };

    std::promise<void> workerReady, start;
    auto ready = workerReady.get_future();
    auto worker = std::async(std::launch::async, [&, go = start.get_future()] {
      workerReady.set_value();
      go.wait();
      return checkAccents();
    });
    ready.wait();
    start.set_value();
    EXPECT_TRUE(checkAccents());
    EXPECT_TRUE(worker.get());
  }
#endif
}
