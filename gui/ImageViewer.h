#pragma once
#include <QFrame>
#include <QImage>
#include <QString>

// Shows one image scaled to fit, with a title above and a small caption below.
// Right-click -> "Save image as..." writes it to disk.
class ImageViewer : public QFrame {
    Q_OBJECT
public:
    explicit ImageViewer(QWidget* parent = nullptr);

    void setContent(const QString& title, const QImage& image, const QString& caption = QString());
    const QImage& image() const { return image_; }
    const QString& title() const { return title_; }

    QSize minimumSizeHint() const override { return QSize(180, 150); }
    QSize sizeHint() const override { return QSize(360, 300); }

protected:
    void paintEvent(QPaintEvent* event) override;
    void contextMenuEvent(QContextMenuEvent* event) override;

private:
    QImage image_;
    QString title_;
    QString caption_;
};
