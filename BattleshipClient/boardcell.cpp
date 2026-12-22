#include "boardcell.h"

BoardCell::BoardCell(QGraphicsScene *mscene, int r, int c, int size)
    : scene(mscene), r(r), c(c), size(size), type(CELL_EMPTY) {
    setFlag(ItemIsSelectable);
    scene->addItem(this);
}

QRectF BoardCell::boundingRect() const { return QRectF(c * size, r * size, size, size); }

void BoardCell::paint(QPainter *painter, const QStyleOptionGraphicsItem *, QWidget *) {
    const QRectF cell = boundingRect();
    const QPointF c = cell.center();
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);
    painter->setPen(Qt::NoPen);
    painter->setBrush(QColor(type == CELL_SHIP  ? "#208e91"
                             : type == CELL_HIT ? "#ca5241"
                             : isSelected()     ? "#275575"
                                                : "#193c57"));
    painter->drawRoundedRect(cell.adjusted(1, 1, -1, -1), 3, 3);
    if (type == CELL_MISS) {
        painter->setBrush(QColor("#abcede"));
        painter->drawEllipse(c, 3, 3);
    } else if (type == CELL_HIT) {
        painter->setPen(QPen(Qt::white, 2.5, Qt::SolidLine, Qt::RoundCap));
        painter->drawLine(c - QPointF(5, 5), c + QPointF(5, 5));
        painter->drawLine(c - QPointF(5, -5), c + QPointF(5, -5));
    }
    painter->restore();
}

void BoardCell::mousePressEvent(QGraphicsSceneMouseEvent *event) {
    update();
    QGraphicsItem::mousePressEvent(event);
}

void BoardCell::mouseReleaseEvent(QGraphicsSceneMouseEvent *event) {
    emit clicked(r, c);

    update();
    QGraphicsItem::mouseReleaseEvent(event);
}

void BoardCell::onReceiveShot(CellType t) {
    setEnabled(false);
    type = t;
    update();
}
