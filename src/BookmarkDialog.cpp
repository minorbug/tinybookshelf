#include "BookmarkDialog.h"
#include "Theme.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QInputDialog>

BookmarkDialog::BookmarkDialog(BookmarkManager *mgr, const QString &libraryItemId,
                               double currentPosition, QWidget *parent)
    : QDialog(parent), m_mgr(mgr), m_libraryItemId(libraryItemId), m_currentPosition(currentPosition)
{
    setWindowTitle("Bookmarks");
    setMinimumSize(400, 300);

    auto *layout = new QVBoxLayout(this);

    auto *addBtn = new QPushButton(QString("Add bookmark at %1").arg(formatTime(currentPosition)), this);
    addBtn->setStyleSheet(
        QString("background-color: %1; color: %2; border: none; border-radius: 4px; font-weight: bold; padding: 6px 12px;")
            .arg(Theme::Accent, Theme::Base));
    connect(addBtn, &QPushButton::clicked, this, [this]() {
        bool ok;
        QString title = QInputDialog::getText(this, "Bookmark Title", "Title:", QLineEdit::Normal,
            QString("Bookmark at %1").arg(formatTime(m_currentPosition)), &ok);
        if (ok && !title.isEmpty()) {
            m_mgr->addBookmark(m_libraryItemId, m_currentPosition, title);
            refresh();
        }
    });
    layout->addWidget(addBtn);

    m_list = new QListWidget(this);
    m_list->setStyleSheet(
        QString("QListWidget { background: %1; border: none; }"
                "QListWidget::item { padding: 6px 8px; color: %2; }"
                "QListWidget::item:hover { background: %3; }")
            .arg(Theme::Base, Theme::TextPrimary, Theme::SurfaceHover));
    layout->addWidget(m_list);

    auto *bottomLayout = new QHBoxLayout;
    auto *deleteBtn = new QPushButton("Delete", this);
    connect(deleteBtn, &QPushButton::clicked, this, [this]() {
        auto *item = m_list->currentItem();
        if (!item) return;
        QDateTime createdAt = item->data(Qt::UserRole + 1).toDateTime();
        m_mgr->removeBookmark(m_libraryItemId, createdAt);
        refresh();
    });

    auto *goBtn = new QPushButton("Go to", this);
    connect(goBtn, &QPushButton::clicked, this, [this]() {
        auto *item = m_list->currentItem();
        if (!item) return;
        emit seekRequested(item->data(Qt::UserRole).toDouble());
        accept();
    });

    auto *closeBtn = new QPushButton("Close", this);
    connect(closeBtn, &QPushButton::clicked, this, &QDialog::reject);

    bottomLayout->addWidget(deleteBtn);
    bottomLayout->addStretch();
    bottomLayout->addWidget(goBtn);
    bottomLayout->addWidget(closeBtn);
    layout->addLayout(bottomLayout);

    refresh();
}

void BookmarkDialog::refresh()
{
    m_list->clear();
    auto bookmarks = m_mgr->bookmarksFor(m_libraryItemId);
    for (const auto &bm : bookmarks) {
        QString text = QString("%1  —  %2").arg(bm.title).arg(formatTime(bm.position));
        auto *item = new QListWidgetItem(text, m_list);
        item->setData(Qt::UserRole, bm.position);
        item->setData(Qt::UserRole + 1, bm.createdAt);
    }
}

QString BookmarkDialog::formatTime(double seconds) const
{
    int total = static_cast<int>(seconds);
    int h = total / 3600, m = (total % 3600) / 60, s = total % 60;
    return QString("%1:%2:%3").arg(h).arg(m, 2, 10, QChar('0')).arg(s, 2, 10, QChar('0'));
}
