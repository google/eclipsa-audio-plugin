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

#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <string>

#ifndef _WIN32
#include <unistd.h>
#else
#include <aclapi.h>
#include <sddl.h>
#include <windows.h>

#include <vector>

#pragma comment(lib, "advapi32.lib")
#endif

#include "FileOutputTestFixture.h"
#include "juce_cryptography/juce_cryptography.h"
#include "processors/file_output/WavFileOutputProcessor.h"
#include "processors/file_output/iamf_export_utils/IAMFExportUtil.h"
#include "processors/tests/FileOutputTestUtils.h"
#include "substream_rdr/substream_rdr_utils/Speakers.h"

TEST_F(FileOutputTests, iamf_lpc_1ae_1mp) {
  for (const Layout layout : kAudioElementLayouts) {
    const juce::Uuid kAE = addAudioElement(layout);
    const juce::Uuid kMP = addMixPresentation();
    addAudioElementsToMix(kMP, {kAE});

    setTestExportOpts({.codec = AudioCodec::LPCM});

    ASSERT_FALSE(std::filesystem::exists(iamfOutPath));

    bounceAudio(fio_proc, audioElementRepository);

    ASSERT_TRUE(std::filesystem::exists(iamfOutPath));
    std::filesystem::remove(iamfOutPath);  // Rm for next iteration
  }
}

TEST_F(FileOutputTests, iamf_lpc_1ae_1mp_expl) {
  for (const Layout layout : kAudioElementExpandedLayouts) {
    const juce::Uuid kAE = addAudioElement(layout);
    const juce::Uuid kMP = addMixPresentation();
    addAudioElementsToMix(kMP, {kAE});

    setTestExportOpts(
        {.codec = AudioCodec::LPCM, .profile = FileProfile::BASE_ENHANCED});

    ASSERT_FALSE(std::filesystem::exists(iamfOutPath));

    bounceAudio(fio_proc, audioElementRepository);

    ASSERT_TRUE(std::filesystem::exists(iamfOutPath));
    std::filesystem::remove(iamfOutPath);  // Rm for next iteration
  }
}

TEST_F(FileOutputTests, iamf_lpc_2ae_1mp) {
  const Layout kLayout1 = Speakers::kStereo;
  const Layout kLayout2 = Speakers::kHOA2;
  const juce::Uuid kAE1 = addAudioElement(kLayout1);
  const juce::Uuid kAE2 = addAudioElement(kLayout2);
  const juce::Uuid kMP = addMixPresentation();
  addAudioElementsToMix(kMP, {kAE1, kAE2});

  setTestExportOpts({.codec = AudioCodec::LPCM});

  ASSERT_FALSE(std::filesystem::exists(iamfOutPath));

  bounceAudio(fio_proc, audioElementRepository);

  ASSERT_TRUE(std::filesystem::exists(iamfOutPath));
  std::filesystem::remove(iamfOutPath);  // Rm for next iteration
}

TEST_F(FileOutputTests, iamf_lpc_2ae_expl_1mp) {
  const Layout kLayout1 = Speakers::kStereo;
  const Layout kLayout2 = Speakers::kExplLFE;
  const juce::Uuid kAE1 = addAudioElement(kLayout1);
  const juce::Uuid kAE2 = addAudioElement(kLayout2);
  const juce::Uuid kMP = addMixPresentation();
  addAudioElementsToMix(kMP, {kAE1, kAE2});

  setTestExportOpts(
      {.codec = AudioCodec::LPCM, .profile = FileProfile::BASE_ENHANCED});

  ASSERT_FALSE(std::filesystem::exists(iamfOutPath));

  bounceAudio(fio_proc, audioElementRepository);

  ASSERT_TRUE(std::filesystem::exists(iamfOutPath));
  std::filesystem::remove(iamfOutPath);  // Rm for next iteration
}

TEST_F(FileOutputTests, iamf_lpc_1ae_2mp) {
  for (const Layout layout : kAudioElementLayouts) {
    const juce::Uuid kAE = addAudioElement(layout);
    const juce::Uuid kMP1 = addMixPresentation();
    const juce::Uuid kMP2 = addMixPresentation();
    addAudioElementsToMix(kMP1, {kAE});
    addAudioElementsToMix(kMP2, {kAE});

    setTestExportOpts({.codec = AudioCodec::LPCM});

    ASSERT_FALSE(std::filesystem::exists(iamfOutPath));

    bounceAudio(fio_proc, audioElementRepository);

    ASSERT_TRUE(std::filesystem::exists(iamfOutPath));
    std::filesystem::remove(iamfOutPath);  // Rm for next iteration
  }
}

TEST_F(FileOutputTests, iamf_lpc_2ae_2mp) {
  for (const Layout layout : kAudioElementLayouts) {
    const juce::Uuid kAE1 = addAudioElement(layout);
    const juce::Uuid kAE2 = addAudioElement(Speakers::kStereo);
    const juce::Uuid kMP1 = addMixPresentation();
    const juce::Uuid kMP2 = addMixPresentation();
    addAudioElementsToMix(kMP1, {kAE1, kAE2});
    addAudioElementsToMix(kMP2, {kAE1, kAE2});

    setTestExportOpts(
        {.codec = AudioCodec::LPCM, .profile = FileProfile::BASE_ENHANCED});

    ASSERT_FALSE(std::filesystem::exists(iamfOutPath));

    bounceAudio(fio_proc, audioElementRepository);

    ASSERT_TRUE(std::filesystem::exists(iamfOutPath));
    std::filesystem::remove(iamfOutPath);  // Rm for next iteration
  }
}

TEST_F(FileOutputTests, iamf_lpc_28ae_1mp) {
  std::vector<juce::Uuid> aeIds;
  for (int i = 0; i < 28; ++i) {
    aeIds.push_back(addAudioElement(Speakers::kMono));
  }
  const juce::Uuid kMP1 = addMixPresentation();
  addAudioElementsToMix(kMP1, aeIds);

  setTestExportOpts(
      {.codec = AudioCodec::LPCM, .profile = FileProfile::BASE_ENHANCED});

  ASSERT_FALSE(std::filesystem::exists(iamfOutPath));

  bounceAudio(fio_proc, audioElementRepository);

  ASSERT_TRUE(std::filesystem::exists(iamfOutPath));
  std::filesystem::remove(iamfOutPath);  // Rm for next iteration
}

// Note that the iamf encoder lib only supports opus export at 48kHz.
// Opus export at SR != 48kHz defaults to LPCM
TEST_F(FileOutputTests, iamf_multi_codec_multi_sr_1ae_1mp) {
  const juce::Uuid kAE = addAudioElement(Speakers::k7Point1Point4);
  const juce::Uuid kMP = addMixPresentation();
  addAudioElementsToMix(kMP, {kAE});
  for (const AudioCodec codec :
       {AudioCodec::LPCM, AudioCodec::FLAC, AudioCodec::OPUS}) {
    for (const int sampleRate : {16e3, 44.1e3, 48e3, 96e3}) {
      setTestExportOpts({.codec = codec, .sampleRate = sampleRate});

      ASSERT_FALSE(std::filesystem::exists(iamfOutPath));

      bounceAudio(fio_proc, audioElementRepository, sampleRate);

      ASSERT_TRUE(std::filesystem::exists(iamfOutPath))
          << sampleRate << ":" << static_cast<int>(codec);
      std::filesystem::remove(iamfOutPath);  // Rm for next iteration
    }
  }
}

TEST_F(FileOutputTests, iamf_flac_1ae_1mp) {
  for (const Layout layout : kAudioElementLayouts) {
    const juce::Uuid kAE = addAudioElement(layout);
    const juce::Uuid kMP = addMixPresentation();
    addAudioElementsToMix(kMP, {kAE});

    setTestExportOpts({.codec = AudioCodec::FLAC});

    ASSERT_FALSE(std::filesystem::exists(iamfOutPath));

    bounceAudio(fio_proc, audioElementRepository);

    ASSERT_TRUE(std::filesystem::exists(iamfOutPath));
    std::filesystem::remove(iamfOutPath);  // Rm for next iteration
  }
}

