#include "Explorer.h"
#include <QImage>
#include <QPainter>
#include <QStyleOptionGraphicsItem>
#include <QtTest>

// Paint via the public base-class interface, not the protected override.
static QImage renderTrainer(QGraphicsItem* item)
{
    QImage image(32, 32, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    QPainter painter(&image);
    painter.translate(4, 8);
    QStyleOptionGraphicsItem option;
    item->paint(&painter, &option, nullptr);
    return image;
}

class TrainerFeedbackTest : public QObject
{
    Q_OBJECT
private slots:
    void walkingAndDamage();
    void fourDirections();
};

void TrainerFeedbackTest::walkingAndDamage()
{
    Explorer a(Qt::green, 24, 24, 100);
    Explorer b(Qt::blue, 48, 24, 100);
    a.setSpriteSheet(":/sprites/trainer1.png");
    b.setSpriteSheet(":/sprites/trainer2.png");
    QVERIFY(!QImage(":/sprites/trainer1.png").isNull());
    QImage idle = renderTrainer(&a);
    QImage other = renderTrainer(&b);
    a.startStepTo(1, 2);
    QVERIFY(a.isMoving());
    QVERIFY(renderTrainer(&a) != idle);
    QCOMPARE(renderTrainer(&b), other);
    a.placeAt(1, 1);
    QCOMPARE(renderTrainer(&a), idle);
    a.takeDamage(10);
    QCOMPARE(a.getHealth(), 90);
    QCOMPARE(a.opacity(), 1.0);
    QVERIFY(renderTrainer(&a) != idle);
    QCOMPARE(renderTrainer(&b), other);
    a.takeDamage(10);
    QCOMPARE(a.getHealth(), 90); // protected
    QTest::qWait(770);
    a.updateDamageFeedback();
    QCOMPARE(renderTrainer(&a), idle);
    a.takeDamage(10);
    QCOMPARE(a.getHealth(), 80);
    a.reset();
    QCOMPARE(a.getHealth(), 100);
    QCOMPARE(renderTrainer(&a), idle);
}

void TrainerFeedbackTest::fourDirections()
{
    Explorer a(Qt::green, 120, 120, 100);
    Explorer b(Qt::blue, 168, 120, 100);
    a.setSpriteSheet(":/sprites/trainer1.png");
    b.setSpriteSheet(":/sprites/trainer2.png");
    QImage poses(8 * 96, 3 * 96, QImage::Format_ARGB32);
    poses.fill(QColor("#e3e7db"));
    QPainter sheet(&poses);
    for (int player = 0; player < 2; player++) {
        Explorer* trainer = player == 0 ? &a : &b;
        for (int dir = 0; dir < 4; dir++) {
            trainer->reset();
            trainer->placeAt(5, 5);
            trainer->setFacing(Explorer::Facing(dir));
            QImage idle = renderTrainer(trainer);
            int dx = 0;
            int dy = 0;
            if (dir == Explorer::Down) dy = 1;
            if (dir == Explorer::Up) dy = -1;
            if (dir == Explorer::Left) dx = -1;
            if (dir == Explorer::Right) dx = 1;
            trainer->startStepTo(5 + dx, 5 + dy);
            QImage walking = renderTrainer(trainer);
            QVERIFY(walking != idle);
            trainer->updateStep(0.08);
            trainer->updateStep(0.08);
            QCOMPARE(renderTrainer(trainer), idle);
            trainer->takeDamage(10);
            QImage hit = renderTrainer(trainer);
            QVERIFY(hit != idle);
            int x = (player * 4 + dir) * 96;
            sheet.drawImage(QRect(x, 0, 96, 96), idle);
            sheet.drawImage(QRect(x, 96, 96, 96), walking);
            sheet.drawImage(QRect(x, 192, 96, 96), hit);
        }
    }
    sheet.end();
    QString screenshot = qEnvironmentVariable("TRAINER_SCREENSHOT");
    if (!screenshot.isEmpty())
        QVERIFY(poses.save(screenshot));
}

QTEST_MAIN(TrainerFeedbackTest)
#include "trainer_feedback_m2.moc"
