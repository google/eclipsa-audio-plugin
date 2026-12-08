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

#include "FileOutputProcessor.h"

#include <logger/logger.h>

#include <algorithm>
#include <string>

#include "WriteFailureClassifier.h"
#include "data_repository/implementation/FilePlaybackRepository.h"
#include "data_structures/src/AudioElement.h"
#include "data_structures/src/FileExport.h"
#include "data_structures/src/FilePlayback.h"
#include "iamf_export_utils/IAMFExportUtil.h"

// Delegates to the shared classifier (WriteFailureClassifier.h) so every
// writer path (IAMF, per-audio-element WAV, direct WAV export) classifies
// failures the same way. Kept as a member for existing callers/tests.
ExportError FileOutputProcessor::classifyWriteFailure(
    const juce::String& path) {
  return ::classifyWriteFailure(path);
}

//==============================================================================
FileOutputProcessor::FileOutputProcessor(
    FileExportRepository& fileExportRepository,
    FilePlaybackRepository& filePlaybackRepository,
    AudioElementRepository& audioElementRepository,
    MixPresentationRepository& mixPresentationRepository,
    MixPresentationLoudnessRepository& mixPresentationLoudnessRepository,
    RoomSetupRepository& roomSetupRepository,
    const YouTubeExportLimits::Limits& youTubeLimits)
    : ProcessorBase(),
      performingRender_(false),
      fileExportRepository_(fileExportRepository),
      fpbr_(filePlaybackRepository),
      audioElementRepository_(audioElementRepository),
      mixPresentationRepository_(mixPresentationRepository),
      mixPresentationLoudnessRepository_(mixPresentationLoudnessRepository),
      roomSetupRepository_(roomSetupRepository),
      youTubeLimits_(youTubeLimits),
      securityScopedHandle_(nullptr) {}

FileOutputProcessor::~FileOutputProcessor() {
  stopSecurityScopedAccess(securityScopedHandle_);
  securityScopedHandle_ = nullptr;
}

//==============================================================================
const juce::String FileOutputProcessor::getName() const {
  return {"FileOutput"};
}
//==============================================================================
void FileOutputProcessor::prepareToPlay(const double sampleRate,
                                        const int samplesPerBlock) {
  FileExport configParams = fileExportRepository_.get();
  if (configParams.getSampleRate() != sampleRate) {
    LOG_ANALYTICS(0, "FileOutputProcessor sample rate changed to " +
                         std::to_string(sampleRate));
    configParams.setSampleRate(sampleRate);
    fileExportRepository_.update(configParams);
  }
  numSamples_ = samplesPerBlock;
  sampleTally_ = 0;
  framesWritten_ = 0;
  sampleRate_ = sampleRate;
}

void FileOutputProcessor::setNonRealtime(const bool isNonRealtime) noexcept {
  // Bouncing in DAW and currently rendering || not bouncing and not rendering
  if (isNonRealtime == performingRender_) {
    return;
  }

  FileExport config = fileExportRepository_.get();
  // Initialize the writer if we are rendering in offline mode
  if (!performingRender_) {
    if ((config.getAudioFileFormat() == AudioFileFormat::IAMF) &&
        (config.getExportAudio())) {
      initializeFileExport(config);
    }
    return;
  }

  // Stop rendering if we are switching back to online mode
  if (performingRender_) {
    closeFileExport(config);
    performingRender_ = false;
  }
}

void FileOutputProcessor::processBlock(juce::AudioBuffer<float>& buffer,
                                       juce::MidiBuffer& midiMessages) {
  juce::ignoreUnused(midiMessages);

  if (!(shouldBufferBeWritten(buffer))) {
    // If we are not performing a render or the buffer is empty, do not write
    return;
  }
  framesWritten_ += buffer.getNumSamples();

  // Process audio elements individually as Wav files
  for (int i = 0; i < iamfWavFileWriters_.size(); ++i) {
    if (!iamfWavFileWriters_[i]->write(buffer)) {
      // A per-audio-element frame write failed mid-export (e.g. disk full,
      // WAV size limit exceeded). Record it unless a more specific error is
      // already on record, mirroring the guard used for the IAMF path below.
      FileExport config = fileExportRepository_.get();
      if (config.recordExportErrorIfUnset(kFileWriteFailed)) {
        fileExportRepository_.update(config);
      }
    }
  }

  // Process IAMF File
  if (iamfFileWriter_ && !iamfFileWriter_->writeFrame(buffer)) {
    // A frame write failed mid-export (e.g. disk full). Record it unless a
    // more specific error is already on record, mirroring the guard used at
    // close-time and mux-time in closeFileExport.
    FileExport config = fileExportRepository_.get();
    if (config.recordExportErrorIfUnset(kFileWriteFailed)) {
      fileExportRepository_.update(config);
    }
  }
}

