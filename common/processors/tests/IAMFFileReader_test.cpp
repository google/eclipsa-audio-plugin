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

#include "../file_output/iamf_export_utils/IAMFFileReader.h"

#include <gtest/gtest.h>
#include <juce_audio_formats/juce_audio_formats.h>

#include <atomic>
#include <filesystem>
#include <memory>

#include "FileOutputTestFixture.h"
#include "iamf_tools_api_types.h"
#include "processors/tests/FileOutputTestUtils.h"
#include "substream_rdr/substream_rdr_utils/Speakers.h"

class IAMFFileReaderTest : public FileOutputTests {};

const std::filesystem::path kReferenceFilePath =
    std::filesystem::current_path() / "test_reader.iamf";

std::atomic_bool abortConstructionFlag(false);

TEST_F(IAMFFileReaderTest, open_iamf) {
  createBasicIAMFFile(kReferenceFilePath);
  std::unique_ptr<IAMFFileReader> reader =
      IAMFFileReader::createIamfReader(kReferenceFilePath);
  ASSERT_NE(reader, nullptr);

  const IAMFFileReader::StreamData kSData = reader->getStreamData();
  EXPECT_TRUE(kSData.valid);
  EXPECT_EQ(kSData.numChannels, 2);
  EXPECT_EQ(kSData.frameSize, kSamplesPerFrame);
  // Note: All input audio is resampled to 48kHz during IAMF encoding!
  EXPECT_EQ(kSData.sampleRate, 48e3);
}

// Open the file with a decoder output layout that differs from the AE layout in
// the file
TEST_F(IAMFFileReaderTest, open_iamf_different_playback) {
  createBasicIAMFFile(kReferenceFilePath);
  const IAMFFileReader::Settings kSettings = {
      .requested_mix =
          {.output_layout =
               iamf_tools::api::OutputLayout::kItu2051_SoundSystemB_0_5_0},
  };
  std::unique_ptr<IAMFFileReader> reader = IAMFFileReader::createIamfReader(
      kReferenceFilePath, kSettings, abortConstructionFlag);
  ASSERT_NE(reader, nullptr);

  const IAMFFileReader::StreamData kSData = reader->getStreamData();
  EXPECT_TRUE(kSData.valid);
  EXPECT_EQ(kSData.numChannels, Speakers::k5Point1.getNumChannels());
  EXPECT_EQ(kSData.sampleRate, 48e3);
  EXPECT_EQ(kSData.frameSize, kSamplesPerFrame);
}

// In a file with multiple mix presentations, decodes the mix presentation with
// a `loudness_layout` matching the requested layout
TEST_F(IAMFFileReaderTest, multi_mix) {
  createIAMFFile2AE2MP(kReferenceFilePath);
  std::unique_ptr<IAMFFileReader> reader = IAMFFileReader::createIamfReader(
      kReferenceFilePath,
      {
          .requested_mix =
              {.output_layout =
                   iamf_tools::api::OutputLayout::kItu2051_SoundSystemB_0_5_0},
      },
      abortConstructionFlag);
  ASSERT_NE(reader, nullptr);

  const IAMFFileReader::StreamData kSData = reader->getStreamData();
  EXPECT_TRUE(kSData.valid);
  EXPECT_EQ(kSData.numChannels, Speakers::k5Point1.getNumChannels());
  EXPECT_EQ(kSData.sampleRate, 16e3);
  EXPECT_EQ(kSData.frameSize, kSamplesPerFrame);

  size_t totalFramesRead = 0, samplesRead = 0;
  juce::AudioBuffer<float> buffer(kSData.numChannels, kSData.frameSize);
  while ((samplesRead = reader->readFrame(buffer)) > 0) {
    ASSERT_EQ(samplesRead, (size_t)kSData.frameSize);

    // Decoded samples should match the written 660Hz sine wave
    for (int i = 0; i < kSData.numChannels; ++i) {
      for (int j = 0; j < samplesRead; ++j) {
        ASSERT_NEAR(buffer.getSample(i, j),
                    sampleSine(660.f, totalFramesRead * kSData.frameSize + j,
                               kSData.sampleRate),
                    .0001f);
      }
    }
    ++totalFramesRead;
  }
}

