// SPDX-FileCopyrightText: 2026 Lordbooker
// SPDX-License-Identifier: GPL-2.0-only

#pragma once

#include <QString>
#include <QStringList>

// The device model the window starts with: the one chosen last, if it is
// known; else the first connected one in the order of the model selector;
// else the first model. Empty only without models.
inline QString chooseStartModel(const QString &last, const QStringList &order, const QStringList &connected)
{
    if (order.contains(last))
        return last;
    for (const QString &model : order) {
        if (connected.contains(model))
            return model;
    }
    return order.isEmpty() ? QString() : order.constFirst();
}
