#pragma once

#include <QMainWindow>
#include <QStackedWidget>
#include <QToolBar>
#include <QComboBox>
#include <QLineEdit>
#include <QToolButton>
#include <QPushButton>
#include <QLabel>

#include "ApiClient.h"
#include "AudioEngine.h"
#include "ProgressSync.h"
#include "LibraryModel.h"
#include "LibraryView.h"
#include "ItemDetailView.h"
#include "PlayerBar.h"
#include "BookmarkManager.h"
#include "CoverCache.h"

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(ApiClient *api, QWidget *parent = nullptr);

protected:
    void closeEvent(QCloseEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;

private slots:
    void onLoginComplete(bool success, const QString &error);
    void onLibrariesReady(const QVector<LibraryInfo> &libraries, const QString &defaultId);
    void onLibraryItemsReady(const QVector<LibraryItem> &items, int page);
    void onItemActivated(const QString &itemId);
    void onItemDetailReady(const ItemDetail &detail);
    void onPlayRequested(const QString &itemId, const QString &episodeId);
    void onPlaybackSessionReady(const PlaybackSession &session);
    void onCoverReady(const QString &itemId, const QByteArray &data);
    void onNetworkError(const QString &message);
    void onLibraryChanged(int index);
    void onSearchTextChanged(const QString &text);
    void onSearchCleared();
    void navigateBack();

private:
    void setupToolbar();
    void setupCentralWidget();
    void loadLibraryItems();
    void showSearch();
    void hideSearch();

    ApiClient *m_api;
    AudioEngine *m_engine;
    ProgressSync *m_sync;
    LibraryModel *m_model;
    BookmarkManager *m_bookmarks;
    CoverCache *m_coverCache;

    QToolBar *m_toolbar;
    QPushButton *m_backBtn;
    QAction *m_backAction;
    QComboBox *m_libraryCombo;
    QToolButton *m_searchBtn;
    QLineEdit *m_searchEdit;
    QLabel *m_statusLabel;

    QStackedWidget *m_stack;
    LibraryView *m_libraryView;
    ItemDetailView *m_detailView;

    PlayerBar *m_playerBar;

    QVector<LibraryInfo> m_libraries;
    int m_currentPage = 0;
    bool m_searchActive = false;
    QString m_currentPlayingItemId;
    double m_pendingSeekPosition = -1;
};
