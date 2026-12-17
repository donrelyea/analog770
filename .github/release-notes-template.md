# Analog770 __TAG__

Tester builds for macOS (universal, arm64 and x86_64) and Windows (x64). The zip files on this release can be downloaded without a GitHub account.

Not affiliated with, endorsed by, or sponsored by Korg Inc. Korg is a trademark of its respective owner.

## macOS

`Analog770-macOS-universal.zip` contains the VST3, the Audio Unit, and the standalone app.

1. Unzip the archive.
2. Copy `Analog770.vst3` to `~/Library/Audio/Plug-Ins/VST3/` (or `/Library/Audio/Plug-Ins/VST3/`).
3. Copy `Analog770.component` to `~/Library/Audio/Plug-Ins/Components/` if you want the Audio Unit.
4. Quit and relaunch the DAW so it rescans. In Reason, open Preferences > Folders and make sure the VST3 folder is listed, then relaunch. Analog770 shows up as an instrument under Relyea.
5. `Analog770.app` is the standalone.

If macOS quarantines an unsigned download, clear it:

```
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/Analog770.vst3
```

Do the same for the Audio Unit and the app if you copied those. A stapled Developer ID build does not need that.

## Windows

`Analog770-Windows-x64.zip` contains the VST3 and the standalone app.

1. Unzip the archive.
2. Copy the `Analog770.vst3` folder to `C:\Program Files\Common Files\VST3\`.
3. Rescan plug-ins in the DAW, or quit and relaunch it.
4. `Analog770.exe` is the standalone. Run it from the unzipped folder.

`INSTALL-WINDOWS.txt` in the zip says the same thing.

## License

GNU Affero General Public License v3. `README.md` and `LICENSES.md` are inside each zip.
