# tinybookshelf — Design Spec

A lightweight Qt5 Widgets audiobookshelf client for 32-bit low-end Linux hardware.

## Target Hardware

- **Device:** Acer Aspire One D250 (2009 netbook)
- **CPU:** Intel Atom N270/N280, single-core hyperthreaded, ~1.6GHz
- **RAM:** 1GB (possibly 2GB with chip upgrade)
- **GPU:** Intel GMA 950 — basic X11 accel, no useful GL
- **Display:** 1024x600 (usable: ~1024x550 after window chrome)
- **OS:** Debian Edu 12 (Bookworm), 32-bit
- **Performance target:** <30MB RSS, <2s cold start

## Scope

### In scope (v1)

- Browse audiobook and podcast libraries on an audiobookshelf server
- Search library items
- Stream playback (direct play for common formats, server HLS transcode for exotic ones)
- Chapter navigation, seeking, bookmarks
- Progress sync with server (resume across devices)
- Config via INI file (no settings UI)

### Out of scope (v1)

- Offline/download support
- Playback speed adjustment
- Sleep timer
- E-book/PDF reader
- Multiple server configs
- QML
- Socket.IO (poll REST instead)
- Any UI for editing server connection

## Architecture

```
┌─────────────┐     ┌──────────────┐     ┌─────────────────┐
│ ConfigManager│────>│  ApiClient   │────>│ Audiobookshelf   │
│ (TOML file)  │     │ (REST/JSON)  │     │ Server           │
└─────────────┘     └──────┬───────┘     └─────────────────┘
                           │
              ┌────────────┼────────────┐
              v            v            v
      ┌─────────────┐ ┌────────┐ ┌──────────────┐
      │ LibraryModel │ │AudioEng│ │ ProgressSync │
      │ (list model) │ │(player)│ │ (60s timer)  │
      └──────┬──────┘ └───┬────┘ └──────────────┘
             v             v
      ┌──────────────────────────────────┐
      │          MainWindow              │
      │  Toolbar | ContentStack | Player │
      └──────────────────────────────────┘
```

### Modules

**ConfigManager** — Reads `~/.config/tinybookshelf/config.ini` at startup via QSettings. Provides server URL and credentials. No write path, no UI.

```ini
[server]
url=http://192.168.1.50:13378
username=matt
password=hunter2
```

**ApiClient** — Wraps QNetworkAccessManager. Handles all HTTP to the audiobookshelf server. Authenticates via POST `/login`, caches JWT in memory, re-authenticates on 401. All methods return via signals (async, non-blocking). Responsible for:

- Authentication (login, token refresh via re-login)
- Library listing and browsing (paginated)
- Item detail fetching
- Search
- Playback session lifecycle (start, sync, close)
- Cover image fetching

**LibraryModel** — QAbstractListModel subclass. Backs the library grid view. Stores a flat list of library items with: id, title, author/podcastAuthor, coverUrl, mediaType, hasProgress, progressPercent. Fetches pages on demand as user scrolls (lazy pagination). Supports switching between libraries and search result mode.

**AudioEngine** — Wraps QMediaPlayer (GStreamer backend on Linux, CoreAudio on Mac). Manages:

- Loading playback sessions from the API response
- Multi-track audiobooks: maintains track list, maps absolute book position to track index + offset, auto-advances across tracks
- Chapter metadata: maps chapter start/end to absolute times, provides next/prev chapter navigation
- Seek: handles cross-track seeking transparently
- Bookmark storage: reads/writes `~/.config/tinybookshelf/bookmarks.json`
- Error recovery: auto-retry on network drop (5s delay), skip failed tracks

Playback request includes `supportedMimeTypes` listing formats GStreamer handles natively (MP3, AAC, FLAC, OGG, OPUS). The server direct-plays matching formats and falls back to HLS transcode for exotic ones. This avoids unnecessary transcoding while ensuring compatibility.

**ProgressSync** — QTimer-based. Every 60 seconds during active playback, pushes current position to `/api/session/{id}/sync`. On app launch, reads user's `mediaProgress` from the login response to populate resume positions. On app close, sends final sync + closes the playback session.

**MainWindow** — Top-level QMainWindow. Contains:

- Toolbar (QToolBar)
- Content stack (QStackedWidget with library, detail, and search pages)
- Player bar (custom QWidget, docked at bottom)

## UI Design

### Design Principles

Optimized for a 1024x600 10.1" screen driven by mouse/trackpad. Every pixel has purpose.