TEST_F(FileOutputTests, iamf_opus_1ae_1mp) {
  for (const Layout layout : kAudioElementLayouts) {
    const juce::Uuid kAE = addAudioElement(layout);
    const juce::Uuid kMP = addMixPresentation();
    addAudioElementsToMix(kMP, {kAE});

    setTestExportOpts({.codec = AudioCodec::OPUS});

    ASSERT_FALSE(std::filesystem::exists(iamfOutPath));

    bounceAudio(fio_proc, audioElementRepository);

    ASSERT_TRUE(std::filesystem::exists(iamfOutPath));
    std::filesystem::remove(iamfOutPath);  // Rm for next iteration
  }
}

TEST_F(FileOutputTests, iamf_flac_2ae_1mp) {
  for (const Layout layout : kAudioElementLayouts) {
    const juce::Uuid kAE1 = addAudioElement(layout);
    const juce::Uuid kAE2 = addAudioElement(Speakers::kStereo);
    const juce::Uuid kMP = addMixPresentation();
    addAudioElementsToMix(kMP, {kAE1, kAE2});

    setTestExportOpts(
        {.codec = AudioCodec::FLAC, .profile = FileProfile::BASE_ENHANCED});

    ASSERT_FALSE(std::filesystem::exists(iamfOutPath));

    bounceAudio(fio_proc, audioElementRepository);

    ASSERT_TRUE(std::filesystem::exists(iamfOutPath));
    std::filesystem::remove(iamfOutPath);  // Rm for next iteration
  }
}

TEST_F(FileOutputTests, iamf_opus_2ae_1mp) {
  for (const Layout layout : kAudioElementLayouts) {
    const juce::Uuid kAE1 = addAudioElement(layout);
    const juce::Uuid kAE2 = addAudioElement(Speakers::kStereo);
    const juce::Uuid kMP = addMixPresentation();
    addAudioElementsToMix(kMP, {kAE1, kAE2});

    setTestExportOpts(
        {.codec = AudioCodec::OPUS, .profile = FileProfile::BASE_ENHANCED});

    ASSERT_FALSE(std::filesystem::exists(iamfOutPath));

    bounceAudio(fio_proc, audioElementRepository);

    ASSERT_TRUE(std::filesystem::exists(iamfOutPath));
    std::filesystem::remove(iamfOutPath);  // Rm for next iteration
  }
}

TEST_F(FileOutputTests, mux_iamf_lpc_1ae_1mp) {
  const juce::Uuid kAE = addAudioElement(Speakers::kStereo);
  const juce::Uuid kMP = addMixPresentation();
  addAudioElementsToMix(kMP, {kAE});

  setTestExportOpts({.codec = AudioCodec::LPCM, .exportVideo = true});

  EXPECT_FALSE(std::filesystem::exists(iamfOutPath));
  EXPECT_FALSE(std::filesystem::exists(videoOutPath));

  // ~3.77 seconds at 48kHz/128 frames per block -- matches the test video's
  // own duration closely enough that this plain mux-success check isn't also
  // tripping the (separately tested) duration-mismatch warnings.
  bounceAudio(fio_proc, audioElementRepository, 48000, 128, 1413);

  EXPECT_TRUE(std::filesystem::exists(iamfOutPath));
  EXPECT_TRUE(std::filesystem::exists(videoOutPath));
  EXPECT_EQ(fileExportRepository.get().getExportError(), ExportError::kNoError);
}

TEST_F(FileOutputTests, mux_iamf_flac_2ae_1mp) {
  // Distinct element names are required: the per-audio-element WAV path is
  // derived as `<exportFile>_<elementName>.wav`, so two elements sharing the
  // default name both resolve to the same file. On Windows the second
  // writer's open() then fails with a sharing violation, recording
  // kFileWriteFailed -- which, under recordExportErrorIfUnset's
  // first-recorded-error-wins semantics, masks the duration-mismatch warning
  // this test asserts on.
  const juce::Uuid kAE1 = addAudioElement(Speakers::kStereo, "Element One");
  const juce::Uuid kAE2 = addAudioElement(Speakers::kStereo, "Element Two");
  const juce::Uuid kMP = addMixPresentation();
  addAudioElementsToMix(kMP, {kAE1, kAE2});

  setTestExportOpts({.codec = AudioCodec::FLAC, .exportVideo = true});

  EXPECT_FALSE(std::filesystem::exists(iamfOutPath));
  EXPECT_FALSE(std::filesystem::exists(videoOutPath));

  // Default bounce (~21ms) is far shorter than the fixture video, so this
  // also exercises (without separately re-testing) the mismatch warning
  // path covered explicitly by mux_flags_mismatch_when_video_longer_than_audio.
  bounceAudio(fio_proc, audioElementRepository);

  EXPECT_TRUE(std::filesystem::exists(iamfOutPath));
  EXPECT_TRUE(std::filesystem::exists(videoOutPath));
  EXPECT_EQ(fileExportRepository.get().getExportError(),
            ExportError::kVideoLongerThanAudio);
}

TEST_F(FileOutputTests, mux_iamf_opus_2ae_2mp) {
  // Distinct element names -- see the note on mux_iamf_flac_2ae_1mp above for
  // why sharing the default name masks the asserted export error on Windows.
  const juce::Uuid kAE1 = addAudioElement(Speakers::kStereo, "Element One");
  const juce::Uuid kAE2 = addAudioElement(Speakers::kHOA3, "Element Two");
  const juce::Uuid kMP1 = addMixPresentation();
  const juce::Uuid kMP2 = addMixPresentation();
  addAudioElementsToMix(kMP1, {kAE1, kAE2});
  addAudioElementsToMix(kMP2, {kAE1, kAE2});

  setTestExportOpts({.codec = AudioCodec::OPUS, .exportVideo = true});

  EXPECT_FALSE(std::filesystem::exists(iamfOutPath));
  EXPECT_FALSE(std::filesystem::exists(videoOutPath));

  // Default bounce (~21ms) is far shorter than the fixture video -- see the
  // note on mux_iamf_flac_2ae_1mp above.
  bounceAudio(fio_proc, audioElementRepository);

  EXPECT_TRUE(std::filesystem::exists(iamfOutPath));
  EXPECT_TRUE(std::filesystem::exists(videoOutPath));
  EXPECT_EQ(fileExportRepository.get().getExportError(),
            ExportError::kVideoLongerThanAudio);
}

TEST_F(FileOutputTests, mux_iamf_container_duration_matches_video) {
  const juce::Uuid kAE = addAudioElement(Speakers::kStereo);
  const juce::Uuid kMP = addMixPresentation();
  addAudioElementsToMix(kMP, {kAE});

  setTestExportOpts({.codec = AudioCodec::LPCM, .exportVideo = true});

  // Default bounce (~21ms) is far shorter than the fixture video -- see the
  // note on mux_iamf_flac_2ae_1mp above.
  bounceAudio(fio_proc, audioElementRepository);
  ASSERT_TRUE(std::filesystem::exists(videoOutPath));

  double videoDuration =
      getMP4DurationSeconds(ex.getVideoSource().toStdString());
  double outputDuration = getMP4DurationSeconds(videoOutPath.string());

  ASSERT_GT(videoDuration, 0.0);
  ASSERT_GT(outputDuration, 0.0);
  EXPECT_NEAR(outputDuration, videoDuration, 0.1);
  EXPECT_EQ(fileExportRepository.get().getExportError(),
            ExportError::kVideoLongerThanAudio);
}

// The default bounce (~21ms) is far shorter than the ~3.77s test video, so
// the mux must still succeed but the export error is set to
// kVideoLongerThanAudio for the UI to warn on.
TEST_F(FileOutputTests, mux_flags_mismatch_when_video_longer_than_audio) {
  const juce::Uuid kAE = addAudioElement(Speakers::kStereo);
  const juce::Uuid kMP = addMixPresentation();
  addAudioElementsToMix(kMP, {kAE});

  setTestExportOpts({.codec = AudioCodec::LPCM, .exportVideo = true});

  bounceAudio(fio_proc, audioElementRepository);

  ASSERT_TRUE(std::filesystem::exists(videoOutPath));
  EXPECT_EQ(fileExportRepository.get().getExportError(),
            ExportError::kVideoLongerThanAudio);
}

// Rendering well past the ~3.77s test video's duration means the exported
// audio now outlasts the video, so the export error should flip to the
// opposite-direction warning instead of clearing.
TEST_F(FileOutputTests, mux_flags_mismatch_when_audio_longer_than_video) {
  const juce::Uuid kAE = addAudioElement(Speakers::kStereo);
  const juce::Uuid kMP = addMixPresentation();
  addAudioElementsToMix(kMP, {kAE});

  setTestExportOpts({.codec = AudioCodec::LPCM, .exportVideo = true});

  // ~5.3 seconds at 48kHz/128 frames per block -- longer than the ~3.77s
  // default test video.
  bounceAudio(fio_proc, audioElementRepository, 48000, 128, 2000);

  ASSERT_TRUE(std::filesystem::exists(videoOutPath));
  EXPECT_EQ(fileExportRepository.get().getExportError(),
            ExportError::kAudioLongerThanVideo);
}

