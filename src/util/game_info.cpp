// SPDX-FileCopyrightText: 2024 RPCS4 Contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "game_info.hpp"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QPixmap>
#include <QByteArray>
#include <QDataStream>
#include <QDateTime>

// ============================================================================
// SFO binary format structures (mirrors the core's SFOLoader.hpp)
// ============================================================================
//
// We replicate the minimal SFO parsing needed for the GUI here so that
// game_info.cpp does not depend on the core static library. This keeps
// the GUI build independent and avoids pulling in the emulation engine
// just to read game metadata.
//
// SFO Header (16 bytes):
//   u32 magic           // "\0PSF" (0x00505346)
//   u32 version
//   u32 key_table_start
//   u32 data_table_start
//   u32 n_entries
//
// SFO Index Entry (16 bytes each):
//   u16 key_offset      // relative to key_table_start
//   u16 data_fmt        // 0x0404 = UTF-8, 0x0204 = UTF-8 special, 0x0404 = int
//   u32 data_len        // actual data length (without null)
//   u32 data_max_len    // max data length (with null)
//   u32 data_offset     // relative to data_table_start
// ============================================================================

#pragma pack(push, 1)
struct SFOHeader {
    std::uint32_t magic;
    std::uint32_t version;
    std::uint32_t key_table_start;
    std::uint32_t data_table_start;
    std::uint32_t n_entries;
};

struct SFOIndexEntry {
    std::uint16_t key_offset;
    std::uint16_t data_fmt;
    std::uint32_t data_len;
    std::uint32_t data_max_len;
    std::uint32_t data_offset;
};
#pragma pack(pop)

// ============================================================================
// Minimal SFO parser
// ============================================================================

static bool readSFO(const QString& path,
                    std::unordered_map<std::string, std::string>& strings,
                    std::unordered_map<std::string, std::uint32_t>& ints) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        return false;
    }

    const QByteArray data = file.readAll();
    file.close();

    if (static_cast<size_t>(data.size()) < sizeof(SFOHeader)) {
        return false;
    }

    const auto* header = reinterpret_cast<const SFOHeader*>(data.constData());

    // Validate magic: "\0PSF" = 0x00 0x50 0x53 0x46
    const std::uint8_t expected_magic[] = {0x00, 0x50, 0x53, 0x46};
    const auto* raw_magic = reinterpret_cast<const std::uint8_t*>(&header->magic);
    if (std::memcmp(raw_magic, expected_magic, 4) != 0) {
        return false;
    }

    for (std::uint32_t i = 0; i < header->n_entries; i++) {
        const size_t entry_offset = sizeof(SFOHeader) + (sizeof(SFOIndexEntry) * i);
        if (entry_offset + sizeof(SFOIndexEntry) > static_cast<size_t>(data.size())) {
            break;
        }

        const auto* entry = reinterpret_cast<const SFOIndexEntry*>(
            data.constData() + entry_offset);

        // Read key string
        const size_t key_pos = header->key_table_start + entry->key_offset;
        if (key_pos >= static_cast<size_t>(data.size())) continue;

        std::string key;
        const char* key_ptr = data.constData() + key_pos;
        while (key_pos + key.length() < static_cast<size_t>(data.size()) && *key_ptr != '\0') {
            key += *key_ptr++;
        }

        // Read data
        const size_t data_pos = header->data_table_start + entry->data_offset;
        if (data_pos >= static_cast<size_t>(data.size())) continue;

        switch (entry->data_fmt) {
        case 0x0404:  // UTF-8 string
        case 0x0204:  // UTF-8 string (special)
        {
            std::string value;
            size_t max_read = std::min(static_cast<size_t>(entry->data_max_len),
                                       static_cast<size_t>(data.size()) - data_pos);
            const char* val_ptr = data.constData() + data_pos;
            for (size_t j = 0; j < max_read && val_ptr[j] != '\0'; j++) {
                value += val_ptr[j];
            }
            strings[key] = value;
            break;
        }
        case 0x0404:  // Integer
        {
            if (data_pos + 4 <= static_cast<size_t>(data.size())) {
                std::uint32_t value;
                std::memcpy(&value, data.constData() + data_pos, 4);
                ints[key] = value;
            }
            break;
        }
        default:
            break;
        }
    }

    return true;
}

