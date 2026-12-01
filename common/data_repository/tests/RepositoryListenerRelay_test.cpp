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

#include "../repository_base/RepositoryListenerRelay.h"

#include <gtest/gtest.h>
#include <juce_data_structures/juce_data_structures.h>

#include <atomic>
#include <chrono>
#include <thread>

namespace {

const juce::Identifier kTreeType{"relay_test"};
const juce::Identifier kValue{"value"};

class CountingListener : public juce::ValueTree::Listener {
 public:
  void valueTreePropertyChanged(juce::ValueTree&,
                                const juce::Identifier&) override {
    ++calls;
  }
  int calls = 0;
};

// Holds a property callback open until released, to model a callback that a
// processor thread is still running.
class BlockingListener : public juce::ValueTree::Listener {
 public:
  void valueTreePropertyChanged(juce::ValueTree&,
                                const juce::Identifier&) override {
    entered = true;
    while (!released) {
      std::this_thread::yield();
    }
  }
  std::atomic<bool> entered{false};
  std::atomic<bool> released{false};
};

}  // namespace

// The relay forwards to its target, and stops once that target is cleared.
TEST(RepositoryListenerRelay, forwards_until_target_cleared) {
  juce::ValueTree tree(kTreeType);
  RepositoryListenerRelay relay;
  CountingListener target;
  tree.addListener(&relay);
  relay.setTarget(&target);

  tree.setProperty(kValue, 1, nullptr);
  EXPECT_EQ(target.calls, 1);

  relay.clearTarget(&target);
  tree.setProperty(kValue, 2, nullptr);
  EXPECT_EQ(target.calls, 1);
  tree.removeListener(&relay);
}

// Clearing an old target leaves a newer one in place.
TEST(RepositoryListenerRelay, clearing_stale_target_keeps_current) {
  juce::ValueTree tree(kTreeType);
  RepositoryListenerRelay relay;
  CountingListener oldTarget;
  CountingListener newTarget;
  tree.addListener(&relay);
  relay.setTarget(&oldTarget);
  relay.setTarget(&newTarget);

  relay.clearTarget(&oldTarget);
  tree.setProperty(kValue, 1, nullptr);
  EXPECT_EQ(newTarget.calls, 1);
  EXPECT_EQ(oldTarget.calls, 0);
  tree.removeListener(&relay);
}

// clearTarget waits for a callback running on another thread to finish, so
// the target can be destroyed once it returns.
TEST(RepositoryListenerRelay, clear_target_waits_for_running_callback) {
  juce::ValueTree tree(kTreeType);
  RepositoryListenerRelay relay;
  BlockingListener target;
  tree.addListener(&relay);
  relay.setTarget(&target);

  std::thread processorThread(
      [&tree] { tree.setProperty(kValue, 1, nullptr); });
  while (!target.entered) {
    std::this_thread::yield();
  }

  std::atomic<bool> cleared{false};
  std::thread messageThread([&relay, &target, &cleared] {
    relay.clearTarget(&target);
    cleared = true;
  });
  std::this_thread::sleep_for(std::chrono::milliseconds(100));
  EXPECT_FALSE(cleared);

  target.released = true;
  processorThread.join();
  messageThread.join();
  EXPECT_TRUE(cleared);
  tree.removeListener(&relay);
}