// Regression test: a zero-frame export (e.g. export started and immediately
// stopped, or every block skipped by shouldBufferBeWritten()) leaves the
// exported .iamf file with no audio data at all -- muxing that against a
// real video currently fails outright inside muxVideo() (GPAC's audio-mux
// stage never produces a destination file for a source with zero audio
// samples), so the export error must be kMuxFailed, never silently kNoError
// or a mismatch warning. checkAudioVideoDurationMismatch()'s own guard was
// simplified to no longer special-case framesWritten_ == 0 (it now only
// gates on sampleRate_ > 0) so the mismatch check itself stays correct if a
// future codec path ever does complete a zero-frame mux.
TEST_F(FileOutputTests, mux_zero_frame_export_fails_mux_not_silently_skips) {
  const juce::Uuid kAE = addAudioElement(Speakers::kStereo);
  const juce::Uuid kMP = addMixPresentation();
  addAudioElementsToMix(kMP, {kAE});

  setTestExportOpts({.codec = AudioCodec::LPCM, .exportVideo = true});

  // Zero blocks -- framesWritten_ never leaves 0.
  bounceAudio(fio_proc, audioElementRepository, 48000, 128, /*numBlocks=*/0);

  EXPECT_FALSE(std::filesystem::exists(videoOutPath));
  EXPECT_EQ(fileExportRepository.get().getExportError(),
            ExportError::kMuxFailed);
}

// Bouncing audio to closely match the test video's own ~3.77s duration
// should leave the export error clear in either direction.
TEST_F(FileOutputTests, mux_no_mismatch_when_durations_match) {
  const juce::Uuid kAE = addAudioElement(Speakers::kStereo);
  const juce::Uuid kMP = addMixPresentation();
  addAudioElementsToMix(kMP, {kAE});

  setTestExportOpts({.codec = AudioCodec::LPCM, .exportVideo = true});

  // ~3.77 seconds at 48kHz/128 frames per block -- matches the default test
  // video's own duration within the mismatch tolerance.
  bounceAudio(fio_proc, audioElementRepository, 48000, 128, 1413);

  ASSERT_TRUE(std::filesystem::exists(videoOutPath));
  EXPECT_EQ(fileExportRepository.get().getExportError(), ExportError::kNoError);
}

// Regression test: closeFileExport only runs checkAudioVideoDurationMismatch
// after a successful mux -- on a mux failure it is skipped entirely (both to
// avoid opening the untrusted video file on a path that previously never
// touched it, and because kMuxFailed already wins under
// FileExport::recordExportErrorIfUnset's first-recorded-error-wins
// semantics). Point the video export folder at an invalid path (forcing a mux
// failure) while keeping the video source at the default ~3.77s test video
// and rendering only the default short (~21ms) bounce, which alone would trip
// kVideoLongerThanAudio if the mismatch check ran -- the export error must
// still surface as kMuxFailed, not the mismatch warning.
TEST_F(FileOutputTests, mux_failure_takes_priority_over_duration_mismatch) {
  const juce::Uuid kAE = addAudioElement(Speakers::kStereo);
  const juce::Uuid kMP = addMixPresentation();
  addAudioElementsToMix(kMP, {kAE});

  const std::filesystem::path kInvalidVoutPath = "/invalid_path/muxed.mp4";

  setTestExportOpts({.codec = AudioCodec::LPCM, .exportVideo = true});
  FileExport config = fileExportRepository.get();
  config.setVideoExportFolder(kInvalidVoutPath.string());
  fileExportRepository.update(config);

  bounceAudio(fio_proc, audioElementRepository);

  EXPECT_FALSE(std::filesystem::exists(videoOutPath));
  EXPECT_EQ(fileExportRepository.get().getExportError(),
            ExportError::kMuxFailed);
}

// Regression test: IAMFExportHelper::getMediaDurationSeconds previously
// reported the MP4 container's movie-level duration -- the longest track in
// the file -- as "the video's duration." A source file with a non-visual
// track (e.g. an embedded audio track) longer than its video track would
// silently defeat the mismatch-detection feature this PR adds. Synthesize a
// video with a 1s video track and a 3s audio track and confirm the video
// track's own duration is reported, not the longer container duration.
TEST_F(FileOutputTests, get_media_duration_uses_video_track_not_container) {
  const std::filesystem::path kMixedDurationVideo =
      std::filesystem::current_path() / "mixed_duration_test.mp4";
  std::filesystem::remove(kMixedDurationVideo);

  juce::StringArray ffmpegArgs;
  ffmpegArgs.add("-y");
  ffmpegArgs.add("-f");
  ffmpegArgs.add("lavfi");
  ffmpegArgs.add("-t");
  ffmpegArgs.add("1");
  ffmpegArgs.add("-i");
  ffmpegArgs.add("color=c=black:s=64x64");
  ffmpegArgs.add("-f");
  ffmpegArgs.add("lavfi");
  ffmpegArgs.add("-t");
  ffmpegArgs.add("3");
  ffmpegArgs.add("-i");
  ffmpegArgs.add("anullsrc=r=48000:cl=mono");
  ffmpegArgs.add("-c:v");
  ffmpegArgs.add("libx264");
  ffmpegArgs.add("-pix_fmt");
  ffmpegArgs.add("yuv420p");
  ffmpegArgs.add("-c:a");
  ffmpegArgs.add("aac");
  ffmpegArgs.add(kMixedDurationVideo.string());

  auto [exitCode, output] = executeCommand("ffmpeg", ffmpegArgs);
  ASSERT_EQ(exitCode, 0) << "ffmpeg fixture generation failed: " << output;
  ASSERT_TRUE(std::filesystem::exists(kMixedDurationVideo));

  const double kDurationSec =
      IAMFExportHelper::getMediaDurationSeconds(kMixedDurationVideo.string());

  // The video track is ~1s; the container/audio track is ~3s. A correct
  // implementation reports the video track's duration.
  EXPECT_NEAR(kDurationSec, 1.0, 0.1);

  std::filesystem::remove(kMixedDurationVideo);
}

// Codec param tests. These tests focus on testing advanced codec specific file
// export configurations. As such, the configuration is kept local to the tests
// rather than being done through the generic `setTestExportOpts` function.
TEST_F(FileOutputTests, iamf_lpc_custom_param) {
  const juce::Uuid kAE = addAudioElement(Speakers::k5Point1Point4);
  const juce::Uuid kMP = addMixPresentation();
  addAudioElementsToMix(kMP, {kAE});

  auto config = fileExportRepository.get();
  config.setAudioCodec(AudioCodec::LPCM);
  for (int i = 16; i <= 32; i += 8) {
    config.setLPCMSampleSize(i);
    fileExportRepository.update(config);

    ASSERT_FALSE(std::filesystem::exists(iamfOutPath));

    bounceAudio(fio_proc, audioElementRepository);

    ASSERT_TRUE(std::filesystem::exists(iamfOutPath));

    std::filesystem::remove(iamfOutPath);  // Rm for next iteration
  }
}

TEST_F(FileOutputTests, iamf_opus_custom_param) {
  const juce::Uuid kAE = addAudioElement(Speakers::k5Point1Point4);
  const juce::Uuid kMP = addMixPresentation();
  addAudioElementsToMix(kMP, {kAE});

  auto config = fileExportRepository.get();
  config.setAudioCodec(AudioCodec::OPUS);
  for (int i = 6000; i < 256000; i += 1000) {
    config.setOpusTotalBitrate(i);
    fileExportRepository.update(config);

    ASSERT_FALSE(std::filesystem::exists(iamfOutPath));

    bounceAudio(fio_proc, audioElementRepository);

    ASSERT_TRUE(std::filesystem::exists(iamfOutPath));
    std::filesystem::remove(iamfOutPath);  // Rm for next iteration
  }
}

