// SPDX-FileCopyrightText: 2026 Lordbooker
// SPDX-License-Identifier: GPL-2.0-only

#include "ProfileActions.h"

#include "ConfigPaths.h"
#include "MacroStore.h"
#include "ModelRegistry.h"
#include "Profile.h"
#include "ProfileStore.h"
#include "ProfileTransfer.h"

#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QInputDialog>
#include <QMenu>
#include <QMessageBox>
#include <QSaveFile>

#include <memory>
#include <utility>

ProfileActions::ProfileActions(QWidget *window, const ModelRegistry *registry, MacroStore *macros,
                               std::function<Shown()> shown)
    : QObject(window), m_window(window), m_registry(registry), m_macros(macros), m_shown(std::move(shown))
{
}

QMenu *ProfileActions::createMenu(QWidget *parent)
{
    auto *menu = new QMenu(parent);
    menu->addAction(tr("New..."), this, &ProfileActions::onNew);
    menu->addAction(tr("Duplicate..."), this, &ProfileActions::onDuplicate);
    menu->addAction(tr("Rename..."), this, &ProfileActions::onRename);
    menu->addSeparator();
    menu->addAction(tr("Export..."), this, &ProfileActions::onExport);
    menu->addAction(tr("Import..."), this, &ProfileActions::onImport);
    menu->addSeparator();
    menu->addAction(tr("Delete"), this, &ProfileActions::onDelete);
    return menu;
}

const Profile *ProfileActions::currentProfile() const
{
    const Shown shown = m_shown();
    return shown.store ? shown.store->profile(shown.profileName) : nullptr;
}

bool ProfileActions::save(ProfileStore *store, const Profile &profile)
{
    QString error;
    if (!store->save(profile, &error)) {
        QMessageBox::warning(m_window, tr("Save profile"), error);
        return false;
    }
    return true;
}

void ProfileActions::onNew()
{
    const Shown shown = m_shown();
    if (!shown.store)
        return;
    bool ok = false;
    const QString name =
        QInputDialog::getText(m_window, tr("New profile"), tr("Name:"), QLineEdit::Normal, {}, &ok).trimmed();
    if (!ok || name.isEmpty())
        return;
    if (shown.store->profile(name)) {
        QMessageBox::warning(m_window, tr("New profile"), tr("A profile \"%1\" already exists.").arg(name));
        return;
    }
    Profile profile;
    profile.setName(name);
    if (save(shown.store, profile))
        emit profileChosen(shown.modelId, name);
}

void ProfileActions::onDuplicate()
{
    const Shown shown = m_shown();
    const Profile *current = currentProfile();
    if (!current)
        return;
    bool ok = false;
    const QString name = QInputDialog::getText(m_window, tr("Duplicate profile"), tr("Name of the copy:"),
                                               QLineEdit::Normal, tr("%1 (copy)").arg(current->name()), &ok)
                             .trimmed();
    if (!ok || name.isEmpty())
        return;
    if (shown.store->profile(name)) {
        QMessageBox::warning(m_window, tr("Duplicate profile"), tr("A profile \"%1\" already exists.").arg(name));
        return;
    }
    Profile copy = *current;
    copy.setName(name);
    if (save(shown.store, copy))
        emit profileChosen(shown.modelId, name);
}

void ProfileActions::onRename()
{
    const Shown shown = m_shown();
    const Profile *current = currentProfile();
    if (!current)
        return;
    const QString oldName = current->name();
    bool ok = false;
    const QString name =
        QInputDialog::getText(m_window, tr("Rename profile"), tr("New name:"), QLineEdit::Normal, oldName, &ok)
            .trimmed();
    if (!ok || name.isEmpty() || name == oldName)
        return;
    QString error;
    if (!shown.store->rename(oldName, name, &error)) {
        QMessageBox::warning(m_window, tr("Rename profile"), error);
        return;
    }
    emit profileChosen(shown.modelId, name);
}

// One file with the profile and the macros it plays, to share or back up.
void ProfileActions::onExport()
{
    const Shown shown = m_shown();
    const Profile *current = currentProfile();
    if (!current)
        return;
    QString fileName = current->name();
    fileName.replace(u'/', u'_');
    const QString path = QFileDialog::getSaveFileName(m_window, tr("Export profile"),
                                                      QDir::home().filePath(fileName + QStringLiteral(".json")),
                                                      tr("Profiles (*.json)"));
    if (path.isEmpty())
        return;
    QStringList missing;
    const QByteArray exported = ProfileTransfer::exportProfile(shown.modelId, *current, *m_macros, &missing);
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly) || file.write(exported) < 0 || !file.commit()) {
        QMessageBox::warning(m_window, tr("Export profile"), QStringLiteral("%1: %2").arg(path, file.errorString()));
        return;
    }
    if (!missing.isEmpty()) {
        QMessageBox::information(m_window, tr("Export profile"),
                                 tr("The profile is exported. These macros it plays do not exist and are not in "
                                    "the file:\n%1")
                                     .arg(missing.join(u'\n')));
    } else {
        emit message(tr("Profile exported to %1").arg(path), 6000);
    }
}

