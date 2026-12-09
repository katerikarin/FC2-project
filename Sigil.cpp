#include "Sigil.h"
#include <QBrush>
#include <QPen>
#include <QFont>
#include <QGraphicsEllipseItem>
#include <QGraphicsSimpleTextItem>

Sigil::Sigil(QGraphicsScene* scene, int clueId, int x, int y, QObject* parent)
    : QObject(parent)
    , sheet(QStringLiteral(":/sprites/sigil_light.png"))
{
    this->clueId = clueId;
    taken = false;

    // Collision hitbox (24x24 centered at x, y)
    item = new QGraphicsRectItem(-12, -12, 24, 24);
    item->setPos(x, y);
    item->setZValue(5);
    item->hide();

    if (!sheet.isNull()) {
        item->setBrush(Qt::NoBrush);
        item->setPen(QPen(Qt::NoPen));

        spriteItem = new QGraphicsPixmapItem(item);
        spriteItem->setOffset(-12, -12);
        spriteItem->setPixmap(sheet.copy(0, 0, 24, 24));

        // the picture always has an A on it, so a small coin with the real letter
        // of this sigil goes on top (sigil 1 shows G, sigil 2 shows O ...)
        QString letter = letterFor(clueId);
        if (letter != "") {
            coin = new QGraphicsEllipseItem(-6, -6, 12, 12, item);
            coin->setBrush(QBrush(QColor("#fdf0c0")));
            coin->setPen(QPen(QColor("#9c6b1e"), 1));

            QGraphicsSimpleTextItem* text = new QGraphicsSimpleTextItem(letter, coin);
            QFont font;
            font.setBold(true);
            font.setPixelSize(9);
            text->setFont(font);
            text->setBrush(QBrush(QColor("#7a4f10")));
            text->setPos(-text->boundingRect().width() / 2, -text->boundingRect().height() / 2);
        }
    } else {
        item->setRotation(45);
        item->setBrush(QBrush(QColor("#e8c547")));
        item->setPen(QPen(QColor("#7a5c00"), 2));
    }

    scene->addItem(item);
}

void Sigil::setSprite(const QString& path)
{
    sheet.load(path);
    if (spriteItem != nullptr && !sheet.isNull())
        spriteItem->setPixmap(sheet.copy(0, 0, 24, 24));
    if (coin != nullptr)
        coin->hide();
}

void Sigil::updateAnimation()
{
    if (!spriteItem || sheet.isNull() || !animTimer.isValid())
        return;

    const int frame = int((animTimer.elapsed() / 160) % 4);
    spriteItem->setPixmap(sheet.copy(frame * 24, 0, 24, 24));
}

void Sigil::update(Explorer* a, Explorer* b)
{
    if (taken || !item->isVisible())
        return;

    updateAnimation();

    if (a->bodyRect().intersects(item->sceneBoundingRect())|| b->bodyRect().intersects(item->sceneBoundingRect())) {
        taken = true;
        item->hide();
        emit collected(clueId);
    }
}

void Sigil::reset()
{
    taken = false;
    animTimer.invalidate();
    item->hide();
}

QString Sigil::letterFor(int clueId)
{
    QString word = "GOLD";
    if (clueId < 1 || clueId > word.size())
        return "";
    return QString(word[clueId - 1]);
}

void Sigil::appear()
{
    if (!taken) {
        animTimer.start();
        updateAnimation();
        item->show();
    }
}