//==============================================================================
void FileOutputProcessor::initializeFileExport(FileExport& config) {
  LOG_ANALYTICS(0, "Beginning .iamf file export");
  securityScopedHandle_ =
      startSecurityScopedAccess(config.getSecurityBookmark().toStdString());
  LOG_DEBUG(0, "FileOutputProcessor: Starting security scoped access");
  performingRender_ = true;
  startSampleIdx_ = config.getStartSampleIdx();
  endSampleIdx_ = config.getEndSampleIdx();
  sampleRate_ = config.getSampleRate();
  sampleTally_ = 0;
  framesWritten_ = 0;

  // Set the sample tally in the configuration for FLAC encoding
  config.setSampleTally(sampleTally_);
  // Every export begins from a clean slate.
  config.setExportError(kNoError);
  fileExportRepository_.update(config);
  // Reset the playback processor to stop any ongoing playback
  FilePlayback fpb = fpbr_.get();
  fpb.setPlaybackFile("");
  fpb.setPlaybackCommand(FilePlayback::PlaybackCommand::kPause);
  fpbr_.update(fpb);

  iamfWavFileWriters_.clear();
  iamfFileWriter_ = nullptr;
  youTubeStopped_ = false;
  youTubeFrameCap_ = 0;
  if (isYouTubeProfile(roomSetupRepository_.get().getExportProfile())) {
    youTubeFrameCap_ = static_cast<juce::int64>(youTubeLimits_.maxDurationSec *
                                                config.getSampleRate());
    const ExportError kLimitError = checkYouTubeLimitsBeforeRender(config);
    if (kLimitError != kNoError) {
      // performingRender_ stays true, so closeFileExport still runs and
      // stops security-scoped access; with no writers it has nothing to mux.
      LOG_WARNING(0, "FileOutputProcessor: export exceeds YouTube limits.");
      youTubeStopped_ = true;
      recordExportError(kLimitError);
      return;
    }
  }

  // To create the IAMF file, create a list of all the audio element wav
  // files to be created
  juce::OwnedArray<AudioElement> audioElements;
  audioElementRepository_.getAll(audioElements);
  iamfWavFileWriters_.reserve(audioElements.size());
  for (int i = 0; i < audioElements.size(); i++) {
    const juce::String kElemName =
        juce::File::createLegalFileName(audioElements[i]->getName());
    const juce::String kWavFilePath =
        config.getExportFile() + "_" + kElemName + ".wav";

    iamfWavFileWriters_.emplace_back(new AudioElementFileWriter(
        kWavFilePath, config.getSampleRate(), config.getBitDepth(),
        config.getAudioCodec(), *audioElements[i]));
  }

  const juce::String kIamfPath = config.getExportFile();
  if (FileExport::validateFilePath(
          FileExport::expandTildePath(kIamfPath).toStdString(), false)) {
    // Create an IAMF file writer to perform the file writing
    iamfFileWriter_ = std::make_unique<IAMFFileWriter>(
        fileExportRepository_, audioElementRepository_,
        mixPresentationRepository_, mixPresentationLoudnessRepository_,
        numSamples_, config.getSampleRate());

    // Open the file for writing
    bool openSuccess = iamfFileWriter_->open(kIamfPath.toStdString());
    if (!openSuccess) {
      iamfFileWriter_ = nullptr;
      LOG_ERROR(0, "IAMF File Writer: Failed to open file for writing: " +
                       kIamfPath.toStdString());
      config.setExportError(classifyWriteFailure(kIamfPath));
      fileExportRepository_.update(config);
    }
  } else {
    LOG_WARNING(
        0, "FileOutputProcessor: Cannot write IAMF data to an invalid path.");
    config.setExportError(kInvalidExportPath);
    fileExportRepository_.update(config);
  }

  // Check the per-audio-element WAV writers for open failures (invalid or
  // oversized element-name-derived filename, permission denied, disk full).
  // Runs after the IAMF checks above so an IAMF-path error always wins --
  // the guard below only ever records the first error of the export.
  for (const auto& writer : iamfWavFileWriters_) {
    if (!writer->isOpen()) {
      LOG_ERROR(0,
                "FileOutputProcessor: Failed to open per-audio-element WAV "
                "file for writing: " +
                    writer->getFilePath());
      FileExport freshConfig = fileExportRepository_.get();
      if (freshConfig.recordExportErrorIfUnset(
              classifyWriteFailure(juce::String(writer->getFilePath())))) {
        fileExportRepository_.update(freshConfig);
      }
    }
  }
}