// Imports an export (or a plain profile file) for the model it belongs to.
// Nothing existing is overwritten: a taken profile name is asked about, macros
// whose names are taken by different macros are saved as copies.
void ProfileActions::onImport()
{
    const Shown shown = m_shown();
    const QString path = QFileDialog::getOpenFileName(m_window, tr("Import profile"), QDir::homePath(),
                                                      tr("Profiles (*.json);;All files (*)"));
    if (path.isEmpty())
        return;
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        QMessageBox::warning(m_window, tr("Import profile"), QStringLiteral("%1: %2").arg(path, file.errorString()));
        return;
    }
    auto imported = ProfileTransfer::parse(file.read(ProfileTransfer::MaxFileSize + 1), shown.modelId);
    if (!imported) {
        QMessageBox::warning(m_window, tr("Import profile"), QStringLiteral("%1: %2").arg(path, imported.error()));
        return;
    }
    const DeviceModel *model = m_registry->findById(imported->modelId);
    if (!model) {
        QMessageBox::warning(m_window, tr("Import profile"),
                             tr("The profile belongs to the device model \"%1\", which this version does not know.")
                                 .arg(imported->modelId));
        return;
    }

    // The profiles of that model (the shown ones, or those of another model).
    std::unique_ptr<ProfileStore> otherStore;
    ProfileStore *store = shown.store;
    if (model->id() != shown.modelId || !store) {
        otherStore = std::make_unique<ProfileStore>(*model, ConfigPaths::profileDir(model->id()));
        store = otherStore.get();
    }

    Profile &profile = imported->profile;
    QString name = profile.name();
    while (store->profile(name)) {
        bool ok = false;
        const QString suggestion =
            ProfileTransfer::uniqueName(name, [store](const QString &candidate) { return store->profile(candidate); });
        name = QInputDialog::getText(m_window, tr("Import profile"),
                                     tr("A profile \"%1\" already exists for the %2. Name of the imported profile:")
                                         .arg(name, model->name()),
                                     QLineEdit::Normal, suggestion, &ok)
                   .trimmed();
        if (!ok || name.isEmpty())
            return;
    }
    profile.setName(name);
    profile.validateFor(*model);

    const ProfileTransfer::MacroPlan plan = ProfileTransfer::planMacros(imported->macros, *m_macros);
    QString error;
    if (!ProfileTransfer::applyMacros(plan, *m_macros, profile, &error) || !store->save(profile, &error)) {
        QMessageBox::warning(m_window, tr("Import profile"), error);
        return;
    }

    QStringList report{tr("Imported the profile \"%1\" for the %2.").arg(name, model->name())};
    const int added = static_cast<int>(plan.save.size()) - static_cast<int>(plan.renamed.size());
    if (added > 0)
        report.append(tr("New macros: %1").arg(added));
    if (!plan.reused.isEmpty())
        report.append(
            tr("Macros that existed already with the same steps: %1").arg(plan.reused.join(QStringLiteral(", "))));
    if (!plan.renamed.isEmpty()) {
        QStringList renamed;
        for (auto it = plan.renamed.constBegin(); it != plan.renamed.constEnd(); ++it)
            renamed.append(QStringLiteral("%1 → %2").arg(it.key(), it.value()));
        report.append(
            tr("Macros whose names were taken by different macros, imported as copies:\n%1").arg(renamed.join(u'\n')));
    }
    if (!profile.warnings().isEmpty())
        report.append(tr("Bindings this device cannot use (kept, but inactive): %1").arg(profile.warnings().size()));

    // Show the imported profile (switching to its device if needed). The
    // window may replace the shown store meanwhile: nothing of it is used below.
    const QString modelId = model->id();
    otherStore.reset();
    emit profileChosen(modelId, name);
    QMessageBox::information(m_window, tr("Import profile"), report.join(QStringLiteral("\n\n")));
}

void ProfileActions::onDelete()
{
    const Shown shown = m_shown();
    const Profile *current = currentProfile();
    if (!current)
        return;
    if (shown.store->names().size() <= 1) {
        QMessageBox::information(m_window, tr("Delete profile"), tr("The last profile cannot be deleted."));
        return;
    }
    const QString name = current->name();
    if (QMessageBox::question(m_window, tr("Delete profile"), tr("Delete the profile \"%1\"?").arg(name)) !=
        QMessageBox::Yes)
        return;
    QString error;
    if (!shown.store->remove(name, &error)) {
        QMessageBox::warning(m_window, tr("Delete profile"), error);
        return;
    }
    emit profileChosen(shown.modelId, QString());
}
