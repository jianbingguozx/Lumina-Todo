#pragma once

#include <QColor>
#include <QString>
#include <QWidget>

namespace lumina {

class ProgressRing : public QWidget {
    Q_OBJECT
public:
    explicit ProgressRing(QWidget* parent = nullptr);

    void setProgress(qreal value); // 0.0 to 1.0
    void setColors(const QColor& track, const QColor& arc, const QColor& text, const QColor& subtext = QColor());
    void setStrokeWidth(qreal width);
    void setCenterText(const QString& primary, const QString& secondary = QString());
    void setTextSizes(int primaryPx, int secondaryPx = 12);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    qreal m_progress = 0.0;
    qreal m_strokeWidth = 5.0;
    QColor m_trackColor = QColor("#E2E8F0");
    QColor m_arcColor = QColor("#3B82F6");
    QColor m_textColor = QColor("#111827");
    QColor m_subtextColor = QColor("#6B7280");
    QString m_primaryText;
    QString m_secondaryText;
    int m_primaryPx = 12;
    int m_secondaryPx = 11;
};

} // namespace lumina
