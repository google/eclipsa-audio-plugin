/*
 * Copyright 2025 Google LLC
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#pragma once
#include <juce_data_structures/juce_data_structures.h>

#include <array>

#include "data_structures/src/AudioElement.h"
#include "data_structures/src/RepositoryItem.h"

// Persisted by value in saved sessions: WAV is the Room WAV export, so never
// renumber existing entries.
enum AudioFileFormat { IAMF = 0, WAV = 1, ADM = 2, BinauralWav = 3 };

struct AudioFileFormatOption {
  const char* label;
  AudioFileFormat format;
};

// The export formats offered in the renderer's format dropdown, in display
// order.
inline constexpr std::array<AudioFileFormatOption, 3>
    kSelectableAudioFileFormats{{{"IAMF", AudioFileFormat::IAMF},
                                 {"Binaural WAV", AudioFileFormat::BinauralWav},
                                 {"Room WAV", AudioFileFormat::WAV}}};

// File extension, including the leading dot, written by `format`.
inline juce::String getAudioFileFormatExtension(AudioFileFormat format) {
  return format == AudioFileFormat::IAMF ? ".iamf" : ".wav";
}

enum AudioCodec { LPCM = 0, FLAC = 1, OPUS = 2 };

// Classifies why an export failed, or warns about other export conditions.
// Set by FileOutputProcessor via FileExport::recordExportErrorIfUnset() as it
// progresses through an export, so failures/warnings propagate out of the
// audio processor into the data layer instead of only being logged. Only the
// first error/warning recorded during an export is kept -- later
// recordExportErrorIfUnset() calls are no-ops once any non-kNoError value is
// set. The values below are ordered to match the sequence these conditions
// are checked during an export (per-block write failures, then close/mux
// failures, then the duration-mismatch check), not by comparison of the
// values themselves.
enum ExportError {
  kNoError = 0,
  kInvalidExportPath = 1,
  kFileWriteFailed = 2,
  kPermissionDenied = 3,
  kMuxFailed = 4,
  kVideoLongerThanAudio = 5,
  kAudioLongerThanVideo = 6,
  kYouTubeDurationExceeded = 7,
  kYouTubeSizeExceeded = 8
};

// Using a macro here to help minimize the amount of code
//  If we need custom getters/setters we can
//  break this macro up into variable creation and getter/setter creation
//  and then only define the getter/setter when default getter/setters are
//  needed
#define EXPORT_VALUE(type, x, y)          \
 private:                                 \
  type x##_;                              \
                                          \
 public:                                  \
  void set##y(const type x) { x##_ = x; } \
  type get##y() const { return x##_; }    \
  inline static const juce::Identifier k##y{#x};

enum FileProfile { SIMPLE, BASE, BASE_ENHANCED };

class FileProfileHelper {
 public:
  // Helper function to determine the number of channels in a profile
  static int profileChannels(FileProfile profile) {
    switch (profile) {
      case SIMPLE:
        return 16;
      case BASE:
        return 18;
      case BASE_ENHANCED:
        return 28;
    }
  }

  // Helper function to determine the number of audio elements in a profile
  static int profileAudioElements(FileProfile profile) {
    switch (profile) {
      case SIMPLE:
        return 1;
      case BASE:
        return 2;
      case BASE_ENHANCED:
        return 28;
    }
  }

  // The minimum profile for a session's audio elements and their channels.
  static FileProfile minimumProfile(
      juce::OwnedArray<AudioElement>& audioElements) {
    int numChannels = 0;
    for (const AudioElement* audioElement : audioElements) {
      numChannels += audioElement->getChannelCount();
    }
    return minimumProfile(numChannels, audioElements);
  }

  // Helper function to determine the minimum profile for a given number of
  // channels and audio elements
  static FileProfile minimumProfile(
      int numChannels, juce::OwnedArray<AudioElement>& audioElements) {
    for (int i = 0; i < audioElements.size(); ++i) {
      // Check if this audio element is an extended audio element
      if (audioElements[i]->getChannelConfig().isExpandedLayout()) {
        return BASE_ENHANCED;
      }
    }
    if (numChannels <= 16 && audioElements.size() <= 1) {
      return SIMPLE;
    } else if (numChannels <= 18 && audioElements.size() <= 2) {
      return BASE;
    } else {
      return BASE_ENHANCED;
    }
  }
};

class FileExport final : public RepositoryItemBase {
 public:
  FileExport();
  FileExport(juce::int64 startSampleIdx, juce::int64 endSampleIdx,
             juce::String exportFile, juce::String exportFolder,
             AudioFileFormat audioFileFormat, AudioCodec audioCodec,
             int bitDepth, int sampleRate, bool exportAudioElements,
             bool exportAudio, bool exportVideo, juce::String videoSource,
             juce::String videoExportFolder, bool manualExport,
             FileProfile profile, int flac_compression_level,
             int opus_total_bitrate, int lpcm_sample_size, bool exportCompleted,
             juce::String securityBookmark);

  ~FileExport() = default;

  static FileExport fromTree(const juce::ValueTree tree);
  virtual juce::ValueTree toValueTree() const override;

  // Checks if the file's parent directory exists. Checks source file existence
  // if indicated. Returns false, without throwing, when the check itself fails.
  static bool validateFilePath(const std::filesystem::path& path,
                               const bool sourceFile);

  static juce::String expandTildePath(const juce::String& path);

  inline static const juce::Identifier kTreeType{"file_export"};

 private:
  EXPORT_VALUE(juce::int64, startSampleIdx, StartSampleIdx);
  EXPORT_VALUE(juce::int64, endSampleIdx, EndSampleIdx);
  EXPORT_VALUE(juce::String, exportFile, ExportFile);
  EXPORT_VALUE(juce::String, exportFolder, ExportFolder);
  EXPORT_VALUE(AudioFileFormat, audioFileFormat, AudioFileFormat);
  EXPORT_VALUE(AudioCodec, audioCodec, AudioCodec);
  EXPORT_VALUE(int, bitDepth, BitDepth);
  EXPORT_VALUE(int, sampleRate, SampleRate);
  EXPORT_VALUE(bool, exportAudioElements, ExportAudioElements);
  EXPORT_VALUE(bool, exportAudio, ExportAudio);
  EXPORT_VALUE(bool, exportVideo, ExportVideo);
  EXPORT_VALUE(juce::String, videoSource, VideoSource);
  EXPORT_VALUE(juce::String, videoExportFolder, VideoExportFolder);
  EXPORT_VALUE(bool, manualExport, ManualExport);
  EXPORT_VALUE(FileProfile, profile, Profile);
  EXPORT_VALUE(int, flac_compression_level, FlacCompressionLevel);
  EXPORT_VALUE(int, opus_total_bitrate, OpusTotalBitrate);
  EXPORT_VALUE(int, lpcm_sample_size, LPCMSampleSize);
  EXPORT_VALUE(juce::int64, sample_tally, SampleTally);
  EXPORT_VALUE(bool, exportCompleted, ExportCompleted);
  EXPORT_VALUE(juce::String, securityBookmark, SecurityBookmark);
  EXPORT_VALUE(ExportError, exportError, ExportError);

 public:
  // Records newError only if no error/warning has been recorded yet for this
  // export -- the first call wins; every subsequent call is a no-op until
  // the next export resets exportError_ back to kNoError. Returns whether
  // newError was recorded, so callers can skip an unnecessary repository
  // update when nothing changed.
  bool recordExportErrorIfUnset(ExportError newError) {
    if (exportError_ == kNoError) {
      exportError_ = newError;
      return true;
    }
    return false;
  }
};