- **Information density over whitespace.** This is a small screen — show content, not padding. Use the dense end of the 8pt grid (4px, 8px, 12px spacing).
- **Flat hierarchy.** Two levels max: library grid -> item detail. No deep navigation, no nested menus.
- **Hick's Law.** Minimize choices per screen. Library view shows items. Detail view shows play + chapters. Player bar shows transport controls. That's it.
- **Fitts' Law.** Player controls are always at the screen edge (bottom-docked). Primary actions (play, seek) are the largest targets.
- **No animations.** The GMA 950 and Atom CPU can't spare cycles for transitions. All view switches are instant.

### Color Palette

Dark theme — appropriate for a media player, easy on the eyes for long listening sessions, and high contrast on the D250's TN panel.

60-30-10 rule:

| Role | Color | Hex | Usage |
|------|-------|-----|-------|
| Base (60%) | Dark charcoal | `#1e1e2e` | Window background, content areas |
| Surface (30%) | Slate | `#2d2d3d` | Cards, player bar, toolbar |
| Accent (10%) | Warm amber | `#e5a649` | Play button, active states, progress indicator |
| Text primary | Off-white | `#e0e0e0` | Titles, labels |
| Text secondary | Muted gray | `#8888a0` | Author names, metadata |
| Error | Soft red | `#d94f4f` | Connection errors, failed loads |

Why amber: warm, inviting (this is a cozy audiobook app, not a code editor), high contrast against dark backgrounds, distinct from link-blue and error-red.

### Typography

Qt5 Widgets inherits system font. On Debian 12 this is typically DejaVu Sans or Noto Sans — both are clear at small sizes.

Dense UI scale (ratio 1.125):

| Element | Size | Weight |
|---------|------|--------|
| Item title in grid | 11px | Bold |
| Author/subtitle in grid | 10px | Normal |
| Detail view title | 16px | Bold |
| Detail view metadata | 12px | Normal |
| Chapter list items | 11px | Normal |
| Player bar track title | 11px | Bold |
| Player bar time | 10px | Monospace |
| Toolbar labels | 11px | Normal |

### Layout

Total: 1024x550 usable (after DE window chrome).

```
┌──────────────────────────────────────────────────┐
│ [< Back]  Library: "Audiobooks" [v]    [Search]  │  32px - Toolbar
├──────────────────────────────────────────────────┤
│                                                  │
│  ┌──────┐ ┌──────┐ ┌──────┐ ┌──────┐ ┌──────┐  │
│  │cover │ │cover │ │cover │ │cover │ │cover │  │
│  │80x80 │ │80x80 │ │80x80 │ │80x80 │ │80x80 │  │
│  │Title │ │Title │ │Title │ │Title │ │Title │  │  478px - Content
│  │Author│ │Author│ │Author│ │Author│ │Author│  │
│  └──────┘ └──────┘ └──────┘ └──────┘ └──────┘  │
│  ┌──────┐ ┌──────┐ ┌──────┐ ┌──────┐ ┌──────┐  │
│  │ ...  │ │ ...  │ │ ...  │ │ ...  │ │ ...  │  │
│  └──────┘ └──────┘ └──────┘ └──────┘ └──────┘  │
│                                                  │
├──────────────────────────────────────────────────┤
│ [<<] [>||] [>>]  ══════●═══  Ch 3/12  1:23:45   │  40px - Player bar
│ "Chapter Three: The Garden"              [Bkmk]  │
└──────────────────────────────────────────────────┘
```

### Library Grid View

QListView in IconMode with a custom QStyledItemDelegate.

- **Grid cell:** ~190px wide x ~130px tall (5 columns at 1024px with 8px gutters)
- **Cover art:** 80x80px, square with 2px radius corners, centered in cell
- **Title:** below cover, 11px bold, single line, elided with ellipsis
- **Author:** below title, 10px muted, single line, elided
- **Progress indicator:** thin 2px amber bar at bottom of cover if item has progress
- **Hover state:** surface color lightens slightly (`#3d3d4d`)
- **Selection:** amber left border accent (2px)

Scrolling: QListView's native scroll, with scroll bar styled thin (6px) and auto-hiding. Lazy pagination — fetch next 50 items when scroll nears bottom.

Podcast vs audiobook differentiation: small "POD" badge in top-right of cover for podcast items, using accent color background.

### Item Detail View

Shown when user clicks a library item. Replaces grid in the content stack.

```
┌──────────────────────────────────────────────────┐
│ [< Back]  Library: "Audiobooks" [v]    [Search]  │
├──────────────────────────────────────────────────┤
│ ┌────────┐                                       │
│ │ Cover  │  Title (16px bold)                    │
│ │120x120 │  Author (12px muted)                  │
│ │        │  Duration: 12h 34m  |  Chapters: 24   │
│ └────────┘  [ >>> Play from 3:45:20 ]            │
│─────────────────────────────────────────────────│
│ Chapters:                                        │
│  > 1. The Beginning ..................... 0:00:00 │
│    2. The Journey ..................... 0:45:12   │
│    3. The Garden ...................... 1:23:45   │
│    ...                                           │
│    (scrollable list)                             │
├──────────────────────────────────────────────────┤
│ [<<] [>||] [>>]  ══════●═══  Ch 3/12  1:23:45   │
└──────────────────────────────────────────────────┘
```

