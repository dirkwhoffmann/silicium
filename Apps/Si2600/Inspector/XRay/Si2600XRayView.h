// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#pragma once

#include <QImage>
#include <QQuickItem>

/* Live view of the X-Ray texture. The item follows the frames of its window, so
 * it is idle while the window is hidden.
 */
class Si2600XRayView : public QQuickItem {

    Q_OBJECT

    // Copy of the most recent X-Ray texture
    QImage image;

    QMetaObject::Connection m_frameConnection;

  public:

    explicit Si2600XRayView(QQuickItem *parent = nullptr);

  protected:

    QSGNode *updatePaintNode(QSGNode *node, UpdatePaintNodeData *) override;
    void itemChange(ItemChange change, const ItemChangeData &value) override;

  private:

    // Copies the X-Ray texture
    void grab();
};
