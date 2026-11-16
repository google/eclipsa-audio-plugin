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

#include "../src/RendererProcessor.h"

#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <string>

#include "data_repository/implementation/AudioElementRepository.h"
#include "data_repository/implementation/FileExportRepository.h"
#include "data_repository/implementation/RoomSetupRepository.h"
#include "data_structures/src/ActiveMixPresentation.h"
#include "data_structures/src/AudioElement.h"
#include "data_structures/src/FileExport.h"
#include "data_structures/src/RoomSetup.h"
#include "juce_core/system/juce_PlatformDefs.h"
#include "substream_rdr/substream_rdr_utils/Speakers.h"

void manuallyConfigureRepositories(
    RendererProcessor& rendererProcessor,
    const Speakers::AudioElementSpeakerLayout& layout = Speakers::kStereo) {
  // add a stereo audio element
  AudioElement audioElement;
  audioElement.setName("Audio Element");
  audioElement.setDescription(layout.toString());
  audioElement.setChannelConfig(layout);
  audioElement.setFirstChannel(0);
  AudioElementRepository& aeRepo = rendererProcessor.getRepositories().aeRepo_;
  aeRepo.add(audioElement);

  // create a mix presentation
  // add the audio element to the mix presentation
  MixPresentationRepository& mixPresentationRepository =
      rendererProcessor.getRepositories().mpRepo_;
  MixPresentation mixPresentation;
  mixPresentation.setName("Mix Presentation");
  mixPresentation.setLanguage(LanguageData::MixLanguages::English);

  const juce::Uuid mixPresID = mixPresentation.getId();
  mixPresentation.addAudioElement(audioElement.getId(), 1.f, "Audio Element");
  mixPresentationRepository.updateOrAdd(mixPresentation);

  // update the activeMixPresentationRepository
  ActiveMixRepository& activeMixRepository =
      rendererProcessor.getRepositories().activeMPRepo_;
  ActiveMixPresentation activeMix(mixPresID);
  activeMixRepository.update(activeMix);

  RoomSetupRepository& roomSetupRepository =
      rendererProcessor.getRepositories().roomSetupRepo_;
  RoomSetup roomSetup;
  roomSetup.setSpeakerLayout(speakerLayoutConfigurationOptions[0]);
  roomSetupRepository.update(roomSetup);
}

TEST(test_renderer_processor, processor_chain) {
  // Data used by all test fixtures:
  // Constants
  const int kSampleRate = 48e3;
  const int kSamplesPerFrame = 128;
  // Set the duration of the input video file.
  const float kAudioDuration_s = 0.2f;
  const int kTotalSamples = kAudioDuration_s * kSampleRate;

  RendererProcessor rendererProcessor;
  manuallyConfigureRepositories(rendererProcessor);

  // Generate a 440Hz tone
  // will pass to the renderer processor
  const float kAmplitude_ = 0.1f;
  juce::AudioBuffer<float> sineWaveAudio(1, kSamplesPerFrame);
  for (int i = 0; i < kSamplesPerFrame; ++i) {
    sineWaveAudio.setSample(
        0, i, kAmplitude_ * std::sin(2 * M_PI * 440 * (float)i / kSampleRate));
  }

  // Copy the the sine wave audio to each buffer channel
  const int kNumChannels_ = Speakers::kHOA5.getNumChannels();
  const Speakers::AudioElementSpeakerLayout layout(
      rendererProcessor.getRepositories()
          .aeRepo_.getFirst()
          .value()
          .getChannelConfig());

  juce::AudioBuffer<float> audioBuffer(kNumChannels_, kSamplesPerFrame);
  juce::MidiBuffer midiBuffer;
  for (int i = 0; i < layout.getNumChannels(); ++i) {
    audioBuffer.copyFrom(i, 0, sineWaveAudio, 0, 0, kSamplesPerFrame);
  }

  // Apply arbitrary gains to the first 2 channels
  const int numChannelsModified = 2;
  const std::array<float, numChannelsModified> gains = {2.f, 0.5f};

  MultiChannelRepository& multiChannelRepository =
      rendererProcessor.getRepositories().chGainRepo_;
  // update the repository with the gains
  for (int i = 0; i < gains.size(); ++i) {
    ChannelGains channelGains = multiChannelRepository.get();
    channelGains.setChannelGain(i, gains[i]);
    multiChannelRepository.update(channelGains);
  }

  // Process the audio buffer
  rendererProcessor.prepareToPlay(kSampleRate, kSamplesPerFrame);

  rendererProcessor.processBlock(audioBuffer, midiBuffer);

  // confirm the gains were applied
  for (int i = 0; i < kNumChannels_; ++i) {
    for (int j = 0; j < kSamplesPerFrame; ++j) {
      if (i < numChannelsModified) {
        ASSERT_EQ(audioBuffer.getSample(i, j),
                  sineWaveAudio.getSample(0, j) * gains[i]);
      }
    }
  }
}