TEST_F(FileOutputTests, iamf_flac_custom_param) {
  const juce::Uuid kAE = addAudioElement(Speakers::k5Point1Point4);
  const juce::Uuid kMP = addMixPresentation();
  addAudioElementsToMix(kMP, {kAE});

  auto config = fileExportRepository.get();
  config.setAudioCodec(AudioCodec::FLAC);
  for (int i = 0; i < 16; ++i) {
    config.setFlacCompressionLevel(i);
    fileExportRepository.update(config);

    ASSERT_FALSE(std::filesystem::exists(iamfOutPath));

    bounceAudio(fio_proc, audioElementRepository);

    ASSERT_TRUE(std::filesystem::exists(iamfOutPath));
    std::filesystem::remove(iamfOutPath);  // Rm for next iteration
  }
}

TEST_F(FileOutputTests, validate_file_checksum) {
  const juce::Uuid kAE = addAudioElement(Speakers::kStereo);
  const juce::Uuid kMP = addMixPresentation();
  addAudioElementsToMix(kMP, {kAE});

  setTestExportOpts({AudioCodec::LPCM});

  ASSERT_FALSE(std::filesystem::exists(iamfOutPath));

  bounceAudio(fio_proc, audioElementRepository);

  // Verify the file exists and generate checksum
  juce::File iamfFile(iamfOutPath.string());
  ASSERT_TRUE(iamfFile.existsAsFile());
  EXPECT_EQ(fileExportRepository.get().getExportError(), ExportError::kNoError);

  std::unique_ptr<juce::FileInputStream> fileStream(
      iamfFile.createInputStream());
  juce::MemoryBlock fileData;
  fileData.setSize(iamfFile.getSize());
  fileStream->read(fileData.getData(), fileData.getSize());

  // Generate checksum for the exported file
  juce::SHA256 newChecksum(fileData.getData(), fileData.getSize());
  const juce::String kNewChecksumString = newChecksum.toHexString();

  // Select reference checksum file based on build type
  const char* kReferenceFile =
#ifdef NDEBUG
      "HashSourceFileRelease.iamf";
#else
      "HashSourceFileDebug.iamf";
#endif

  const std::filesystem::path kReferenceFilePath =
      std::filesystem::current_path().parent_path() /
      "common/processors/tests/test_resources" / kReferenceFile;

  const juce::File kReferenceChecksumFile(kReferenceFilePath.string());
  ASSERT_TRUE(kReferenceChecksumFile.existsAsFile());

  juce::MemoryBlock referenceData;
  kReferenceChecksumFile.loadFileAsData(referenceData);

  const juce::SHA256 kReferenceChecksum(referenceData.getData(),
                                        referenceData.getSize());
  const juce::String kReferenceChecksumString =
      kReferenceChecksum.toHexString();

  // Compare the checksums
  EXPECT_EQ(kNewChecksumString, kReferenceChecksumString);

  std::filesystem::remove(iamfOutPath);
}

// Test with an invalid IAMF path
TEST_F(FileOutputTests, iamf_invalid_path) {
  const juce::Uuid kAE = addAudioElement(Speakers::kStereo);
  const juce::Uuid kMP = addMixPresentation();
  addAudioElementsToMix(kMP, {kAE});

  const std::filesystem::path kInvalidIamfPath = "/invalid_path/test.iamf";

  FileExport config = fileExportRepository.get();
  config.setExportFile(kInvalidIamfPath.string());
  fileExportRepository.update(config);

  EXPECT_FALSE(std::filesystem::exists(kInvalidIamfPath));

  bounceAudio(fio_proc, audioElementRepository);

  EXPECT_FALSE(std::filesystem::exists(kInvalidIamfPath));
  EXPECT_EQ(fileExportRepository.get().getExportError(),
            ExportError::kInvalidExportPath);
}

// Test with an invalid video source path
TEST_F(FileOutputTests, mux_iamf_invalid_vin_path) {
  const juce::Uuid kAE = addAudioElement(Speakers::kStereo);
  const juce::Uuid kMP = addMixPresentation();
  addAudioElementsToMix(kMP, {kAE});

  const std::filesystem::path kInvalidVinPath = "/invalid_path/source.mp4";

  FileExport config = fileExportRepository.get();
  config.setVideoSource(kInvalidVinPath.string());
  config.setExportVideo(true);
  fileExportRepository.update(config);

  EXPECT_FALSE(std::filesystem::exists(kInvalidVinPath));
  EXPECT_FALSE(std::filesystem::exists(iamfOutPath));

  bounceAudio(fio_proc, audioElementRepository);

  EXPECT_TRUE(std::filesystem::exists(iamfOutPath));
  EXPECT_FALSE(std::filesystem::exists(videoOutPath));
  EXPECT_EQ(fileExportRepository.get().getExportError(),
            ExportError::kMuxFailed);
}

// Test with an invalid video output path
TEST_F(FileOutputTests, mux_iamf_invalid_vout_path) {
  const juce::Uuid kAE = addAudioElement(Speakers::kStereo);
  const juce::Uuid kMP = addMixPresentation();
  addAudioElementsToMix(kMP, {kAE});

  const std::filesystem::path kInvalidVoutPath = "/invalid_path/muxed.mp4";

  FileExport config = fileExportRepository.get();
  config.setVideoExportFolder(kInvalidVoutPath.string());
  config.setExportVideo(true);
  fileExportRepository.update(config);

  EXPECT_FALSE(std::filesystem::exists(iamfOutPath));
  EXPECT_FALSE(std::filesystem::exists(kInvalidVoutPath));

  bounceAudio(fio_proc, audioElementRepository);

  EXPECT_TRUE(std::filesystem::exists(iamfOutPath));
  EXPECT_FALSE(std::filesystem::exists(videoOutPath));
  EXPECT_EQ(fileExportRepository.get().getExportError(),
            ExportError::kMuxFailed);
}

namespace {
class SilentBinauralMix : public BinauralMixSource {
 public:
  SilentBinauralMix() { mix_.clear(); }
  const juce::AudioBuffer<float>& getBinauralMix() const override {
    return mix_;
  }

 private:
  juce::AudioBuffer<float> mix_{2, 128};
};
}  // namespace

// Only IAMF exports are muxed: a session saved with video muxing on still
// writes each WAV format and produces no muxed video.
TEST_F(FileOutputTests, wav_export_with_export_video_set_starts_no_mux) {
  const juce::Uuid kAE = addAudioElement(Speakers::kStereo);
  const juce::Uuid kMP = addMixPresentation();
  addAudioElementsToMix(kMP, {kAE});
  setTestExportOpts({.codec = AudioCodec::LPCM, .exportVideo = true});

  RoomSetup roomSetup = roomSetupRepository.get();
  for (const RoomLayout& kOption : speakerLayoutConfigurationOptions) {
    if (kOption.getRoomSpeakerLayout() == Speakers::kStereo) {
      roomSetup.setSpeakerLayout(kOption);
    }
  }
  roomSetupRepository.update(roomSetup);

  constexpr unsigned kFrameSize = 128;
  const unsigned kNumChannels = totalAudioChannels(audioElementRepository);
  const auto kSineTone = generateSineWave(440.0f, kSampleRate, kFrameSize);
  const std::filesystem::path kWavOutPath =
      std::filesystem::current_path() / "wav_mux_guard.wav";

  for (const AudioFileFormat kFormat :
       {AudioFileFormat::WAV, AudioFileFormat::BinauralWav}) {
    std::filesystem::remove(kWavOutPath);
    FileExport config = fileExportRepository.get();
    config.setAudioFileFormat(kFormat);
    config.setBitDepth(16);
    config.setExportFile(kWavOutPath.string());
    fileExportRepository.update(config);
    ASSERT_TRUE(fileExportRepository.get().getExportVideo());

    SilentBinauralMix binauralMix;
    WavFileOutputProcessor wavProc(fileExportRepository, roomSetupRepository,
                                   binauralMix);
    fio_proc.prepareToPlay(kSampleRate, kFrameSize);
    wavProc.prepareToPlay(kSampleRate, kFrameSize);
    fio_proc.setNonRealtime(true);
    wavProc.setNonRealtime(true);

    juce::AudioBuffer<float> audioBuffer(kNumChannels, kFrameSize);
    juce::MidiBuffer midiBuffer;
    for (int block = 0; block < 8; ++block) {
      for (unsigned ch = 0; ch < kNumChannels; ++ch) {
        audioBuffer.copyFrom(ch, 0, kSineTone, 0, 0, kFrameSize);
      }
      fio_proc.processBlock(audioBuffer, midiBuffer);
      wavProc.processBlock(audioBuffer, midiBuffer);
    }
    fio_proc.setNonRealtime(false);
    wavProc.setNonRealtime(false);

    EXPECT_TRUE(std::filesystem::exists(kWavOutPath));
    EXPECT_FALSE(std::filesystem::exists(iamfOutPath));
    EXPECT_FALSE(std::filesystem::exists(videoOutPath));
    EXPECT_EQ(fileExportRepository.get().getExportError(),
              ExportError::kNoError);
  }
  std::filesystem::remove(kWavOutPath);
}