// Helper: look up a string key in the SFO data, with a default
static QString sfoString(const std::unordered_map<std::string, std::string>& strings,
                          const std::string& key, const QString& defaultVal = QString()) {
    auto it = strings.find(key);
    if (it != strings.end() && !it->second.empty()) {
        return QString::fromUtf8(it->second.c_str(), static_cast<int>(it->second.length()));
    }
    return defaultVal;
}

// ============================================================================
// GameInfo serialization
// ============================================================================

QString GameInfo::serialize() const {
    // Format: key=value pairs separated by newlines
    // Only store per-game persistent data (not SFO metadata)
    QStringList parts;
    parts << QStringLiteral("title_id=%1").arg(title_id);
    parts << QStringLiteral("play_time=%1").arg(play_time);
    parts << QStringLiteral("last_played=%1").arg(last_played);
    parts << QStringLiteral("is_hidden=%1").arg(is_hidden ? 1 : 0);
    parts << QStringLiteral("compatibility=%1").arg(compatibility);
    return parts.join(QLatin1Char('\n'));
}

GameInfo GameInfo::deserialize(const QString& data) {
    GameInfo info;
    const QStringList lines = data.split(QLatin1Char('\n'), Qt::SkipEmptyParts);
    for (const QString& line : lines) {
        const int eq = line.indexOf(QLatin1Char('='));
        if (eq <= 0) continue;
        const QString key = line.left(eq);
        const QString value = line.mid(eq + 1);

        if (key == QLatin1String("title_id"))        info.title_id = value;
        else if (key == QLatin1String("play_time"))   info.play_time = value;
        else if (key == QLatin1String("last_played")) info.last_played = value.toInt();
        else if (key == QLatin1String("is_hidden"))   info.is_hidden = (value.toInt() != 0);
        else if (key == QLatin1String("compatibility")) info.compatibility = value;
    }
    return info;
}

// ============================================================================
// Image loading
// ============================================================================

QPixmap loadGameIcon(const QString& game_dir) {
    const QString icon_path = game_dir + QLatin1String("/sce_sys/icon0.png");
    QPixmap pixmap;
    if (QFileInfo::exists(icon_path)) {
        pixmap.load(icon_path);
    }
    return pixmap;
}

QPixmap loadCoverArt(const QString& game_dir) {
    const QString pic_path = game_dir + QLatin1String("/sce_sys/pic0.png");
    QPixmap pixmap;
    if (QFileInfo::exists(pic_path)) {
        pixmap.load(pic_path);
    }
    return pixmap;
}

// ============================================================================
// Game directory parsing
// ============================================================================

bool parseGameDirectory(const QString& dir, GameInfo& info) {
    const QString sfo_path = dir + QLatin1String("/sce_sys/param.sfo");
    if (!QFileInfo::exists(sfo_path)) {
        return false;
    }

    std::unordered_map<std::string, std::string> strings;
    std::unordered_map<std::string, std::uint32_t> ints;

    if (!readSFO(sfo_path, strings, ints)) {
        return false;
    }

    // Populate GameInfo from SFO data
    info.title        = sfoString(strings, "TITLE");
    info.title_id     = sfoString(strings, "TITLE_ID");
    info.version      = sfoString(strings, "APP_VER");
    info.serial       = info.title_id;  // PS4 uses TITLE_ID as serial
    info.category     = sfoString(strings, "CATEGORY");
    info.content_id   = sfoString(strings, "CONTENT_ID");
    info.install_path = QDir(dir).absolutePath();
    info.icon_path    = dir + QLatin1String("/sce_sys/icon0.png");
    info.pic_path     = dir + QLatin1String("/sce_sys/pic0.png");

    // Check firmware version if available
    info.firmware_version = sfoString(strings, "SYSTEM_VER");

    // Load images
    info.icon      = loadGameIcon(dir);
    info.cover_art = loadCoverArt(dir);

    return !info.title_id.isEmpty();
}

// ============================================================================
// Directory scanning
// ============================================================================

QList<GameInfo> scanGamesDirectory(const QString& dir) {
    QList<GameInfo> games;
    QDir game_dir(dir);

    if (!game_dir.exists() || !game_dir.isReadable()) {
        return games;
    }

    // Each game is an immediate subdirectory containing sce_sys/param.sfo
    const QStringList entries = game_dir.entryList(
        QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name);

    for (const QString& entry : entries) {
        const QString full_path = game_dir.absoluteFilePath(entry);

        // Skip directories that look like non-game folders
        if (entry.startsWith(QLatin1Char('.'))) continue;

        GameInfo info;
        if (parseGameDirectory(full_path, info)) {
            games.append(info);
        }
    }

    return games;
}