// In a file with multiple mix presentations, decodes the mix presentation given
// the requested ID
TEST_F(IAMFFileReaderTest, multi_mix_2) {
  createIAMFFile2AE2MP(kReferenceFilePath);
  std::unique_ptr<IAMFFileReader> reader = IAMFFileReader::createIamfReader(
      kReferenceFilePath,
      {
          .requested_mix = {.mix_presentation_id = 0},
      },
      abortConstructionFlag);
  ASSERT_NE(reader, nullptr);

  const IAMFFileReader::StreamData kSData = reader->getStreamData();
  EXPECT_TRUE(kSData.valid);
  EXPECT_EQ(kSData.numChannels, Speakers::kStereo.getNumChannels());
  EXPECT_EQ(kSData.sampleRate, 16e3);
  EXPECT_EQ(kSData.frameSize, kSamplesPerFrame);

  size_t totalFramesRead = 0, samplesRead = 0;
  juce::AudioBuffer<float> buffer(kSData.numChannels, kSData.frameSize);
  while ((samplesRead = reader->readFrame(buffer)) > 0) {
    ASSERT_EQ(samplesRead, (size_t)kSData.frameSize);

    // Decoded samples should match the written 440Hz sine wave
    for (int i = 0; i < kSData.numChannels; ++i) {
      for (int j = 0; j < samplesRead; ++j) {
        ASSERT_NEAR(buffer.getSample(i, j),
                    sampleSine(440.f, totalFramesRead * kSData.frameSize + j,
                               kSData.sampleRate),
                    .0001f);
      }
    }
    ++totalFramesRead;
  }
}

// Construct a reader for a file with multiple mix presentations. Destroy the
// reader and construct one for the same file with a different layout
TEST_F(IAMFFileReaderTest, swap_mix) {
  createIAMFFile2AE2MP(kReferenceFilePath);
  std::unique_ptr<IAMFFileReader> reader =
      IAMFFileReader::createIamfReader(kReferenceFilePath);
  ASSERT_NE(reader, nullptr);

  const IAMFFileReader::StreamData kSData = reader->getStreamData();
  EXPECT_TRUE(kSData.valid);
  EXPECT_EQ(kSData.numChannels, Speakers::kStereo.getNumChannels());
  EXPECT_EQ(kSData.sampleRate, 16e3);
  EXPECT_EQ(kSData.frameSize, kSamplesPerFrame);

  const IAMFFileReader::Settings kSettings = {
      .requested_mix = {
          .output_layout =
              iamf_tools::api::OutputLayout::kItu2051_SoundSystemB_0_5_0}};
  reader = IAMFFileReader::createIamfReader(kReferenceFilePath, kSettings,
                                            abortConstructionFlag);
  ASSERT_NE(reader, nullptr);

  const IAMFFileReader::StreamData kSData2 = reader->getStreamData();
  EXPECT_TRUE(kSData2.valid);
  EXPECT_EQ(kSData2.numChannels, Speakers::k5Point1.getNumChannels());
  EXPECT_EQ(kSData2.sampleRate, 16e3);
  EXPECT_EQ(kSData2.frameSize, kSamplesPerFrame);
}

