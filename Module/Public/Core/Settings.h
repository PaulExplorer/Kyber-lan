// Copyright Armchair Developers / Sean Kahler. Licensed under GPLv3.

#pragma once

#include <SDK/TypeInfo.h>

#include <Windows.h>
#include <mutex>
#include <string>
#include <vector>

namespace Kyber
{
struct MapRotationEntry
{
    MapRotationEntry(const std::string& level, const std::string& mode)
        : level(level)
        , mode(mode)
    {}

    std::string level;
    std::string mode;
};

class MapRotation
{
public:
    MapRotationEntry GetNextEntry()
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        KYBER_ASSERT(!m_entries.empty());

        if (m_current + 1 > m_entries.size())
        {
            m_current = 0;
        }

        return m_entries[m_current++];
    }

    MapRotationEntry PeekNextEntry() const
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        KYBER_ASSERT(!m_entries.empty());

        uint16_t peakCurrent = m_current;
        if (peakCurrent + 1 > m_entries.size())
        {
            peakCurrent = 0;
        }

        return m_entries[peakCurrent];
    }

    bool Empty() const
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        return m_entries.empty();
    }

    void Reset()
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_entries.clear();
        m_current = 0;
    }

    void AddEntry(const std::string& level, const std::string& mode)
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_entries.emplace_back(level, mode);
    }

    void RemoveNextEntry()
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        if (m_entries.empty())
        {
            KYBER_LOG(Error, "Attempted to remove entry when nothing exists in the rotation.");
            return;
        }

        if (m_entries.size() == 1)
        {
            KYBER_LOG(Warning, "Attempted to remove next entry in map rotation when there is only one entry in the list.");
            return;
        }

        uint16_t peakCurrent = m_current;
        if (peakCurrent + 1 > m_entries.size())
        {
            peakCurrent = 0;
        }

        m_entries.erase(m_entries.begin() + peakCurrent);
    }

    // Returns a copy of the map rotation
    std::vector<MapRotationEntry> GetList() const
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        return m_entries;
    }

    uint16_t GetIndex() const
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        return m_current;
    }

    uint16_t GetCurrentPlayingIndex() const
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        if (m_entries.empty())
        {
            return 0;
        }

        return m_current == 0 ? 0 : static_cast<uint16_t>((m_current - 1) % m_entries.size());
    }

private:
    mutable std::mutex m_mutex;
    std::vector<MapRotationEntry> m_entries;
    uint16_t m_current = 0;
};

class KyberSettingsManager
{
public:
    KyberSettingsManager();

    void RegisterSettings(const char* groupName, TypeInfo* typeInfo);
    void ApplySettings();

private:
    struct RegisteredSettings
    {
        std::string groupName;
        TypeInfo* typeInfo;
    };

    std::vector<RegisteredSettings> m_registeredSettings;
};
}