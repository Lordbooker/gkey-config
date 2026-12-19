# Changelog

All notable changes to gkey-config are documented in this file. The format follows
[Keep a Changelog](https://keepachangelog.com/en/1.1.0/); versions follow
[Semantic Versioning](https://semver.org/).

## [Unreleased]

## [1.11.0] - 2026-12-19

### Added

- Command line tool `gkeyctl` for scripts: switch profiles and layers, set the backlight, run
  macros, write text to the LCD (also from standard input), show LCD pages, show the status
  (also as JSON). Example for the launch options of a Steam game:
  `gkeyctl profile "My game"; %command%; gkeyctl profile Default`.

### Changed

- Logitech G15 (first version) is marked as tested: a user confirmed it with 1.10.1
  ([#49](https://github.com/Lordbooker/gkey-config/issues/49)). The device selector no longer
  shows *(untested)* for it.
- NVIDIA GPUs on the LCD (system page and page *NVIDIA GPU*) are confirmed to work on real
  hardware.

## [1.10.1] - 2026-12-15

### Changed

- Configuration tool: it starts with the device that was chosen last in the device selector (or
  by an imported profile). On the first start it shows the first connected device, in the order
  of the selector.

### Fixed

- Configuration tool: since 1.8.1 it always started with the Logitech G11, even with another
  device connected, because the daemon's answer arrived after the choice.

## [1.10.0] - 2026-12-12

### Added

- LCD system page: NVIDIA GPUs (load, temperature, VRAM). With an AMD and an NVIDIA GPU the one
  with more VRAM is shown. Not on laptops whose NVIDIA GPU has runtime power management, see below.

### Changed

- NVIDIA: NVML is only used when the system has an NVIDIA graphics device, and a GPU that the
  kernel has put to sleep is not woken (the page *NVIDIA GPU* says so). On laptops whose GPU has
  runtime power management, NVML is closed when the page *NVIDIA GPU* is left, so that the GPU
  can sleep. Still untested on real NVIDIA hardware.
- Configuration tool: the profile actions, the tray icon and the *Settings* menu are separate
  classes; the main window is about a third shorter. After each action of the menu *Manage* the
  window reads the profile directory again.
- CI: Dependabot updates CodeQL *init* and *analyze* together, so their versions can no longer
  differ, and CodeQL trusts the checkout inside its container.

## [1.9.0] - 2026-11-20

### Added

- Macro tab: *Rename*. Keys bound to the macro keep playing it: its bindings in all profiles of
  all devices get the new name.
- Profile menu *Manage*: *Export...* writes the profile together with the macros it plays into one
  file, *Import...* reads it (or a plain profile file) for the device it belongs to. Nothing
  existing is overwritten: a taken profile name is asked about, and a macro whose name is taken by a
  different macro is imported as a copy that the profile then plays.

### Changed

- CI runs each check once per change instead of up to five times per release: no second run on
  pushes to `main` and for the fast-forward of `dev` after a release, no CodeQL run on pushes to
  `dev`, and a newer push cancels the run of the older one.
- Release tags are checked at once: a tag whose version does not match or that is not on `main`
  fails before the checks. `scripts/tag-release.sh` tags `main` only when the release is complete.

## [1.8.1] - 2026-11-18

### Fixed

- The configuration tool no longer freezes while the daemon is busy or hangs: it calls the daemon
  asynchronously. Until now every call waited for the answer, up to 3 seconds.

### Changed

- D-Bus `RunMacro`: a macro runs at most once at a time, as on a key. A call while it is still
  running is ignored; a script calling it in a loop no longer starts it many times in parallel.

## [1.8.0] - 2026-11-12

### Added

- LCD tab: *After the start animation* chooses the page that follows the animation (2 seconds
  after it has ended). By default its final image stays as before, until you switch to the next
  page. ([#29](https://github.com/Lordbooker/gkey-config/issues/29))
- *Settings > Tray icon* (also in the menu of the tray icon): the icon in colour as before, or in
  one colour, light for dark panels or dark for light panels, to match desktops whose panel shows
  only such icons. ([#30](https://github.com/Lordbooker/gkey-config/issues/30))

## [1.7.1] - 2026-11-12

### Fixed

- A profile created, duplicated or renamed in the configuration tool is active on the device at
  once. Until now the daemon did not know the new file yet when it was asked to select it: a new
  profile was not activated, and after renaming the active profile the device fell back to the
  first profile.
- *Quit* (File menu, tray menu) and closing the window without a tray icon ask before unsaved
  changes of a macro are lost.
- *Show the tray icon at login* writes a valid autostart entry when the program lies in a path
  with spaces (installation outside `PATH`).
- D-Bus `LcdText`: a duration of more than 24 hours is limited to 24 hours; very large values
  overflowed.

### Security

- Model files with an absurd LCD size or stick range are rejected, and profile and macro files
  larger than 4 MiB are ignored, instead of exhausting the memory of the daemon.
- CI: the workflow token is no longer kept in the checked-out repository, and the REUSE tool has a
  fixed version.

## [1.7.0] - 2026-11-06

### Added

- openSUSE Tumbleweed: RPM package `gkey-config-<version>-1.tumbleweed.x86_64.rpm`, built,
  installed and tested in CI. openSUSE Leap 16 has Linux 6.12, which drives G11, G15 and G510 but
  not the G13 (Linux 6.19 or newer).

## [1.6.0] - 2026-10-29

### Added

- LCD page *Profile name*: when the profile changes, its name is shown for 3 seconds, as large as it
  fits (up to the size of the G13 logo of the start animation, two lines for longer names), then
  the previous page returns. It can be switched off in the LCD tab; existing settings list it
  unchecked.

### Changed

- G13: keys without effect in the stick mode of the profile are greyed out in the device picture
  and cannot be selected, with the reason as tooltip: in mode *Joystick* the three stick buttons
  (they go to games unchanged) and in all modes except *Keys* the four stick directions. Until
  now they could be bound without anything happening.

## [1.5.0] - 2026-10-28

### Added

- SteamOS (Steam Deck): archive `gkey-config-<version>-steamos-x86_64.tar.gz` with an install
  script. SteamOS replaces `/usr` with every update, so the programs go into the home directory;
  the udev rule is kept over updates through `/etc/atomic-update.conf.d`. Built and installation
  tested against the packages of SteamOS 3.9 in CI, untested on a Steam Deck.

### Changed

- Package build: the Ubuntu package starts with `archive.ubuntu.com` and keeps a mirror that
  worked instead of trying the slow one again in every step.

## [1.4.1] - 2026-10-26

### Changed

- CPU page on Intel CPUs (untested): of the per-core temperatures of `coretemp` only the hottest
  is shown next to the package temperature (`Pkg 61° Max 68°`), and the clock scale uses the
  highest clock of all cores (P- and E-cores of hybrid CPUs differ).

## [1.4.0] - 2026-10-25

### Added

- LCD pages for the CPU (load, all temperatures, one clock bar per logical CPU), the AMD GPU and
  the NVIDIA GPU (load, core and memory clock, temperatures, VRAM, power, fan). They are off by
  default and can be enabled in the LCD tab; a key can switch to them. NVIDIA is read through NVML
  from the NVIDIA driver and is untested.

### Fixed

- A degree sign in LCD text from scripts was shown as "?".
- Error messages are produced thread-safely (`strerror_r`, `getpwuid_r`, `getgrnam_r`); the LCD
  writer reports errors from a thread of its own.

### Changed

- CI: warnings are errors, plus a Release build, a Clang build with clang-tidy, tests with
  AddressSanitizer and UndefinedBehaviorSanitizer, a clang-format check and CodeQL. Packages are
  built and released only after all checks have passed. All C++ sources were formatted once with
  clang-format.

## [1.3.0] - 2026-10-24

### Added

- LCD start animation from linux-g13-driver: a flame wall burns the start image and reveals Tux
  and the device name. On the G13 it starts with the firmware logo, on G15, G15 v2 and G510 with a
  dark display. It is the first entry in the LCD tab and can be switched off there; when enabled
  it plays every time the device connects and stays until the next page is chosen. Enabled by
  default for new installations; existing settings list it unchecked.

## [1.2.1] - 2026-10-23

### Changed

- `scripts/probe-g13.sh` is now `scripts/probe-device.sh` and covers all supported devices,
  including the access rights (ACL) of the LCD node.
- Install directories of the udev rule, the systemd user unit and sysusers.d come from
  `pkg-config` and can be set with CMake options.
- The daemon writes the LCD in a thread of its own: a hanging USB device can no longer stop the
  key handling (a write to the LCD can block for seconds).


### Fixed

- Right after login the daemon could start before the session had access to `/dev/uinput`; it
  failed and was restarted by systemd 5 s later. It now waits up to 10 s for the access.
- The LCD stayed off for the whole connection when its device node appeared after the keys;
  the daemon now looks for it when writing and reopens it after an error.
- Errors when sending keys through the virtual input device are logged (once per kind of error).
- Saving a profile from the configuration tool no longer drops bindings that this version cannot
  use (e.g. key names of a newer version, or keys that cannot be bound on the device); they are
  kept unchanged in the file.
- Logitech G11: the minimum kernel is Linux 5.7, not 5.5 (the G11 was added to `hid-lg-g15` after
  the G15 and G510). The status bar now reports Linux 5.5 and 5.6 as too old for the G11.

### Security

- Documented: the access to `/dev/uinput` that the daemon needs lets every program of the
  logged-in user send key presses (README, wiki).
- The systemd user unit of the daemon is hardened (system call filter, only the socket types
  the daemon needs, no new privileges, files created by the daemon only readable by the user).
- The configuration tool's single-instance socket is now in the user's runtime directory
  (`$XDG_RUNTIME_DIR`) and only accessible by the user. Before, it was in `/tmp`, where another
  local user could block the configuration tool from starting.


## [1.2.0] - 2026-10-23

### Added

- Logitech G510 (untested, no test hardware): 18 G keys, M1–M3 and MR, LCD keys, RGB backlight,
  M LEDs and the LCD pages, with a simple device picture. The headphone and microphone mute keys
  keep working while gkey-config uses the keyboard's gaming keys.
- Logitech G15, first version (untested, no test hardware): 18 G keys, M1–M3 and MR, LCD keys,
  M LEDs and the LCD pages. The backlight of the keys and of the LCD can be set per profile in
  three steps (off, dim, bright).
- Logitech G11 (untested, no test hardware): 18 G keys, M1–M3 and MR, M LEDs and the backlight
  brightness per profile.
- Logitech G15 v2 (untested, no test hardware): 6 G keys, M1–M3 and MR, LCD keys, M LEDs, the
  LCD pages and the backlight brightness of keys and LCD per profile.
- `gkey-config --screenshot … --show-model <id>` (documentation).
- Documentation moved to the [wiki](https://github.com/Lordbooker/gkey-config/wiki), with one page
  per device; the README is a short overview.

### Changed

- The round button BD next to the LCD keys always shows the next LCD page and can no longer be
  bound; otherwise there was no way left to page through the LCD on the device. Existing bindings
  of BD are ignored (with a note in the daemon log). L1–L4 remain freely bindable, e.g. for
  "previous page" or a specific page.

### Fixed

- G13 stick in key mode: after a restart of the computer a key bound to the stick (e.g. A for
  "left") stayed pressed and did not work on the normal keyboard until the daemon was restarted.
  Before the G13 reports for the first time, the kernel shows the stick at 0/0 ("left" and "up");
  the daemon no longer takes this as the stick position.

## [1.1.1] - 2026-10-22

### Fixed

- LCD page *System*: the RAM row showed no value. Files in `/proc` report a size of 0, so
  `/proc/meminfo` was read as empty.

## [1.1.0] - 2026-10-22

### Added

- LCD page *System*: load of CPU, RAM, GPU and VRAM as bars with percentages, temperatures of CPU
  and GPU, used RAM and VRAM. GPU values for AMD graphics cards (`amdgpu`); without one the page
  shows CPU, RAM and swap. Enabled by default for new installations; existing settings list it
  unchecked in the LCD tab.
- Degree sign in the LCD font.
- `gkey-config --screenshot … --dark` renders the window in a dark colour scheme (documentation).

### Fixed

- The status bar of the configuration tool was several lines high when a long diagnosis text was
  shown.

## [1.0.0] - 2026-10-22

First release.

### Added

- Daemon `gkeyd` for the Logitech G13 on the kernel driver `hid-lg-g15`: exclusive access to the
  gaming keys, output through a virtual input device, hotplug, live reload of profiles and macros.
- Bindings: key, key combination, mouse button, macro, layer, profile and LCD page.
- Three layers (M1–M3) per profile with the M LEDs, any number of profiles, backlight colour per
  profile.
- Macros with recording (keyboard or MR on the device) and the modes once, while held, toggle and
  count.
- G13 stick as keys (diagonals press two), mouse pointer, scroll wheel or joystick; dead zone,
  speeds and measured rest position.
- G13 LCD: status page, clock and text from scripts; pages selectable and ordered.
- D-Bus API on the session bus, with D-Bus activation of the daemon.
- Application *G-Key Configuration* with drawn device picture, tray icon, first-start setup of
  the daemon autostart and LED access, per-user autostart settings.
- Diagnosis in the status bar when a plugged-in device is not usable (kernel too old, kernel driver
  not active, device used by another program).
- Translations: English, German, French, Italian, Spanish, Portuguese.
- Packages for Ubuntu 26.04 and Fedora 44, AUR package `gkey-config`.

[Unreleased]: https://github.com/Lordbooker/gkey-config/compare/v1.11.0...HEAD
[1.11.0]: https://github.com/Lordbooker/gkey-config/compare/v1.10.1...v1.11.0
[1.10.1]: https://github.com/Lordbooker/gkey-config/compare/v1.10.0...v1.10.1
[1.10.0]: https://github.com/Lordbooker/gkey-config/compare/v1.9.0...v1.10.0
[1.9.0]: https://github.com/Lordbooker/gkey-config/compare/v1.8.1...v1.9.0
[1.8.1]: https://github.com/Lordbooker/gkey-config/compare/v1.8.0...v1.8.1
[1.8.0]: https://github.com/Lordbooker/gkey-config/compare/v1.7.1...v1.8.0
[1.7.1]: https://github.com/Lordbooker/gkey-config/compare/v1.7.0...v1.7.1
[1.7.0]: https://github.com/Lordbooker/gkey-config/compare/v1.6.0...v1.7.0
[1.6.0]: https://github.com/Lordbooker/gkey-config/compare/v1.5.0...v1.6.0
[1.5.0]: https://github.com/Lordbooker/gkey-config/compare/v1.4.1...v1.5.0
[1.4.1]: https://github.com/Lordbooker/gkey-config/compare/v1.4.0...v1.4.1
[1.4.0]: https://github.com/Lordbooker/gkey-config/compare/v1.3.0...v1.4.0
[1.3.0]: https://github.com/Lordbooker/gkey-config/compare/v1.2.1...v1.3.0
[1.2.1]: https://github.com/Lordbooker/gkey-config/compare/v1.2.0...v1.2.1
[1.2.0]: https://github.com/Lordbooker/gkey-config/compare/v1.1.1...v1.2.0
[1.1.1]: https://github.com/Lordbooker/gkey-config/compare/v1.1.0...v1.1.1
[1.1.0]: https://github.com/Lordbooker/gkey-config/compare/v1.0.0...v1.1.0
[1.0.0]: https://github.com/Lordbooker/gkey-config/releases/tag/v1.0.0
