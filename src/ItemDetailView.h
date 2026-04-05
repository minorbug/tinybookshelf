#pragma once

#include <QWidget>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include "ApiClient.h"
#include "CoverCache.h"

class ItemDetailView : public QWidget
{
    Q_OBJECT
public:
    explicit ItemDetailView(CoverCache *cache, QWidget *parent = nullptr);
    void showItem(const ItemDetail &detail, const QVector<MediaProgress> &progress);
    void clear();
    QString currentItemId() const { return m_itemId; }
signals:
    void playRequested(const QString &itemId, const QString &episodeId);
    void chapterSeekRequested(double position);
private:
    void setupUi();
    void populateChapters(const ItemDetail &detail);
    void populateEpisodes(const ItemDetail &detail);
    QString formatDuration(double seconds) const;
    QString formatEpisodeBadge(const PodcastEpisode &ep) const;

    CoverCache *m_cache;
    QString m_itemId;
    QString m_mediaType;
    QLabel *m_coverLabel;
    QLabel *m_titleLabel;
    QLabel *m_authorLabel;
    QLabel *m_metaLabel;
    QPushButton *m_playBtn;
    QListWidget *m_listWidget;
};
