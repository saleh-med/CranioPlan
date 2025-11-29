#include "TransferFunctionEditor.h"
#include <QPainter>
#include <QMouseEvent>
#include <QColorDialog>
#include <algorithm>
#include <cmath>
#include <qpainterpath.h>

TransferFunctionEditor::TransferFunctionEditor(QWidget* parent)
    : QWidget(parent)
{
    setMinimumHeight(50);
    setAttribute(Qt::WA_OpaquePaintEvent, false);       // allow blending
    setAttribute(Qt::WA_TranslucentBackground, true);  // allows checkerboard to show


    // Default gradient: black->red->white with full opacity
    mStops.push_back({0.0f, Qt::black, 1.0f});
    mStops.push_back({0.5f, Qt::red, 1.0f});
    mStops.push_back({1.0f, Qt::white, 1.0f});
}

void TransferFunctionEditor::setStops(const std::vector<Stop>& stops)
{
    mStops = stops;
    update();
}

int TransferFunctionEditor::findStopNear(int x)
{
    for (size_t i = 0; i < mStops.size(); ++i) {
        int px = mStops[i].position * width();
        if (std::abs(px - x) <= mHandleRadius)
            return int(i);
    }
    return -1;
}

void TransferFunctionEditor::paintEvent(QPaintEvent*)
{
    QPainter p(this);

    // --- 0. Draw checkerboard for transparency ---
    int checkerSize = 10; // pixels
    QColor light(200, 200, 200);
    QColor dark(150, 150, 150);

    QRect rect(0, 0, width(), height()/2); // only top half for alpha visualization
    for (int y = 0; y < rect.height() - checkerSize; y += checkerSize) {
        for (int x = 0; x < rect.width(); x += checkerSize) {
            bool isLight = ((x / checkerSize) + (y / checkerSize)) % 2 == 0;
            p.fillRect(x, y, checkerSize, checkerSize, isLight ? light : dark);
        }
    }

    // --- Draw gradient bar ---

    QLinearGradient grad(0, 0, width(), 0);
    for (auto& s : mStops){
        QColor c = s.color;
        c.setAlphaF(s.alpha);
        grad.setColorAt(s.position, c);
    }

    QRect barRect(0, 0, width(), height()/2);
    p.fillRect(barRect, grad);

    // --- Draw opacity bar ---
    for (auto& s : mStops) {
        int px = s.position * width();
        int h =  int(s.alpha * height()/2);
        p.setPen(Qt::black);
        p.drawLine(px, height()/2, px, height()/2 - h);
    }

    // --- 3. Draw alpha straight lines ---
    // {
    //     QPainterPath path;
    //     bool first = true;
    //
    //     for (auto& s : m_stops) {
    //         int px = int(s.position * width());
    //         int py = height()/2 - int(s.alpha * height()/2);
    //
    //         if (first) {
    //             path.moveTo(px, py);
    //             first = false;
    //         } else {
    //             path.lineTo(px, py);
    //         }
    //     }
    //
    //     p.setPen(QPen(Qt::black, 1));
    //     p.drawPath(path);
    // }


    // --- Smooth alpha curve using Akima spline + monotone tangent clamp ---
    {
        int n = mStops.size();
        if (n < 2) return;

        QPainterPath path;

        auto pX = [&](int i) { return mStops[i].position * width(); };
        auto pY = [&](int i) { return height()/2 - mStops[i].alpha * (height()/2); };

        std::vector<QPointF> P(n);
        for (int i = 0; i < n; ++i)
            P[i] = QPointF(pX(i), pY(i));

        path.moveTo(P[0]);

        if (n == 2) {
            path.lineTo(P[1]);
        } else {
            // --- 1. Slopes between points ---
            std::vector<double> m(n - 1);
            for (int i = 0; i < n - 1; ++i) {
                double dx = P[i+1].x() - P[i].x();
                double dy = P[i+1].y() - P[i].y();
                m[i] = (dx == 0.0) ? 0.0 : dy / dx;
            }

            // --- 2. Akima tangents ---
            std::vector<double> t(n);

            auto w = [&](int i) {
                return std::abs(m[i+1] - m[i]);
            };

            // endpoints
            t[0] = m[0];
            t[n-1] = m[n-2];

            for (int i = 1; i < n - 1; ++i) {
                double w1 = (i >= 2)     ? w(i-2) : 0.0;
                double w2 = (i < n - 2) ? w(i)   : 0.0;

                if (w1 + w2 == 0)
                    t[i] = (m[i-1] + m[i]) / 2.0;
                else
                    t[i] = (w2 * m[i-1] + w1 * m[i]) / (w1 + w2);
            }

            // --- 3. Monotonicity clamp (Fritsch–Carlson) ---
            for (int i = 0; i < n - 1; ++i) {
                double dx = P[i+1].x() - P[i].x();
                double dy = P[i+1].y() - P[i].y();

                if (dx == 0) continue;

                double secSlope = dy / dx;

                // If no change in y → flatten tangents
                if (std::abs(secSlope) < 1e-8) {
                    t[i] = 0.0;
                    t[i+1] = 0.0;
                    continue;
                }

                // Max tangent allowed to avoid overshoot
                double limit = 3.0 * std::abs(secSlope);

                t[i]   = std::clamp(t[i],   -limit, limit);
                t[i+1] = std::clamp(t[i+1], -limit, limit);
            }

            // --- 4. Build cubic segments (Hermite → Bezier) ---
            for (int i = 0; i < n - 1; ++i) {
                QPointF p0 = P[i];
                QPointF p1 = P[i+1];

                double dx = p1.x() - p0.x();

                QPointF c1(
                    p0.x() + dx / 3.0,
                    p0.y() + t[i] * dx / 3.0
                );

                QPointF c2(
                    p1.x() - dx / 3.0,
                    p1.y() - t[i+1] * dx / 3.0
                );

                path.cubicTo(c1, c2, p1);
            }
        }

        p.setRenderHint(QPainter::Antialiasing, true);
        p.setPen(QPen(Qt::black, 1));
        p.drawPath(path);
    }



    // --- Draw stop handles ---
    for (auto& s : mStops) {
        int px = s.position * width();
        int py = height()/2;
        p.setBrush(s.color);
        p.setPen(Qt::black);
        p.drawEllipse(px - mHandleRadius, py - mHandleRadius, mHandleRadius*2, mHandleRadius*2);
    }
}

