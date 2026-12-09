#ifndef SPAWNHEALTHSETTINGS_H
#define SPAWNHEALTHSETTINGS_H

#include <QPoint>
#include <QString>
class TileMap;

// A value object. Validation completes before Level uses any loaded settings.
class SpawnHealthSettings
{
public:
    QPoint spawnA;
    QPoint spawnB;
    int maxHealthA = 100;
    int maxHealthB = 100;

    bool load(const QString& path, const TileMap& map, QString& error);
private:
    bool reachable(const TileMap& map, QPoint start, QPoint target) const;
};
#endif
