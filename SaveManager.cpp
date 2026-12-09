#include "SaveManager.h"
#include <QDir>
#include <QFile>
#include <QStandardPaths>
#include <QTextStream>

QString SaveManager::slotFilePath(int slotIndex)
{
    const QString baseDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(baseDir);
    return baseDir + QStringLiteral("/save%1.txt").arg(qBound(1, slotIndex, 3));
}

SaveSlotData SaveManager::loadSlot(int slotIndex)
{
    SaveSlotData data;
    data.slotIndex = qBound(1, slotIndex, 3);

    QFile file(slotFilePath(data.slotIndex));
    if (!file.exists() || !file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return data; // exists = false -> fresh slot
    }

    data.exists = true;
    QTextStream in(&file);
    while (!in.atEnd()) {
        const QString line = in.readLine().trimmed();
        if (line.isEmpty() || line.startsWith('#'))
            continue;

        const QStringList parts = line.split('=');
        if (parts.size() != 2)
            continue;

        const QString key = parts[0].trimmed();
        const QString val = parts[1].trimmed();

        if (key == QStringLiteral("highestUnlocked")) {
            data.highestUnlocked = qBound(1, val.toInt(), 5);
        } else if (key == QStringLiteral("totalClues")) {
            data.totalClues = qMax(0, val.toInt());
        } else if (key.startsWith(QStringLiteral("cleared_"))) {
            const int idx = key.mid(8).toInt() - 1;
            if (idx >= 0 && idx < 5)
                data.levelCleared[idx] = (val.toInt() != 0);
        } else if (key.startsWith(QStringLiteral("bestTime_"))) {
            const int idx = key.mid(9).toInt() - 1;
            if (idx >= 0 && idx < 5)
                data.bestTimeSec[idx] = qMax(0, val.toInt());
        }
    }
    return data;
}

bool SaveManager::saveSlot(const SaveSlotData& data)
{
    QFile file(slotFilePath(data.slotIndex));
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate))
        return false;

    QTextStream out(&file);
    out << "# Ruins of the Unown Save Slot " << data.slotIndex << "\n";
    out << "highestUnlocked=" << qBound(1, data.highestUnlocked, 5) << "\n";
    out << "totalClues=" << qMax(0, data.totalClues) << "\n";
    for (int i = 0; i < 5; ++i) {
        out << "cleared_" << (i + 1) << "=" << (data.levelCleared[i] ? 1 : 0) << "\n";
        out << "bestTime_" << (i + 1) << "=" << data.bestTimeSec[i] << "\n";
    }
    return true;
}

bool SaveManager::deleteSlot(int slotIndex)
{
    QFile file(slotFilePath(slotIndex));
    if (file.exists())
        return file.remove();
    return true;
}

void SaveManager::recordLevelClear(int slotIndex, int levelNumber, int elapsedSeconds, int cluesEarned)
{
    if (levelNumber < 1 || levelNumber > 5)
        return;

    SaveSlotData data = loadSlot(slotIndex);
    data.exists = true;

    const int idx = levelNumber - 1;
    data.levelCleared[idx] = true;
    data.totalClues += qMax(0, cluesEarned);

    if (elapsedSeconds > 0 && (data.bestTimeSec[idx] == 0 || elapsedSeconds < data.bestTimeSec[idx])) {
        data.bestTimeSec[idx] = elapsedSeconds;
    }

    if (levelNumber < 5) {
        data.highestUnlocked = qMax(data.highestUnlocked, levelNumber + 1);
    }

    saveSlot(data);
}