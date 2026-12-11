// SPDX-FileCopyrightText: 2026 Lordbooker
// SPDX-License-Identifier: GPL-2.0-only

#pragma once

#include <QObject>
#include <QString>

#include <functional>

class MacroStore;
class ModelRegistry;
class Profile;
class ProfileStore;
class QMenu;
class QWidget;

// The profile menu "Manage" of the main window: new, duplicate, rename,
// export, import and delete. The dialogs belong to the window given; what is
// shown at the moment (profiles of which model, which profile) comes from the
// window through a callback, so this class keeps no copy of it.
class ProfileActions : public QObject {
    Q_OBJECT
public:
    // What the window shows: the profiles of the model shown, its ID and the
    // name of the profile shown. store may be null (no model).
    struct Shown {
        ProfileStore *store = nullptr;
        QString modelId;
        QString profileName;
    };

    ProfileActions(QWidget *window, const ModelRegistry *registry, MacroStore *macros, std::function<Shown()> shown);

    // The menu with the actions, owned by parent.
    QMenu *createMenu(QWidget *parent);

signals:
    // A profile was written or removed: show the profile `name` of the model
    // `modelId` (empty name: the first one) and activate it on the device.
    void profileChosen(const QString &modelId, const QString &name);
    // A short note for the status bar.
    void message(const QString &text, int timeoutMs);

private:
    void onNew();
    void onDuplicate();
    void onRename();
    void onExport();
    void onImport();
    void onDelete();
    const Profile *currentProfile() const;
    bool save(ProfileStore *store, const Profile &profile);

    QWidget *m_window;
    const ModelRegistry *m_registry;
    MacroStore *m_macros;
    std::function<Shown()> m_shown;
};