void FileOutputProcessor::closeFileExport(const FileExport& config) {
  LOG_ANALYTICS(0, "closing writers and exporting IAMF file");
  // close the output file, since rendering is completed
  for (const auto& writer : iamfWavFileWriters_) {
    if (!writer->close()) {
      // The writer was opened successfully but failed to close/flush -- an
      // unreported write failure. Only escalate if nothing more specific has
      // already been recorded earlier in this export (mirrors the IAMF close
      // guard just below).
      FileExport freshConfig = fileExportRepository_.get();
      if (freshConfig.recordExportErrorIfUnset(kFileWriteFailed)) {
        fileExportRepository_.update(freshConfig);
      }
    }
  }

  // If muxing is enabled and audio export was successful, mux the audio and
  // video files.
  const bool kHadIamfWriter = iamfFileWriter_ != nullptr;
  const bool kIamfExported = iamfFileWriter_ ? iamfFileWriter_->close() : false;
  if (kHadIamfWriter && !kIamfExported) {
    // The writer was opened successfully but failed to close/finalize --
    // an unreported write failure. Only escalate if nothing more specific
    // has already been recorded earlier in this export.
    FileExport freshConfig = fileExportRepository_.get();
    if (freshConfig.recordExportErrorIfUnset(kFileWriteFailed)) {
      fileExportRepository_.update(freshConfig);
    }
  }
  // Under YouTube, a finished file over the size limit is not muxed.
  if (kIamfExported && youTubeFrameCap_ > 0 && !youTubeStopped_) {
    const FileExport kConfig = fileExportRepository_.get();
    std::int64_t bytes =
        juce::File(FileExport::expandTildePath(kConfig.getExportFile()))
            .getSize();
    if (shouldMuxVideo(kConfig)) {
      bytes += juce::File(kConfig.getVideoSource()).getSize();
    }
    if (YouTubeExportLimits::check(-1.0, bytes, youTubeLimits_) != kNoError) {
      youTubeStopped_ = true;
      recordExportError(kYouTubeSizeExceeded);
    }
  }

  if (kIamfExported && !youTubeStopped_ &&
      shouldMuxVideo(fileExportRepository_.get())) {
    double videoDurationSec = -1.0;
    const bool kMuxIamfSuccess = IAMFExportHelper::muxIAMF(
        fileExportRepository_.get(), &videoDurationSec);

    if (!kMuxIamfSuccess) {
      LOG_WARNING(0,
                  "IAMF Muxing: Failed to mux IAMF file with provided video.");
      FileExport freshConfig = fileExportRepository_.get();
      if (freshConfig.recordExportErrorIfUnset(kMuxFailed)) {
        fileExportRepository_.update(freshConfig);
      }
    }

    // Only run the mismatch check when the mux above succeeded. If it
    // failed, kMuxFailed is already on record, and videoDurationSec may
    // hold a duration muxVideo() read from the destination file before one
    // of its own later failure points (final rename, track-count
    // verification, etc.) -- gating here avoids acting on a duration read
    // from a mux that did not actually complete.
    if (kMuxIamfSuccess) {
      checkAudioVideoDurationMismatch(videoDurationSec);
    }
  }

  if (!config.getExportAudioElements()) {
    // Delete the extraneuos audio element files
    for (auto& writer : iamfWavFileWriters_) {
      juce::File audioElementFile(writer->getFilePath());
      audioElementFile.deleteFile();
    }
  }
  iamfWavFileWriters_.clear();

  // Mark export as completed
  const FileExport kExport = fileExportRepository_.get();
  FilePlayback fpb = fpbr_.get();
  fpb.setPlaybackFile(kExport.getExportFile());
  fpb.setPlaybackCommand(FilePlayback::PlaybackCommand::kPause);
  fpbr_.update(fpb);

  LOG_DEBUG(0, "FileOutputProcessor: Stopping security scoped access");
  stopSecurityScopedAccess(securityScopedHandle_);
  securityScopedHandle_ = nullptr;
}

void FileOutputProcessor::checkAudioVideoDurationMismatch(
    double videoDurationSec) {
  // Note: framesWritten_ == 0 is intentionally NOT gated out here -- only
  // sampleRate_ > 0 is required. This is defense-in-depth for a
  // hypothetical future codec path that completes a zero-frame mux; today, a
  // zero-frame export always fails the mux outright (kMuxFailed) before this
  // function is ever reached (see
  // FileOutputTests.mux_zero_frame_export_fails_mux_not_silently_skips), so
  // the framesWritten_ == 0 case is not actually exercised via this branch in
  // practice.
  if (!(sampleRate_ > 0)) {
    return;
  }
  // Failure tolerance is reasonably large to avoid false positives as 0.5s of
  // silence is unlikely to be noticed and video/audio recordings seem to often
  // have a mismatch of ~2-10 frames, which is ~0.05-0.2s at 48kHz.
  constexpr double kDurationMismatchToleranceSec = 0.5;
  const double kAudioDurationSec =
      static_cast<double>(framesWritten_) / sampleRate_;
  if (videoDurationSec <= 0.0) {
    return;
  }
  FileExport freshConfig = fileExportRepository_.get();
  ExportError mismatchError = kNoError;
  if (videoDurationSec > kAudioDurationSec + kDurationMismatchToleranceSec) {
    mismatchError = kVideoLongerThanAudio;
  } else if (kAudioDurationSec >
             videoDurationSec + kDurationMismatchToleranceSec) {
    mismatchError = kAudioLongerThanVideo;
  }
  if (mismatchError != kNoError &&
      freshConfig.recordExportErrorIfUnset(mismatchError)) {
    LOG_WARNING(0,
                "FileOutputProcessor: Audio/video duration mismatch -- "
                "audio: " +
                    std::to_string(kAudioDurationSec) +
                    "s, video: " + std::to_string(videoDurationSec) + "s (" +
                    std::string(mismatchError == kVideoLongerThanAudio
                                    ? "video longer than audio"
                                    : "audio longer than video") +
                    ").");
    fileExportRepository_.update(freshConfig);
  }
}

