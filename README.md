# CheebowAudioKit SDK

The parts of CheebowAudioKit, CHEEBOW's audio plug-in development kit, that published CHEEBOW
products are built from. It is here so that anyone can build those products from their source.

- License: GNU Affero General Public License v3.0 or later (`LICENSE`). Copyright (C) 2026 CHEEBOW.
- This repository is **generated**. CheebowAudioKit is developed in a separate repository; each commit
  here is an export of one commit of it, recorded in `SDK-MANIFEST.json` (`source.commit`), together
  with the SHA-256 of every file. Changes are not made or accepted here.
- It contains only what published products need. At present that is the JUCE-independent Core:
  safe file saving (`SafeFileWriter`, `FileStamp`) and folder locks (`FolderLock`), POSIX (macOS),
  and the check for JSON numbers that JUCE's JSON parser cannot read without overflowing
  (`jsonHasUnsafeNumber`, `cheebow/audio/JsonSafety.h`; call it before `juce::JSON::parse`), parameter
  descriptors with the value mapping of `juce::NormalisableRange` (`cheebow/audio/ParameterDescriptor.h`)
  and the validation of a saved state's parameter values against them (`cheebow/audio/StateValidation.h`).

## Use

Pin a full commit SHA of this repository:

```cmake
include(FetchContent)
FetchContent_Declare(CheebowAudioKit
    GIT_REPOSITORY https://github.com/cheebow/CheebowAudioKit-SDK.git
    GIT_TAG <full commit SHA>
    EXCLUDE_FROM_ALL)
FetchContent_MakeAvailable(CheebowAudioKit)
target_link_libraries(MyTarget PRIVATE CheebowAudioKit::core)
```

Requirements: CMake 3.25 or later, a C++20 compiler, macOS 12 or later.

### Test builds

`cheebow/testing/FileFaults.h` (in `testing/core/include`) holds failure-injection switches for test
programs. They exist only when the SafeFile source is compiled with `CHEEBOW_AUDIO_FILE_FAULTS=1`
(`CHEEBOW_CORE_SAFEFILE_SOURCES`); `CheebowAudioKit::core`, which products link, never contains them.

## Checking an export

`SDK-MANIFEST.json` lists every file of the export with its size and SHA-256. Nothing else belongs to it.
