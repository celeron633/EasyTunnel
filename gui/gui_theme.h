#pragma once

#include <QColor>
#include <QList>
#include <QString>

#include "../tunnel_engine.h"

class QApplication;
class QWidget;

namespace gui_theme {

struct Profile {
    QString id;
    QString name;
    QColor window, surface, surfaceAlt, border, borderStrong;
    QColor text, muted, accent, accentTint;
    QColor tx, rx, latency, success, failure, warning;
};

const QList<Profile>& Profiles();
const Profile& Current();
bool SelectProfile(const Profile& profile);

struct StateStyle {
    const char* label;
    QColor color;
};

inline StateStyle StyleFor(TunnelState state) {
    switch (state) {
        case TunnelState::Connected: return {"CONNECTED", Current().success};
        case TunnelState::Connecting: return {"CONNECTING", Current().warning};
        case TunnelState::Waiting: return {"WAITING", Current().accent};
        case TunnelState::Error: return {"ERROR", Current().failure};
        default: return {"DISCONNECTED", Current().muted};
    }
}

// "color: #rrggbb;" fragment for label style sheets.
inline QString TextColorStyle(const QColor& color) {
    return QStringLiteral("color: %1;").arg(color.name());
}

// Application palette, Fusion controls and shared QSS.
void Apply(QApplication& app);

// Buttons carry a "variant" property the style sheet keys on: "primary" (accent
// fill), "danger" (red fill), "compact" (small, for table rows) or empty.
void SetButtonVariant(QWidget* button, const char* variant);

// Use the same frame for popup and tray menus.
void PrepareMenu(QWidget* menu);

}  // namespace gui_theme
