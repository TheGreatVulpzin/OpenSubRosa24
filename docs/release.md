# Server releases

Download the server package from [Releases](https://github.com/TheGreatVulpzin/OpenSubRosa24/releases).
Each release contains a zip and its `.zip.sha256` file.
Extract the zip, open `opensubrosa_launcher.exe`, select the server folder, then save the server settings.
Click **Start** on Server. **Stop** and window close request a safe stop between server ticks.
The package includes `data/`. The launcher creates `config.txt` on first use, with a new admin password. No separate server installation is needed.

## Build a local package

Use Windows, MSVC x86, CMake, Git and Windows PowerShell 5.1 or PowerShell 7.
The launcher uses the .NET Framework 4 C# compiler that comes with Windows.
It stays x86 and uses no external packages. The public default configuration is an embedded resource.
The build needs no game executable or recordings. The package needs the approved data directory.

```powershell
cmd /c tools\build_hook.bat
cmd /c tools\launcher\build.bat
python -I tools/ci/check_repo.py
.\instrumentation\tests\test_package.ps1
.\instrumentation\tests\test_release_notes.ps1
.\tools\release\make_package.ps1 -Version v0.0.2-test -DataDir original\blackhouser\data
.\instrumentation\tests\test_launcher.ps1
```

Check each command exit code before the next command.
`-DataDir` names the directory that contains `city.sbc`, `block/`, `building/`, `texture/` and `weapon/`.
Without `-Version`, the script uses the Actions tag or an exact tag at `HEAD`.
An explicit version does not create a tag. The script normalizes `0.0.2-test` to `v0.0.2-test`.

Output:

```text
build/package/OpenSubRosa-server-v0.0.2-test/
build/package/OpenSubRosa-server-v0.0.2-test.zip
build/package/OpenSubRosa-server-v0.0.2-test.zip.sha256
```

The package contains three executables, `LEIA-ME.txt`, `version.txt`, `record_focus.txt`, `recording_functions.csv`, `recording_scenarios.txt`, `readme.txt` and `data/`. It has no `config.txt`.
`version.txt` contains the version tag, short commit hash and UTC package date.
The script checks paths, executable formats, game binary hashes, public defaults and the final zip entries.
It rejects private configuration and unexpected files left by an earlier run.
Use a new version or an empty package directory when the data file list changes.
Do not commit anything under `build/`.

The launcher test opens the panel and runs the real server in a new directory under `build/launcher-tests/`.
It uses `build/package/OpenSubRosa-server-v0.0.2-test/data/` as its local data fixture.
It checks default configuration, saved server keys, masked passwords, Start, Stop, window close and Debug presets.
It creates fake packet, configuration, dump, note and recording files, then checks that Save Log exports only the log.
Screenshots go to `build/launcher-screens/`. Test network errors and checksum failures use local fixtures.
The launcher test uses the real package version for its screenshots.
A full automatic update needs a newer published release with its server zip and `.zip.sha256` asset.

The launcher updates only the three executables, `LEIA-ME.txt`, `version.txt`, `record_focus.txt`, `recording_functions.csv` and `recording_scenarios.txt`.
It saves old files under `backup/`. It keeps `config.txt`, `data/`, `readme.txt` and `user/`.
For a first installation, extract the complete package into a new directory.
Older launchers do not install the renamed server executable.
Copy the three `opensubrosa` executables from the package before the first start.
Keep `config.txt`, `data/` and `user/`.

## Name and version in the game

The product name is OpenSubRosa. The GitHub repository keeps the name OpenSubRosa24 until its owner renames it.
The client shows the name and the version in the main menu (the version is below the name) and in the window title.
The default name of a new server is "OpenSubRosa Server".
The settings folder of the client and the game folder of the server keep the name "Sub Rosa", so the settings of an old install stay.

The version text comes from CMake (`SR_VERSION_TEXT`, `src/include/sr_version.h`):

- The release workflow sets `OPENSUBROSA_VERSION` to the release tag (for example `v0.2.0`). The game, `version.txt` and the release name show the same text.
- A local build uses the output of `git describe --tags --always --dirty`, or `dev` when git is missing.
- The number "Alpha 24" in the server list is the network version of the game. It does not change: it keeps old clients and servers compatible.
- CMake reads the version when it configures. A new tag needs a new configure (a fresh `build/` folder, as in the workflow).

The launcher and the package files use the names `opensubrosa_server.exe`, `opensubrosa_server_record.exe` and `opensubrosa_launcher.exe`.
The zip is `OpenSubRosa-server-<tag>.zip`. An older launcher looks for `OpenSubRosa24-server-<tag>.zip` and does not find the new release:
copy the new executables by hand once. The new launcher updates itself from then on.

## Client package

One tag `vX.Y.Z` makes one GitHub release with two zips: `OpenSubRosa-server-<tag>.zip` and `OpenSubRosa-client-<tag>.zip`
(each with its `.sha256` file). The release title is `OpenSubRosa <tag>`.
The client zip holds `opensubrosa_client.exe` (the native client), `LEIA-ME.txt`, `version.txt`, the folders `data`, `shader`, `sound`
and `texture`, and the DLL files that the client loads (`SDL2.dll`, `OpenAL32.dll`, `wrap_oal.dll`, `libspeex.dll`, `libspeexdsp.dll`).

The game data and the DLL files are not in git. They come from the data release `client-data-0.24`, in the same way as the server data:

```powershell
.\tools\release\make_client_data_zip.ps1 -Source original\client
gh release create client-data-0.24 build\package\data-release\client-data-0.24.zip build\package\data-release\client-data-0.24.zip.sha256 `
    --title "Client data 0.24" --notes "Game data and DLL files of the client. The release workflow uses them."
```

The script refuses any file outside the list of `tools\release\client_data.ps1` (executables, `config.txt`, user files).
A data release has no version tag, so the launcher does not offer it as an update.
Without the `client-data-0.24` release the workflow warns and publishes only the server zip.

Local test of the client package (needs `build\hook\opensubrosa_client_native.exe`, from `tools\build_native.bat subvulpes-client-native`):

```powershell
.\instrumentation\tests\test_client_package.ps1
$data = .\tools\release\make_client_data_zip.ps1 -Source original\client
.\tools\release\make_client_package.ps1 -Version v0.0.3-test -DataZip $data.Zip -DataChecksum $data.Checksum
```

`make_client_package.ps1` checks the data zip against its checksum, refuses any entry outside the list, checks that the executable is x86
and that each DLL it needs is in the package or in the system folder (with `dumpbin`, when it is in the PATH).

The CI (`ci.yml`) builds the normal server and the native client on each push and pull request. It does not run the client:
the smoke test needs the game data and a window (`tools/native_test.sh`).

## Launcher operation

The launcher stores the last server folder as `server_folder` in `launcher.ini` beside the launcher.
Server options use `servername`, `maxnumofplayers`, `roundtime`, `port` and `serverpassword` from `src/game/options.c`.
The launcher makes a 16 character password when `config.txt` has none, and refuses to start the server with a blank password. The password starts masked. **Show** reveals or masks it. It never enters `launcher.ini` or launcher log messages.
The player limit is 2 to 128. Round time is 1 to 30 minutes in Round mode.
If `config.txt` is missing, the launcher creates the embedded package default and names the missing file on one line.
It also names missing `data/`. Start needs that directory and the selected server executable.

Normal sessions write `logs/server.log` through `SV_LOG`. The launcher reads that file for live output.
Players and tick speed update when the server writes its minute status line.
Stop signals the named event in `SV_STOP_EVENT`. The server checks it between ticks, then flushes its files.
The launcher waits up to 15 seconds. A timeout leaves the process running and reports the error.
It does not replace safe shutdown with forced termination. Older server executables need the matching launcher update.

**Check for updates** reads the repository releases API with TLS 1.2 and compares tags with the first line of `version.txt`.
It excludes drafts, data releases and pre-releases by default. `pre_releases=1` enables pre-releases.
The Include pre-releases checkbox in Launcher settings writes the same option. Version comparison prevents downgrades.
The launcher shows only the release name, downloads its server zip and checks the release `.sha256` file.
Only a matching SHA-256 reaches the existing `UpdateFiles` installer.
The installer saves a backup and preserves `config.txt`, `data/`, `readme.txt` and `user/`.
The launcher executable updates at its own path if the selected server folder differs.
For **Update from a zip**, check the downloaded `.sha256` yourself before selecting the zip.

**Save Log** opens a file chooser and exports only the current session `server.log` as text.
The saved log and live output mask the current admin password and all text after `/admin ` on each line.
The saved log uses UTF-8. The source log stays unchanged.
It creates no zip and never scans directories for other files.
Configuration, packets, dumps, notes, recordings and version metadata stay outside the saved log.
It refuses to overwrite the live source file.

The top tabs are **Server**, **Server settings**, **Launcher settings** and **Debug**.
The window title reads the first line of `version.txt` in the selected server folder.
Server has Start, Stop, one state line, live output and Save Log. There is no second state in a status bar.
Server settings has Server, Game and Network groups with Save and Undo.
Launcher settings has the server folder, updates, Include pre-releases and Debug Mode.
The pre-release tooltip explains that these are test versions.

Enable **Debug Mode** in Launcher settings to show Debug. It is off by default.
**Ctrl+Shift+D** toggles the same option. `developer=1` in `launcher.ini` also enables it.
The next Start uses the selected preset when Debug Mode is on, regardless of the selected tab.
With Debug Mode off, Start runs without test captures.
Debug retains Normal Playtest, Harness Recording, Playtest (For Speed Issues), Crashhunt and Custom.
It also retains per-test directories, capture controls, marks, dumps, past tests and **Pack this test**.
Test archives can contain private data. Check them before sharing.

## Write the release summary

Commit and review the changes first. Wait for CI success on the commit you will tag.
Use an annotated version tag. Its message becomes the summary:

```powershell
git push origin main
gh run list --repo TheGreatVulpzin/OpenSubRosa24 --workflow ci.yml --limit 10
git tag -a v0.0.2-test -m "Windows server package with game data and a ready-to-edit configuration."
git push origin v0.0.2-test
```

These commands are for the maintainer. Do not run them before review and CI success.
Use the tag message for the short release summary. GitHub supplies the change list.
A manual run under **Actions > Release server package > Run workflow** accepts an existing `tag` and an optional `summary`.
A nonempty manual summary takes precedence over the tag message. An empty summary uses the annotated tag message.
If both are empty, the workflow logs a warning and uses `Server package.`.

The workflow downloads `server-data-0.24.zip` and its checksum with `GITHUB_TOKEN`.
It fails with a clear message if the data release or either asset is missing.
It checks SHA-256 and archive paths before extraction, then passes the data directory to the package script.
Only the release workflow requests `contents: write`. No new secret is needed.

The release body uses `tools/release/release-notes.md`.
It has the summary, one link to the Quick Start of the README, and the changes. The files and their `.sha256` files are in **Assets** on the page, so the
body does not repeat them. The Quick Start says which zip to take and what to open: keep its heading, because the link uses it.
GitHub's `generate-notes` API supplies changes since the nearest earlier version tag in the commit history.
The data tag and development tags do not set that range. The first version release requests all changes.
The formatter removes generated headings so all generated content stays inside **Changes**.
The release body starts with the summary.
Tags that contain `-` create pre-releases and do not become the latest release.
An existing release causes publication to fail. The workflow does not overwrite release assets.

## Preview the body locally

Save example GitHub notes in `build/package/changelog.md`, then run:

```powershell
.\tools\release\make_release_notes.ps1 -Version v0.0.2-test -ChangelogFile build/package/changelog.md -Summary "Windows server package with game data and a ready-to-edit configuration."
Get-Content build/package/release-notes.md
```

The formatter creates no tag or release. Omit `-Summary` to read an existing annotated tag message.
Check publication with `gh release view v0.0.2-test --repo TheGreatVulpzin/OpenSubRosa24` after the maintainer pushes the tag.