// Construct the reader for one given mix of a given file. Destroy the
// reader partway through the file. Recreate while requesting a different
// mix.
TEST_F(IAMFFileReaderTest, swap_reset_mix) {
  createIAMFFile2AE2MP(kReferenceFilePath);
  std::unique_ptr<IAMFFileReader> reader =
      IAMFFileReader::createIamfReader(kReferenceFilePath);
  ASSERT_NE(reader, nullptr);

  const IAMFFileReader::StreamData kSData = reader->getStreamData();
  EXPECT_TRUE(kSData.valid);
  EXPECT_EQ(kSData.numChannels, Speakers::kStereo.getNumChannels());
  EXPECT_EQ(kSData.sampleRate, 16e3);
  EXPECT_EQ(kSData.frameSize, kSamplesPerFrame);

  juce::AudioBuffer<float> buffer(kSData.numChannels, kSData.frameSize);
  reader->readFrame(buffer);

  const IAMFFileReader::Settings kSettings = {
      .requested_mix = {
          .output_layout =
              iamf_tools::api::OutputLayout::kItu2051_SoundSystemB_0_5_0}};
  reader = IAMFFileReader::createIamfReader(kReferenceFilePath, kSettings,
                                            abortConstructionFlag);
  ASSERT_NE(reader, nullptr);

  const IAMFFileReader::StreamData kSData2 = reader->getStreamData();
  EXPECT_TRUE(kSData2.valid);
  EXPECT_EQ(kSData2.numChannels, Speakers::k5Point1.getNumChannels());
  EXPECT_EQ(kSData2.sampleRate, 16e3);
  EXPECT_EQ(kSData2.frameSize, kSamplesPerFrame);
}

// Seek to a valid frame in the file forwards from the current frame
TEST_F(IAMFFileReaderTest, seek_valid) {
  createIAMFFile2AE2MP(kReferenceFilePath);
  std::unique_ptr<IAMFFileReader> reader =
      IAMFFileReader::createIamfReader(kReferenceFilePath);
  reader->indexFile(abortConstructionFlag);
  ASSERT_NE(reader, nullptr);

  const IAMFFileReader::StreamData kSData = reader->getStreamData();
  EXPECT_TRUE(kSData.valid);
  EXPECT_EQ(kSData.numChannels, 2);
  EXPECT_EQ(kSData.sampleRate, 16e3);
  EXPECT_EQ(kSData.frameSize, kSamplesPerFrame);

  // Seek every 10th frame examining correctness
  size_t samplesRead = 0;
  for (size_t frameIdx = 0; frameIdx < 250; frameIdx += 10) {
    juce::AudioBuffer<float> buffer(kSData.numChannels, kSData.frameSize);
    ASSERT_TRUE(reader->seekFrame(frameIdx));
    samplesRead = reader->readFrame(buffer);
    ASSERT_EQ(samplesRead, (size_t)kSData.frameSize);

    // Decoded samples should match the written 440Hz sine wave
    for (int i = 0; i < kSData.numChannels; ++i) {
      for (int j = 0; j < samplesRead; ++j) {
        EXPECT_NEAR(buffer.getSample(i, j),
                    sampleSine(440.f, frameIdx * kSData.frameSize + j,
                               kSData.sampleRate),
                    .0001f);
      }
    }
  }
}

// Seek to a valid frame in the file backwards from the current frame
TEST_F(IAMFFileReaderTest, seek_valid_backwards) {
  createIAMFFile2AE2MP(kReferenceFilePath);
  std::unique_ptr<IAMFFileReader> reader =
      IAMFFileReader::createIamfReader(kReferenceFilePath);
  ASSERT_NE(reader, nullptr);
  reader->indexFile(abortConstructionFlag);
  const IAMFFileReader::StreamData kSData = reader->getStreamData();
  EXPECT_TRUE(kSData.valid);
  EXPECT_EQ(kSData.numChannels, 2);
  EXPECT_EQ(kSData.sampleRate, 16e3);
  EXPECT_EQ(kSData.frameSize, kSamplesPerFrame);

  size_t totalFramesRead = 0, samplesRead = 0;
  juce::AudioBuffer<float> buffer(kSData.numChannels, kSData.frameSize);
  // Read first 10 frames
  for (int i = 0; i < 10; ++i) {
    samplesRead = reader->readFrame(buffer);
    ASSERT_EQ(samplesRead, (size_t)kSData.frameSize);
    ++totalFramesRead;
  }
  // Seek back to frame 5
  const size_t kSeekFrame = 5;
  ASSERT_TRUE(reader->seekFrame(kSeekFrame));
  // Read frame 5
  samplesRead = reader->readFrame(buffer);
  ASSERT_EQ(samplesRead, (size_t)kSData.frameSize);
  ++totalFramesRead;
  // Decoded samples should match the written 440Hz sine wave
  for (int i = 0; i < kSData.numChannels; ++i) {
    for (int j = 0; j < samplesRead; ++j) {
      ASSERT_NEAR(buffer.getSample(i, j),
                  sampleSine(440.f, kSeekFrame * kSData.frameSize + j,
                             kSData.sampleRate),
                  .0001f);
    }
  }
}

