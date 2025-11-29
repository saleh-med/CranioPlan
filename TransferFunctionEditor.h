#ifndef CRANIOPLAN_TRANSFERFUNCTIONEDITOR_H
#define CRANIOPLAN_TRANSFERFUNCTIONEDITOR_H


#include <QWidget>
#include <QColor>
#include <vector>

struct Stop {
    float position;   // 0..1
    QColor color;     // RGB color
    float alpha;      // 0..1 opacity
};

enum struct EAction
{
    NotDecided,
    Horizontal,
    Vertical
};

class TransferFunctionEditor : public QWidget
{
    Q_OBJECT
public:

    TransferFunctionEditor(QWidget* parent = nullptr);

    const std::vector<Stop> stops() const { return mStops; }
    void setStops(const std::vector<Stop>& stops);

    signals:
        void stopsChanged(const std::vector<Stop>& stops);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void mouseDoubleClickEvent(QMouseEvent* event) override;


private:
    int findStopNear(int x);
    void updateCursor(int x);


    std::vector<Stop> mStops;
    int mSelectedStop = -1;
    int mHandleRadius = 6;
    bool mIsDragging = false;
    QPointF mDragStartLocation;
    float mInitialAlpha = 0;
    EAction mCurrentAction = EAction::NotDecided;
};


#endif //CRANIOPLAN_TRANSFERFUNCTIONEDITOR_H