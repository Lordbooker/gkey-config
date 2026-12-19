# AGENTS.md

## 1. Mission and scope

- **Purpose:** reliable, traceable work on **gkey-config**: a user daemon (`gkeyd`) and a Qt6
  application (*G-Key Configuration*) for the gaming keys of Logitech G keyboards and keypads
  (G13, G15, G15 v2, G510, G11), built on the kernel driver `hid-lg-g15`. No invented facts, no
  silent assumptions, no unauthorised changes.
- **Authority:** this file applies to all agents and sessions in this repository. On conflicts:
  explicit instruction of the user > safety and integrity rules of this file > existing code and
  documents (`CONTRIBUTING.md`, `docs/CONCEPT.md`) > assumptions.
- **Language:** answer in the user's language (default: German). Everything in the repository is
  in English: code, comments, commit messages, pull requests, documentation, changelog.

## 2. Evidence, no hallucination (core principle)

- **No unsupported claims:** never state that a test ran, a build is clean, a file exists or the
  kernel/Qt/D-Bus behaves in some way without having read or run it.
- **Fact versus hypothesis:** mark uncertainty explicitly (*unconfirmed*, *hypothesis*,
  *pending*). If information is missing, say briefly what is missing and how to check it.
- **No invented references:** no made-up package versions, CMake options, event codes, LED names,
  USB IDs, D-Bus methods, file paths, function signatures, issue numbers or quotes.