void TransferFunctionEditor::mousePressEvent(QMouseEvent* event)
{
    int idx = findStopNear(event->x());
    if (idx >= 0) {
        mSelectedStop = idx;

        // record drag start info so we can avoid accidental alpha jumps
        if (event->button() == Qt::LeftButton) {
            mIsDragging = true;
            mDragStartLocation = event->position();
            mInitialAlpha = mStops[idx].alpha;
        }

        if (event->button() == Qt::RightButton) {
            if (mStops.size() > 1) {
                mStops.erase(mStops.begin() + idx);
                emit stopsChanged(mStops);
                update();
            }
        }
    } else if (event->button() == Qt::LeftButton) {
        // Add new stop
        Stop s;
        s.position = std::clamp(float(event->x()) / width(), 0.0f, 1.0f);
        s.color = Qt::white;
        s.alpha = 1.0f;
        mStops.push_back(s);
        std::sort(mStops.begin(), mStops.end(), [](const Stop& a, const Stop& b){ return a.position < b.position; });
        emit stopsChanged(mStops);
        update();
    }

    QWidget::mousePressEvent(event);
}

void TransferFunctionEditor::mouseReleaseEvent(QMouseEvent* event)
{
    Q_UNUSED(event);
    mIsDragging = false;
    mSelectedStop = -1; // choice: keep selected or clear selection
    mCurrentAction = EAction::NotDecided;
    QWidget::mouseReleaseEvent(event);
}

void TransferFunctionEditor::mouseDoubleClickEvent(QMouseEvent* event)
{
    int idx = findStopNear(event->x());
    if (idx < 0)
        return;

    // Double-click always edits color
    QColor newColor = QColorDialog::getColor(mStops[idx].color, this);
    if (newColor.isValid()) {
        mStops[idx].color = newColor;
        emit stopsChanged(mStops);
        update();
    }
}

void TransferFunctionEditor::mouseMoveEvent(QMouseEvent* event)
{
    if (mSelectedStop < 0 || !(event->buttons() & Qt::LeftButton))
        return;


    // --- Compute alpha using TOP HALF coordinates only ---
    const float topHalf = float(height()) * 0.5f;
    float y = float(event->y());


    // ------------ Checks whether user is moving vertically or not

    {
        const int LENGTH_THRESHOLD = 10;
        // if mouse started a vertical move (beyond threshold), allow alpha change
        auto dt = event->position() - mDragStartLocation;
        auto dtVector = QVector2D(dt.x(),dt.y());
        auto downVector = QVector2D(0,1);
        auto upVector = QVector2D(0,-1);
        auto rightVector = QVector2D(1,0);
        auto leftVector = QVector2D(-1,0);
        const float ANGLE_THRESHOLD = 15;
        float dtLength = dtVector.length();

        auto dot = QVector2D::dotProduct(dtVector.normalized(),downVector) ;
        dot = std::clamp(dot, -1.0f, 1.0f);
        float angleBetween = qRadiansToDegrees(std::acos(dot));
        if (angleBetween > ANGLE_THRESHOLD)
        {
            dot = QVector2D::dotProduct(dtVector.normalized(),upVector);
            dot = std::clamp(dot, -1.0f, 1.0f);
            angleBetween = qRadiansToDegrees(std::acos(dot));
        }


        if (mIsDragging && dtLength > LENGTH_THRESHOLD && angleBetween < ANGLE_THRESHOLD
            && mCurrentAction == EAction::NotDecided)
        {
            mCurrentAction = EAction::Vertical;
        }

        dot = QVector2D::dotProduct(dtVector.normalized(),rightVector);
        dot = std::clamp(dot, -1.0f, 1.0f);
        angleBetween = qRadiansToDegrees(std::acos(dot));
        if (angleBetween > ANGLE_THRESHOLD)
        {
            dot = QVector2D::dotProduct(dtVector.normalized(),leftVector);
            dot = std::clamp(dot, -1.0f, 1.0f);
            angleBetween = qRadiansToDegrees(std::acos(dot));
        }


        if (mIsDragging && dtLength > LENGTH_THRESHOLD && angleBetween < ANGLE_THRESHOLD
            && mCurrentAction == EAction::NotDecided)
        {
            mCurrentAction = EAction::Horizontal;
        }


    }



    if (mCurrentAction == EAction::Vertical)
    {
        // clamp y to [0, topHalf]
        float yy = std::clamp(y, 0.0f, topHalf);
        // alpha: 1.0 at top (y=0), 0.0 at midline (y=topHalf)
        float alpha = 1.0f - (yy / topHalf);
        mStops[mSelectedStop].alpha = std::clamp(alpha, 0.0f, 1.0f);
    }

    if (mCurrentAction == EAction::Horizontal)
    {
        float newPos = std::clamp(float(event->x()) / float(width()), 0.0f, 1.0f);
        mStops[mSelectedStop].position = newPos;
    }

    emit stopsChanged(mStops);
    update();
    QWidget::mouseMoveEvent(event);
}