- Cover and metadata side-by-side (horizontal layout saves vertical space)
- Play button is the primary CTA — largest element, amber accent, shows resume position if available ("Play from 3:45:20") or "Play" if starting fresh
- Chapter list takes remaining vertical space, scrollable
- Currently playing chapter highlighted with amber text
- Clicking a chapter seeks to that position

**Podcast variant:** Same layout, but the chapter list is replaced with an **episode list** showing: season/episode badge (e.g., "S2 E5"), episode title, publish date, duration. Episodes are sorted by season then episode number (newest first by default). The season badge is displayed in a muted accent style when present; episodes without season data just show the title. Clicking an episode starts playback of that episode (POST `/api/items/{id}/play/{episodeId}`). The currently playing episode is highlighted in amber.

### Search

Triggered by clicking the search icon in toolbar or pressing Ctrl+F. The toolbar search icon is replaced with a QLineEdit (inline search field). Results replace the grid in the content area using the same grid layout. Pressing Escape or clicking the X clears search and returns to browse.

### Player Bar

Always visible at bottom when a playback session is active. Hidden when nothing is playing.

- **Height:** 40px, split into two conceptual rows within that space
- **Top row (20px):** transport controls (prev chapter, play/pause, next chapter), seek slider, time display (current / total)
- **Bottom row (20px):** chapter title (elided), bookmark button (right-aligned)
- **Background:** surface color (`#2d2d3d`)
- **Play/pause button:** 28x28px, amber accent, largest target
- **Skip buttons:** 20x20px
- **Seek slider:** custom-styled QSlider, amber fill, thin track (4px), round handle (10px)
- **Bookmark button:** small star icon, amber when bookmarked

### Bookmarks Dialog

Triggered by clicking bookmark button. Simple QDialog:

- "Add bookmark at current position" button at top
- List of existing bookmarks for current item: title (editable), position, delete button
- Clicking a bookmark seeks to that position
- Stored in `~/.config/tinybookshelf/bookmarks.json`

```json
[
  {
    "libraryItemId": "abc123",
    "position": 4520.5,
    "title": "Good passage about gardens",
    "createdAt": "2026-04-04T12:00:00Z"
  }
]
```

### Keyboard Shortcuts

| Key | Action |
|-----|--------|
| Space | Play/pause |
| Left arrow | Seek back 10s |
| Right arrow | Seek forward 30s |
| Ctrl+Left | Previous chapter |
| Ctrl+Right | Next chapter |
| Ctrl+F | Focus search |
| Escape | Clear search / go back |
| Ctrl+B | Add bookmark |
| Ctrl+Q | Quit |

## API Integration

### Authentication

1. POST `/login` with `{"username": "...", "password": "..."}` 
2. Response: `{"user": {..., "mediaProgress": [...]}, "userDefaultLibraryId": "...", "serverSettings": {...}, "ereaderDevices": [...]}`
3. Extract `user.token` from response — this is the JWT
4. Attach `Authorization: Bearer <token>` to all subsequent requests
5. On any 401 response, re-login with stored credentials. If re-login fails, show error in toolbar and stop.

### Library Browsing

1. GET `/api/libraries` — returns array of libraries with id, name, mediaType
2. Populate library dropdown in toolbar
3. GET `/api/libraries/{id}/items?limit=50&page=0&sort=media.metadata.title&minified=1` — paginated item list
4. Each item has: id, media.metadata.title, media.metadata.authorName, media.coverPath, mediaType
5. Cover URL: `{serverUrl}/api/items/{id}/cover?token={jwt}&width=160` (request 2x resolution for quality, display at 80px)

### Search

GET `/api/libraries/{id}/search?q={query}&limit=25`

Response contains categorized results: `book`, `podcast`, `authors`, `series`. For v1, we display `book` and `podcast` results in the grid.

### Playback

**Start session:**
POST `/api/items/{id}/play` (or `/api/items/{id}/play/{episodeId}` for podcasts)

Request body:
```json
{
  "deviceInfo": {
    "clientName": "tinybookshelf",
    "clientVersion": "0.1.0"
  },
  "supportedMimeTypes": [
    "audio/mpeg",
    "audio/mp4",
    "audio/flac",
    "audio/ogg",
    "audio/x-m4b"
  ],
  "mediaPlayer": "tinybookshelf"
}
```

The server direct-plays files whose MIME type is in `supportedMimeTypes`. For unsupported formats, the server transcodes to HLS (M3U8 + .ts segments). QMediaPlayer via GStreamer handles both direct streams and HLS playlists.