bool FileOutputProcessor::shouldBufferBeWritten(
    const juce::AudioBuffer<float>& buffer) {
  if (!performingRender_ || buffer.getNumSamples() < 1 || youTubeStopped_) {
    return false;
  }

  const juce::int64 currentSample = sampleTally_;
  sampleTally_ += buffer.getNumSamples();

  // No range specified — write everything
  if (startSampleIdx_ <= 0 && endSampleIdx_ <= 0) {
    return withinYouTubeFrameCap(buffer);
  }

  // Skip if buffer starts before the requested start sample
  if (startSampleIdx_ > 0 && currentSample < startSampleIdx_) {
    return false;
  }

  // Skip if buffer starts at or past the requested end sample
  if (endSampleIdx_ > 0 && currentSample >= endSampleIdx_) {
    return false;
  }

  return withinYouTubeFrameCap(buffer);
}

bool FileOutputProcessor::withinYouTubeFrameCap(
    const juce::AudioBuffer<float>& buffer) {
  if (youTubeFrameCap_ <= 0 ||
      framesWritten_ + buffer.getNumSamples() <= youTubeFrameCap_) {
    return true;
  }
  youTubeStopped_ = true;
  recordExportError(kYouTubeDurationExceeded);
  return false;
}

ExportError FileOutputProcessor::checkYouTubeLimitsBeforeRender(
    const FileExport& config) const {
  const double kSampleRate = config.getSampleRate();
  double rangeSec = -1.0;
  if (endSampleIdx_ > 0 && kSampleRate > 0) {
    rangeSec = static_cast<double>(endSampleIdx_ -
                                   std::max<juce::int64>(startSampleIdx_, 0)) /
               kSampleRate;
  }
  double videoSec = -1.0;
  std::int64_t videoBytes = 0;
  if (shouldMuxVideo(config)) {
    videoSec =
        IAMFExportHelper::getMediaDurationSeconds(config.getVideoSource());
    videoBytes = juce::File(config.getVideoSource()).getSize();
  }

  if (YouTubeExportLimits::check(std::max(rangeSec, videoSec), -1,
                                 youTubeLimits_) != kNoError) {
    return kYouTubeDurationExceeded;
  }

  const double kAudioSec = rangeSec > 0 ? rangeSec : videoSec;
  if (kAudioSec <= 0) {
    return kNoError;
  }
  juce::OwnedArray<AudioElement> audioElements;
  audioElementRepository_.getAll(audioElements);
  int channels = 0;
  for (const AudioElement* element : audioElements) {
    channels += element->getChannelCount();
  }
  double audioBytes = 0.0;
  switch (config.getAudioCodec()) {
    case AudioCodec::OPUS:
      audioBytes = config.getOpusTotalBitrate() / 8.0 * kAudioSec;
      break;
    case AudioCodec::FLAC:
      // Uncompressed size, an upper bound for FLAC.
      audioBytes =
          channels * kSampleRate * kAudioSec * config.getBitDepth() / 8.0;
      break;
    case AudioCodec::LPCM:
    default:
      audioBytes =
          channels * kSampleRate * kAudioSec * config.getLPCMSampleSize() / 8.0;
      break;
  }
  return YouTubeExportLimits::check(
      -1.0, videoBytes + static_cast<std::int64_t>(audioBytes), youTubeLimits_);
}

bool FileOutputProcessor::shouldMuxVideo(const FileExport& config) {
  return config.getExportVideo() &&
         config.getAudioFileFormat() == AudioFileFormat::IAMF;
}

void FileOutputProcessor::recordExportError(const ExportError error) {
  FileExport config = fileExportRepository_.get();
  if (config.recordExportErrorIfUnset(error)) {
    fileExportRepository_.update(config);
  }
}
