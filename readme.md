
Created **`foo_podcasts`**, a foobar2000 v2.x component built against the latest official **foobar2000 SDK (`SDK-2026-10-01`)** for both **x64** and **Win32**.

### Features Implemented
- **Search Podcasts & Direct RSS/Atom Feeds** ([podcast_model.cpp](file:///c:/Users/achre/OneDrive/Documents/fbp/foo_podcasts/podcast_model.cpp), [rss_parser.cpp](file:///c:/Users/achre/OneDrive/Documents/fbp/foo_podcasts/rss_parser.cpp)):
  - Searches podcasts via the public iTunes Search API (`https://itunes.apple.com/search?media=podcast`).
  - Also accepts direct `http://` or `https://` RSS 2.0 / Atom feed URLs in the search bar.
- **Follow List & Persistence** ([podcast_model.cpp](file:///c:/Users/achre/OneDrive/Documents/fbp/foo_podcasts/podcast_model.cpp)):
  - **Follow / Unfollow** podcasts from search results or your followed list.
  - Persists followed feeds, cached episodes, played state, and downloaded file paths in foobar2000's `fb2k::configStore`.
- **Play & Enqueue** ([podcast_model.cpp](file:///c:/Users/achre/OneDrive/Documents/fbp/foo_podcasts/podcast_model.cpp)):
  - **Play** (or double-click an episode) adds the episode to a `"Podcasts"` playlist and starts playback immediately.
  - **Enqueue** appends the episode to the `"Podcasts"` playlist without interrupting current playback.
  - Automatically plays the local downloaded file when available (configurable in Preferences), or streams the episode URL directly.
- **Download Manager** ([http_client.cpp](file:///c:/Users/achre/OneDrive/Documents/fbp/foo_podcasts/http_client.cpp)):
  - Downloads episodes in the background via WinHTTP with live percentage progress (`Downloading X%`), cancel support, and local file deletion.
- **Refresh & Auto-Refresh** ([component.cpp](file:///c:/Users/achre/OneDrive/Documents/fbp/foo_podcasts/component.cpp), [podcast_ui.cpp](file:///c:/Users/achre/OneDrive/Documents/fbp/foo_podcasts/podcast_ui.cpp)):
  - **Refresh** (selected feed) and **Refresh All** buttons, plus optional auto-refresh on foobar2000 startup.
- **UI & Preferences** ([podcast_ui.cpp](file:///c:/Users/achre/OneDrive/Documents/fbp/foo_podcasts/podcast_ui.cpp), [preferences.cpp](file:///c:/Users/achre/OneDrive/Documents/fbp/foo_podcasts/preferences.cpp)):
  - **Default UI Element** (`Podcasts` under Media Library Viewers) with foobar2000 color/font/dark-mode integration, episode show notes viewer, and right-click context menus.
  - **View → Podcasts** main menu command to open a standalone Podcasts window.
  - **Preferences → Tools → Podcasts** to configure the download folder, startup auto-refresh, local playback preference, and max cached episodes per feed.

### Build Artifacts
- Packaged component (x64 + Win32): [foo_podcasts.fb2k-component](file:///c:/Users/achre/OneDrive/Documents/fbp/foo_podcasts/foo_podcasts.fb2k-component)
- 64-bit DLL: [foo_podcasts.dll (x64)](file:///c:/Users/achre/OneDrive/Documents/fbp/foo_podcasts/bin/x64/Release/foo_podcasts.dll)
- 32-bit DLL: [foo_podcasts.dll (Win32)](file:///c:/Users/achre/OneDrive/Documents/fbp/foo_podcasts/bin/Win32/Release/foo_podcasts.dll)
- Visual Studio project: [foo_podcasts.vcxproj](file:///c:/Users/achre/OneDrive/Documents/fbp/foo_podcasts/foo_podcasts.vcxproj)

### How to Install
1. Double-click [foo_podcasts.fb2k-component](file:///c:/Users/achre/OneDrive/Documents/fbp/foo_podcasts/foo_podcasts.fb2k-component) (or in foobar2000 open **File → Preferences → Components → Install...** and select it), then restart foobar2000.
2. Open it via **View → Podcasts**, or add the **Podcasts** panel to your layout via **View → Layout → Enable layout editing mode**.
