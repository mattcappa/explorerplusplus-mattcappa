// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#include "stdafx.h"
#include "FrequentLocationsModel.h"
#include "FrequentLocationsStorageHelper.h"
#include "../Helper/ShellHelper.h"
#include <algorithm>
#include <ranges>

FrequentLocationsModel::FrequentLocationsModel(SystemClock *systemClock) :
	m_systemClock(systemClock)
{
}

void FrequentLocationsModel::SetLocationVisits(const std::vector<LocationVisitInfo> &locationVisits)
{
	m_locationVisits.clear();
	m_locationVisits.insert(locationVisits.begin(), locationVisits.end());
	m_locationsChangedSignal();
}

void FrequentLocationsModel::RegisterLocationVisit(const PidlAbsolute &pidl)
{
	auto &locationIndex = m_locationVisits.get<ByLocation>();
	auto itr = locationIndex.find(pidl);

	if (itr == locationIndex.end())
	{
		locationIndex.emplace(pidl, 1, m_systemClock->Now());
	}
	else
	{
		locationIndex.modify(itr,
			[this](auto &locationInfo) { locationInfo.AddVisit(m_systemClock->Now()); });
	}

	m_locationsChangedSignal();
}

const FrequentLocationsModel::ByVisitsIndex &FrequentLocationsModel::GetVisits() const
{
	return m_locationVisits.get<ByVisits>();
}

std::optional<std::wstring> FrequentLocationsModel::GetRemoteHost(const std::wstring &path)
{
	size_t start = 2;
	if (path.size() >= 8 && _wcsnicmp(path.c_str(), L"\\\\?\\UNC\\", 8) == 0)
	{
		start = 8;
	}
	else if (!path.starts_with(L"\\\\") || path.starts_with(L"\\\\?\\")
		|| path.starts_with(L"\\\\.\\"))
	{
		return std::nullopt;
	}

	auto end = path.find(L'\\', start);
	auto host = path.substr(start, end - start);
	if (host.empty() || host == L"." || host == L"..")
	{
		return std::nullopt;
	}

	return host;
}

std::vector<FrequentLocationsModel::RemoteLocation>
FrequentLocationsModel::GetRecentRemoteLocations() const
{
	std::vector<RemoteLocation> remoteLocations;
	for (const auto &visit : GetVisits())
	{
		std::wstring path;
		HRESULT hr = GetDisplayName(visit.GetLocation().Raw(), SHGDN_FORPARSING, path);
		if (FAILED(hr))
		{
			LOG(WARNING) << "Couldn't resolve location for recent remote PCs: " << hr;
			continue;
		}

		auto host = GetRemoteHost(path);
		if (host)
		{
			remoteLocations.push_back({ std::move(*host), visit });
		}
	}

	return SelectRecentRemoteLocations(std::move(remoteLocations));
}

std::vector<FrequentLocationsModel::RemoteLocation>
FrequentLocationsModel::SelectRecentRemoteLocations(std::vector<RemoteLocation> locations)
{
	std::ranges::sort(locations, std::greater{},
		[](const RemoteLocation &location) { return location.visit.GetLastVisitTime(); });

	std::vector<RemoteLocation> result;
	for (const auto &location : locations)
	{
		auto duplicate = std::ranges::find_if(result, [&](const auto &item)
			{ return _wcsicmp(item.host.c_str(), location.host.c_str()) == 0; });
		if (duplicate == result.end())
		{
			result.push_back(location);
			if (result.size() == MAX_RECENT_REMOTE_LOCATIONS)
			{
				break;
			}
		}
	}
	return result;
}

std::vector<LocationVisitInfo> FrequentLocationsModel::GetLocationsToStore() const
{
	std::vector<LocationVisitInfo> result;
	for (const auto &visit :
		GetVisits() | std::views::take(FrequentLocationsStorageHelper::MAX_ITEMS_TO_STORE))
	{
		result.push_back(visit);
	}

	for (const auto &remote : GetRecentRemoteLocations())
	{
		auto duplicate = std::ranges::find_if(result, [&](const auto &visit)
			{ return visit.GetLocation() == remote.visit.GetLocation(); });
		if (duplicate == result.end())
		{
			result.push_back(remote.visit);
		}
	}
	return result;
}

boost::signals2::connection FrequentLocationsModel::AddLocationsChangedObserver(
	const LocationsChangedSignal::slot_type &observer)
{
	return m_locationsChangedSignal.connect(observer);
}