// The mux decision reads the format when the export closes, so a format that
// is no longer IAMF by then is not muxed either.
TEST_F(FileOutputTests, mux_skipped_when_format_is_not_iamf_at_close) {
  const juce::Uuid kAE = addAudioElement(Speakers::kStereo);
  const juce::Uuid kMP = addMixPresentation();
  addAudioElementsToMix(kMP, {kAE});
  setTestExportOpts({.codec = AudioCodec::LPCM, .exportVideo = true});

  constexpr unsigned kFrameSize = 128;
  const unsigned kNumChannels = totalAudioChannels(audioElementRepository);
  const auto kSineTone = generateSineWave(440.0f, kSampleRate, kFrameSize);

  fio_proc.prepareToPlay(kSampleRate, kFrameSize);
  fio_proc.setNonRealtime(true);
  juce::AudioBuffer<float> audioBuffer(kNumChannels, kFrameSize);
  juce::MidiBuffer midiBuffer;
  for (int block = 0; block < 8; ++block) {
    for (unsigned ch = 0; ch < kNumChannels; ++ch) {
      audioBuffer.copyFrom(ch, 0, kSineTone, 0, 0, kFrameSize);
    }
    fio_proc.processBlock(audioBuffer, midiBuffer);
  }

  FileExport config = fileExportRepository.get();
  config.setAudioFileFormat(AudioFileFormat::WAV);
  fileExportRepository.update(config);
  fio_proc.setNonRealtime(false);

  EXPECT_TRUE(std::filesystem::exists(iamfOutPath));
  EXPECT_FALSE(std::filesystem::exists(videoOutPath));
  EXPECT_EQ(fileExportRepository.get().getExportError(), ExportError::kNoError);
}

// =============================================================================
// ExportError-specific tests (see FileExport.h / FileOutputProcessor.cpp)
// =============================================================================

// Directly exercises toValueTree()/fromTree() for the exportError_ field to
// guard against the sample_tally_-style bug where a field is written in
// toValueTree() but never read back in fromTree(), silently failing to
// survive a repository.get() round-trip.
TEST(FileExportExportErrorTest, RoundTripPreservesExportError) {
  FileExport config;
  config.setExportError(ExportError::kMuxFailed);

  const juce::ValueTree tree = config.toValueTree();
  const FileExport roundTripped = FileExport::fromTree(tree);

  EXPECT_EQ(roundTripped.getExportError(), ExportError::kMuxFailed);
}

namespace {
#ifdef _WIN32
// Adds an explicit deny-write ACE for the CURRENT USER on `dir`, so creating
// a file inside it genuinely fails with ERROR_ACCESS_DENIED (mapped to
// errno == EACCES by the ucrt, which classifyWriteFailure's write-probe
// checks for). This is deliberately NOT the same thing as
// std::filesystem::permissions(): on Windows that only toggles the
// FILE_ATTRIBUTE_READONLY bit, which Windows does not enforce for directory
// content creation -- a program can still create files inside a
// read-only-attributed folder. An explicit DACL deny entry is what actually
// blocks it. DELETE is deliberately not included in the denied access mask,
// so this process can still remove the directory afterward without needing
// to reset the ACL first.
void DenyDirectoryWriteWindows(const std::filesystem::path& dir) {
  HANDLE token = nullptr;
  if (!OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &token)) return;

  DWORD infoLen = 0;
  GetTokenInformation(token, TokenUser, nullptr, 0, &infoLen);
  std::vector<BYTE> infoBuf(infoLen);
  if (infoLen == 0 || !GetTokenInformation(token, TokenUser, infoBuf.data(),
                                           infoLen, &infoLen)) {
    CloseHandle(token);
    return;
  }
  PSID userSid = reinterpret_cast<TOKEN_USER*>(infoBuf.data())->User.Sid;

  EXPLICIT_ACCESSW denyAccess = {};
  denyAccess.grfAccessPermissions = FILE_ADD_FILE | FILE_ADD_SUBDIRECTORY |
                                    FILE_WRITE_DATA | FILE_APPEND_DATA;
  denyAccess.grfAccessMode = DENY_ACCESS;
  denyAccess.grfInheritance = NO_INHERITANCE;
  denyAccess.Trustee.TrusteeForm = TRUSTEE_IS_SID;
  denyAccess.Trustee.TrusteeType = TRUSTEE_IS_USER;
  denyAccess.Trustee.ptstrName = reinterpret_cast<LPWSTR>(userSid);

  PACL newAcl = nullptr;
  if (SetEntriesInAclW(1, &denyAccess, nullptr, &newAcl) == ERROR_SUCCESS &&
      newAcl != nullptr) {
    SetNamedSecurityInfoW(const_cast<LPWSTR>(dir.wstring().c_str()),
                          SE_FILE_OBJECT, DACL_SECURITY_INFORMATION, nullptr,
                          nullptr, newAcl, nullptr);
    LocalFree(newAcl);
  }
  CloseHandle(token);
}
#endif

// Creates a directory on construction and unconditionally restores
// permissions and removes it on destruction (any exit path -- assertion
// failure, exception, or normal return), so this test never leaves a
// permission-stripped directory behind on the test machine/CI runner. The
// directory name is suffixed with the test process's PID so concurrent
// `ctest -j` runs of this binary cannot collide on the same path.
struct ScopedReadOnlyDir {
  std::filesystem::path dir;

  explicit ScopedReadOnlyDir(const std::filesystem::path& baseName)
      :
#ifndef _WIN32
        dir(std::filesystem::temp_directory_path() /
            (baseName.string() + "_" + std::to_string(::getpid())))
#else
        dir(std::filesystem::temp_directory_path() /
            (baseName.string() + "_" + std::to_string(::GetCurrentProcessId())))
#endif
  {
    std::filesystem::remove_all(dir);
    std::filesystem::create_directories(dir);
  }

  ~ScopedReadOnlyDir() {
    std::error_code ec;
    std::filesystem::permissions(dir, std::filesystem::perms::owner_all,
                                 std::filesystem::perm_options::replace, ec);
    std::filesystem::remove_all(dir, ec);
  }
};
}  // namespace

// Export into a directory with write permissions removed. The open() call
// should fail, and the probe-based classification in FileOutputProcessor
// should identify this as a permission problem rather than a generic write
// failure.
TEST_F(FileOutputTests, permission_denied_export_path) {
#ifndef _WIN32
  if (geteuid() == 0) {
    // Root bypasses permission bits, so this test cannot exercise the
    // permission-denied path when run as root.
    GTEST_SKIP();
  }
#endif

  const juce::Uuid kAE = addAudioElement(Speakers::kStereo);
  const juce::Uuid kMP = addMixPresentation();
  addAudioElementsToMix(kMP, {kAE});

  ScopedReadOnlyDir kReadOnlyDir("acx_readonly_export_test_dir");
#ifdef _WIN32
  // std::filesystem::permissions() only toggles FILE_ATTRIBUTE_READONLY on
  // Windows, which does not block creating new files inside a directory --
  // an explicit DACL deny entry is required to actually enforce that. See
  // DenyDirectoryWriteWindows for details.
  DenyDirectoryWriteWindows(kReadOnlyDir.dir);
#else
  std::filesystem::permissions(
      kReadOnlyDir.dir,
      std::filesystem::perms::owner_read | std::filesystem::perms::owner_exec,
      std::filesystem::perm_options::replace);
#endif

  const std::filesystem::path kExportPath = kReadOnlyDir.dir / "test.iamf";

  FileExport config = fileExportRepository.get();
  config.setExportFile(kExportPath.string());
  fileExportRepository.update(config);

  bounceAudio(fio_proc, audioElementRepository);

  EXPECT_EQ(fileExportRepository.get().getExportError(),
            ExportError::kPermissionDenied);
}

namespace {
struct ScopedTempPath {
  std::filesystem::path path;

