#include "jukebox/hooks/music_download_manager.hpp"

#include <optional>
#include <string>

#include <Geode/Result.hpp>
#include <Geode/binding/MusicDownloadManager.hpp>
#include <Geode/binding/SongInfoObject.hpp>
#include <Geode/utils/general.hpp>
#include <asp/fs/Path.hpp>
#include <asp/fs/fs.hpp>
#include <asp/fs/std.hpp>  // IWYU pragma: keep

#include "jukebox/events/get_song_info.hpp"
#include "jukebox/managers/nong_manager.hpp"
#include "jukebox/nong/nong.hpp"

using namespace jukebox;

namespace {
// Avoid m_fields on MusicDownloadManager because its virtual destructor/typeinfo
// isn't bound on macOS; MusicDownloadManager is a singleton anyway.
bool g_overrideSongInfo = false;

struct ScopedOverrideFlag {
    bool prev;
    explicit ScopedOverrideFlag(bool val) : prev(g_overrideSongInfo) { g_overrideSongInfo = val; }
    ~ScopedOverrideFlag() { g_overrideSongInfo = prev; }
};
}  // namespace

std::string JBMusicDownloadManager::pathForSong(int id) {
    NongManager::get().m_currentlyPreparingNong = std::nullopt;
    std::optional<Nongs*> nongs = NongManager::get().getNongs(id);
    if (!nongs.has_value()) { return MusicDownloadManager::pathForSong(id); }
    Nongs* value = nongs.value();
    Song* active = value->active();
    if (!asp::fs::exists(active->path().value())) {
        return MusicDownloadManager::pathForSong(id);
    }
    NongManager::get().m_currentlyPreparingNong = value;

    return active->path().value().string();
}

void JBMusicDownloadManager::onGetSongInfoCompleted(std::string p1, std::string p2) {
    ScopedOverrideFlag guard(true);
    MusicDownloadManager::onGetSongInfoCompleted(p1, p2);
    geode::Result<int> songIDRes = geode::utils::numFromString<int>(p2);
    if (songIDRes.isErr()) { return; }

    int songID = songIDRes.unwrap();

    SongInfoObject* obj = this->getSongInfoObject(songID);

    if (obj == nullptr) { return; }

    event::GetSongInfo(songID).send(event::GetSongInfoData {songID, obj->m_songName, obj->m_artistName});
}

SongInfoObject* JBMusicDownloadManager::getSongInfoObject(int id) {
    auto* og = MusicDownloadManager::getSongInfoObject(id);
    if (og == nullptr) { return og; }

    if (g_overrideSongInfo) { return og; }

    std::optional<Nongs*> opt = NongManager::get().getNongs(id);

    if (!opt) { return og; }

    Nongs* res = opt.value();
    Song* active = res->active();

    og->m_songName = active->metadata()->name;
    og->m_artistName = active->metadata()->artist;
    return og;
}
