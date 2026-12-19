// SPDX-FileCopyrightText: 2026 Lordbooker
// SPDX-License-Identifier: GPL-2.0-only

#pragma once

#include <QJsonObject>
#include <QString>
#include <QStringList>

#include <array>
#include <expected>

// Command line of gkeyctl, and the parts of its work that need no D-Bus: the
// choice of the model and of the profile from the daemon's Status() JSON, and
// the readable status. main.cpp makes the calls.
namespace Ctl {

// Exit codes.
inline constexpr int ExitOk = 0;
inline constexpr int ExitFailed = 1;        // the daemon refused, or nothing to choose from
inline constexpr int ExitUsage = 2;         // wrong command line
inline constexpr int ExitUnreachable = 3;   // daemon not running or not answering

enum class Verb {
    Help,
    Version,
    Status,
    Profiles,
    Profile,   // with args: switch, else print the active profile
    Mode,      // with value: switch, else print the active layer
    Backlight,
    BacklightReset,
    Macros,
    MacroRun,
    MacroStop,
    LcdText,
    LcdPage,
    Record,
    Calibrate,
    Reload,
};

struct Command {
    Verb verb = Verb::Help;
    QString model;          // --model; empty: the model of the only connected device
    bool json = false;      // status --json
    QStringList args;       // profile, macro or page name; text lines ("-": read stdin)
    bool hasValue = false;  // profile/mode: a target was given
    int value = 0;          // mode 1-3, lcd text seconds
    std::array<int, 3> rgb{};
    bool on = false;        // record on/off
};

std::expected<Command, QString> parse(const QStringList &arguments);   // without the program name
QString usage();

// The requested model if it exists, else the model of the connected devices
// when there is exactly one.
std::expected<QString, QString> chooseModel(const QJsonObject &status, const QString &requested);

// The profile name to send: exact name, else the one profile that matches
// without regard to case; "next" and "previous" in the daemon's order.
std::expected<QString, QString> resolveProfile(const QJsonObject &status, const QString &model, const QString &target);

QString formatStatus(const QJsonObject &status);

}