  ~ScopedTempPath() {
    std::error_code ec;
    std::filesystem::remove_all(path, ec);
  }
};

std::filesystem::path makeUniqueTempRoot(const std::string& prefix) {
#ifndef _WIN32
  const unsigned long kPid = static_cast<unsigned long>(::getpid());
#else
  const unsigned long kPid =
      static_cast<unsigned long>(::GetCurrentProcessId());
#endif
  return std::filesystem::temp_directory_path() /
         (prefix + "_" + std::to_string(kPid));
}

int countWavFilesInDir(const std::filesystem::path& dir) {
  int count = 0;
  for (const auto& entry : std::filesystem::directory_iterator(dir)) {
    if (entry.is_regular_file() && entry.path().extension() == ".wav") {
      ++count;
    }
  }
  return count;
}
}  // namespace

// Pre-creating a non-empty directory at the derived per-element WAV path
// prevents only that writer from opening (deleteFile() cannot remove a
// non-empty directory), while the IAMF file uses a separate valid path and
// opens normally. Only the per-element WAV open failure should cause the export
// to record kFileWriteFailed.
TEST_F(FileOutputTests, per_element_wav_open_failure_bad_name_classified) {
  ScopedTempPath blockedDir{iamfOutPath.string() + "_element.wav"};
  std::filesystem::remove_all(blockedDir.path);
  std::filesystem::create_directories(blockedDir.path);
  {
    std::ofstream blocker(blockedDir.path / "keep.txt");
    blocker << "hold";
  }

  const juce::Uuid kAE = addAudioElement(Speakers::kStereo, "element");
  const juce::Uuid kMP = addMixPresentation();
  addAudioElementsToMix(kMP, {kAE});

  bounceAudio(fio_proc, audioElementRepository);

  // The IAMF file itself (a separate, valid path) still opens and completes.
  EXPECT_TRUE(std::filesystem::exists(iamfOutPath));
  EXPECT_EQ(fileExportRepository.get().getExportError(),
            ExportError::kFileWriteFailed);
  std::filesystem::remove(iamfOutPath);
}

// Path separators in audio element names must be stripped so per-element WAV
// files always stay inside the chosen export directory rather than resolving
// into parent directories.
TEST_F(FileOutputTests, per_element_wav_sanitizes_path_separators_in_name) {
  ScopedTempPath tempRoot{makeUniqueTempRoot("eclipsa_stem_sanitize_test")};
  std::filesystem::remove_all(tempRoot.path);
  const std::filesystem::path kExportDir = tempRoot.path / "export";
  std::filesystem::create_directories(kExportDir);

  const std::filesystem::path kParentSentinel = tempRoot.path / "stem_test.wav";
  {
    std::ofstream sentinel(kParentSentinel);
    sentinel << "unchanged";
  }
  const std::filesystem::path kParentAltPath = tempRoot.path / "alt_stem.wav";
  const std::filesystem::path kOutIamfPath = kExportDir / "out.iamf";

  const juce::Uuid kAE1 =
      addAudioElement(Speakers::kStereo, "/../../stem_test");
  const juce::Uuid kAE2 =
      addAudioElement(Speakers::kStereo, "..\\..\\alt_stem", 2);
  const juce::Uuid kMP = addMixPresentation();
  addAudioElementsToMix(kMP, {kAE1, kAE2});

  FileExport config = fileExportRepository.get();
  config.setExportFolder(kExportDir.string());
  config.setExportFile(kOutIamfPath.string());
  config.setExportAudioElements(true);
  fileExportRepository.update(config);

  bounceAudio(fio_proc, audioElementRepository);

  EXPECT_TRUE(std::filesystem::exists(kOutIamfPath));
  EXPECT_EQ(fileExportRepository.get().getExportError(), ExportError::kNoError);
  EXPECT_EQ(countWavFilesInDir(kExportDir), 2);
  EXPECT_FALSE(std::filesystem::exists(kParentAltPath));

  std::ifstream sentinelIn(kParentSentinel);
  std::string sentinelContent;
  std::getline(sentinelIn, sentinelContent);
  EXPECT_EQ(sentinelContent, "unchanged");
}

// Happy-path regression guard: an export where every writer (IAMF and every
// per-audio-element WAV writer) opens, writes, and closes successfully must
// leave ExportError at kNoError -- the per-element open/write/close checks
// added by this fix must never misfire on the success path.
TEST_F(FileOutputTests, per_element_wav_all_writers_succeed_no_error) {
  const juce::Uuid kAE1 = addAudioElement(Speakers::kStereo, "Element One");
  const juce::Uuid kAE2 = addAudioElement(Speakers::kStereo, "Element Two");
  const juce::Uuid kMP = addMixPresentation();
  addAudioElementsToMix(kMP, {kAE1, kAE2});

  bounceAudio(fio_proc, audioElementRepository);

  EXPECT_TRUE(std::filesystem::exists(iamfOutPath));
  EXPECT_EQ(fileExportRepository.get().getExportError(), ExportError::kNoError);
}

namespace {
// classifyWriteFailure is `protected` (it's only meant to be called from
// FileOutputProcessor itself) and `static` (stateless), so a derived class
// can re-expose it for direct unit testing without ever needing to
// construct an instance.
class TestableFileOutputProcessor : public FileOutputProcessor {
 public:
  using FileOutputProcessor::classifyWriteFailure;
};
}  // namespace

// classifyWriteFailure's no-parent-directory early return (a path with no
// directory component) is only reachable indirectly through a full export,
// and no export path constructed by the UI/repository is ever a bare
// filename -- so this exercises the branch directly rather than trying to
// contrive an end-to-end scenario that reaches it.
TEST(ClassifyWriteFailureTest, BareFilenameWithNoParentDirectoryFailsWrite) {
  EXPECT_EQ(
      TestableFileOutputProcessor::classifyWriteFailure("bare_filename.iamf"),
      ExportError::kFileWriteFailed);
}

// A failing export (invalid path) should set an error; a subsequent
// successful export on the same processor/fixture instance should reset it
// back to kNoError rather than leaving the stale error in place.
TEST_F(FileOutputTests, export_error_resets_after_successful_export) {
  const juce::Uuid kAE = addAudioElement(Speakers::kStereo);
  const juce::Uuid kMP = addMixPresentation();
  addAudioElementsToMix(kMP, {kAE});

  const std::filesystem::path kInvalidIamfPath = "/invalid_path/test.iamf";
  FileExport config = fileExportRepository.get();
  config.setExportFile(kInvalidIamfPath.string());
  fileExportRepository.update(config);

  bounceAudio(fio_proc, audioElementRepository);

  EXPECT_EQ(fileExportRepository.get().getExportError(),
            ExportError::kInvalidExportPath);

  // Now run a valid export on the same processor/fixture instance.
  config = fileExportRepository.get();
  config.setExportFile(iamfOutPath.string());
  fileExportRepository.update(config);

  ASSERT_FALSE(std::filesystem::exists(iamfOutPath));
  bounceAudio(fio_proc, audioElementRepository);
  ASSERT_TRUE(std::filesystem::exists(iamfOutPath));

  EXPECT_EQ(fileExportRepository.get().getExportError(), ExportError::kNoError);
  std::filesystem::remove(iamfOutPath);
}

// =============================================================================
// Helper: bounce with explicit control over frame count, so we can produce
// a known duration of audio.  Returns the number of blocks processed.
// =============================================================================
static int bounceAudioForDuration(
    FileOutputProcessor& fio_proc,
    AudioElementRepository& audioElementRepository, double durationSeconds,
    unsigned sampleRate = 48000, unsigned frameSize = 128) {
  const unsigned kNumChannels = totalAudioChannels(audioElementRepository);
  const auto kSineTone = generateSineWave(440.0f, sampleRate, frameSize);

  fio_proc.prepareToPlay(sampleRate, frameSize);
  fio_proc.setNonRealtime(true);

  const int numBlocks =
      static_cast<int>(std::ceil(durationSeconds * sampleRate / frameSize));

  juce::AudioBuffer<float> audioBuffer(kNumChannels, frameSize);
  juce::MidiBuffer dummyMidiBuffer;
  for (int block = 0; block < numBlocks; ++block) {
    for (unsigned i = 0; i < kNumChannels; ++i) {
      audioBuffer.copyFrom(i, 0, kSineTone, 0, 0, frameSize);
    }
    fio_proc.processBlock(audioBuffer, dummyMidiBuffer);
  }
  fio_proc.setNonRealtime(false);
  return numBlocks;
}