Response: PlaybackSession with:
- `id` — session ID
- `audioTracks[]` — array of `{index, startOffset, duration, contentUrl, mimeType}`
- `currentTime` — server's last known position
- `chapters[]` — array of `{id, start, end, title}`

**Audio stream URL:** `{serverUrl}{contentUrl}?token={jwt}`

**Sync progress:**
POST `/api/session/{sessionId}/sync`
```json
{
  "currentTime": 4520.5,
  "timeListened": 60,
  "duration": 45000
}
```

**Close session:**
POST `/api/session/{sessionId}/close`
Same body as sync. Called on: app quit, switching to different item, explicit stop.

### Cover Image Caching

- Cache directory: `~/.cache/tinybookshelf/covers/`
- Filename: `{itemId}.jpg`
- On first load: fetch from API, save to disk, load into QPixmap
- On subsequent loads: read from disk
- QPixmapCache with 5MB limit for in-memory thumbnails (~50 covers at 80x80)
- No cache eviction in v1 — disk is cheap, these are small files

## Multi-Track Playback

Audiobooks often consist of multiple audio files. The server returns them as an ordered `audioTracks[]` array.

**Track list management:**
```
Track 0: startOffset=0,      duration=3600   (0:00:00 - 1:00:00)
Track 1: startOffset=3600,   duration=2400   (1:00:00 - 1:40:00)
Track 2: startOffset=6000,   duration=4200   (1:40:00 - 2:50:00)
```

**Absolute position -> track mapping:**
Given an absolute time `t`, find the track where `startOffset <= t < startOffset + duration`. The seek offset within that track is `t - startOffset`.

**Track advancement:**
When QMediaPlayer emits `mediaStatusChanged(EndOfMedia)`, load the next track and play from offset 0. If it's the last track, the book is finished — close the session.

**Cross-track seeking:**
When user seeks to absolute time `t`:
1. Find target track index
2. If same track: just seek within QMediaPlayer
3. If different track: load new track URL, once loaded seek to offset

## Error Handling

| Scenario | Response |
|----------|----------|
| Config file missing/malformed | Print error to stderr, exit with message |
| Server unreachable | Show "Cannot connect to server" in toolbar, retry every 30s |
| Login fails (401) | Show "Login failed — check config" in toolbar, stop |
| Stream interrupted mid-playback | Pause, show "Connection lost" in player bar, auto-retry every 5s for up to 1 minute |
| Track load fails | Skip to next track, show brief error. If all tracks fail, stop playback with error |
| Cover fetch fails | Show default placeholder (solid color with first letter of title) |

## Build System

**CMake** project. Single binary target.

**Dependencies (Debian 12 packages):**
- `qtbase5-dev` — core widgets, networking, JSON
- `qtmultimedia5-dev` — QMediaPlayer
- `libgstreamer1.0-dev` + plugins — QtMultimedia backend
- `cmake` (3.25+)

**Mac development dependencies (Homebrew):**
- `qt@5`
- CMake

**Project structure:**
```
tinybookshelf/
├── CMakeLists.txt
├── src/
│   ├── main.cpp
│   ├── ConfigManager.h / .cpp
│   ├── ApiClient.h / .cpp
│   ├── AudioEngine.h / .cpp
│   ├── ProgressSync.h / .cpp
│   ├── LibraryModel.h / .cpp
│   ├── MainWindow.h / .cpp
│   ├── LibraryView.h / .cpp        # grid view with custom delegate
│   ├── ItemDetailView.h / .cpp     # detail page
│   ├── PlayerBar.h / .cpp          # bottom player widget
│   └── BookmarkDialog.h / .cpp     # bookmark management
├── resources/
│   └── icons/                       # play, pause, skip, bookmark, search SVGs
├── docs/
│   └── superpowers/specs/
│       └── 2026-04-04-tinybookshelf-design.md
└── README.md (not created by us)
```

**Build commands:**
```bash
# Mac (development)
mkdir build && cd build
cmake .. -DCMAKE_PREFIX_PATH=$(brew --prefix qt@5)
make -j$(sysctl -n hw.ncpu)

# Debian 12 (target)
mkdir build && cd build
cmake ..
make -j2
```

## Testing Strategy

No automated test framework in v1. Testing is manual:

1. Build and run on Mac — verify UI layout, API integration, search, navigation
2. SSH into Aspire One, build, and run — verify performance, audio playback via GStreamer, memory usage
3. Key metrics to validate on target hardware:
   - RSS < 30MB idle, < 50MB during playback with covers loaded
   - Cold start < 2 seconds
   - Library scroll is smooth (no visible lag)
   - Audio playback doesn't stutter
   - Chapter transitions are seamless
