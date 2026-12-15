// SPDX-FileCopyrightText: 2026 Lordbooker
// SPDX-License-Identifier: GPL-2.0-only

#pragma once

#include "ModelRegistry.h"
#include "Profile.h"

#include <QMainWindow>

#include <optional>

class Action;
class BindingEditor;
class DaemonClient;
class DeviceView;
class LcdPage;
class Settings;
class BacklightPage;
class StickPage;
struct StickSettings;
class MacroEditor;
class MacroStore;
class ProfileStore;
class SessionSetup;
class SettingsMenu;
class TrayController;
class QAction;
class QButtonGroup;
class QComboBox;
class QLabel;
class QMenu;
class QPushButton;
class QToolButton;

// Main window: device picture, profile and layer selection, binding editor,
// backlight colour and macro library. Profiles and macros are edited as files
// (the daemon reloads them); switching profile/layer and live feedback go
// through the daemon's D-Bus API.
class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

    // Creates the tray icon when a system tray is available; returns true if it exists.
    bool setupTray();
    bool hasTray() const;

    void showWindow();

    // Selects a key and a tab (0 key, 1 backlight, 2 stick, 3 LCD, 4 macros), e.g. for screenshots.
    void showKey(const QString &keyId, int tab);
    // Selects a device model by ID, e.g. for screenshots; false if unknown.
    bool showModel(const QString &modelId);

    // Renders the window to an image file (documentation, tests).
    bool saveScreenshot(const QString &path);

    static QIcon appIcon();

protected:
    void closeEvent(QCloseEvent *event) override;

private:
    void setupUi();
    // Ends the program (window and tray icon); asks first if a macro has unsaved changes.
    void quit();
    bool confirmUnsavedMacro();
    void selectModel(const QString &modelId);
    void chooseModel(const QString &modelId);
    QStringList modelOrder() const;
    void reloadProfiles();
    void reloadView();
    void selectKey(const QString &keyId);
    // Bindable keys without effect in the stick mode of the profile, with the reason.
    QHash<QString, QString> inactiveKeys(const Profile *profile) const;
    const Profile *currentProfile() const;
    bool saveProfile(const Profile &profile);

    void onProfileActivated(int index);
    void onModeClicked(int mode);
    void onBindingChanged(const QString &keyId, const std::optional<Action> &action);
    // After a profile action (ProfileActions): show the profile and activate it.
    void onProfileChosen(const QString &modelId, const QString &name);
    void onStickSettingsChanged(const StickSettings &settings);
    void onStickWasd();
    void onStickCalibrate();
    void onBacklightColourChanged(const std::optional<Profile::Rgb> &rgb);
    void onBacklightLevelsChanged(const std::optional<int> &keys, const std::optional<int> &lcd);
    void updateDaemonState();
    void runSystemctl(const QString &verb);
    void updateLedHint();
    void updateStatusText();
    QString diagnosisText() const;
    void openFolder(const QString &path);
    void onLedAccessFinished(bool success, const QString &message);

    ModelRegistry m_registry;
    DaemonClient *m_client = nullptr;
    MacroStore *m_macros = nullptr;
    ProfileStore *m_store = nullptr;
    DeviceModel m_model;
    QString m_profileName;
    int m_mode = 1;
    QString m_selectedKey;
    QHash<QString, QString> m_inactiveKeys;

    QComboBox *m_modelCombo = nullptr;
    QComboBox *m_profileCombo = nullptr;
    QToolButton *m_profileMenuButton = nullptr;
    QButtonGroup *m_modeGroup = nullptr;
    DeviceView *m_view = nullptr;
    BindingEditor *m_bindingEditor = nullptr;
    MacroEditor *m_macroEditor = nullptr;
    StickPage *m_stickPage = nullptr;
    LcdPage *m_lcdPage = nullptr;
    class QTabWidget *m_tabs = nullptr;
    Settings *m_settings = nullptr;
    BacklightPage *m_backlightPage = nullptr;
    SessionSetup *m_session = nullptr;
    SettingsMenu *m_settingsMenu = nullptr;
    QLabel *m_daemonLabel = nullptr;
    QPushButton *m_daemonButton = nullptr;

    TrayController *m_tray = nullptr;
    bool m_quitting = false;
    // Without a device chosen last: switch to the first connected one once
    // the daemon has answered, unless a device was shown in the meantime.
    bool m_pickConnectedModel = false;
};
