#include "SpawnHealthSettings.h"
#include "TileMap.h"
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QJsonParseError>
#include <QSet>
#include <cmath>

namespace {
bool integer(const QJsonValue& value, int minimum, int maximum)
{
    return value.isDouble() && value.toDouble() >= minimum &&
           value.toDouble() <= maximum && std::floor(value.toDouble()) == value.toDouble();
}

bool readCell(const QJsonValue& value, const TileMap& map, QPoint& cell)
{
    if (!value.isArray())
        return false;
    QJsonArray pair = value.toArray();
    if (pair.size() != 2 || !integer(pair[0], 0, map.cols() - 1) ||
        !integer(pair[1], 0, map.rows() - 1))
        return false;
    cell = QPoint(pair[0].toInt(), pair[1].toInt());
    char marker = map.cellAt(cell.x(), cell.y());
    return marker == '.' || marker == 'A' || marker == 'B';
}
}

bool SpawnHealthSettings::reachable(const TileMap& map, QPoint start, QPoint target) const
{
    QList<QPoint> queue;
    QSet<QPoint> visited;
    queue.append(start);
    visited.insert(start);
    const QPoint directions[] = {QPoint(1, 0), QPoint(-1, 0), QPoint(0, 1), QPoint(0, -1)};
    for (int i = 0; i < queue.size(); i++) {
        QPoint current = queue[i];
        if (current == target)
            return true;
        for (int j = 0; j < 4; j++) {
            QPoint next = current + directions[j];
            // Both gates are closed when a level starts.
            if (!visited.contains(next) && map.isWalkableCell(next.x(), next.y(), false, false)) {
                visited.insert(next);
                queue.append(next);
            }
        }
    }
    return false;
}

bool SpawnHealthSettings::load(const QString& path, const TileMap& map, QString& error)
{
    error.clear();
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        error = "Cannot read spawn/health settings.";
        return false;
    }
    if (file.size() > 4096) {
        error = "Spawn/health file exceeds 4096 bytes.";
        return false;
    }
    QJsonParseError parseError;
    QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        error = "Spawn/health settings must be a JSON object.";
        return false;
    }
    QJsonObject object = document.object();
    const QStringList fields = {"spawnA", "spawnB", "maxHealthA", "maxHealthB"};
    if (object.size() != fields.size()) {
        error = "Spawn/health settings require exactly four fields.";
        return false;
    }
    for (int i = 0; i < fields.size(); i++) {
        if (!object.contains(fields[i])) {
            error = "Missing setting: " + fields[i];
            return false;
        }
    }
    SpawnHealthSettings candidate;
    if (!readCell(object.value("spawnA"), map, candidate.spawnA) ||
        !readCell(object.value("spawnB"), map, candidate.spawnB) ||
        !integer(object.value("maxHealthA"), 1, 1000) ||
        !integer(object.value("maxHealthB"), 1, 1000)) {
        error = "Use safe floor cells and whole health values from 1 to 1000.";
        return false;
    }
    if (candidate.spawnA == candidate.spawnB ||
        qAbs(candidate.spawnA.x() - candidate.spawnB.x()) > 13 ||
        qAbs(candidate.spawnA.y() - candidate.spawnB.y()) > 8) {
        error = "Choose distinct spawn cells within the shared camera.";
        return false;
    }
    QPoint startA = (map.startPosA() / TileMap::TileSize).toPoint();
    QPoint startB = (map.startPosB() / TileMap::TileSize).toPoint();
    if (!reachable(map, startA, candidate.spawnA) || !reachable(map, startB, candidate.spawnB)) {
        error = "A spawn is separated from the starting area by a closed gate.";
        return false;
    }
    candidate.maxHealthA = object.value("maxHealthA").toInt();
    candidate.maxHealthB = object.value("maxHealthB").toInt();
    *this = candidate;
    return true;
}
