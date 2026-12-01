// Copyright 2025 Google LLC
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//      http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

#include "../src/FileExport.h"

#include <gtest/gtest.h>
#include <juce_data_structures/juce_data_structures.h>

#include <filesystem>
#include <string>

TEST(test_file_export, default_state) {
  const FileExport fileExport;

  // Per-element WAV export is opt-in: a fresh export screen (default
  // FileExport state) must not have it enabled.
  EXPECT_FALSE(fileExport.getExportAudioElements());
}

TEST(test_file_export, from_tree_missing_export_audio_elements_defaults_false) {
  // A ValueTree that never had kExportAudioElements set (e.g. an older
  // saved session) must not implicitly re-enable per-element WAV export.
  const juce::ValueTree tree{FileExport::kTreeType, {}};

  const FileExport fileExport = FileExport::fromTree(tree);

  EXPECT_FALSE(fileExport.getExportAudioElements());
}

// Regression test: startSampleIdx_/endSampleIdx_ were widened from `long`
// (32-bit on Windows LLP64) to juce::int64 so a sample index deep into a
// long session (e.g. past ~12.4 hours at 48kHz) doesn't silently
// truncate/wrap. Confirm a value past INT32_MAX survives a
// toValueTree()/fromTree() round-trip -- the same path FileExportRepository
// uses internally -- fully intact.
TEST(test_file_export, round_trip_preserves_sample_indices_past_int32_max) {
  constexpr juce::int64 kBeyondInt32Max = 3'000'000'000LL;  // > 2^31 - 1

  FileExport config;
  config.setStartSampleIdx(kBeyondInt32Max);
  config.setEndSampleIdx(kBeyondInt32Max + 1000);

  const juce::ValueTree tree = config.toValueTree();
  const FileExport roundTripped = FileExport::fromTree(tree);

  EXPECT_EQ(roundTripped.getStartSampleIdx(), kBeyondInt32Max);
  EXPECT_EQ(roundTripped.getEndSampleIdx(), kBeyondInt32Max + 1000);
}

// A session saved with the old "WAV" format value loads as Room WAV.
TEST(FileExportFormat, saved_wav_value_loads_as_room_wav) {
  juce::ValueTree tree{FileExport::kTreeType, {}};
  tree.setProperty(FileExport::kAudioFileFormat, 1, nullptr);

  const FileExport fileExport = FileExport::fromTree(tree);

  EXPECT_EQ(fileExport.getAudioFileFormat(), AudioFileFormat::WAV);
}

// BinauralWav survives a toValueTree()/fromTree() round trip.
TEST(FileExportFormat, binaural_wav_round_trips) {
  FileExport config;
  config.setAudioFileFormat(AudioFileFormat::BinauralWav);

  const FileExport roundTripped = FileExport::fromTree(config.toValueTree());

  EXPECT_EQ(roundTripped.getAudioFileFormat(), AudioFileFormat::BinauralWav);
}

// The dropdown table lists IAMF, Binaural WAV and Room WAV in that order.
TEST(FileExportFormat, selectable_formats_in_display_order) {
  ASSERT_EQ(kSelectableAudioFileFormats.size(), 3u);
  EXPECT_STREQ(kSelectableAudioFileFormats[0].label, "IAMF");
  EXPECT_EQ(kSelectableAudioFileFormats[0].format, AudioFileFormat::IAMF);
  EXPECT_STREQ(kSelectableAudioFileFormats[1].label, "Binaural WAV");
  EXPECT_EQ(kSelectableAudioFileFormats[1].format,
            AudioFileFormat::BinauralWav);
  EXPECT_STREQ(kSelectableAudioFileFormats[2].label, "Room WAV");
  EXPECT_EQ(kSelectableAudioFileFormats[2].format, AudioFileFormat::WAV);
}

// Each selectable format maps to the extension of the file it writes.
TEST(FileExportFormat, extension_follows_format) {
  EXPECT_EQ(getAudioFileFormatExtension(AudioFileFormat::IAMF), ".iamf");
  EXPECT_EQ(getAudioFileFormatExtension(AudioFileFormat::BinauralWav), ".wav");
  EXPECT_EQ(getAudioFileFormatExtension(AudioFileFormat::WAV), ".wav");
}

// A save path validates when its parent directory exists and fails when not.
TEST(FileExportValidatePath, save_path_checks_parent_directory) {
  const std::filesystem::path kTmp = std::filesystem::temp_directory_path();

  EXPECT_TRUE(FileExport::validateFilePath(kTmp / "out.iamf", false));
  EXPECT_FALSE(FileExport::validateFilePath(
      kTmp / "eclipsa_missing_dir_116" / "out.iamf", false));
}

// A path component over the OS name limit makes the existence check fail
// with ENAMETOOLONG; both branches report it as invalid instead of throwing.
TEST(FileExportValidatePath, over_long_component_is_invalid_not_thrown) {
  const std::filesystem::path kLongDir =
      std::filesystem::temp_directory_path() / std::string(300, 'a');

  bool saveValid = true;
  EXPECT_NO_THROW(
      saveValid = FileExport::validateFilePath(kLongDir / "out.iamf", false));
  EXPECT_FALSE(saveValid);

  bool sourceValid = true;
  EXPECT_NO_THROW(sourceValid = FileExport::validateFilePath(kLongDir, true));
  EXPECT_FALSE(sourceValid);
}