std::filesystem::path manuallyConfigureFileExport(
    RendererProcessor& rendererProcessor, const juce::String& fileName,
    const float kAudioDuration_s, const int& kSampleRate) {
  // Set up an output filepath for the file export
  const juce::String extension = ".iamf";
  jassert(fileName.contains(extension));
  juce::String iamfPathStr(juce::File::getCurrentWorkingDirectory()
                               .getChildFile(fileName)
                               .getFullPathName());
  std::filesystem::path iamfPath(iamfPathStr.toStdString());
  std::filesystem::remove(iamfPath);
  FileExportRepository& fileExportRepository =
      rendererProcessor.getRepositories().fioRepo_;

  const juce::String fileWithOutExtension =
      fileName.substring(0, fileName.length() - extension.length());
  FileExport ex = fileExportRepository.get();
  ex.setExportFolder(
      juce::File::getCurrentWorkingDirectory().getFullPathName());
  ex.setExportFile(juce::File::getCurrentWorkingDirectory()
                       .getChildFile(fileWithOutExtension)
                       .getFullPathName());
  ex.setSampleRate(kSampleRate);
  ex.setExportAudio(true);
  ex.setAudioFileFormat(AudioFileFormat::IAMF);
  ex.setProfile(FileProfile::BASE);
  fileExportRepository.update(ex);
  return iamfPath;
}

TEST(test_renderer_processor, validate_up_mixing) {
  // Data used by all test fixtures:
  // Constants
  const int kSampleRate = 48e3;
  const int kSamplesPerFrame = 128;
  // Set the duration of the input video file.
  const float kAudioDuration_s = 0.2f;
  const int kTotalSamples = kAudioDuration_s * kSampleRate;

  RendererProcessor rendererProcessor;
  manuallyConfigureRepositories(rendererProcessor, Speakers::kMono);

  // Generate a 440Hz tone
  // will pass to the renderer processor
  juce::AudioBuffer<float> sineWaveAudio(1, kSamplesPerFrame);
  for (int i = 0; i < kSamplesPerFrame; ++i) {
    sineWaveAudio.setSample(0, i,
                            std::sin(2 * M_PI * 440 * (float)i / kSampleRate));
  }

  // Copy the the sine wave audio to each buffer channel
  const int kNumChannels_ = Speakers::kHOA5.getNumChannels();
  const Speakers::AudioElementSpeakerLayout layout(
      rendererProcessor.getRepositories()
          .aeRepo_.getFirst()
          .value()
          .getChannelConfig());

  const int numChannelsModified = layout.getNumChannels();

  juce::AudioBuffer<float> audioBuffer(kNumChannels_, kSamplesPerFrame);
  juce::MidiBuffer midiBuffer;
  for (int i = 0; i < layout.getNumChannels(); ++i) {
    audioBuffer.copyFrom(i, 0, sineWaveAudio, 0, 0, kSamplesPerFrame);
  }

  // Process the audio buffer
  rendererProcessor.prepareToPlay(kSampleRate, kSamplesPerFrame);

  rendererProcessor.processBlock(audioBuffer, midiBuffer);

  // confirm the gains were applied
  for (int i = 0; i < kNumChannels_; ++i) {
    for (int j = 0; j < kSamplesPerFrame; ++j) {
      if (i < 2) {
        ASSERT_NEAR(audioBuffer.getSample(i, j),
                    0.707f * sineWaveAudio.getSample(0, j), 0.01f);
      }
    }
  }
}
namespace {
ExportProfile storedExportProfile(RendererProcessor& processor) {
  return processor.getRepositories().roomSetupRepo_.get().getExportProfile();
}

void setStoredExportProfile(RendererProcessor& processor,
                            const ExportProfile profile) {
  RoomSetupRepository& repo = processor.getRepositories().roomSetupRepo_;
  RoomSetup setup = repo.get();
  setup.setExportProfile(profile);
  repo.update(setup);
}
}  // namespace

