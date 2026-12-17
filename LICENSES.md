# Licences

## Analog770

Copyright (C) 2026 Don Relyea.

Analog770 is free software under the GNU Affero General Public License, version 3. The full text is in [LICENSE](LICENSE). You can redistribute it and change it under those terms. If you distribute a binary, or run a modified version as a network service, the AGPL requires you to offer the corresponding source under the same license.

## JUCE

The plugin is built with [JUCE 9.0.6](https://juce.com). JUCE is not stored in this repository. CMake downloads it when you configure the build, or you can point CMake at a local checkout with `-DANALOG770_JUCE_PATH`.

This project uses JUCE under the **GNU AGPLv3** option, the same license as Analog770. That is the open-source path, not a paid JUCE seat. A binary built from this tree includes JUCE, so the source you offer with that binary has to include the JUCE pieces under the AGPL as well. JUCE's own terms are at [juce.com/legal/juce-9-licence](https://juce.com/legal/juce-9-licence/).

## Sound

Every factory sound is synthesized in `Source/Synth/Engine.cpp`. There are no sampled waveforms in the plugin or in `demos/`.

The oscillators use the published polyBLEP band-limiting method. The triangle is an integrated band-limited square. The filter is an original nonlinear zero-delay state-variable pair (trapezoidal integration, with saturation in the signal path). Pink noise uses Paul Kellet's published economy filter.

## Other tools

- pluginval, used only in CI, is GPL. It is downloaded at build time and is not linked into Analog770.
- The macOS workflow uses GitHub Actions, CMake, Ninja, ccache, and ffmpeg.
- The Windows workflow uses GitHub Actions, CMake, and MSVC.
