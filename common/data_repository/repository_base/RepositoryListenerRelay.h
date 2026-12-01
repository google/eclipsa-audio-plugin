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

// Forwards ValueTree callbacks from any thread to a target that is set and
// cleared on the message thread. ListenerList does not wait for a callback in
// flight when a listener is removed, so a short-lived listener registers
// through a relay owned by the repositories' owner instead. clearTarget waits
// for a forwarded callback still running, so the target can be destroyed once
// it returns.
class RepositoryListenerRelay : public juce::ValueTree::Listener {
 public:
  void setTarget(juce::ValueTree::Listener* target) {
    const juce::ScopedLock lock(lock_);
    target_ = target;
  }

  // Leaves a newer target in place.
  void clearTarget(juce::ValueTree::Listener* target) {
    const juce::ScopedLock lock(lock_);
    if (target_ == target) {
      target_ = nullptr;
    }
  }

  void valueTreePropertyChanged(juce::ValueTree& tree,
                                const juce::Identifier& property) override {
    const juce::ScopedLock lock(lock_);
    if (target_ != nullptr) {
      target_->valueTreePropertyChanged(tree, property);
    }
  }

  void valueTreeChildAdded(juce::ValueTree& parent,
                           juce::ValueTree& child) override {
    const juce::ScopedLock lock(lock_);
    if (target_ != nullptr) {
      target_->valueTreeChildAdded(parent, child);
    }
  }

  void valueTreeChildRemoved(juce::ValueTree& parent, juce::ValueTree& child,
                             int index) override {
    const juce::ScopedLock lock(lock_);
    if (target_ != nullptr) {
      target_->valueTreeChildRemoved(parent, child, index);
    }
  }

  void valueTreeChildOrderChanged(juce::ValueTree& parent, int oldIndex,
                                  int newIndex) override {
    const juce::ScopedLock lock(lock_);
    if (target_ != nullptr) {
      target_->valueTreeChildOrderChanged(parent, oldIndex, newIndex);
    }
  }

  void valueTreeParentChanged(juce::ValueTree& tree) override {
    const juce::ScopedLock lock(lock_);
    if (target_ != nullptr) {
      target_->valueTreeParentChanged(tree);
    }
  }

  void valueTreeRedirected(juce::ValueTree& tree) override {
    const juce::ScopedLock lock(lock_);
    if (target_ != nullptr) {
      target_->valueTreeRedirected(tree);
    }
  }

 private:
  juce::CriticalSection lock_;
  juce::ValueTree::Listener* target_ = nullptr;
};