// Seek to an invalid frame past the end of the file
TEST_F(IAMFFileReaderTest, seek_invalid) {
  createIAMFFile2AE2MP(kReferenceFilePath);
  std::unique_ptr<IAMFFileReader> reader =
      IAMFFileReader::createIamfReader(kReferenceFilePath);
  reader->indexFile(abortConstructionFlag);
  ASSERT_NE(reader, nullptr);
  const IAMFFileReader::StreamData kSData = reader->getStreamData();
  EXPECT_TRUE(kSData.valid);
  EXPECT_EQ(kSData.numChannels, 2);
  EXPECT_EQ(kSData.sampleRate, 16e3);
  EXPECT_EQ(kSData.frameSize, kSamplesPerFrame);
  size_t totalFramesRead = 0, samplesRead = 0;
  juce::AudioBuffer<float> buffer(kSData.numChannels, kSData.frameSize);
  // Read first 10 frames
  for (int i = 0; i < 10; ++i) {
    samplesRead = reader->readFrame(buffer);
    ASSERT_EQ(samplesRead, (size_t)kSData.frameSize);
    ++totalFramesRead;
  }
  // Seek to invalid frame index
  ASSERT_FALSE(reader->seekFrame(1000));
}

// Reset the layout to a different speaker configuration without reindexing
TEST_F(IAMFFileReaderTest, reset_layout) {
  createIAMFFile2AE2MP(kReferenceFilePath);
  auto reader = IAMFFileReader::createIamfReader(kReferenceFilePath);
  ASSERT_NE(reader, nullptr);

  const IAMFFileReader::StreamData kInitialData = reader->getStreamData();
  EXPECT_TRUE(kInitialData.valid);
  EXPECT_EQ(kInitialData.numChannels, Speakers::kStereo.getNumChannels());
  EXPECT_EQ(kInitialData.playbackLayout, Speakers::kStereo);
  const size_t kOriginalFrameCount = kInitialData.numFrames;

  // Reset to 5.1 layout
  ASSERT_TRUE(reader->resetLayout(Speakers::k5Point1));

  const IAMFFileReader::StreamData kNewData = reader->getStreamData();
  EXPECT_TRUE(kNewData.valid);
  EXPECT_EQ(kNewData.numChannels, Speakers::k5Point1.getNumChannels());
  EXPECT_EQ(kNewData.playbackLayout, Speakers::k5Point1);
  // Frame count should be preserved
  EXPECT_EQ(kNewData.numFrames, kOriginalFrameCount);
  // Should reset to beginning of file
  EXPECT_EQ(kNewData.currentFrameIdx, 0);

  // Verify we can read frames with the new layout
  juce::AudioBuffer<float> buffer(kNewData.numChannels, kNewData.frameSize);
  size_t samplesRead = reader->readFrame(buffer);
  EXPECT_EQ(samplesRead, kNewData.frameSize);
}

