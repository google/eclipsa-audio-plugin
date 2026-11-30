# Copyright 2025 Google LLC
#
# Licensed under the Apache License, Version 2.0 (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at
#
#      http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS,
# WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
# See the License for the specific language governing permissions and
# limitations under the License.

eclipsa_add_test(test_export_error_banner ExportErrorBanner_test.cpp "components")
eclipsa_add_test(test_youtube_upload YouTubeUpload_test.cpp "components")
eclipsa_add_test(test_room_coordinates Coordinates_test.cpp "components")
eclipsa_add_test(test_elevation_geometry ElevationGeometry_test.cpp "components")
eclipsa_add_test(test_elevation_surfaces ElevationSurfaces_test.cpp "components")
eclipsa_add_test(test_height_indicator HeightIndicator_test.cpp "components")
eclipsa_add_test(test_panner_input PannerInput_test.cpp "components")
eclipsa_add_test(test_panner_screen_face PannerScreenFace_test.cpp "components")
eclipsa_add_test(test_listener_head ListenerHead_test.cpp "components")
eclipsa_add_test(test_text_editor_controlled_dial TextEditorControlledDial_test.cpp "components")
eclipsa_add_test(test_panner_source_display PannerSourceDisplay_test.cpp "components;processors")
eclipsa_add_test(test_selection_box SelectionBox_test.cpp "components")
eclipsa_add_test(test_loudness_warning_banner LoudnessWarningBanner_test.cpp "components")
eclipsa_add_test(test_mix_presentation_warning_banner MixPresentationWarningBanner_test.cpp "components")
eclipsa_add_test(test_segmented_toggle_button SegmentedToggleButton_test.cpp "components")
eclipsa_add_test(test_audio_file_player AudioFilePlayer_test.cpp "components")
eclipsa_add_test(test_display_fitted_editor_size DisplayFittedEditorSize_test.cpp "components")
eclipsa_add_test(test_eclipsa_look_and_feel EclipsaLookAndFeel_test.cpp "components")
eclipsa_add_test(test_button_fonts ButtonFonts_test.cpp "components;processors")
eclipsa_add_test(test_outline_title OutlineTitle_test.cpp "components")
eclipsa_add_test(test_cap_centred_text CapCentredText_test.cpp "components")
eclipsa_add_test(test_text_fonts TextFonts_test.cpp "components;processors")
