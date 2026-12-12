#include "main_window.h"

#include <QApplication>
#include <QCheckBox>
#include <QClipboard>
#include <QDateTime>
#include <QHBoxLayout>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScrollBar>
#include <QVBoxLayout>

#include "../log.h"
#include "gui_theme.h"

namespace {
constexpr int kMaxLogLines = 2000;
}  // namespace

QWidget* MainWindow::BuildLogTab() {
    auto* tab = new QWidget(this);
    auto* layout = new QVBoxLayout(tab);
    layout->setContentsMargins(18, 14, 18, 12);
    layout->setSpacing(12);
    logLineCount_ = new QLabel(tab);

    auto* toolbar = new QHBoxLayout();
    auto* copyButton = new QPushButton(QStringLiteral("Copy all"), tab);
    copyButton->setToolTip(QStringLiteral("Copy all in-memory log lines to the clipboard"));
    auto* clearButton = new QPushButton(QStringLiteral("Clear"), tab);
    logAutoScroll_ = new QCheckBox(QStringLiteral("Auto-scroll"), tab);
    logAutoScroll_->setChecked(true);
    logLineCount_->setProperty("tone", "muted");
    auto* title = new QLabel(QStringLiteral("Event log"), tab);
    title->setObjectName(QStringLiteral("panelTitle"));
    toolbar->addWidget(title);
    toolbar->addWidget(logLineCount_);
    toolbar->addStretch(1);
    toolbar->addWidget(logAutoScroll_);
    toolbar->addSpacing(10);
    toolbar->addWidget(copyButton);
    toolbar->addWidget(clearButton);
    layout->addLayout(toolbar);

    logView_ = new QPlainTextEdit(tab);
    logView_->setReadOnly(true);
    logView_->setLineWrapMode(QPlainTextEdit::NoWrap);
    logView_->setMaximumBlockCount(kMaxLogLines);
    layout->addWidget(logView_, 1);

    const std::string filePath = GetLogFilePath();
    auto* fileLabel = new QLabel(QStringLiteral("File: %1").arg(
        filePath.empty() ? QStringLiteral("unavailable") : QString::fromStdString(filePath)), tab);
    fileLabel->setProperty("tone", "muted");
    fileLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
    layout->addWidget(fileLabel);

    connect(copyButton, &QPushButton::clicked, this, [this] {
        QApplication::clipboard()->setText(logView_->toPlainText());
    });
    connect(clearButton, &QPushButton::clicked, this, [this] {
        logView_->clear();
        UpdateLogLineCount();
    });
    connect(logAutoScroll_, &QCheckBox::toggled, this, [this](bool enabled) {
        if (enabled) {
            logView_->verticalScrollBar()->setValue(logView_->verticalScrollBar()->maximum());
        }
    });
    UpdateLogLineCount();
    return tab;
}

// blockCount() is 1 for both an empty document and a single line, so the
// count is refreshed explicitly after every change instead of on its signal.
void MainWindow::UpdateLogLineCount() {
    const int lines = logView_->document()->isEmpty()
        ? 0 : logView_->document()->blockCount();
    logLineCount_->setText(QStringLiteral("%1 lines").arg(lines));
}

void MainWindow::DrainLog() {
    std::vector<std::string> lines;
    {
        std::lock_guard<std::mutex> lock(logMutex_);
        if (pendingLogLines_.empty()) return;
        lines.swap(pendingLogLines_);
    }
    QString text;
    for (const std::string& line : lines) {
        if (!text.isEmpty()) text += '\n';
        text += QString::fromStdString(line);
    }
    QScrollBar* scrollBar = logView_->verticalScrollBar();
    const int previousPosition = scrollBar->value();
    logView_->appendPlainText(text);
    scrollBar->setValue(logAutoScroll_->isChecked() ? scrollBar->maximum()
                                                    : previousPosition);
    UpdateLogLineCount();
}

// Called from any thread; the UI tick appends the buffered lines.
void MainWindow::OnLog(LogLevel /*level*/, const std::string& message) {
    std::lock_guard<std::mutex> lock(logMutex_);
    const std::string timestamp = QDateTime::currentDateTime()
        .toString(QStringLiteral("yyyy-MM-dd HH:mm:ss.zzz ")).toStdString();
    // Prefix continuation lines too, using the same arrival time for one message.
    std::size_t start = 0;
    do {
        const auto end = message.find('\n', start);
        std::string line = message.substr(start, end == std::string::npos
            ? std::string::npos : end - start);
        if (!line.empty() && line.back() == '\r') line.pop_back();
        pendingLogLines_.push_back(timestamp + line);
        if (end == std::string::npos) break;
        start = end + 1;
    } while (start < message.size());
    if (pendingLogLines_.size() > kMaxLogLines) {
        pendingLogLines_.erase(pendingLogLines_.begin(),
                               pendingLogLines_.end() - kMaxLogLines);
    }
}
