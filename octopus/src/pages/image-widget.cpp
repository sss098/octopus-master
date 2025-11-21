#include "image-widget.h"

#include "graphics/texture-widget.h"

#include <QVBoxLayout>

ImageDockWidget::ImageDockWidget(const QString& title, QWidget *parent, const Qt::WindowFlags flags)
    : DockWidget(title, parent, flags)
{
    setMinimumHeight(160);

    texture_widget_ = new TextureWidget();
    layout_->addWidget(texture_widget_);
}

void ImageDockWidget::preset(const av::frame& frame) const { texture_widget_->present(frame); }