// A fresh renderer instance starts on the YouTube - Base profile.
TEST(RendererProcessorExportProfile, fresh_instance_is_youtube_base) {
  RendererProcessor processor;
  EXPECT_EQ(storedExportProfile(processor), ExportProfile::kYouTubeBase);
}

// A saved state with no export_profile, as written before the profile
// existed, loads as Open.
TEST(RendererProcessorExportProfile, legacy_state_loads_open) {
  juce::MemoryBlock state;
  {
    RendererProcessor source;
    source.getStateInformation(state);
  }
  std::unique_ptr<juce::XmlElement> xml =
      juce::AudioProcessor::getXmlFromBinary(state.getData(),
                                             static_cast<int>(state.getSize()));
  ASSERT_NE(xml, nullptr);
  juce::XmlElement* roomSetup =
      xml->getChildByName(RoomSetup::kTreeType.toString());
  ASSERT_NE(roomSetup, nullptr);
  ASSERT_TRUE(roomSetup->hasAttribute(RoomSetup::kExportProfile.toString()));
  roomSetup->removeAttribute(RoomSetup::kExportProfile.toString());
  juce::MemoryBlock legacyState;
  juce::AudioProcessor::copyXmlToBinary(*xml, legacyState);

  RendererProcessor restored;
  restored.setStateInformation(legacyState.getData(),
                               static_cast<int>(legacyState.getSize()));
  EXPECT_EQ(storedExportProfile(restored), ExportProfile::kOpen);
}

// Saving and restoring the plugin state keeps each export profile.
TEST(RendererProcessorExportProfile, state_round_trip_keeps_value) {
  for (const ExportProfile profile :
       {ExportProfile::kYouTubeSimple, ExportProfile::kYouTubeBase,
        ExportProfile::kOpen}) {
    juce::MemoryBlock state;
    {
      RendererProcessor source;
      setStoredExportProfile(source, profile);
      source.getStateInformation(state);
    }
    RendererProcessor restored;
    // Start from the other value so the restore has to change it.
    setStoredExportProfile(restored, profile == ExportProfile::kOpen
                                         ? ExportProfile::kYouTubeSimple
                                         : ExportProfile::kOpen);
    restored.setStateInformation(state.getData(),
                                 static_cast<int>(state.getSize()));
    EXPECT_EQ(storedExportProfile(restored), profile);
  }
}

// Restoring serialized state with manualExport enabled must clear the flag on
// non-Premiere hosts and leave any target export file untouched.
TEST(test_renderer_processor, set_state_information_clears_manual_export) {
  const std::filesystem::path kSentinelPath =
      std::filesystem::current_path() / "renderer_restore_sentinel.wav";
  struct ScopedSentinelCleanup {
    std::filesystem::path path;
    ~ScopedSentinelCleanup() {
      std::error_code ec;
      std::filesystem::remove(path, ec);
    }
  } cleanup{kSentinelPath};
  std::filesystem::remove(kSentinelPath);
  {
    std::ofstream out(kSentinelPath);
    out << "keep";
  }

  juce::MemoryBlock state;
  {
    RendererProcessor source;
    FileExportRepository& exportRepo = source.getFileExportRepository();
    FileExport config = exportRepo.get();
    config.setExportFile(kSentinelPath.string());
    config.setExportAudio(true);
    config.setAudioFileFormat(AudioFileFormat::WAV);
    config.setManualExport(false);
    exportRepo.update(config);
    source.getStateInformation(state);
  }

  std::unique_ptr<juce::XmlElement> xml =
      juce::AudioProcessor::getXmlFromBinary(state.getData(),
                                             static_cast<int>(state.getSize()));
  ASSERT_NE(xml, nullptr);
  juce::XmlElement* fileExportXml =
      xml->getChildByName(FileExport::kTreeType.toString());
  ASSERT_NE(fileExportXml, nullptr);
  fileExportXml->setAttribute(FileExport::kManualExport.toString(), 1);
  juce::MemoryBlock modifiedState;
  juce::AudioProcessor::copyXmlToBinary(*xml, modifiedState);

  RendererProcessor restored;
  restored.setStateInformation(modifiedState.getData(),
                               static_cast<int>(modifiedState.getSize()));

  EXPECT_FALSE(restored.getFileExportRepository().get().getManualExport());
  ASSERT_TRUE(std::filesystem::exists(kSentinelPath));
  std::ifstream in(kSentinelPath);
  std::string content;
  std::getline(in, content);
  EXPECT_EQ(content, "keep");
}