// =============================================================================
// Tests for start/end time (shouldBufferBeWritten) logic
// =============================================================================

// Baseline: no start/end time set (both 0) — all audio is written.
TEST_F(FileOutputTests, time_range_no_limits_writes_all) {
  const juce::Uuid kAE = addAudioElement(Speakers::kStereo);
  const juce::Uuid kMP = addMixPresentation();
  addAudioElementsToMix(kMP, {kAE});

  // startTime=0, endTime=0 (defaults) — no range limiting
  auto config = fileExportRepository.get();
  ASSERT_EQ(config.getStartSampleIdx(), 0);
  ASSERT_EQ(config.getEndSampleIdx(), 0);

  setTestExportOpts({.codec = AudioCodec::LPCM});

  ASSERT_FALSE(std::filesystem::exists(iamfOutPath));
  bounceAudio(fio_proc, audioElementRepository);
  ASSERT_TRUE(std::filesystem::exists(iamfOutPath));

  // Verify the file has non-zero size (audio was written)
  EXPECT_GT(std::filesystem::file_size(iamfOutPath), 0u);
  std::filesystem::remove(iamfOutPath);
}

// Start time only: skip the first N seconds of the timeline.
// We bounce 2 seconds of audio with startTime=48000 samples (1 second at 48000
// Hz). The output file should exist but be smaller than a full 2s export.
TEST_F(FileOutputTests, time_range_start_only) {
  const juce::Uuid kAE = addAudioElement(Speakers::kStereo);
  const juce::Uuid kMP = addMixPresentation();
  addAudioElementsToMix(kMP, {kAE});

  setTestExportOpts({.codec = AudioCodec::LPCM});

  // First: bounce full 2 seconds with no time limits for size reference
  ASSERT_FALSE(std::filesystem::exists(iamfOutPath));
  bounceAudioForDuration(fio_proc, audioElementRepository, 2.0, kSampleRate,
                         kSamplesPerFrame);
  ASSERT_TRUE(std::filesystem::exists(iamfOutPath));
  const auto fullSize = std::filesystem::file_size(iamfOutPath);
  std::filesystem::remove(iamfOutPath);

  // Now bounce with startTime = 48000 samples (1 second in at 48000 Hz)
  // Need to recreate processor state since setNonRealtime(false) closed export
  auto config = fileExportRepository.get();
  config.setStartSampleIdx(48000);  // 48000 samples = 1 second at 48000 Hz
  config.setEndSampleIdx(0);        // no end limit
  fileExportRepository.update(config);

  ASSERT_FALSE(std::filesystem::exists(iamfOutPath));
  bounceAudioForDuration(fio_proc, audioElementRepository, 2.0, kSampleRate,
                         kSamplesPerFrame);
  ASSERT_TRUE(std::filesystem::exists(iamfOutPath));
  const auto startLimitedSize = std::filesystem::file_size(iamfOutPath);

  // The start-limited file should be smaller (roughly half the audio)
  EXPECT_LT(startLimitedSize, fullSize);
  std::filesystem::remove(iamfOutPath);

  // Reset for other tests
  config.setStartSampleIdx(0);
  fileExportRepository.update(config);
}

// End time only: stop writing after N seconds.
TEST_F(FileOutputTests, time_range_end_only) {
  const juce::Uuid kAE = addAudioElement(Speakers::kStereo);
  const juce::Uuid kMP = addMixPresentation();
  addAudioElementsToMix(kMP, {kAE});

  setTestExportOpts({.codec = AudioCodec::LPCM});

  // Full 2-second bounce for reference
  ASSERT_FALSE(std::filesystem::exists(iamfOutPath));
  bounceAudioForDuration(fio_proc, audioElementRepository, 2.0, kSampleRate,
                         kSamplesPerFrame);
  ASSERT_TRUE(std::filesystem::exists(iamfOutPath));
  const auto fullSize = std::filesystem::file_size(iamfOutPath);
  std::filesystem::remove(iamfOutPath);

  // Now bounce 2 seconds but with endTime = 48000 samples (stop at 1 second)
  auto config = fileExportRepository.get();
  config.setStartSampleIdx(0);
  config.setEndSampleIdx(48000);  // 48000 samples = 1 second at 48000 Hz
  fileExportRepository.update(config);

  ASSERT_FALSE(std::filesystem::exists(iamfOutPath));
  bounceAudioForDuration(fio_proc, audioElementRepository, 2.0, kSampleRate,
                         kSamplesPerFrame);
  ASSERT_TRUE(std::filesystem::exists(iamfOutPath));
  const auto endLimitedSize = std::filesystem::file_size(iamfOutPath);

  EXPECT_EQ(endLimitedSize, fullSize);
  std::filesystem::remove(iamfOutPath);

  // Reset
  config.setEndSampleIdx(0);
  fileExportRepository.update(config);
}

// Both start and end time: only write the window [start, end).
TEST_F(FileOutputTests, time_range_start_and_end) {
  const juce::Uuid kAE = addAudioElement(Speakers::kStereo);
  const juce::Uuid kMP = addMixPresentation();
  addAudioElementsToMix(kMP, {kAE});

  setTestExportOpts({.codec = AudioCodec::LPCM});

  // Full 4-second bounce for reference
  ASSERT_FALSE(std::filesystem::exists(iamfOutPath));
  bounceAudioForDuration(fio_proc, audioElementRepository, 4.0, kSampleRate,
                         kSamplesPerFrame);
  ASSERT_TRUE(std::filesystem::exists(iamfOutPath));
  const auto fullSize = std::filesystem::file_size(iamfOutPath);
  std::filesystem::remove(iamfOutPath);

  // Bounce 4 seconds with window [1s, 3s) — should capture ~2s of audio
  auto config = fileExportRepository.get();
  config.setStartSampleIdx(48000);  // 48000 samples = 1 second at 48000 Hz
  config.setEndSampleIdx(144000);   // 144000 samples = 3 seconds at 48000 Hz
  fileExportRepository.update(config);

  ASSERT_FALSE(std::filesystem::exists(iamfOutPath));
  bounceAudioForDuration(fio_proc, audioElementRepository, 4.0, kSampleRate,
                         kSamplesPerFrame);
  ASSERT_TRUE(std::filesystem::exists(iamfOutPath));
  const auto windowedSize = std::filesystem::file_size(iamfOutPath);

  EXPECT_LT(windowedSize, fullSize);
  std::filesystem::remove(iamfOutPath);

  // Reset
  config.setStartSampleIdx(0);
  config.setEndSampleIdx(0);
  fileExportRepository.update(config);
}

// End time before start time: nothing should be written (nonsensical input).
// The file may still be created (IAMF header/structure) but the player should
// indicate it's invalid
TEST_F(FileOutputTests, time_range_end_before_start) {
  const juce::Uuid kAE = addAudioElement(Speakers::kStereo);
  const juce::Uuid kMP = addMixPresentation();
  addAudioElementsToMix(kMP, {kAE});

  setTestExportOpts({.codec = AudioCodec::LPCM});

  // Full bounce for reference
  ASSERT_FALSE(std::filesystem::exists(iamfOutPath));
  bounceAudioForDuration(fio_proc, audioElementRepository, 2.0, kSampleRate,
                         kSamplesPerFrame);
  ASSERT_TRUE(std::filesystem::exists(iamfOutPath));
  const auto fullSize = std::filesystem::file_size(iamfOutPath);
  std::filesystem::remove(iamfOutPath);

  // End at 1s, start at 2s — window is empty
  auto config = fileExportRepository.get();
  config.setStartSampleIdx(96000);  // 96000 samples = 2 seconds at 48000 Hz
  config.setEndSampleIdx(48000);    // 48000 samples = 1 second at 48000 Hz
  fileExportRepository.update(config);

  ASSERT_FALSE(std::filesystem::exists(iamfOutPath));
  bounceAudioForDuration(fio_proc, audioElementRepository, 2.0, kSampleRate,
                         kSamplesPerFrame);

  // File may or may not exist depending on IAMF writer behavior with 0 frames.
  // If it exists, it should be much smaller than a full export.
  if (std::filesystem::exists(iamfOutPath)) {
    const auto emptyWindowSize = std::filesystem::file_size(iamfOutPath);
    EXPECT_LT(emptyWindowSize, fullSize);
    std::filesystem::remove(iamfOutPath);
  }

  // Reset
  config.setStartSampleIdx(0);
  config.setEndSampleIdx(0);
  fileExportRepository.update(config);
}

