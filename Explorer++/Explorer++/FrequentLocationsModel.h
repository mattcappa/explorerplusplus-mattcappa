// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#pragma once

#include "LocationVisitInfo.h"
#include "../Helper/Pidl.h"
#include <boost/multi_index/composite_key.hpp>
#include <boost/multi_index/hashed_index.hpp>
#include <boost/multi_index/mem_fun.hpp>
#include <boost/multi_index/ordered_index.hpp>
#include <boost/multi_index/tag.hpp>
#include <boost/multi_index_container.hpp>
#include <boost/signals2.hpp>
#include <optional>
#include <string>

// Stores information about how often locations are visited. A sorted set of frequently visited
// locations can be retrieved.
class FrequentLocationsModel
{
public:
	using LocationsChangedSignal = boost::signals2::signal<void()>;

	struct RemoteLocation
	{
		std::wstring host;
		LocationVisitInfo visit;
	};

	static constexpr size_t MAX_RECENT_REMOTE_LOCATIONS = 10;

	// This struct and the one below are used as tags with the multi_index_container. That is, they
	// allow specific indices to be accessed in a more descriptive way (rather than by the index
	// order number).
	struct ByVisits
	{
	};

	struct ByLocation
	{
	};

	// clang-format off
	using LocationVisits = boost::multi_index_container<LocationVisitInfo,
		boost::multi_index::indexed_by<
			// An index of visits, sorted by visit count and then last visit time (when the visit
			// counts are the same).
			boost::multi_index::ordered_non_unique<
				boost::multi_index::tag<ByVisits>,
				boost::multi_index::composite_key<
					LocationVisitInfo,
					boost::multi_index::const_mem_fun<LocationVisitInfo, int, &LocationVisitInfo::GetNumVisits>,
					boost::multi_index::const_mem_fun<LocationVisitInfo, SystemClock::TimePoint,
						&LocationVisitInfo::GetLastVisitTime>
				>,
				// Items are sorted in descending order of visit count (i.e. most visited first) and
				// descending order of last visit time (i.e. most recently visited items first).
				boost::multi_index::composite_key_compare<
					std::greater<int>,
					std::greater<SystemClock::TimePoint>
				>
			>,
			// A non-sorted index of visits, based on the pidl.
			boost::multi_index::hashed_unique<
				boost::multi_index::tag<ByLocation>,
				boost::multi_index::const_mem_fun<LocationVisitInfo, PidlAbsolute, &LocationVisitInfo::GetLocation>
			>
		>
	>;
	// clang-format on

	using ByVisitsIndex = LocationVisits::index<ByVisits>::type;

	FrequentLocationsModel(SystemClock *systemClock);

	void SetLocationVisits(const std::vector<LocationVisitInfo> &locationVisits);
	void RegisterLocationVisit(const PidlAbsolute &pidl);
	const ByVisitsIndex &GetVisits() const;
	std::vector<RemoteLocation> GetRecentRemoteLocations() const;
	std::vector<LocationVisitInfo> GetLocationsToStore() const;
	static std::optional<std::wstring> GetRemoteHost(const std::wstring &path);
	static std::vector<RemoteLocation> SelectRecentRemoteLocations(
		std::vector<RemoteLocation> locations);
	boost::signals2::connection AddLocationsChangedObserver(
		const LocationsChangedSignal::slot_type &observer);

private:
	SystemClock *const m_systemClock;
	LocationVisits m_locationVisits;
	LocationsChangedSignal m_locationsChangedSignal;
};
