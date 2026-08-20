// SPDX-FileCopyrightText: 2024 RPCS4 Contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QString>
#include <QPixmap>
#include <QDateTime>
#include <QUuid>
#include <QList>

// ============================================================================
// GameInfo - Represents a single game entry in the user's library
// ============================================================================
//
// Each GameInfo is populated by scanning a PS4 game directory and reading
// the param.sfo file located at sce_sys/param.sfo. The SFO (System File
// Object) contains metadata such as the game title, title ID, version,
// category, and content ID.
//
// GameInfo instances can be serialized to a string for per-game persistent
// storage (play time, last played timestamp, hidden state, etc.) in QSettings.
//

struct GameInfo {
    QString title_id;       // e.g. "CUSA00900"
    QString title;          // e.g. "Bloodborne"
    QString version;        // e.g. "1.09"
    QString serial;         // typically same as title_id
    QString category;       // "GD" = Game Disc, "PG" = Patch, etc.
    QString content_id;     // Sony content ID
    QString install_path;   // absolute path to the game directory
    QString icon_path;      // path to sce_sys/icon0.png
    QString pic_path;       // path to sce_sys/pic0.png (cover art)
    QString play_time;      // formatted play time string (e.g. "12h 34m")
    int last_played = 0;    // unix timestamp of last play session
    bool is_hidden = false;
    QString compatibility;  // "Playable", "Ingame", "Intro", "Boots", "Broken", "Unknown"
    QString firmware_version; // minimum required firmware

    QPixmap icon;           // loaded icon pixmap (128x128)
    QPixmap cover_art;      // loaded cover art pixmap (pic0.png)

    // Serialize this GameInfo to a string for QSettings storage.
    // Only stores per-game data (play_time, last_played, is_hidden).
    // The rest is re-read from param.sfo on each scan.
    QString serialize() const;

    // Deserialize from a previously serialized string.
    // Returns a partial GameInfo; the caller must merge SFO data.
    static GameInfo deserialize(const QString& data);

    // Two GameInfo are equal if they refer to the same game.
    bool operator==(const GameInfo& other) const { return title_id == other.title_id; }
    bool operator!=(const GameInfo& other) const { return !(*this == other); }
};

// ============================================================================
// Game scanning functions
// ============================================================================

// Scans a directory for PS4 game folders.
// Each immediate subdirectory is checked for sce_sys/param.sfo.
// Returns a list of parsed GameInfo structs.
QList<GameInfo> scanGamesDirectory(const QString& dir);

// Attempts to parse a single directory as a PS4 game.
// Returns true if the directory contains a valid param.sfo, false otherwise.
// On success, `info` is populated with metadata from the SFO.
bool parseGameDirectory(const QString& dir, GameInfo& info);

// Loads the game icon (icon0.png) from the game's sce_sys/ directory.
// Returns a null pixmap if the file does not exist or cannot be loaded.
QPixmap loadGameIcon(const QString& game_dir);

// Loads the cover art (pic0.png) from the game's sce_sys/ directory.
// Returns a null pixmap if the file does not exist or cannot be loaded.
QPixmap loadCoverArt(const QString& game_dir);
