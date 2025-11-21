#ifndef SCANNER_VIDEO_WINDOW_H
#define SCANNER_VIDEO_WINDOW_H

#include "media/ffmpeg-wrapper.h"
#include "widgets/dock-widget.h"

class TextureWidget;

class ImageDockWidget final : public DockWidget
{
    Q_OBJECT
public:
    explicit ImageDockWidget(const QString& title, QWidget *parent = nullptr,
                             Qt::WindowFlags flags = Qt::WindowFlags());

    void preset(const av::frame& frame) const;

private:
    QPointer<TextureWidget> texture_widget_{};
};

#endif //! SCANNER_VIDEO_WINDOW_H