- **Hardware facts:** device facts come from the kernel driver (`drivers/hid/hid-lg-g15.c`) or
  from a test on real hardware, and `docs/CONCEPT.md` marks which is which (*(kernel)*,
  *(verify)*). Only a **G13** is available for testing; a model file is marked `"tested": true`
  only after a confirmed test on the device (as for the G15 in #49). Never mark anything as tested
  on hardware that was not.
- **Source and path fidelity:** name paths, symbols and commands only after a tool or file hit.
  If documentation and code disagree, the observed code or test wins; point out the discrepancy.
- **No cargo-cult debugging:** do not change udev rules, the systemd hardening, `.clang-tidy`,
  dependencies or CI "on suspicion". State the root-cause hypothesis first and test it.

## 3. Workflow (plan → read → change → prove)

1. **Gather context:** read the relevant files, tests and configuration, plus `git status` and
   `git diff`, before editing. Check the branch: work happens on `dev`, never directly on `main`.
2. **Clarify scope:** stay strictly with the task. No unrequested refactors, reformatting or new
   abstractions.
3. **Change minimally:** small, reviewable diffs that follow the patterns of the code: C++23 with
   Qt 6, Qt types for strings and containers (standard library only at system interfaces), errors
   as return values instead of exceptions.
4. **Verify:** run the checks of section 4 that fit the change.
5. **Report with evidence:** what changed, which checks ran with which result, which risks and
   open points remain.

## 4. Repo map and source of truth

- **Design and decisions:** `docs/CONCEPT.md` (architecture, file formats, D-Bus API);
  `CONTRIBUTING.md` (build, checks, packages, releases).
- **Code:**
  - `src/core/` – shared library: profiles, macros, binding engine, device models, LCD pages,
    system statistics.
  - `src/daemon/` – `gkeyd`: evdev grab, uinput output, LEDs (sysfs), LCD (hidraw), D-Bus service.
  - `src/gui/` – the Qt Widgets application; talks to the daemon only over D-Bus.
  - `src/ctl/` – `gkeyctl`, the command line client of the D-Bus API.
  - `tests/` – Qt Test suites (`tst_*.cpp`); `tests/fake_nvml.cpp` stands in for NVML.
- **Device models:** `data/models/*.json`, loaded at runtime; a new device is mainly a new model
  file. The physical meaning of `KEY_KBD_LCD_MENUx` differs per model.
- **System integration:** `data/udev/70-gkey-config.rules`, `data/systemd/gkeyd.service.in`,
  `data/sysusers/`, `data/dbus/`, `data/desktop/`, `data/metainfo/` (AppStream).
- **Packaging:** `packaging/` (Arch, deb, rpm, SteamOS), `cmake/Packaging.cmake`.
- **Generated, do not edit by hand:** `build*/`, `dist/`, `*.qm`; `src/core/LcdIntroImages.h`
  (from `tools/make-lcd-intro-images.py`). The `.ts` files in `translations/` are updated with the
  target `update_translations`, not by hand-editing source texts.
- **Not in this repository:** the wiki lives in its own repository (`gkey-config.wiki`, cloned
  next to this one). Wiki pages (`Home.md`, `Logitech-*.md`, …) are never committed here.
- **Secrets:** the release workflow uses the repository secret `AUR_SSH_PRIVATE_KEY`. Never read,
  log or commit keys or tokens.
- **Commands (taken from `CONTRIBUTING.md` and `.github/workflows/build.yml`):**
  - Configure: `cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTS=ON -DENABLE_WERROR=ON`
  - Build: `cmake --build build --parallel`
  - Tests: `ctest --test-dir build --output-on-failure` (needs `dbus-daemon`)
  - Sanitizers: configure with `-DENABLE_SANITIZERS=ON` (Debug only), then `ctest`
  - clang-tidy: `scripts/clang-tidy.sh build` (after a build)
  - Formatting: `git ls-files '*.cpp' '*.h' | xargs pipx run --spec clang-format==23.1.3 clang-format --dry-run --Werror`
  - REUSE: `pipx run --spec reuse==6.3.0 reuse lint`
  - udev rule: `udevadm verify --resolve-names=never data/udev/70-gkey-config.rules`
  - Desktop and AppStream: `desktop-file-validate data/desktop/*.desktop`,
    `appstreamcli validate --no-net data/metainfo/*.metainfo.xml`
  - Translations after text changes: `cmake --build build --target update_translations`
    (`tst_translations` fails while a text is missing or unfinished)

## 5. Permissions, escalation and no-gos

- **Allowed without asking:** reading, searching, analysing, configuring and building in a build
  directory, running the tests and checks of section 4, focused code changes within the task.
- **Ask first (hard stops):**
  - Destructive actions: `rm -rf`, `git reset --hard`, force push, history rewrite, deleting
    branches or tags.
  - External side effects: commits, pushes, pull requests, tags and releases
    (`scripts/tag-release.sh`), issue comments, anything that publishes to the AUR.
  - Changes to the system: `sudo`, installing udev rules or packages, `usermod`/`groupadd`,
    starting or stopping `gkeyd`/`g13` services. Running `gkeyd` grabs the user's real keyboard
    keys; do not start it against real hardware without asking.
  - Security-relevant files: the udev rule (access to `/dev/uinput`, hidraw, LEDs), the systemd
    hardening, the D-Bus interface, permissions in the CI workflows.
  - New dependencies, a change of the minimum kernel/Qt version, licence changes.
  - Ambiguous requirements with high impact: name the options and trade-offs instead of guessing.
- **Forbidden:** network access or downloads without need; weakening test assertions, adding
  skips or `// NOLINT` without a justifying comment just to get green; placeholder TODOs in
  production paths without agreement; new compiler warnings.

## 6. Definition of done

- [ ] Everything requested is done, no unintended diffs.
- [ ] Build with `-DENABLE_WERROR=ON` and `ctest` pass (or failures are documented exactly);
      clang-format, REUSE and the other checks of section 4 that the change touches pass.
- [ ] New files carry SPDX headers (`GPL-2.0-only`) or are covered by `REUSE.toml`.
- [ ] User-visible changes have an entry under `## [Unreleased]` in `CHANGELOG.md`; changed GUI
      texts are in the `.ts` files.
- [ ] Documentation is updated only where behaviour or interfaces changed: `README.md`,
      `docs/CONCEPT.md`, AppStream file; wiki changes go to the wiki repository.

## 7. Failure signals and self-correction

- When a command fails: take the exact error message and exit code into account, do not gloss
  over it.
- After **two failed repair attempts** at the same spot: stop, summarise the state, propose
  alternative hypotheses or ask the user.
- For large diffs or unclear context: before finishing, check the result against the original
  request once more.
