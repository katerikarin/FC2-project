#include "SpawnHealthSettings.h"
#include "Level.h"
#include <QtTest>
#include <QTemporaryDir>
#include <QFile>

class SettingsTest : public QObject
{
    Q_OBJECT
private slots:
    void validateFiles();
    void levelResetAndFallback();
};

static void writeFile(const QString& path, const QByteArray& contents)
{
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    QCOMPARE(file.write(contents), qint64(contents.size()));
}

void SettingsTest::validateFiles()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    QGraphicsScene scene;
    TileMap map(&scene);
    QString path = directory.filePath("settings.json");
    SpawnHealthSettings settings;
    QString error;
    QVERIFY(!settings.load(path, map, error));
    QByteArray valid = R"({"spawnA":[5,28],"spawnB":[9,28],"maxHealthA":80,"maxHealthB":120})";
    writeFile(path, valid);
    QVERIFY2(settings.load(path, map, error), qPrintable(error));
    QCOMPARE(settings.maxHealthA, 80);
    QCOMPARE(settings.maxHealthB, 120);
    QList<QByteArray> invalid;
    invalid << "{}" << "[]" << "{broken" << valid + "garbage";
    invalid << QByteArray(valid).replace("80", "0") << QByteArray(valid).replace("80", "-1");
    invalid << QByteArray(valid).replace("80", "80.5") << QByteArray(valid).replace("80", "true");
    invalid << QByteArray(valid).replace("80", "\"80\"") << QByteArray(valid).replace("120", "1001");
    invalid << QByteArray(valid).replace("[5,28]", "[0,0]") << QByteArray(valid).replace("[5,28]", "[500,28]");
    invalid << QByteArray(valid).replace("[5,28]", "[5.5,28]") << QByteArray(valid).replace("[5,28]", "[9,28]");
    invalid << QByteArray(valid).replace("[5,28]", "[5,5]"); // sealed upper chamber
    invalid << QByteArray(valid).replace("}", ",\"extra\":1}") << QByteArray(5000, ' ');
    for (int i = 0; i < invalid.size(); i++) {
        writeFile(path, invalid[i]);
        QVERIFY2(!settings.load(path, map, error), invalid[i].constData());
        QVERIFY(!error.isEmpty());
        QCOMPARE(settings.spawnA, QPoint(5, 28));
        QCOMPARE(settings.maxHealthA, 80); // failed loads never partly overwrite values
    }
}

void SettingsTest::levelResetAndFallback()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    QString path = directory.filePath("level1.json");
    writeFile(path, R"({"spawnA":[5,28],"spawnB":[9,28],"maxHealthA":80,"maxHealthB":120})");
    QGraphicsScene scene;
    Level level(&scene, nullptr, directory.path());
    level.loadLevel(1);
    QCOMPARE(level.getExplorerA()->getHealth(), 80);
    QCOMPARE(level.getExplorerB()->getHealth(), 120);
    level.getExplorerA()->takeDamage(10);
    level.getExplorerB()->placeAt(7, 30);
    level.reset();
    QCOMPARE(level.getExplorerA()->getHealth(), 80);
    QCOMPARE(level.getExplorerB()->gridCell(), QPoint(9, 28));
    writeFile(path, "broken");
    level.loadLevel(1);
    QCOMPARE(level.getExplorerA()->getHealth(), 100);
    QCOMPARE(level.getExplorerB()->getHealth(), 100);
    QCOMPARE(level.getExplorerA()->gridCell(), QPoint(6, 28));
    level.unloadLevel();
}

QTEST_MAIN(SettingsTest)
#include "spawn_health_m2.moc"