// Decode a stereo IAMF file requesting binaural output. The decoder renders
// binaural from the stereo element; output should be 2-channel with kBinaural
// reported as the playback layout.
TEST_F(IAMFFileReaderTest, open_iamf_binaural) {
  createBasicIAMFFile(kReferenceFilePath);
  const IAMFFileReader::Settings kSettings = {
      .requested_mix = {.output_layout =
                            iamf_tools::api::OutputLayout::kIAMF_Binaural},
      .requested_profile_versions =
          {iamf_tools::api::ProfileVersion::kIamfBaseEnhancedProfile},
      .requested_output_sample_type =
          iamf_tools::api::OutputSampleType::kInt32LittleEndian,
  };
  std::unique_ptr<IAMFFileReader> reader = IAMFFileReader::createIamfReader(
      kReferenceFilePath, kSettings, abortConstructionFlag);
  ASSERT_NE(reader, nullptr);

  const IAMFFileReader::StreamData kSData = reader->getStreamData();
  EXPECT_TRUE(kSData.valid);
  EXPECT_EQ(kSData.numChannels, Speakers::kBinaural.getNumChannels());
  EXPECT_EQ(kSData.sampleRate, 48e3);
  EXPECT_EQ(kSData.frameSize, kSamplesPerFrame);
  EXPECT_EQ(kSData.playbackLayout, Speakers::kBinaural);
}

// Reset an existing reader's layout to binaural. Channel count and layout
// should update while the indexed frame count is preserved.
TEST_F(IAMFFileReaderTest, reset_layout_to_binaural) {
  createIAMFFile2AE2MP(kReferenceFilePath);
  auto reader = IAMFFileReader::createIamfReader(kReferenceFilePath);
  ASSERT_NE(reader, nullptr);
  reader->indexFile(abortConstructionFlag);

  const IAMFFileReader::StreamData kInitialData = reader->getStreamData();
  EXPECT_EQ(kInitialData.numChannels, Speakers::kStereo.getNumChannels());
  const size_t kOriginalNumFrames = kInitialData.numFrames;

  ASSERT_TRUE(reader->resetLayout(Speakers::kBinaural));

  const IAMFFileReader::StreamData kBinauralData = reader->getStreamData();
  EXPECT_TRUE(kBinauralData.valid);
  EXPECT_EQ(kBinauralData.numChannels, Speakers::kBinaural.getNumChannels());
  EXPECT_EQ(kBinauralData.playbackLayout, Speakers::kBinaural);
  EXPECT_EQ(kBinauralData.numFrames, kOriginalNumFrames);
  EXPECT_EQ(kBinauralData.currentFrameIdx, 0);

  // Verify frames can be read after the layout reset
  juce::AudioBuffer<float> buffer(kBinauralData.numChannels,
                                  kBinauralData.frameSize);
  EXPECT_GT(reader->readFrame(buffer), 0u);
}

// Test aborting construction during file indexing
TEST_F(IAMFFileReaderTest, abort_indexing) {
  createIAMFFile30SecStereo(kReferenceFilePath);
  std::atomic_bool earlyAbortFlag(false);

  std::unique_ptr<IAMFFileReader> reader = IAMFFileReader::createIamfReader(
      kReferenceFilePath, IAMFFileReader::kDefaultReaderSettings,
      earlyAbortFlag);

  earlyAbortFlag = true;
  const size_t kNumFrames = reader->indexFile(earlyAbortFlag);

  ASSERT_EQ(kNumFrames, -1);
}

// A path component over the OS name limit returns no reader instead of
// throwing filesystem_error.
TEST(IAMFFileReaderPath, over_long_component_returns_null_not_thrown) {
  const std::filesystem::path kLongPath =
      std::filesystem::temp_directory_path() / std::string(300, 'a') / "x.iamf";

  std::unique_ptr<IAMFFileReader> reader;
  EXPECT_NO_THROW(reader = IAMFFileReader::createIamfReader(kLongPath));
  EXPECT_EQ(reader, nullptr);
}
