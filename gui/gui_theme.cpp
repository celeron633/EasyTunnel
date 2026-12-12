#include "gui_theme.h"

#include <algorithm>
#include <utility>

#include <QApplication>
#include <QFontDatabase>
#include <QSettings>
#include <QPainter>
#include <QPainterPath>
#include <QPalette>
#include <QProxyStyle>
#include <QStyle>
#include <QStyleFactory>
#include <QStyleOption>
#include <QWidget>

namespace gui_theme {

const QList<Profile>& Profiles() {
    static const QList<Profile> profiles = {
        {"green", "Phosphor Green",
         "#07120f", "#0a1b16", "#102a21", "#295440", "#548669",
         "#d3fbe3", "#92bca5", "#69f6a5", "#15462e",
         "#69f6a5", "#65dcf1", "#ffd57e", "#69f6a5", "#ff8787", "#ffd57e"},
        {"amber", "Amber CRT",
         "#160f08", "#21180e", "#302214", "#604324", "#946837",
         "#ffedcb", "#d4ad79", "#ffbe55", "#503412",
         "#ffbe55", "#9edecb", "#ff9282", "#b9e685", "#ff8e7d", "#ffce78"},
        {"blue", "DOS Blue",
         "#071748", "#0a205d", "#102f78", "#39569b", "#7598dc",
         "#f2f6ff", "#b3c9fa", "#65f5ff", "#17488e",
         "#65f5ff", "#a1fa99", "#ffda67", "#a1fa99", "#ff9898", "#ffda67"},
        {"ice", "Midnight Cyan",
         "#0a101a", "#101a28", "#182638", "#31465c", "#577590",
         "#e3effa", "#9fb7ce", "#60d8ff", "#173e56",
         "#60d8ff", "#bfa6ff", "#ffc865", "#65e6ac", "#ff899b", "#ffc865"},
        {"paper", "Paper Light",
         "#eaf0f5", "#ffffff", "#edf3f8", "#b8c8d7", "#8199af",
         "#152a45", "#506681", "#135aa9", "#d8ebff",
         "#135aa9", "#00786b", "#995900", "#007353", "#b8263a", "#995900"}
    };
    return profiles;
}

namespace {
Profile current;
constexpr auto kProfileKey = "gui/profile";
QSettings Preferences() {
    return QSettings(QSettings::IniFormat, QSettings::UserScope, "EasyTunnel", "EasyTunnel");
}
}  // namespace

const Profile& Current() { return current; }

namespace {
constexpr int kInputHeight = 24;

// Fusion does the drawing; this adjusts only what the style sheet cannot
// without taking over the whole control: flat check boxes, taller inputs and
// list-style combo popups.
class DesktopStyle : public QProxyStyle {
public:
    DesktopStyle() : QProxyStyle(QStyleFactory::create(QStringLiteral("Fusion"))) {}

    int pixelMetric(PixelMetric metric, const QStyleOption* option,
                    const QWidget* widget) const override {
        if (metric == PM_IndicatorWidth || metric == PM_IndicatorHeight) return 16;
        return QProxyStyle::pixelMetric(metric, option, widget);
    }

    QSize sizeFromContents(ContentsType type, const QStyleOption* option,
                           const QSize& contentsSize, const QWidget* widget) const override {
        QSize size = QProxyStyle::sizeFromContents(type, option, contentsSize, widget);
        if (type == CT_LineEdit || type == CT_SpinBox || type == CT_ComboBox) {
            size.setHeight(std::max(size.height(), kInputHeight));
        }
        return size;
    }

    int styleHint(StyleHint hint, const QStyleOption* option, const QWidget* widget,
                  QStyleHintReturn* returnData) const override {
        // A plain list popup instead of Fusion's menu-style popup, which is only
        // a few rows tall and scrolls with arrow buttons.
        if (hint == SH_ComboBox_Popup) return 0;
        return QProxyStyle::styleHint(hint, option, widget, returnData);
    }