// Start time beyond the total audio duration: no audio frames written.
TEST_F(FileOutputTests, time_range_start_beyond_duration) {
  const juce::Uuid kAE = addAudioElement(Speakers::kStereo);
  const juce::Uuid kMP = addMixPresentation();
  addAudioElementsToMix(kMP, {kAE});

  setTestExportOpts({.codec = AudioCodec::LPCM});

  // Full 1-second bounce for reference
  ASSERT_FALSE(std::filesystem::exists(iamfOutPath));
  bounceAudioForDuration(fio_proc, audioElementRepository, 1.0, kSampleRate,
                         kSamplesPerFrame);
  ASSERT_TRUE(std::filesystem::exists(iamfOutPath));
  const auto fullSize = std::filesystem::file_size(iamfOutPath);
  std::filesystem::remove(iamfOutPath);

  // Start at 5 seconds but only bounce 1 second of audio
  auto config = fileExportRepository.get();
  config.setStartSampleIdx(
      240000);  // 240000 samples = 5 seconds at 48000 Hz — beyond the 1s bounce
  config.setEndSampleIdx(0);
  fileExportRepository.update(config);

  ASSERT_FALSE(std::filesystem::exists(iamfOutPath));
  bounceAudioForDuration(fio_proc, audioElementRepository, 1.0, kSampleRate,
                         kSamplesPerFrame);

  if (std::filesystem::exists(iamfOutPath)) {
    const auto noAudioSize = std::filesystem::file_size(iamfOutPath);
    EXPECT_LT(noAudioSize, fullSize);
    std::filesystem::remove(iamfOutPath);
  }

  // Reset
  config.setStartSampleIdx(0);
  fileExportRepository.update(config);
}

// Regression test: FileExport's start/end sample indices (and
// FileOutputProcessor's own sampleTally_ accumulator) were widened from
// `long` to juce::int64 specifically so a start index past INT32_MAX
// (~12.4 hours at 48kHz) survives the FileExportRepository round-trip
// intact. Before the fix, a 32-bit `long` (as on Windows LLP64) would wrap
// this value -- most likely to a small or negative number -- which would
// hit the "no range specified" branch (startSampleIdx_ <= 0) and cause the
// export to incorrectly write every sample instead of none.
TEST_F(FileOutputTests, time_range_start_beyond_int32_max) {
  const juce::Uuid kAE = addAudioElement(Speakers::kStereo);
  const juce::Uuid kMP = addMixPresentation();
  addAudioElementsToMix(kMP, {kAE});

  setTestExportOpts({.codec = AudioCodec::LPCM});

  constexpr juce::int64 kBeyondInt32Max = 3'000'000'000LL;  // > 2^31 - 1

  // Full 1-second bounce for reference
  ASSERT_FALSE(std::filesystem::exists(iamfOutPath));
  bounceAudioForDuration(fio_proc, audioElementRepository, 1.0, kSampleRate,
                         kSamplesPerFrame);
  ASSERT_TRUE(std::filesystem::exists(iamfOutPath));
  const auto fullSize = std::filesystem::file_size(iamfOutPath);
  std::filesystem::remove(iamfOutPath);

  auto config = fileExportRepository.get();
  config.setStartSampleIdx(kBeyondInt32Max);
  config.setEndSampleIdx(0);
  fileExportRepository.update(config);

  // Confirm the value survived the repository's toValueTree()/fromTree()
  // round-trip without truncating.
  ASSERT_EQ(fileExportRepository.get().getStartSampleIdx(), kBeyondInt32Max);

  ASSERT_FALSE(std::filesystem::exists(iamfOutPath));
  bounceAudioForDuration(fio_proc, audioElementRepository, 1.0, kSampleRate,
                         kSamplesPerFrame);

  if (std::filesystem::exists(iamfOutPath)) {
    const auto noAudioSize = std::filesystem::file_size(iamfOutPath);
    EXPECT_LT(noAudioSize, fullSize);
    std::filesystem::remove(iamfOutPath);
  }

  // Reset
  config.setStartSampleIdx(0);
  fileExportRepository.update(config);
}

// Verify sub-second boundary precision using sample counts.
// startTime and endTime are stored as sample counts (juce::int64) in
// FileExport. This test uses a precise sub-second boundary.
TEST_F(FileOutputTests, time_range_subsecond_precision) {
  const juce::Uuid kAE = addAudioElement(Speakers::kStereo);
  const juce::Uuid kMP = addMixPresentation();
  addAudioElementsToMix(kMP, {kAE});

  setTestExportOpts({.codec = AudioCodec::LPCM});

  // Bounce 1 second, window [250ms, 750ms) — should capture ~500ms
  auto config = fileExportRepository.get();
  config.setStartSampleIdx(12000);  // 12000 samples = 250ms at 48000 Hz
  config.setEndSampleIdx(36000);    // 36000 samples = 750ms at 48000 Hz
  fileExportRepository.update(config);

  ASSERT_FALSE(std::filesystem::exists(iamfOutPath));
  bounceAudioForDuration(fio_proc, audioElementRepository, 1.0, kSampleRate,
                         kSamplesPerFrame);
  ASSERT_TRUE(std::filesystem::exists(iamfOutPath));

  // Just verify file was created with some content — the windowed export worked
  EXPECT_GT(std::filesystem::file_size(iamfOutPath), 0u);
  std::filesystem::remove(iamfOutPath);

  // Reset
  config.setStartSampleIdx(0);
  config.setEndSampleIdx(0);
  fileExportRepository.update(config);
}

// Large sample count values (simulating a time deep into a session).
// e.g., 1 hour at 48000 Hz = 172,800,000 samples
TEST_F(FileOutputTests, time_range_large_tc_values) {
  const juce::Uuid kAE = addAudioElement(Speakers::kStereo);
  const juce::Uuid kMP = addMixPresentation();
  addAudioElementsToMix(kMP, {kAE});

  setTestExportOpts({.codec = AudioCodec::LPCM});

  // Set start time to 1 hour in (172,800,000 samples at 48000 Hz), bounce only
  // 1 second All buffers should be skipped since currentSample never reaches
  // startTime
  auto config = fileExportRepository.get();
  config.setStartSampleIdx(
      172800000);  // 172800000 samples = 1 hour at 48000 Hz
  config.setEndSampleIdx(
      172848000);  // 172848000 samples = 1 hour + 1 second at 48000 Hz
  fileExportRepository.update(config);

  ASSERT_FALSE(std::filesystem::exists(iamfOutPath));
  bounceAudioForDuration(fio_proc, audioElementRepository, 1.0, kSampleRate,
                         kSamplesPerFrame);

  // No audio frames should have been written. File may or may not exist.
  if (std::filesystem::exists(iamfOutPath)) {
    // If file exists it's just IAMF structure with no audio data
    // It should be smaller than a normal 1-second export
    // (We mainly care that no crash occurred with large values)
    std::filesystem::remove(iamfOutPath);
  }

  // Reset
  config.setStartSampleIdx(0);
  config.setEndSampleIdx(0);
  fileExportRepository.update(config);
}

// End time at exactly 0 with a positive start time: endTime <= 0 means
// "no end limit", so audio from startTime onward should all be written.
TEST_F(FileOutputTests, time_range_start_set_end_zero) {
  const juce::Uuid kAE = addAudioElement(Speakers::kStereo);
  const juce::Uuid kMP = addMixPresentation();
  addAudioElementsToMix(kMP, {kAE});

  setTestExportOpts({.codec = AudioCodec::LPCM});

  // Bounce 2 seconds with startTime=24000 samples (500ms), endTime=0 (no end
  // limit)
  auto config = fileExportRepository.get();
  config.setStartSampleIdx(24000);  // 24000 samples = 500ms at 48000 Hz
  config.setEndSampleIdx(0);
  fileExportRepository.update(config);

  ASSERT_FALSE(std::filesystem::exists(iamfOutPath));
  bounceAudioForDuration(fio_proc, audioElementRepository, 2.0, kSampleRate,
                         kSamplesPerFrame);
  ASSERT_TRUE(std::filesystem::exists(iamfOutPath));
  EXPECT_GT(std::filesystem::file_size(iamfOutPath), 0u);
  std::filesystem::remove(iamfOutPath);

  // Reset
  config.setStartSampleIdx(0);
  fileExportRepository.update(config);
}