    void drawPrimitive(PrimitiveElement element, const QStyleOption* option,
                       QPainter* painter, const QWidget* widget) const override {
        if (element == PE_IndicatorCheckBox || element == PE_IndicatorItemViewItemCheck
            || element == PE_IndicatorMenuCheckMark) {
            DrawCheckBox(option, painter);
            return;
        }
        QProxyStyle::drawPrimitive(element, option, painter, widget);
    }

private:
    static void DrawCheckBox(const QStyleOption* option, QPainter* painter) {
        const bool checked = option->state & State_On;
        const bool hovered = option->state & State_MouseOver;
        const QRectF box = QRectF(option->rect).adjusted(0.5, 0.5, -0.5, -0.5);
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing);
        if (!(option->state & State_Enabled)) painter->setOpacity(0.4);
        if (checked) {
            painter->setPen(Qt::NoPen);
            painter->setBrush(hovered ? current.accent.lighter(112) : current.accent);
            painter->drawRect(box);
            QPainterPath tick;
            tick.moveTo(box.left() + box.width() * 0.24, box.top() + box.height() * 0.52);
            tick.lineTo(box.left() + box.width() * 0.43, box.top() + box.height() * 0.70);
            tick.lineTo(box.left() + box.width() * 0.77, box.top() + box.height() * 0.32);
            painter->setPen(QPen(current.window, 1.6, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            painter->setBrush(Qt::NoBrush);
            painter->drawPath(tick);
        } else {
            painter->setPen(QPen(hovered ? current.accent : current.borderStrong, 1.0));
            painter->setBrush(current.surface);
            painter->drawRect(box);
        }
        painter->restore();
    }
};

QString StyleSheet() {
    QString sheet = QStringLiteral(R"(
QToolTip {
    color: @text; background: @surface; border: 1px solid @borderStrong;
    padding: 4px 6px;
}

QFrame#appHeader { background: @surfaceAlt; border-bottom: 1px solid @borderStrong; }
QLabel#brand { color: @accent; font-size: 16pt; font-weight: bold; }
QLabel#stateBadge, QLabel[identityBadge="true"], QLabel#onlineCount {
    background: @accentTint; color: @accent; padding: 3px 8px; font-weight: bold;
}
QLabel#stateBadge, QLabel[identityBadge="true"] { background: @muted; color: @window; }
QLabel#stateBadge[state="CONNECTED"] { background: @success; }
QLabel#stateBadge[state="CONNECTING"] { background: @warning; }
QLabel#stateBadge[state="WAITING"] { background: @accent; }
QLabel#stateBadge[state="ERROR"] { background: @failure; }
QLabel[tone="muted"] { color: @muted; }
QLabel[tone="warning"] { color: @warning; }
QLabel[tone="success"] { color: @success; }
QLabel[tone="failure"] { color: @failure; }

QTabWidget::pane { border: none; border-top: 1px solid @border; }
QTabWidget::tab-bar { left: 14px; }
QTabBar::tab {
    background: @surfaceAlt; color: @muted; border: 1px solid @border;
    font-weight: bold; padding: 7px 14px; margin-right: 3px;
}
QTabBar#settingsNavigation::tab { padding: 6px 10px; }
QTabBar::tab:hover { background: @accentTint; color: @accent; }
QTabBar::tab:selected { background: @accent; color: @window; border-color: @accent; }

QFrame[panel="true"], QGroupBox {
    background: @surface; border: 1px solid @borderStrong;
}
QLabel#panelTitle, QGroupBox { font-size: 12pt; font-weight: bold; color: @accent; }
QPlainTextEdit {
    background: @surface; color: @text; border: 1px solid @borderStrong; padding: 10px;
}
QLineEdit, QSpinBox, QComboBox {
    background: @surface; border: 1px solid @borderStrong;
    padding: 4px 8px; min-height: 21px;
}
QSpinBox, QComboBox { padding-right: 28px; }
QSpinBox::up-button, QSpinBox::down-button, QComboBox::drop-down {
    subcontrol-origin: padding; width: 26px; border: none;
    border-left: 1px solid @border; background: @surfaceAlt;
}
QSpinBox::up-button { subcontrol-position: top right; }
QSpinBox::down-button { subcontrol-position: bottom right; }
QSpinBox::up-button:hover, QSpinBox::down-button:hover, QComboBox::drop-down:hover {
    background: @accentTint;
}
QSpinBox::up-arrow { image: url(:/icons/up.xpm); width: 9px; height: 5px; }
QSpinBox::down-arrow, QComboBox::down-arrow {
    image: url(:/icons/down.xpm); width: 9px; height: 5px;
}
QLineEdit:focus, QSpinBox:focus, QComboBox:focus { border-color: @accent; }
QLineEdit:disabled, QSpinBox:disabled, QComboBox:disabled { background: @surfaceAlt; }
QCheckBox { spacing: 8px; }
QGroupBox[settingsCard="true"] { margin-top: 0; padding: 32px 0 0 0; }
QGroupBox[settingsCard="true"]::title { left: 16px; top: 12px; }
QComboBox QAbstractItemView {
    background: @surface; color: @text; selection-background-color: @accent;
    selection-color: @window; border: 1px solid @borderStrong;
}
QPushButton {
    background: @surfaceAlt; color: @text; border: 1px solid @borderStrong;
    padding: 5px 12px; min-height: 18px; font-weight: bold;
}
QPushButton[variant="primary"] { background: @accent; border-color: @accent; color: @window; }
QPushButton[variant="danger"] { background: @failure; border-color: @failure; color: @window; }
QPushButton:enabled:hover, QPushButton:enabled:focus {
    background: @accentTint; border-color: @accent; color: @accent;
}
QPushButton:enabled:pressed { background: @text; color: @window; }
QPushButton:disabled, QPushButton[variant]:disabled {
    color: @muted; background: @surfaceAlt; border-color: @border;
}
QPushButton[variant="compact"] { padding: 2px 10px; min-height: 0; }

QTableView, QHeaderView, QPlainTextEdit {
    font-family: "@fixedFont"; font-size: 11pt;
}
QTableView {
    background: @surface; alternate-background-color: @surfaceAlt;
    border: 1px solid @border; gridline-color: transparent;
    selection-background-color: @accentTint; selection-color: @text; outline: none;
}
QTableView::item { padding: 0 10px; border: none; }
QTableView::item:hover { background: @accentTint; }
QTableView::item:selected { background: @accentTint; color: @text; }
QHeaderView { background: transparent; }
QHeaderView::section {
    background: @surfaceAlt; color: @muted; border: none;
    border-bottom: 1px solid @border; padding: 6px 10px; font-weight: 600;
}
QTableCornerButton::section { background: @surfaceAlt; border: none; }

QScrollArea, QScrollArea > QWidget > QWidget { background: transparent; }
QScrollBar:vertical { background: transparent; width: 10px; margin: 2px; }
QScrollBar:horizontal { background: transparent; height: 10px; margin: 2px; }
QScrollBar::handle { background: @borderStrong; }
QScrollBar::handle:vertical { min-height: 24px; }
QScrollBar::handle:horizontal { min-width: 24px; }
QScrollBar::handle:hover { background: @accent; }
QScrollBar::add-line, QScrollBar::sub-line { width: 0; height: 0; }
QScrollBar::add-page, QScrollBar::sub-page { background: transparent; }

QStatusBar { background: @surface; padding: 2px 12px; border-top: 1px solid @border; }
QStatusBar::item { border: none; }
QStatusBar QLabel { padding: 2px 6px; }

QMenu {
    background: @surface; border: 1px solid @borderStrong;
    padding: 4px;
}
QMenu::item {
    background: transparent; padding: 6px 28px 6px 10px; min-width: 150px;
}
QMenu::item:selected { background: @accentTint; color: @text; }
QMenu::item:disabled { color: @muted; }
QMenu::separator { height: 1px; background: @border; margin: 4px 6px; }
)");
    sheet.replace(QStringLiteral("@fixedFont"), QApplication::font().family());
    // Longest names first so no token is a prefix of one replaced later.
    const std::pair<const char*, QColor> tokens[] = {
        {"@borderStrong", current.borderStrong},
        {"@border", current.border},
        {"@surfaceAlt", current.surfaceAlt},
        {"@surface", current.surface},
        {"@accentTint", current.accentTint},
        {"@accent", current.accent},
        {"@window", current.window},
        {"@muted", current.muted},
        {"@text", current.text},
        {"@success", current.success},
        {"@warning", current.warning},
        {"@failure", current.failure},
    };
    for (const auto& [token, color] : tokens) {
        sheet.replace(QLatin1String(token), color.name());
    }
    return sheet;
}

void ApplyPalette(QApplication& app) {
    QPalette palette;
    palette.setColor(QPalette::Window, current.window);
    palette.setColor(QPalette::WindowText, current.text);
    palette.setColor(QPalette::Base, current.surface);
    palette.setColor(QPalette::AlternateBase, current.surfaceAlt);
    palette.setColor(QPalette::ToolTipBase, current.surface);
    palette.setColor(QPalette::ToolTipText, current.text);
    palette.setColor(QPalette::PlaceholderText, current.borderStrong);
    palette.setColor(QPalette::Text, current.text);
    palette.setColor(QPalette::Button, current.surface);
    palette.setColor(QPalette::ButtonText, current.text);
    palette.setColor(QPalette::BrightText, Qt::white);
    palette.setColor(QPalette::Highlight, current.accent);
    palette.setColor(QPalette::HighlightedText, current.window);
    palette.setColor(QPalette::Link, current.accent);
    palette.setColor(QPalette::Light, current.surface);
    palette.setColor(QPalette::Midlight, current.surfaceAlt);
    palette.setColor(QPalette::Mid, current.border);
    palette.setColor(QPalette::Dark, current.borderStrong);
    const QColor disabledText = current.muted;
    for (const QPalette::ColorRole role :
         {QPalette::WindowText, QPalette::Text, QPalette::ButtonText}) {
        palette.setColor(QPalette::Disabled, role, disabledText);
    }
    palette.setColor(QPalette::Disabled, QPalette::Base, current.surfaceAlt);
    app.setPalette(palette);
    app.setStyleSheet(StyleSheet());
}

}  // namespace

void Apply(QApplication& app) {
    const QString id = Preferences().value(kProfileKey).toString();
    current = Profiles().first();
    for (const auto& profile : Profiles()) {
        if (profile.id == id) current = profile;
    }
    app.setStyle(new DesktopStyle());
    QFont font = QFontDatabase::systemFont(QFontDatabase::FixedFont);
#ifdef Q_OS_WIN
    font.setFamily(QStringLiteral("Consolas"));
#endif
    font.setPointSize(11);
    app.setFont(font);
    ApplyPalette(app);
}

bool SelectProfile(const Profile& profile) {
    current = profile;
    ApplyPalette(*qApp);
    auto settings = Preferences();
    settings.setValue(kProfileKey, profile.id);
    settings.sync();
    return settings.status() == QSettings::NoError;
}

void SetButtonVariant(QWidget* button, const char* variant) {
    if (button->property("variant").toString() == QLatin1String(variant)) return;
    button->setProperty("variant", QString::fromLatin1(variant));
    // Dynamic properties only take effect in the style sheet after a re-polish.
    button->style()->unpolish(button);
    button->style()->polish(button);
}

void PrepareMenu(QWidget* menu) {
    menu->setWindowFlags(menu->windowFlags() | Qt::FramelessWindowHint
                         | Qt::NoDropShadowWindowHint);
    menu->setAttribute(Qt::WA_TranslucentBackground);
}

}  // namespace gui_theme
